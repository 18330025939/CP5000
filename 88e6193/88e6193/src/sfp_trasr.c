#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/io.h>
#include <time.h>
#define inportb(x)	inb(x)
#define outportb(x, y)	outb(y, x)
#define inportw(x)	inw(x)
#define outportw(x, y)	outw(y, x)
#define inportl(x)	inl(x)
#define outportl(x, y)	outl(y, x)
#define delay(x)	usleep(x*1000)
#define sleep(x)	usleep(x*1000000)


#include "../inc/ioaccess.h"
#include "../inc/sfp_trasr.h"

// /*PCI configuration space definition */
// #define PCI_INDEX_PORT 0xCF8
// #define PCI_DATA_PORT  0xCFC
// #define PCIADDR        0x80000000

// /* PMIO for AMD */
// #define PMIO_INDEX_PORT   0xCD6
// #define PMIO_DATA_PORT    0xCD7
// #define SmBus0En          0x2c
#if 1
static int inter_val_show(uint8_t instr, struct st_sfp_msa *psfp);

/* @description   : Read sfp register
*
* @param - fd     : pmbus port address
* @param - psw    : struct st_smbus_switch pointer
* @return         : read result
*/
static int sfp_reg_read(int fd, struct st_sfp_msa *psf)
{

	if (0 == i2c_smbus_read_byte_data(fd, psf->dev_addr, psf->reg_maddr, &psf->data_msb, 0)) {
		if (0 == i2c_smbus_read_byte_data(fd, psf->dev_addr, psf->reg_laddr, &psf->data_lsb, 0))
			return 0;
		else
			return -1;

	} else
		return -1;

}

/* @description   : Get sfp-msa internal measurement data
*
* @param - fd     : pmbus port address
* @param - psw    : struct st_smbus_switch point
* @return         : NULL
*/
static void sfp_meas_val_aqt(int fd, struct st_smbus_switch *p_switch)
{
	struct st_sfp_msa *tp_sfp = p_switch->sfp;


	//tp_sfp = (struct st_sfp_msa*)malloc(sizeof(struct st_sfp_msa));
	memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
	tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
	tp_sfp->reg_maddr = TEMP_MSB_ADDR;
	tp_sfp->reg_laddr = TEMP_LSB_ADDR;
	sfp_reg_read(fd, tp_sfp);
	inter_val_show(INSTR_TEMP, p_switch);

	memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
	tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
	tp_sfp->reg_maddr = VCC_MSB_ADDR;
	tp_sfp->reg_laddr = VCC_LSB_ADDR;
	sfp_reg_read(fd, tp_sfp);
	inter_val_show(INSTR_VCC, p_switch);

	memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
	tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
	tp_sfp->reg_maddr = TX_BIAS_MSB_ADDR;
	tp_sfp->reg_laddr = TX_BIAS_LSB_ADDR;
	sfp_reg_read(fd, tp_sfp);
	inter_val_show(INSTR_TX_BIAS, p_switch);


	memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
	tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
	tp_sfp->reg_maddr = TX_POW_MSB_ADDR;
	tp_sfp->reg_laddr = TX_POW_LSB_ADDR;
	sfp_reg_read(fd, tp_sfp);
	inter_val_show(INSTR_TX, p_switch);

	memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
	tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
	tp_sfp->reg_maddr = RX_POW_MSB_ADDR;
	tp_sfp->reg_laddr = RX_POW_LSB_ADDR;
	sfp_reg_read(fd, tp_sfp);
	inter_val_show(INSTR_RX, p_switch);

	//free((void *)tp_sfp);
}

/* @description   : Get through smbus
*
* @param - fd     : pmbus port address
* @param - portx  : which port
* @param - psw    : struct st_smbus_switch pointer
* @return         : through result
*/
static int get_through_smbus(int fd, uint8_t portx, struct st_smbus_switch *psw)
{

	memset((char*)psw, 0, sizeof(struct st_smbus_switch));

	if (portx <= SFP_PORT2)
		psw->sw_addr = SMBUS_SWITCH1_ADDR;
	else if ((SFP_PORT2 < portx) && (portx <= SFP_PORT4)) 
		psw->sw_addr = SMBUS_SWITCH2_ADDR;
	else if (((SFP_PORT4 < portx) && (portx <= SFP_PORT6)) || ((SFP_PORT8 < portx) && (portx <= SFP_PORT16)))
		psw->sw_addr = SMBUS_SWITCH3_ADDR;
	else if (((SFP_PORT6 < portx) && (portx <= SFP_PORT8)) || ((SFP_PORT16 < portx) && (portx <= SFP_PORT24)))
		psw->sw_addr = SMBUS_SWITCH4_ADDR;
	else 
		return -1;

	switch (portx) {
		case SFP_PORT1:
		case SFP_PORT9:
		case SFP_PORT17:
		// case SFP_PORT21:
			psw->sw_data = PORT5_SWITCH_DATA;
			break;
		case SFP_PORT2:
		case SFP_PORT10:
		case SFP_PORT18:
		// case SFP_PORT22:
			psw->sw_data = PORT6_SWITCH_DATA;
			break;
		case SFP_PORT3:
		case SFP_PORT11:
		case SFP_PORT19:
		// case SFP_PORT23:
			psw->sw_data = PORT7_SWITCH_DATA;
			break;
		case SFP_PORT4:
		case SFP_PORT12:
		case SFP_PORT20:
		// case SFP_PORT24:
			psw->sw_data = PORT8_SWITCH_DATA;
			break;
		case SFP_PORT5:
		case SFP_PORT13:
		case SFP_PORT21:
			psw->sw_data = PORT9_SWITCH_DATA;
			break;
		case SFP_PORT6:
		case SFP_PORT14:
		case SFP_PORT22:
			psw->sw_data = PORT10_SWITCH_DATA;
			break;
		case SFP_PORT7:
		case SFP_PORT15:
		case SFP_PORT23:
			psw->sw_data = PORT11_SWITCH_DATA;
			break;
		case SFP_PORT8:
		case SFP_PORT16:
		case SFP_PORT24:
			psw->sw_data = PORT12_SWITCH_DATA;
			break;	
		default :
			return -1;		
	}

	if (i2c_smbus_write_byte_data(fd, psw->sw_addr, psw->sw_data, 0)) {
		fprintf(stdout, "Get through SMBUS failed\n");
		return -1;
	}

	return 0;

}

/* @description    : Display internal measurements
*
* @param - instr   : command to be displayed 
* @param - psfp    : struct st_sfp_msa pointer
* @return          : 0
*/
static int inter_val_show(uint8_t cmd, struct st_sfp_msa *psfp)
{
	float tmp_val;
	
	switch (cmd) {
		case INSTR_TEMP:
			tmp_val = TEMP_VAL(psfp->data_msb, psfp->data_lsb);
			fprintf(stdout, "Internal temperature : %.2lf t\n", tmp_val);
		break;
		case INSTR_VCC:
			tmp_val = VCC_VAL(psfp->data_msb, psfp->data_lsb);
			fprintf(stdout, "Internal vcc : %.2lf uV\n", tmp_val);
		break;
		case INSTR_TX_BIAS:
			tmp_val = TXB_VAL(psfp->data_msb, psfp->data_lsb);
			fprintf(stdout, "Internal current : %.2lf uA\n", tmp_val);
		break;
		case INSTR_TX:
			tmp_val = TX_POW_VAL(psfp->data_msb, psfp->data_lsb);
			fprintf(stdout, "Internal TX power : %.2lf dBm\n", tmp_val);
		break;
		case INSTR_RX:
			tmp_val = RX_POW_VAL(psfp->data_msb, psfp->data_lsb);
			fprintf(stdout, "Internal RX power : %.2lf dBm\n", tmp_val);
		break;

	}	
	return 0;

}
#endif
/* Try to get Base/Sub class code from pci configuration register */
/* In this case I Just probe Intel ICH Bus0 Dev1F Fun3 */
int probe_smbus_controller(void) 
{
  unsigned long addr, data_tmp,amd_base=0; //V1.2.6 +amd_base init value
  unsigned char ret_val;
  int ret_value=0;
	//check if the smbus is AMD
	addr= (PCIADDR) | ((0x14 <<3)<<8) | (0x00<<8 | 0x00);
	outportl(PCI_INDEX_PORT, addr);
	data_tmp=inportl(PCI_DATA_PORT);
	if(data_tmp == 0x43851002)	
	{
		outportb(PMIO_INDEX_PORT,SmBus0En+1);
		data_tmp = inportb(PMIO_DATA_PORT);
		amd_base=data_tmp;
		//fprintf(stdout, "AMD base address:0x%x\n",amd_base);
		outportb(PMIO_INDEX_PORT,SmBus0En+2);
		data_tmp = inportb(PMIO_DATA_PORT);
		amd_base=(amd_base << 4) | data_tmp;
		//fprintf(stdout, "AMD base address:0x%x\n",amd_base);
		outportb(PMIO_INDEX_PORT,SmBus0En+3);
		data_tmp = inportb(PMIO_DATA_PORT);
		amd_base=(amd_base << 4) | data_tmp;
		//fprintf(stdout, "AMD base address:0x%x\n",amd_base);
		//check the amd i2c base address
		ret_value = i2c_smbus_read_byte_data(amd_base, 0x37, 0, &ret_val, 1);
		if(ret_value == 0)
			return amd_base;
		amd_base=(amd_base | 0x20);
		ret_value = i2c_smbus_read_byte_data(amd_base, 0x37, 0, &ret_val, 1);
		if(ret_value == 0)
			return amd_base;
		return 0;
	}
	else
	{       
        //check the chipset smbus controller is working?  Bus0, Dev31, Fun3    
		addr= (PCIADDR) | ((0x1F <<3)<<8) | (0x03<<8 | 0x08);
		outportl(PCI_INDEX_PORT, addr);
		data_tmp=inportl(PCI_DATA_PORT);
		if((data_tmp!=0xffffffff)&&( (data_tmp>>16)==(0x0c05)))
		{
			//+V1.2.6 Enable SMbus Memory and IO Space 
			addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x03<<8)|0x04;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp=inportl(PCI_DATA_PORT);
			outportl(PCI_DATA_PORT, data_tmp | 0x03);
						
			//try to get smbus base address
			addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x03<<8)|0x20;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp=inportl(PCI_DATA_PORT);
			return (data_tmp&0x0000fffe);
		}
		else
		    //check the chipset smbus controller is working?  skylake platform Bus0, Dev31, Fun4
	       	addr= (PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8 | 0x08);
		    outportl(PCI_INDEX_PORT, addr);
		    data_tmp=inportl(PCI_DATA_PORT);
		    if((data_tmp!=0xffffffff)&&( (data_tmp>>16)==(0x0c05)))
		    {
				//+V1.2.6 Enable SMbus Memory and IO Space 
			    addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x04;
			    outportl(PCI_INDEX_PORT, addr);
			    data_tmp=inportl(PCI_DATA_PORT);
			    outportl(PCI_DATA_PORT, data_tmp | 0x03);
			    //try to get smbus base address
			    addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x20;
			    outportl(PCI_INDEX_PORT, addr);
			    data_tmp=inportl(PCI_DATA_PORT);
			    return (data_tmp&0x0000fffe);
	     	} 
            else
 		        //check the chipset smbus controller is working?  apollo lake platform Bus0, Dev31, Fun1
	       	    addr= (PCIADDR) | ((0x1F <<3)<<8) | (0x01<<8 | 0x08);
		        outportl(PCI_INDEX_PORT, addr);
		        data_tmp=inportl(PCI_DATA_PORT);
		        if((data_tmp!=0xffffffff)&&( (data_tmp>>16)==(0x0c05)))
		        {
					//+V1.2.6 Enable SMbus Memory and IO Space 
			       addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x01<<8)|0x04;
			       outportl(PCI_INDEX_PORT, addr);
			       data_tmp=inportl(PCI_DATA_PORT);
			       outportl(PCI_DATA_PORT, data_tmp | 0x03);
					
			       //try to get smbus base address
			       addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x01<<8)|0x20;
			       outportl(PCI_INDEX_PORT, addr);
			       data_tmp=inportl(PCI_DATA_PORT);
		           return (data_tmp&0x0000fffe);
	     	    }  
                else                        		
			         return 0;  
	}
}
int main(void) 
{

	int fd, i;
	struct st_smbus_switch *tp_smbus_sw = NULL;


	iopl(3);

	//fprintf(stderr, "probe_smbus_controller\n");
	/* 1. adapter_number is meaning for base address of SMBUS controller */
 	fd = probe_smbus_controller();  
  	if ( fd == 0 ) {
        fprintf(stderr, "Failed to probe SMBUS controller\n");
        return -1;
  	}
  	if (1) {
        fprintf(stdout, "Found SMBUS controller, base address = 0x%4x\n", fd);
		return 0;
	}
#if 1
	tp_smbus_sw = (struct st_smbus_switch*)malloc(sizeof(struct st_smbus_switch));
	memset((void *)tp_smbus_sw, 0, sizeof(struct st_smbus_switch));
	for (i = 1; i <= SFP_PORT24; i++) {
		get_through_smbus(fd, i, tp_smbus_sw);
		fprintf(stdout, "SFP-MSA related information for network port %d :\n", i);
		tp_smbus_sw->port = i;
		sfp_meas_val_aqt(fd, &tp_smbus_sw->sfp);
		printf("\n");
	}

	free(tp_smbus_sw);
	// inter_val_get(fd, &inter_val);
#endif
	return 0;
}