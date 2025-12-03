#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdint.h>
#include <ctype.h>
#include <unistd.h>
#include <signal.h>
#include <sys/time.h>
#include <time.h>

#define CMD_STR_LEN  0x40
#define RET_MSG_LEN  0x1000

#define CMD_BPWD_READ   1
#define CMD_BPWD_WRITE  0

#define CMD_ON_BOARD    1
#define CMD_EXT_SLOT    0


#define PTHREAD_MUTEX_ENABLE
typedef enum _ng_cmd_type {

    NG_CMD_BPWD = 0,
    NG_CMD_HWM,
    NG_CMD_PMBUS,
    NG_CMD_SLOT,
    NG_CMD_TRANS,
    NG_CMD_SFP
}ng_cmd_type;



typedef enum _ng_bpwd_type {
    
    NG_BPWD_SET_TIME1 = 0,
    NG_BPWD_SET_TIME2,
    NG_BPWD_SET_TIME3,
    NG_BPWD_RESET_TIME1,
    NG_BPWD_RESET_TIME2,
    NG_BPWD_RESET_TIME3,
    NG_BPWD_WDT1_START,
    NG_BPWD_WDT2_START,
    NG_BPWD_WDT3_START,
    NG_BPWD_RUN_TIME,
    NG_BPWD_POWER_ON,
    NG_BPWD_POWER_OFF,
    NG_BPWD_RUN_TIME1,
    NG_BPWD_POWER_ON1,
    NG_BPWD_POWER_OFF1,
    NG_BPWD_RUN_TIME2,
    NG_BPWD_POWER_ON2,
    NG_BPWD_POWER_OFF2,
    NG_BPWD_STOP_TIME1,
    NG_BPWD_STOP_TIME2,
    NG_BPWD_STOP_TIME3,
    NG_BPWD_WDT_BYPASS

}ng_bpwd_type;

// typedef enum _ng_slot_type {


// }ng_slot_type;

// typedef enum _ng_trans_type {

// }ng_trans_type;

// typedef enum _ng_pmbus_type {

// }ng_pmbus_type;


struct ng_cmd_fragment {

    char cmd_str[CMD_STR_LEN];
    uint8_t dev_addr;
    uint8_t reg_addr;
    uint8_t wrt_value;
    
    ng_cmd_type cmd_type;

    pthread_mutex_t mutex;
};


static char ret_msg[RET_MSG_LEN];

struct ng_cmd_fragment *g_cmd = NULL;


void get_sys_time(void);

#define LOG_DEBUG(format,...)	\
do {							\
	get_sys_time();	\
	printf("[%6s %6d]  "format"\n", __FILE__, __LINE__, ##__VA_ARGS__);	\
} while(0)
 

void get_sys_time(void)
{
    struct timeval    tv;
    struct tm         *tm_ptr;
    
    gettimeofday(&tv, NULL);
 
    tm_ptr = localtime(&tv.tv_sec);
    printf("[%d-%02d-%02d %02d:%02d:%02d.%ld] ", 1900+tm_ptr->tm_year, 1+tm_ptr->tm_mon, 
		tm_ptr->tm_mday, tm_ptr->tm_hour, tm_ptr->tm_min, tm_ptr->tm_sec, tv.tv_usec/1000);
}



static struct ng_cmd_fragment *cmdInstance(void)
{
    if (g_cmd == NULL) {
        g_cmd = malloc(sizeof(struct ng_cmd_fragment));
        memset(g_cmd, 0, sizeof(struct ng_cmd_fragment));
    }

    return g_cmd;
}

static void cmd_destory(struct ng_cmd_fragment *g_cmd)
{

    if (g_cmd != NULL) {
        free(g_cmd);
        g_cmd = NULL;
    }
}

static int ng_system_cmd(const char * cmd, char *pRetMsg, int msg_len)
{
    FILE *fp;
    int ret = -1;

    if (cmd == NULL || pRetMsg == NULL || msg_len <= 0) 
        return -1;

    memset(pRetMsg, 0, msg_len);
    if ((fp = popen(cmd, "r")) == NULL)
        return -2;
    else {
        memset(pRetMsg, 0, msg_len);
        while (fgets(pRetMsg, msg_len, fp) != NULL) {
            //fprintf(stdout, "fgets returns null\n");
        }
         
    }

    if ((ret = pclose(fp)) == -1)
        return -3;

    pRetMsg[strlen(pRetMsg) - 1] = '\0';

    return 0;
}

static int ng_cmd_distr(struct ng_cmd_fragment * pCmd, uint8_t rw_flag, uint8_t on_board)
{
    const char *hwm_str = "./hwm";
    const char *pmbus_str = "./pmbus";
    int ret = -1;

    // struct ng_cmd_fragment *pCmd = cmdInstance();

    memset((void *)pCmd->cmd_str, 0, sizeof(pCmd->cmd_str));
    if (pCmd->cmd_type == NG_CMD_BPWD) {
        if (rw_flag) {
            if (on_board)
                sprintf(pCmd->cmd_str, "./bpwd_tst -r -d %02x -c %02x -a 0", pCmd->dev_addr, pCmd->reg_addr);
            else
                sprintf(pCmd->cmd_str, "./bpwd_tst -r -d %02x -c %02x -M LR-42122 -a 0", pCmd->dev_addr, pCmd->reg_addr);
        }
        else
            if (on_board)
                sprintf(pCmd->cmd_str, "./bpwd_tst -w -d %02x -c %02x -o %02x -a 0", pCmd->dev_addr, pCmd->reg_addr, pCmd->wrt_value);
            else
                sprintf(pCmd->cmd_str, "./bpwd_tst -w -d %02x -c %02x -o %02x -M LR-42122 -a 0", pCmd->dev_addr, pCmd->reg_addr, pCmd->wrt_value);
    } else if (pCmd->cmd_type == NG_CMD_HWM) {
        strcpy(pCmd->cmd_str, hwm_str);

    } else if (pCmd->cmd_type == NG_CMD_PMBUS) {
        strcpy(pCmd->cmd_str, pmbus_str);

    } else 
        return -1;
    
    ret = ng_system_cmd(pCmd->cmd_str, ret_msg, RET_MSG_LEN);
    if (ret) {
        fprintf(stdout, "ng_sys_cmd :%s error \n", pCmd->cmd_str);
    }

    LOG_DEBUG("%s\n", ret_msg);

    return ret;
}


static void ng_get_power_info(void)
{
    struct ng_cmd_fragment *cmd = cmdInstance();
#ifdef PTHREAD_MUTEX_ENABLE
    pthread_mutex_lock(&cmd->mutex);
#endif
    cmd->cmd_type = NG_CMD_PMBUS;
    ng_cmd_distr(cmd, 0, CMD_ON_BOARD);
#ifdef PTHREAD_MUTEX_ENABLE
    pthread_mutex_unlock(&cmd->mutex);
#endif
}

static void ng_get_hwm_info(void)
{
    struct ng_cmd_fragment * cmd = cmdInstance();
#ifdef PTHREAD_MUTEX_ENABLE
    pthread_mutex_lock(&cmd->mutex);
#endif
    cmd->cmd_type = NG_CMD_HWM;
    ng_cmd_distr(cmd, 0, CMD_ON_BOARD);
#ifdef PTHREAD_MUTEX_ENABLE
    pthread_mutex_unlock(&cmd->mutex);
#endif
}

static void ng_bpwd_rw(uint8_t rw_flag, uint8_t type)
{
    uint8_t cmd_whr;
    struct ng_cmd_fragment * cmd = cmdInstance();

#ifdef PTHREAD_MUTEX_ENABLE
    pthread_mutex_lock(&cmd->mutex);
#endif
    switch (type)
    {
    case NG_BPWD_SET_TIME1:
        cmd->dev_addr = 0x37;
        cmd->reg_addr = 0x22;
        cmd->wrt_value = 0x20;
        cmd_whr = CMD_ON_BOARD;        
        break;
    case NG_BPWD_SET_TIME2:
        cmd->dev_addr = 0x30;
        cmd->reg_addr = 0x22;
        cmd->wrt_value = 0x20;
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_SET_TIME3:
        cmd->dev_addr = 0x31;
        cmd->reg_addr = 0x22;
        cmd->wrt_value = 0x20;
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_WDT1_START:
        cmd->dev_addr = 0x37;
        cmd->reg_addr = 0x24;
        cmd->wrt_value = 0x00;
        cmd_whr = CMD_ON_BOARD;       
        break;
    case NG_BPWD_WDT2_START:
        cmd->dev_addr = 0x30;
        cmd->reg_addr = 0x24;
        cmd->wrt_value = 0x00; 
        cmd_whr = CMD_EXT_SLOT;  
        break;
    case NG_BPWD_WDT3_START:
        cmd->dev_addr = 0x31;
        cmd->reg_addr = 0x24;
        cmd->wrt_value = 0x00; 
        cmd_whr = CMD_EXT_SLOT;  
        break;     
    case NG_BPWD_POWER_ON:
        cmd->dev_addr = 0x37;
        cmd->reg_addr = 0x11;
        cmd_whr = CMD_ON_BOARD;       
        break;
    case NG_BPWD_POWER_OFF:
        cmd->dev_addr = 0x37;
        cmd->reg_addr = 0x10;  
        cmd_whr = CMD_ON_BOARD;    
        break;
    case NG_BPWD_RUN_TIME:
        cmd->dev_addr = 0x37;
        cmd->reg_addr = 0x12;
        cmd_whr = CMD_ON_BOARD;
        break;
    case NG_BPWD_POWER_ON1:
        cmd->dev_addr = 0x30;
        cmd->reg_addr = 0x11;
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_POWER_OFF1:
        cmd->dev_addr = 0x30;
        cmd->reg_addr = 0x10;  
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_RUN_TIME1:
        cmd->dev_addr = 0x30;
        cmd->reg_addr = 0x12;
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_POWER_ON2:
        cmd->dev_addr = 0x31;
        cmd->reg_addr = 0x11;
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_POWER_OFF2:
        cmd->dev_addr = 0x31;
        cmd->reg_addr = 0x10;  
        cmd_whr = CMD_EXT_SLOT;
        break;
    case NG_BPWD_RUN_TIME2:
        cmd->dev_addr = 0x31;
        cmd->reg_addr = 0x12;
        cmd_whr = CMD_EXT_SLOT;
        break;    
    case NG_BPWD_STOP_TIME1:
        cmd->dev_addr = 0x37;
        cmd->reg_addr = 0x25;
        cmd->wrt_value = 0x00;
        cmd_whr = CMD_ON_BOARD;
        break;
    case NG_BPWD_STOP_TIME2:
       cmd->dev_addr = 0x30;
       cmd->reg_addr = 0x25;
       cmd->wrt_value = 0x00;
       cmd_whr = CMD_EXT_SLOT;
       break;
    case NG_BPWD_STOP_TIME3:
       cmd->dev_addr = 0x31;
       cmd->reg_addr = 0x25;
       cmd->wrt_value = 0x00;
       cmd_whr = CMD_EXT_SLOT;
       break;
    default:
        pthread_mutex_unlock(&cmd->mutex);
        return ;
    }
    cmd->cmd_type = NG_CMD_BPWD;
    ng_cmd_distr(cmd, rw_flag, cmd_whr);
#ifdef PTHREAD_MUTEX_ENABLE
    pthread_mutex_unlock(&cmd->mutex);
#endif

}
static void * ng_pthread_wdt(void *arg)
{

    //set time
    ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_SET_TIME1);
    ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_SET_TIME2);
    ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_SET_TIME3);
    //wdt on
    ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_WDT1_START);
    ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_WDT2_START);
    ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_WDT3_START);
    while (1) {

        LOG_DEBUG("%s s\n",__FUNCTION__);
        //reset timeout
        ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_SET_TIME1);
        ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_SET_TIME2);
        ng_bpwd_rw(CMD_BPWD_WRITE, NG_BPWD_SET_TIME3);

        LOG_DEBUG("%s e\n", __FUNCTION__);

        sleep(3);
    }
}

static void * ng_pthread_info_acquisition(void * arg)
{

    while (1) {

        LOG_DEBUG("%s s\n", __FUNCTION__);
        //get fan information
        ng_get_hwm_info();
        //get onboard runtime status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_RUN_TIME);
        //get onboard power-on status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_POWER_ON);
        //get onboard power-off status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_POWER_OFF);
        //get extend_slot1 runtime status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_RUN_TIME1);
        //get extend_slot1 power-on status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_POWER_ON1);
        //get extend_slot1 power-off status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_POWER_OFF1);
        //get extend_slot2 runtime status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_RUN_TIME2);
        //get extend_slot2 power-on status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_POWER_ON2);
        //get extend_slot2 power-off status
        ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_POWER_OFF2);
        //get wdt-bypass status
        // ng_bpwd_rw(CMD_BPWD_READ, NG_BPWD_WDT_BYPASS);
        //get power information
        ng_get_power_info();
        
        LOG_DEBUG("%s e\n", __FUNCTION__);

        sleep(1);
    }
}



static void ng_exit_handle(int sig)
{

    struct ng_cmd_fragment * cmd = cmdInstance();
    if (sig == SIGINT) {
        printf("Aborting Exit...\n");
        pthread_mutex_lock(&cmd->mutex);
        pthread_mutex_destroy(&cmd->mutex);
        cmd->dev_addr = 0x71;
        cmd->reg_addr = 0x25;
        cmd->wrt_value = 0x00;
        cmd->cmd_type = NG_CMD_BPWD;
        ng_cmd_distr(cmd, CMD_BPWD_WRITE, CMD_ON_BOARD);
        cmd->dev_addr = 0x30;
        cmd->reg_addr = 0x25;
        cmd->wrt_value = 0x00;
        cmd->cmd_type = NG_CMD_BPWD;
        ng_cmd_distr(cmd, CMD_BPWD_WRITE, CMD_EXT_SLOT);
        cmd->dev_addr = 0x31;
        cmd->reg_addr = 0x25;
        cmd->wrt_value = 0x00;
        cmd->cmd_type = NG_CMD_BPWD;
        ng_cmd_distr(cmd, CMD_BPWD_WRITE, CMD_EXT_SLOT);      

        exit(0);
    }

}


int main(void)
{

    pthread_t tid1, tid2, tid3, tid4, tid5;
    int ret = -1;
    void *tRet;
    struct ng_cmd_fragment *cmd = cmdInstance();

    if (cmd == NULL)
        exit(-1);

    pthread_mutex_init(&cmd->mutex, NULL);

    ret = pthread_create(&tid1, NULL, ng_pthread_pmbus, NULL);
    if (ret) {
        fprintf(stderr, "pthread1 create Error %s\n", strerror(ret));
        goto tid1_err;
    }

    ret = pthread_create(&tid2, NULL, ng_pthread_hwm, NULL);
    if (ret) {
        fprintf(stderr, "pthread2 create Error %s \n", strerror(ret));
        goto tid2_err;
    }

    ret = pthread_create(&tid3, NULL, ng_pthread_slot, NULL);
    if (ret) {
        fprintf(stderr, "pthread3 create Error %s \n", strerror(ret));
        goto tid3_err;
    }

    ret = pthread_create(&tid4, NULL, ng_pthread_trans, NULL);
    if (ret) {
        fprintf(stderr, "pthread4 create Error %s \n", strerror(ret));
        goto tid4_err;
    }

    ret = pthread_create(&tid5, NULL, ng_pthread_sfp, NULL);
    if (ret) {
        fprintf(stderr, "pthread5 create Error %s \n", strerror(ret));
        goto tid5_err;
    }

    signal(SIGINT, ng_exit_handle); 
    ret = pthread_join(tid1, &tRet);
    ret = pthread_join(tid2, &tRet);
    ret = pthread_join(tid3, &tRet);
    ret = pthread_join(tid4, &tRet);
    ret = pthread_join(tid5, &tRet);

tid5_err:
    pthread_cancel(tid5);
tid4_err:
    pthread_cancel(tid4);
tid3_err:
    pthread_cancel(tid3);
tid2_err:
    pthread_cancel(tid2);
tid1_err:
    pthread_cancel(tid1);
    cmd_destory(g_cmd);
    exit(0);
}
