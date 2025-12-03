
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/ide.h>
#include <linux/gpio.h>
#include <linux/io.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/fs.h>
#include <linux/semaphore.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/errno.h>
#include <linux/string>

/**********************************************
 * file name      :INTn_input.c
 * author         :null
 * version        :V1.0
 * describe       :INTn input
 *********************************************/
#define E6193IRQ_CNT            1
#define E6193IRQ_NAME          "88E6193_INTn"

#define E6193_INTN_VALUE        0x01
#define E6193_INTN_INVAL        0xFF
#define E6193_INTN_NUM          1

#define E6193_INTN_GPIO          27



#define PCH_PCR_BASE_ADDRESS    0xFD000000
#define PCH_PCR_ADDRESS(Pid, Off) (PCH_PCR_BASE_ADDRESS | ((Pid) << 16) | (Off))

/* PCH Device / Function Type */
#define GPIO_WEST_PORT_ID   (0xC2)
#define GPIO_EAST_PORT_ID   (0xC5)

/* GPIO West Sideband Registers*/
#define PAD_OWN_WEST2_2_OFF        (0x28)
#define HOSTSW_OWN_WEST2_0_OFF     (0x120)   
#define PAD_CFG_DW0_GBE3_LED1_OFF  (0x960)
#define PAD_CFG_DW1_GBE3_LED1_OFF  (0x964)
#define PAD_CFG_DW2_GBE3_LED1_OFF  (0x964)

/* Register address */
#define PAD_OWN_WEST2_2_ADDR       PCH_PCR_ADDRESS(GPIO_WEST_PORT_ID, PAD_OWN_WEST2_2_OFF)
#define HOSTSW_OWN_WEST2_0_ADDR    PCH_PCR_ADDRESS(GPIO_WEST_PORT_ID, HOSTSW_OWN_WEST2_0_OFF)
#define PAD_CFG_DW0_GBE3_LED1_ADDR PCH_PCR_ADDRESS(GPIO_WEST_PORT_ID, PAD_CFG_DW0_GBE3_LED1_OFF)
#define PAD_CFG_DW1_GBE3_LED1_ADDR PCH_PCR_ADDRESS(GPIO_WEST_PORT_ID, PAD_CFG_DW1_GBE3_LED1_OFF)
#define PAD_CFG_DW2_GBE3_LED1_ADDR PCH_PCR_ADDRESS(GPIO_WEST_PORT_ID, PAD_CFG_DW2_GBE3_LED1_OFF)

#define REGISTER_LENGTH   4

static struct resource iomem_resource[] = {
    [0] = {
        .name  = "WEST2 mem" 
        .start = PAD_OWN_WEST2_2_ADDR,
        .end   = (PAD_OWN_WEST2_2_ADDR + REGISTER_LENGTH - 1),
        .flags = IORESOURCE_MEM,
    },
    [1] = {
        .start = HOSTSW_OWN_WEST2_0_ADDR,
        .end   = (HOSTSW_OWN_WEST2_0_ADDR + REGISTER_LENGTH - 1),
        .flags = IORESOURCE_MEM,
    },
    [2] = {
        .start = HOSTSW_OWN_WEST2_0_ADDR,
        .end   = (HOSTSW_OWN_WEST2_0_ADDR + REGISTER_LENGTH - 1),
        .flags = IORESOURCE_MEM,
    },
    [3] = {
        .start = PAD_CFG_DW1_GBE3_LED1_ADDR,
        .end   = (PAD_CFG_DW1_GBE3_LED1_ADDR + REGISTER_LENGTH - 1),
        .flags = IORESOURCE_MEM,
    },
    [4] = {
        .start = PAD_CFG_DW2_GBE3_LED1_ADDR,
        .end   = (PAD_CFG_DW2_GBE3_LED1_ADDR + REGISTER_LENGTH - 1),
        .flags = IORESOURCE_MEM,
    },
};

/* Register name */
static void __iomem *P_PAD_OWN_WEST2_2_ADDR;
static void __iomem *P_HOSTSW_OWN_WEST2_0_ADDR;
static void __iomem *P_PAD_CFG_DW0_ADDR;
static void __iomem *P_PAD_CFG_DW1_ADDR;
static void __iomem *P_PAD_CFG_DW2_ADDR;

struct irq_intndesc {
    int gpio;
    int irq_num;
    unsigned char value;
    char name[10];
    irqreturn_t (*handler)(int, void *);
};

struct e6193irq_dev {
    dev_t  devid;
    int major;
    int minor;
    struct cdev cdev;
    struct class *class;
    struct device *device;
    struct device_node *nd;
    struct timer_list timer;
    struct irq_desc irqdesc[E6193_INTN_NUM];
    struct fasync_struct *async_queue;
};

struct e6193irq_dev e6193irq;
/* @description     : Set private data
* 
* @param - inode    : inode
* @param - filp     : file struct pointer
* @return           : 
*/
static int e6193irq_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &e6193irq;
    return 0;

}
/* @description     : Use the fasync_helper function to initialize structure member variables
* 
* @param - fd       : file descriptor
* @param - filp     : file struct pointer
* @param - on       : 
* @return           : fasync_struct init return
*/
static int e6193_fasync(int fd, struct file *filp, int on)
{
    struct e6193irq_dev *dev = filp->private_date;
    return fasync_helper(fd, filp, on, &dev->async_queue); 
}
/* @description     : Free the fasync_struct pointer variable
* 
* @param - inode    : inode pointer
* @param - filp     : file struct pointer
* @return           : 
*/
static int e6193_release(struct inode *inode, struct file *filp)
{
    return e6193_fasync(-1, filp, 0); 
}

static const struct file_operation e6193irq_fops = {
    .owner = THIS_MODE,
    .open = e6193irq_open,
    .release = e6193_release,
    .fasync = e6193_fasync,
};

/* @description      : interrupt servier function, start timer,delay 10ms
* 
* @param - irq       : interrupt number
* @param - dev_id    : device struct
* @return            : irqreturn_t
*/
static irqreturn_t e6193intn_handler(int irq, void * dev_id)
{
    struct e6193irq_dev *dev = (struct e6193irq_dev *)dev_id;

    dev->timer.data = (volatile long)dev_id;
    mod_timer(&dev->timer, jiffies + msecs_to_jiffies(10));
    return IRQ_RETVAL(IRQ_HANDLED);
}

/* @description       : The timer service function is used to eliminate the jitter of the key. 
                        After the timer arrives, read the key value again. If the key is still pressed, 
                        it means that the key is valid.
*  @param - arg       : interrupt number
*  @return            : NULL 
*/
void timer_function(unsigned char arg)
{
    unsigned char value;
    struct e6193irq_dev *dev = (struct e6193irq_dev *)arg;


    if (dev->async_queue) {
        kill_fasync(&dev->async_queue, SIGIO, POLL_IN);
}


/*
* @descriptiom    : Irq IO Init
* @param - dev    : device struct
* @return         : init result
*/
static int irqio_init(struct e6193irq_dev *dev)
{
    int ret;
    unsigned int val = 0;
    struct resource *gpiosource[5];


    request_mem_region()

    P_PAD_OWN_WEST2_2_ADDR = ioremap(iomem_resource[0].start, resource_size(iomem_resource[0]));
    P_HOSTSW_WEST2_0_ADDR = ioremap(iomem_resource[1].start, resource_size(iomem_resource[1]));
    P_PAD_CFG_DW0_ADDR = ioremap(iomem_resource[2].start, resource_size(iomem_resource[2]));
    P_PAD_CFG_DW1_ADDR = ioremap(iomem_resource[3].start, resource_size(iomem_resource[3]));
    P_PAD_CFG_DW2_ADDR = ioremap(iomem_resource[4].start, resource_size(iomem_resource[4]));


    val = readl(P_PAD_OWN_WEST2_2_ADDR);
    val &=  0xFCFFFFFF;
    writel(val, P_PAD_OWN_WEST2_2_ADDR);
    
    val = readl(P_HOSTSW_WEST2_0_ADDR);
    val &= 0xFFBFFFF;
    writel(val, P_HOSTSW_WEST2_0_ADDR);

    val = readl(P_PAD_CFG_DW0_ADDR);
    val &= 0xFFFFE3FF;
    val |= 0x00100000;
    writel(val, P_PAD_CFG_DW0_ADDR);

    val = readl(P_PAD_CFG_DW1_ADDR);
    val |= 0x0000001F;
    writel(val, P_PAD_CFG_DW1_ADDR);


    dev->irqdesc[0].gpio = E6193_INTN_GPIO;
    /* request gpio */
    memset(dev->irqdesc[0].name, 0, sizeof(dev->irqdesc[0].name));
    sprintf(dev->irqdesc[0].name, "INTN%d", 0);
    ret = gpio_request(dev->irqdesc[0].gpio, keyinputdev.irqkeydesc[0].name);
    if (ret) {
        printk("Failed to request gpio \r\n");
        ret = -EINVAL;
        goto failed_findnode;
    }

    ret = gpio_direction_input(dev->irqdesc[0].gpio);
    if (ret < 0)
        goto failed_setinput;
    dev->irqdesc[0].irq_num = gpiod_to_irq(dev->irqdesc[0].gpio);


    /* requeset handle */
    dev->irqdesc[0].handler = e6193intn_handler;
    dev->irqdesc[0].value = E6193_INTN_INVAL;

    ret = request_irq(dev->irqdesc[0].irq_num, dev->irqdesc[0].handler,
                    IRQF_TRIGGER_FALLING | IRQF_TRIGGER_RSING,
                    dev->irqdesc[0].name, &e6193irq);
    if (ret < 0) {
        printk("irq %d request failed! \n", dev->irqdesc[0].irq_num);
        goto failed_irq;
    }
    /* init timer */
    init_timer(&dev->timer);
    dev->timer.function = timer_function;

    return 0;

failed_irq:
failed_setinput:
    gpio_free(dev->irqdesc[0].gpio);
failed_findnode:
    return ret;
}

/* 
* @description     : drives enter function
* @param           : NULL
* @return          : 
*/
static int __init e6193intn_init(void)
{
    int ret = 0;

    e6193irq.major = 0;
    if (e6193irq.major) {
        e6193irq.devid = MKDEV(e6193irq.major, 0);
        ret = register_chrdev_region(e6193irq.devid, E6193IRQ_CNT, E6193IRQ_NAME);
    } else {
        ret = alloc_chrdev_region(&e6193irq.devid, 0, E6193IRQ_CNT, E6193IRQ_NAME);
        e6193irq.major = MAJOR(e6193irq.devid);
        e6193irq.minor = MINOR(e6193irq.devid);
    }
    if (ret < 0)
        goto failed_devid;

    /* add char device */
    e6193irq.cdev.ower = THIS_MODULE;
    cdev_init(&e6193irq.cdev, &e6193irq_fops);
    ret = cdev_add(&e6193irq.cdev, e6193irq.devid, E6193IRQ_CNT);
    if (ret < 0)
        goto failed_cdev;

    /* add device inode */
    /* create class*/
    e6193irq.class = class_create(THIS_MODULE, E6193IRQ_NAME);
    if (IS_ERR(e6193irq.class)) {
        ret = PTR_ERR(e6193irq.class);
        goto failed_class;
    }
    /* create device */
    e6193irq.device = device_create(e6193irq.class, NULL, e6193irq.devid, NULL, E6193IRQ_NAME);
    if (IS_ERR(e6193irq.device)) {
        ret = PTR_ERR(e6193irq.device);
        goto failed_device;
    }

    /* init IO */
    ret = irqio_init(&e6193irq);
    if (ret < 0) 
        goto failed_irqinit;

    return 0;

failed_irqinit:
failed_device:
    class_destory(e6193irq.class);
failed_class:
    cdev_del(&e6193irq.cdev);
failed_cdev:
    unregister_chrdev_region(e6193irq.devid, E6193IRQ_CNT);
failed_devid:
    return ret;
}
/* 
* @description    : drives leave function
* @param          : NULL
* @pretun         : NULL
*/
static void __exit e6193intn_exit(void)
{

    iou
    /* free irq */
    free_irq(e6193irq.irqdesc[0].irqnum, &e6193irq);
    /* free gpio */
    gpio_free(e6193irq.irqdesc[0].gpio);
    /* delete timer */
    del_timer_sync(&e6193irq.timer);
    /* unregister of char device */
    cdev_del(&e6193irq.cdev);
    unregister_chrdev_region(e6193irq.devid, E6193IRQ_CNT);

    device_destroy(e6193irq.class, e6193irq.devid);
    class_destory(e6193irq.class);
    
}

module_init(e6193intn_init);
module_exit(e6193intn_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("leill")；
