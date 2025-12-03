#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/io.h>
#include <time.h>
#include <math.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <linux/ethtool.h>
#include <linux/sockios.h>


#define inportb(x)	inb(x)
#define outportb(x, y)	outb(y, x)
#define inportw(x)	inw(x)
#define outportw(x, y)	outw(y, x)
#define inportl(x)	inl(x)
#define outportl(x, y)	outl(y, x)


#include "../inc/ioaccess.h"
#include "../inc/sfp_trasr.h"

static struct st_smbus_switch *g_smbus_sw = NULL;
static struct cmd_context *g_ctx = NULL;
static uint8_t verbose = 0;
static uint8_t plat_model = PLAT_MODEL_UNKW;

static struct st_network_inter network_inter_table[] = {
	{.cstr_network = "XG1",  .pstr_network = "XG5",  .port_num = 1},
	{.cstr_network = "XG2",  .pstr_network = "XG6",  .port_num = 2},
	{.cstr_network = "XG3",  .pstr_network = "XG7",  .port_num = 3},
	{.cstr_network = "XG4",  .pstr_network = "XG8",  .port_num = 4},
	{.cstr_network = "XG5",  .pstr_network = "XG9",  .port_num = 5},
	{.cstr_network = "XG6",  .pstr_network = "XG10", .port_num = 6},
	{.cstr_network = "XG7",  .pstr_network = "XG11", .port_num = 7},
	{.cstr_network = "XG8",  .pstr_network = "XG12", .port_num = 8},
	{.cstr_network = "GE19", .pstr_network = "GE17", .port_num = 9},
	{.cstr_network = "GE20", .pstr_network = "GE18", .port_num = 10},
	{.cstr_network = "GE21", .pstr_network = "GE19", .port_num = 11},
	{.cstr_network = "GE22", .pstr_network = "GE20", .port_num = 12},
	{.cstr_network = "GE23", .pstr_network = "GE21", .port_num = 13},
	{.cstr_network = "GE24", .pstr_network = "GE22", .port_num = 14},
	{.cstr_network = "GE25", .pstr_network = "GE23", .port_num = 15},
	{.cstr_network = "GE26", .pstr_network = "GE24", .port_num = 16},
	{.cstr_network = "GE27", .pstr_network = "GE25", .port_num = 17},
	{.cstr_network = "GE28", .pstr_network = "GE26", .port_num = 18},
	{.cstr_network = "GE29", .pstr_network = "GE27", .port_num = 19},
	{.cstr_network = "GE30", .pstr_network = "GE28", .port_num = 20},
	{.cstr_network = "GE31", .pstr_network = "GE29", .port_num = 21},
	{.cstr_network = "GE32", .pstr_network = "GE30", .port_num = 22},
	{.cstr_network = "GE33", .pstr_network = "GE31", .port_num = 23},
	{.cstr_network = "GE34", .pstr_network = "GE32", .port_num = 24},
	{.cstr_network = "NULL", .pstr_network = "XG1",  .port_num = 25},
	{.cstr_network = "NULL", .pstr_network = "XG2",  .port_num = 26},
	{.cstr_network = "NULL", .pstr_network = "XG3",  .port_num = 27},
	{.cstr_network = "NULL", .pstr_network = "XG4",  .port_num = 28},
	{.cstr_network = "NULL", .pstr_network = "NULL", .port_num = 0},
};

#if 1

static struct st_smbus_switch *smbus_instance(void)
{

	if (g_smbus_sw == NULL) {
		g_smbus_sw = (struct st_smbus_switch*)malloc(sizeof(struct st_smbus_switch));
		if (g_smbus_sw != NULL)
			memset((void *)g_smbus_sw, 0, sizeof(struct st_smbus_switch));
	}

	return g_smbus_sw;

}

static struct cmd_context *ctx_instance(void)
{
	if (g_ctx == NULL) {
		g_ctx = (struct cmd_context*)malloc(sizeof(struct cmd_context));
		if (g_ctx != NULL)
			memset(g_ctx, 0, sizeof(struct cmd_context));
	}

	return g_ctx;
}

static int _system_(const char *cmd, char *pRetMsg, int msg_len)
{

	FILE *fp;
	int ret = -1;

	if (cmd == NULL || pRetMsg == NULL || msg_len <= 0)
		return -1;

	if ((fp = popen(cmd, "r")) == NULL)
		return -2;
	else {
		memset(pRetMsg, 0, msg_len);
		do{}
		while (fgets(pRetMsg, msg_len, fp) != NULL);
	}

	if ((ret = pclose(fp)) == -1)
		return -3;

	pRetMsg[strlen(pRetMsg)-1] = '\0';

	return 0;

}
#if 1
static void get_plat_model(void) {
	char cmd_str[0x40] = {0};
	char ret_msg[0x40] = {0};
	char *str_2522 = "2522";
	char *str_2521 = "2521";
	int ret = 0;

	sprintf(cmd_str, "dmidecode -s bios-version");
	ret = _system_(cmd_str, ret_msg, sizeof(ret_msg));
	if (ret < 0) {
		fprintf(stdout, "Unkown platform device\n");
		return;
	}
	if ((1 < strlen(ret_msg)) && (strstr(ret_msg, str_2522) != NULL)) {
		plat_model = PLAT_MODEL_2522;
	} else if ((1 < strlen(ret_msg)) && (strstr(ret_msg, str_2521) != NULL))
		plat_model = PLAT_MODEL_2521;

}
#endif

static int find_net_name(void *p, uint32_t bus, uint32_t dev, uint32_t func)
{

	char f_cmd[100] = {0};
	char ret_msg[100] = {0};
	int ret = 0;
	uint8_t *tp = p;
	FILE *fp = NULL;

	if (tp == NULL)
		return -1;

	memset(f_cmd,  0, sizeof(f_cmd));
	sprintf(f_cmd, "ls /sys/bus/pci/devices/0000:%02x:%02x.%x/net 2> /dev/null", bus, dev, func);

	memset(ret_msg, 0, sizeof(ret_msg));
	ret = _system_(f_cmd, ret_msg, sizeof(ret_msg));
	if (ret < 0) {
		printf("Net name not found...\n");
		return -1;
	}

	if (strlen(ret_msg) > 0)
		sprintf((char*)p, "%s", ret_msg);
	else
		return -1; 
	//fprintf(stdout, "%s\n", (char*)p);

	return 0;

}

static int inter_val_show(uint8_t instr, struct st_sfp_msa *psfp);

/* @description   : Read sfp register
*
* @param - fd     : pmbus port address
* @param - psf    : struct st_sfp_msa pointer
* @return         : 0: success, non-zero: error
*/
// static int sfp_reg_read(int fd, struct st_sfp_msa *psf)
static int sfp_reg_read(int fd, struct st_smbus_switch *swt)
{
	uint8_t reg_addr = swt->sfp.reg_saddr, i = 0;

	do {
		if (swt->port < SFP_PORT25) {
			if (0 != i2c_smbus_read_byte_data(fd, swt->sfp.dev_addr >> 1, reg_addr, &(swt->sfp.data[i]), 0)) {
				return -1;
			}
		} 
#ifdef ACCESS_METHOD_MMIO
		else {
			if (0 != read_reg_byte(swt->sfp.dev_addr, reg_addr, &(swt->sfp.data[i]))) {
				return -1;
			}
		}
#endif
		reg_addr++;
		i++;
	} while (reg_addr <= swt->sfp.reg_eaddr);

	return 0;
}

/* @description   : Get sfp-msa internal measurement data
*
* @param - fd     : pmbus port address
* @param - pswt   : struct st_smbus_switch point
* @return         : 0: success, non-zero: error
*/
static int sfp_meas_val_aqt(int fd, struct st_smbus_switch *pswt)
{
	int i = 0, ret = 0;
	struct st_sfp_msa *tp_sfp = (struct st_sfp_msa *)&(pswt->sfp);
#if 1
	memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
	tp_sfp->dev_addr = SFP_DEV_LO_ADDR;
	tp_sfp->reg_saddr = SFF8636_CTOR_OFFSET;
	tp_sfp->reg_eaddr = SFF8636_CTOR_OFFSET;
	if ((ret = sfp_reg_read(fd, pswt)) != 0) {
		if (verbose) {
			fprintf(stdout, "sfp register read error\n");
		}
		return -1;
	}
	if (tp_sfp->data[0] == SFF8636_CTOR_RJ45)
		return 0;

#endif
	fprintf(stdout, "success\n");
	for (; i <= INSTR_RX; i++) {

		memset((void *)tp_sfp, 0, sizeof(struct st_sfp_msa));
		if (i == TRANS_TYPE) {
			tp_sfp->dev_addr = SFP_DEV_LO_ADDR;
			tp_sfp->reg_saddr = SFF8636_ETHERNET_COMP_OFFSET;
			tp_sfp->reg_eaddr = SFF8636_GIGE_COMP_OFFSET;
		} else if (i == WAVE_LEN) {
			tp_sfp->dev_addr = SFP_DEV_LO_ADDR;
			tp_sfp->reg_saddr = SFF8636_WAVE_LENGTH_HB_ADDR;
			tp_sfp->reg_eaddr = SFF8636_WAVE_LENGTH_LB_ADDR;
		} else if (i == VENDOR_NAME) {
			tp_sfp->dev_addr = SFP_DEV_LO_ADDR;
			tp_sfp->reg_saddr = SFF8636_VENDOR_NAME_ADDR;
			tp_sfp->reg_eaddr = SFF8636_VENDOR_NAME_ADDR + SFF8636_VENDOR_NAME_LEN - 1;
		} else if (i == INSTR_TEMP) {
			tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
			tp_sfp->reg_saddr = SFF8636_TEMP_MSB_ADDR;
			tp_sfp->reg_eaddr = SFF8636_TEMP_LSB_ADDR;
		} else if (i == INSTR_VCC) {
			tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
			tp_sfp->reg_saddr = SFF8636_VCC_MSB_ADDR;
			tp_sfp->reg_eaddr = SFF8636_VCC_LSB_ADDR;
		} else if (i == INSTR_TX_BIAS) {
			tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
			tp_sfp->reg_saddr = SFF8636_TX_BIAS_MSB_ADDR;
			tp_sfp->reg_eaddr = SFF8636_TX_BIAS_LSB_ADDR;
		} else if (i == INSTR_TX) {
			tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
			tp_sfp->reg_saddr = SFF8636_TX_POW_MSB_ADDR;
			tp_sfp->reg_eaddr = SFF8636_TX_POW_LSB_ADDR;
		} else if (i == INSTR_RX) {
			tp_sfp->dev_addr = SFP_DEV_HO_ADDR;
			tp_sfp->reg_saddr = SFF8636_RX_POW_MSB_ADDR;
			tp_sfp->reg_eaddr = SFF8636_RX_POW_LSB_ADDR;
		} else
			return -1;
		if ((ret = sfp_reg_read(fd, pswt)) != 0) {
			if (verbose) {
				fprintf(stdout, "sfp register read error\n");
			}
			return -1;
		}

		inter_val_show(i, tp_sfp);
	}

	if (pswt->port < SFP_PORT25)
		i2c_smbus_write_byte(fd, pswt->sw_addr, 0x00, 0, NULL);

#ifdef ACCESS_METHOD_MMIO
	else
		write_byte(pswt->sw_addr << 1, 0x00);
#endif	
	return 0;
}

/* @description   : Get through smbus
*
* @param - fd     : pmbus port address
* @param - portx  : which port
* @param - psw    : struct st_smbus_switch pointer
* @return         : 0: success, non-zero: error
*/
static int get_through_smbus(int fd, uint8_t portx, struct st_smbus_switch *psw)
{
	uint8_t byte_val = 0;
	uint8_t tmp_port = 0;
	uint8_t i, ret;
	memset((char*)psw, 0, sizeof(struct st_smbus_switch));

	if (plat_model == 0)
		return -1;
	if (portx <= SFP_PORT8) {
		psw->sw_addr = SMBUS_SWITCH1_ADDR;
		tmp_port = plat_model == PLAT_MODEL_2521 ?  portx : portx + 4;
	} else if ((SFP_PORT8 < portx) && (portx <= SFP_PORT16)) {
		psw->sw_addr = SMBUS_SWITCH2_ADDR;
		tmp_port = plat_model == PLAT_MODEL_2521 ?  portx + 10 : portx + 8;
	} else if ((SFP_PORT16 < portx) && (portx <= SFP_PORT24)) {
		psw->sw_addr = SMBUS_SWITCH3_ADDR;
		tmp_port = plat_model == PLAT_MODEL_2521 ?  portx + 10 : portx + 8;
	} 
#ifdef ACCESS_METHOD_MMIO
	else if ((SFP_PORT24 < portx) && (portx <= SFP_PORT28)) {
		psw->sw_addr = SMBUS_SWITCH4_ADDR;
		tmp_port = portx - 24;
	}
#endif
	else 
		return -1;

	switch (portx) {
		case SFP_PORT1:
		case SFP_PORT9:
		case SFP_PORT17:
			psw->sw_data = PORT5_SWITCH_DATA;
			break;
		case SFP_PORT2:
		case SFP_PORT10:
		case SFP_PORT18:
			psw->sw_data = PORT6_SWITCH_DATA;
			break;
		case SFP_PORT3:
		case SFP_PORT11:
		case SFP_PORT19:
			psw->sw_data = PORT7_SWITCH_DATA;
			break;
		case SFP_PORT4:
		case SFP_PORT12:
		case SFP_PORT20:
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
#ifdef ACCESS_METHOD_MMIO
		case SFP_PORT25:
			psw->sw_data = PORT1_SWITCH_DATA;
			break;
		case SFP_PORT26:
			psw->sw_data = PORT2_SWITCH_DATA;
			break;
		case SFP_PORT27:
			psw->sw_data = PORT3_SWITCH_DATA;
			break;
		case SFP_PORT28:
			psw->sw_data = PORT4_SWITCH_DATA;
			break;
#endif
		default :
			return -1;		
	}
	if (portx <= SFP_PORT24) {
		//fprintf(stdout, "psw->sw_addr:0x%x, psw->sw_data:0x%x\n",psw->sw_addr,psw->sw_data);
		if (i2c_smbus_write_byte(fd, psw->sw_addr, psw->sw_data, 0, NULL)) {
			if (verbose)
				fprintf(stdout, "Get through SMBUS failed\n");
			return -1;
		}

		if (i2c_smbus_read_byte_data(fd, SFP_DEV_LO_ADDR >> 1, SFF8636_ETHERNET_COMP_OFFSET, &byte_val, 0)) {
			if (verbose)
				fprintf(stderr, "Failed to get the type of transceiver!\n");
			return -1;
		}
	} 
#ifdef ACCESS_METHOD_MMIO
	else {
		write_byte(psw->sw_addr << 1, psw->sw_data);

		if (read_reg_byte(SFP_DEV_LO_ADDR, SFF8636_VENDOR_NAME_ADDR, &byte_val)) {
			if (verbose)
				fprintf(stderr, "Failed to get the type of transceiver!\n");
			return -1;
		}
	}
#endif
	if (verbose) {
		if (portx <= SFP_PORT8 || portx >= SFP_PORT25)
			fprintf(stdout, "SFP-MSA related information for network port XG%d :\n", tmp_port);
		else 
			fprintf(stdout, "SFP-MSA related information for network port GE%d :\n", tmp_port);
	}
	return 0;

}

static void sff_transceiver(char *p, uint8_t *code)
{
	/* 10G Ethernet Compliance Codes */
	if (code[0] & (1 << 7))
		strcpy(p, "10G Ethernet: 10G Base-ER");
	else if (code[0] & (1 << 6))
		strcpy(p, "10G Ethernet: 10G Base-LRM");
	else if (code[0] & (1 << 5))
		strcpy(p, "10G Ethernet: 10G Base-LR");
	else if (code[0] & (1 << 4))
		strcpy(p, "10G Ethernet: 10G Base-SR");
	/* Infiniband Compliance Codes */
	else if (code[0] & (1 << 3))
		strcpy(p, "Infiniband: 1X SX");
	else if (code[0] & (1 << 2))
		strcpy(p, "Infiniband: 1X LX");
	else if (code[0] & (1 << 1))
		strcpy(p, "Infiniband: 1X Copper Active");
	else if (code[0] & (1 << 0))
		strcpy(p, "Infiniband: 1X Copper Active");
	/* ESCON Compliance Codes */
	else if (code[1] & (1 << 7))
		strcpy(p, "ESCON: ESCON MMF, 1310nm LED");
	else if (code[1] & (1 << 6))
		strcpy(p, "ESCON: ESCON SMF, 1310nm Laser");
	/* SONET Compliance Codes */
	else if (code[1] & (1 << 5))
		strcpy(p, "SONET: OC-192, short reach");
	else if (code[1] & (1 << 4))
		strcpy(p, "SONET: SONET reach specifier bit 1");
	else if (code[1] & (1 << 3))
		strcpy(p, "SONET: SONET reach specifier bit 2");
	else if (code[1] & (1 << 2))
		strcpy(p, "SONET: OC-48, long reach");
	else if (code[1] & (1 << 1))
		strcpy(p, "SONET: OC-48, intermediate reach");
	else if (code[1] & (1 << 0))
		strcpy(p, "SONET: OC-48, short reach");
	else if (code[2] & (1 << 6))
		strcpy(p, "SONET: OC-12, single mode, long reach");
	else if (code[2] & (1 << 5))
		strcpy(p, "SONET: OC-12, single mode, inter. reach");
	else if (code[2] & (1 << 4))
		strcpy(p, "SONET: OC-12, short reach");
	else if (code[2] & (1 << 2))
		strcpy(p, "SONET: OC-3, single mode, long reach");
	else if (code[2] & (1 << 1))
		strcpy(p, "SONET: OC-3, single mode, inter. reach");
	else if (code[2] & (1 << 0))
		strcpy(p, "SONET: OC-3, short reach");
	/* Ethernet Compliance Codes */	
	else if (code[3] & (1 << 7))
		strcpy(p, "Ethernet: BASE-PX");
	else if (code[3] & (1 << 6))
		strcpy(p, "Ethernet: BASE-BX10");
	else if (code[3] & (1 << 5))
		strcpy(p, "Ethernet: 100BASE-FX");
	else if (code[3] & (1 << 4))
		strcpy(p, "Ethernet: 100BASE-LX/LX10");
	else if (code[3] & (1 << 3))
		strcpy(p, "Ethernet: 1000BASE-T");
	else if (code[3] & (1 << 2))
		strcpy(p, "Ethernet: 1000BASE-CX");
	else if (code[3] & (1 << 1))
		strcpy(p, "Ethernet: 1000BASE-LX");
	else if (code[3] & (1 << 0))
		strcpy(p, "Ethernet: 1000BASE-SX");

}

static void  sff_conv_ascii(char *p, uint8_t *id, int len)
{
	uint8_t val;
	int i;

	while (0 <= len && id[len] == ' ') {
		if (len == 0)
			return ;
		len --;
	}
	for (i = 0; i <= len; i++) {
		val = id[i];
		*p = ((val >= 32) && (val <= 126)) ? val : ' ';
		p++;
	}
	*p = '\0';
}

static double convert_mw_to_dbm(double mw)
{
	return (10 * log10(mw));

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
	char tmp_str[40] = {0};
	
	switch (cmd) {
		case TRANS_TYPE:
			sff_transceiver(tmp_str, &psfp->data[0]);
			//fprintf(stdout, "Transceiver type    : %s\n", tmp_str);
			fprintf(stdout, "%s\n", tmp_str);
		break;
		case WAVE_LEN:
			//fprintf(stdout, "Laser wavelength    : %unm\n", (psfp->data[0] << 8) | psfp->data[1]);
			fprintf(stdout, "%unm\n", (psfp->data[0] << 8) | psfp->data[1]);
		break;
		case VENDOR_NAME:
			sff_conv_ascii(tmp_str, psfp->data, SFF8636_VENDOR_NAME_LEN);
			//fprintf(stdout, "Vendor name         : %s\n", tmp_str);
			fprintf(stdout, "%s\n", tmp_str);
		break;
		case INSTR_TEMP:
			tmp_val = TEMP_VAL(psfp->data[0], psfp->data[1]);
			//fprintf(stdout, "Module Temperature  : %.2lf degrees C\n", tmp_val);
			fprintf(stdout, "%.2lf\n", tmp_val);
		break;
		case INSTR_VCC:
			tmp_val = VCC_VAL(psfp->data[0], psfp->data[1]);
			//fprintf(stdout, "Module Voltage      : %.2lf V\n", tmp_val);
			fprintf(stdout, "%.2lf\n", tmp_val);
		break;
		case INSTR_TX_BIAS:
			tmp_val = TXB_VAL(psfp->data[0], psfp->data[1]);
			//fprintf(stdout, "Laser Bias Current  : %.2lf mA\n", tmp_val);
			fprintf(stdout, "%.2lf\n", tmp_val);
		break;
		case INSTR_TX:
			tmp_val = TX_POW_VAL(psfp->data[0], psfp->data[1]);
			//fprintf(stdout, "Laser Tx Power      : %.2lf dBm\n", convert_mw_to_dbm(tmp_val));
			fprintf(stdout, "%.2lf\n", convert_mw_to_dbm(tmp_val));
		break;
		case INSTR_RX:
			tmp_val = RX_POW_VAL(psfp->data[0], psfp->data[1]);
			//fprintf(stdout, "Laser Rx Power      : %.2lf dBm\n", convert_mw_to_dbm(tmp_val));
			fprintf(stdout, "%.2lf\n", convert_mw_to_dbm(tmp_val));
		break;

	}	
	return 0;

}
#endif



static void sff_info_show(uint8_t *id)
{
	int i;
	struct st_smbus_switch *smbus = smbus_instance();

	for (i = TRANS_TYPE; i <= INSTR_RX; i++) {

		memset((void *)&(smbus->sfp), 0, sizeof(struct st_sfp_msa));

		if (i == TRANS_TYPE) {
			memcpy(&smbus->sfp.data[0], &id[SFF8636_ETHERNET_COMP_OFFSET], 4);
		} else if (i == VENDOR_NAME) {
			memcpy(smbus->sfp.data, &id[SFF8636_VENDOR_NAME_ADDR], SFF8636_VENDOR_NAME_LEN);
		} else if (i == WAVE_LEN) {
			smbus->sfp.data[0] = id[SFF8636_WAVE_LENGTH_HB_ADDR];
			smbus->sfp.data[1] = id[SFF8636_WAVE_LENGTH_LB_ADDR];
		} else if (i == INSTR_TEMP) {
			smbus->sfp.data[0] = A2_OFFSET_TO_U8(SFF8636_TEMP_MSB_ADDR);
			smbus->sfp.data[1] = A2_OFFSET_TO_U8(SFF8636_TEMP_LSB_ADDR);
		} else if (i == INSTR_VCC) {
			smbus->sfp.data[0] = A2_OFFSET_TO_U8(SFF8636_VCC_MSB_ADDR);
			smbus->sfp.data[1] = A2_OFFSET_TO_U8(SFF8636_VCC_LSB_ADDR);
		} else if (i == INSTR_TX_BIAS) {
			smbus->sfp.data[0] = A2_OFFSET_TO_U8(SFF8636_TX_BIAS_MSB_ADDR);
			smbus->sfp.data[1] = A2_OFFSET_TO_U8(SFF8636_TX_BIAS_LSB_ADDR);
		} else if (i == INSTR_TX) {
			smbus->sfp.data[0] = A2_OFFSET_TO_U8(SFF8636_TX_POW_MSB_ADDR);
			smbus->sfp.data[1] = A2_OFFSET_TO_U8(SFF8636_TX_POW_LSB_ADDR);
		} else if (i == INSTR_RX) {
			smbus->sfp.data[0] = A2_OFFSET_TO_U8(SFF8636_RX_POW_MSB_ADDR);
			smbus->sfp.data[1] = A2_OFFSET_TO_U8(SFF8636_RX_POW_LSB_ADDR);
		} 

		inter_val_show(i, &(smbus->sfp));
	}

}

static int open_ctrl_socket(void)
{
	struct cmd_context *ctx = ctx_instance();
	
	ctx->fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (ctx->fd < 0) {
		fprintf(stderr, "Cannot get control socket\n");
		return -1;
	}
	return 0;
}

static int destroy_ctrl_socket(void)
{
	struct cmd_context *ctx = ctx_instance();
	
	if (ctx->fd)
		close(ctx->fd);
	if (ctx != NULL) {
		free(ctx);
		ctx = NULL;
	}
	return 0;
}

static int get_module(char *devname, uint8_t port)
{
	struct ethtool_modinfo modinfo;
	struct ethtool_eeprom *eeprom;
	int err;
	struct cmd_context *ctx = ctx_instance();
	
	if (devname == NULL || ctx == NULL)
		return -1;

	memset(&(ctx->ifr), 0, sizeof(struct ifreq));
	strcpy(ctx->ifr.ifr_ifrn.ifrn_name, devname);

	//fprintf(stdout, "%s\n", ctx->ifr.ifr_ifrn.ifrn_name);
	modinfo.cmd = ETHTOOL_GMODULEINFO;
	ctx->ifr.ifr_ifru.ifru_data = (void *)&modinfo;
	err = ioctl(ctx->fd, SIOCETHTOOL, &ctx->ifr);
	if (err < 0) {
		if (verbose)
			fprintf(stderr, "Cannot get module EEPROM information\n");
		return -1;
	}

	eeprom = (struct ethtool_eeprom *)calloc(1, sizeof(struct ethtool_eeprom) + modinfo.eeprom_len);
	if (!eeprom) {
		if (verbose)
			fprintf(stderr, "Cannot allocate memory for Module EEPROM Data\n");
		return -1;
	}

	eeprom->cmd = ETHTOOL_GMODULEEEPROM;
	eeprom->len = modinfo.eeprom_len;
	eeprom->offset = 0;
	ctx->ifr.ifr_ifru.ifru_data = (void *)eeprom;
	err = ioctl(ctx->fd, SIOCETHTOOL, &ctx->ifr);
	if (err < 0) {
		if (verbose)
			fprintf(stderr, "Cannot get Module EEPROM data\n");
		free(eeprom);
		return -1;
	}
	if (verbose)
		fprintf(stdout, "SFP-MSA related information for network port XG%d :\n", port);
	
	if (eeprom->data[SFF8636_CTOR_OFFSET] != SFF8636_CTOR_RJ45) {
		sff_info_show(eeprom->data);
		fprintf(stdout, "\n");
	}
	free(eeprom);
	return 0;
}

static void dir_draw_sfp14(uint8_t port)
{
	char name[10] = {0};
	uint32_t bus, dev, func;
	int ret = 0;
	
	bus = 0xec;
	dev = 0x00;
	func = 0x04 + port - 25;
	
	memset(name, 0, sizeof(name));
	ret = find_net_name(name, bus, dev, func);
	if (ret < 0) {
		return ;
	}
	get_module(name, port - 24);
}

static int _system_(const char *cmd, char *pRetMsg, int msg_len)
{

	FILE *fp;
	int ret = -1;

	if (cmd == NULL || pRetMsg == NULL || msg_len <= 0)
		return -1;

	if ((fp = popen(cmd, "r")) == NULL)
		return -2;
	else {
		memset(pRetMsg, 0, msg_len);
		do{}
		while (fgets(pRetMsg, msg_len, fp) != NULL);
	}

	if ((ret = pclose(fp)) == -1)
		return -3;

	pRetMsg[strlen(pRetMsg)-1] = '\0';

	return 0;

}

/* Try to get Base/Sub class code from pci configuration register */
/* In this case I Just probe Intel ICH Bus0 Dev1F Fun3 */
int probe_smbus_controller(void)
{
	unsigned long addr, data_tmp = 0; //V1.2.6 +amd_base init value
	char find_cmd[100] = {0};
	char ret_msg[256] = {0};
	int fd = 0, ret = 0;

	//+V1.2.6 Enable SMbus Memory and IO Space 
	addr=(PCI_BASE_ADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x04;
	outportl(PCI_INDEX_PORT, addr);
	data_tmp=inportl(PCI_DATA_PORT);
	if (data_tmp & 0x03 == 0) {
		outportl(PCI_DATA_PORT, data_tmp | 0x03);
	}
	sprintf(find_cmd, "lspci -vvv | grep -A 5 00:1f.4 | grep \"I/O ports at\" | cut -c25-29");
	ret = _system_(ret_msg, 0, sizeof(ret_msg));
	if (ret == 0) {
		fd = strtoul(ret_msg, 0, 0x10);
	}
	return fd;
	// outportl(PCI_DATA_PORT, data_tmp | 0x03);
	// //try to get smbus base address
	// addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x20;
	// outportl(PCI_INDEX_PORT, addr);
	// data_tmp=inportl(PCI_DATA_PORT);
	// return (data_tmp&0x0000fffe);
}

/*
 * Parse argument, if error, return -1
 */ 
int parse_argument(int argc, char** argv)
{
	int ret = -1;
	struct st_network_inter *p_inter = (struct st_network_inter*)network_inter_table;

	do {
	
		if (((strcmp(argv[1], p_inter->cstr_network) == 0) && plat_model == PLAT_MODEL_2521)
			|| ((strcmp(argv[1], p_inter->pstr_network) == 0) && plat_model == PLAT_MODEL_2522)) {
			ret =  p_inter->port_num;
			break;
		}
		p_inter++;

	} while (p_inter->port_num != 0);


	return ret;
}

int main(int argc, char ** argv) 
{

	int fd = 0x3000, i;
	struct st_smbus_switch *tp_smbus_sw = NULL;
	unsigned char port;
	
	
	if (argc != 2)
		return -1;

	iopl(3);
#if 1
	/* 1. adapter_number is meaning for base address of SMBUS controller */
 	fd = probe_smbus_controller();  
  	if ( fd == 0 ) {
        fprintf(stderr, "Failed to probe SMBUS controller\n");
		iopl(0);
        return -1;
  	}
  	if (verbose) {
        fprintf(stdout, "Found SMBUS controller, base address = 0x%4x\n", fd);
	}
#endif

	if (host_try_get_lock(fd)) {		
		return -1;
	}

	tp_smbus_sw = smbus_instance();
	if (tp_smbus_sw == NULL) {
		host_release_lock(fd);
		return -1;
	}
	get_plat_model();

	port = parse_argument(argc, argv);
	if ((port < 0) || (plat_model == PLAT_MODEL_2521 && port >= 25)) {
		fprintf(stdout, "error\n");
		goto free;
	}

#ifndef ACCESS_METHOD_MMIO
	if (plat_model == PLAT_MODEL_2522 && port >= 25) {
		open_ctrl_socket();
		dir_draw_sfp14(port);
		destroy_ctrl_socket();
		goto free;
	}
#else
	if (port >= 25)
		i2c_bus_init();
#endif

	if (get_through_smbus(fd, port, tp_smbus_sw)) {
		fprintf(stdout, "error\n");
		goto free;
	}

	tp_smbus_sw->port = port;
	sfp_meas_val_aqt(fd, tp_smbus_sw);

free:
#ifdef ACCESS_METHOD_MMIO
	if (port >= 25)
		i2c_bus_destroy();

#endif

	if (tp_smbus_sw != NULL) {
		free(tp_smbus_sw);
		tp_smbus_sw = NULL;
	}

	host_release_lock(fd);
	// iopl(0);
	return 0;

}
