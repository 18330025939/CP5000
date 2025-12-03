//ver 1.0.1 lay
//1>modify BOARD_NUM(8->12)
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<stdint.h>
#include<unistd.h>
#include<sys/io.h>
#include<ctype.h>
#include<malloc.h>
#include <net/if.h>
#include <sys/types.h>
#include <dirent.h>

#include "../inc/slot.h"
#include "../inc/ioaccess.h"

typedef unsigned long DWORD;
typedef unsigned int WORD;
typedef unsigned long DWORD;


static uint8_t s_pci_num = 0;
static uint8_t verbose = 0;
static uint8_t plat_model = PLAT_MODEL_UNKW;

static char g_unkw_mac[] = "Mac xx:xx:xx:xx:xx:xx";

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
		fgets(pRetMsg, msg_len, fp);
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
		return ;
	}

	if ((1 < strlen(ret_msg)) && (strstr(ret_msg, str_2521) != NULL))
		plat_model = PLAT_MODEL_2521;

}
#endif

int find_net_mac(void *p, WORD bus, WORD dev, WORD func)
{
	char find_cmd[100] = {0};
	char ret_msg[256] = {0};
	char mac_addr[20] = {0};
	char *mac_str = "Mac ";
	int ret = 0;
	FILE *fp;

	memset(find_cmd, 0, sizeof(find_cmd));
	sprintf(find_cmd, "find /sys/devices/ | grep %02x:%02x.%x | grep address", bus, dev, func);
	
	memset(ret_msg, 0, sizeof(ret_msg));
	ret = _system_(find_cmd, ret_msg, sizeof(ret_msg));
	if (ret < 0) {
		if (verbose)
			printf("MAC address not found...\n");
		return -1;
	}

	if ((fp = fopen(ret_msg, "r")) == NULL) {
		if (verbose)
			printf("File cannot be opend...\n");
		return -1;
	}
	else {
		memset(mac_addr, 0, sizeof(mac_addr));
		fgets(mac_addr, sizeof(mac_addr), fp);
		mac_addr[strlen(mac_addr)-1] = '\0';
		sprintf((char*)p, "%s%s", mac_str, mac_addr);
		//memcpy((char *)p, (const char*)mac_addr, strlen(mac_addr));
		//printf("%s\n", (char*)p);
	}				

	if ((ret = fclose(fp)) == -1)
		return -1;

	return 0;

}

DWORD get_pci_data(DWORD addr)
{
	DWORD data;

	outl(addr, CONFIG_ADDR);
	data = inl(CONFIG_DATA);

	return data;
}
unsigned char pci_bridge_devs(WORD bus_l, WORD bus_h, struct st_slot_info *slot_info)
{
	WORD bus,dev,fun, i = 0;
	DWORD addr, data;
	int ret = 0;

	for (bus = bus_l; bus <= bus_h; bus++)
		for (dev = 0; dev <= PCI_MAX_DEV; dev++)
			for (fun = 0; fun <= PCI_MAX_FUN; fun++) {

				addr = MK_PCIaddr(bus, dev, fun);
				data = get_pci_data(addr);

				if((data != 0xffffffff) && (data != 0)) {

					switch (data) {
						case 0x15398086:
						case 0x15338086:
						case 0x15368086:
						case 0x15e48086:
						case 0x15218086:
						case 0x15728086:
						case 0x15818086:
						case 0x15228086:
						case 0x18928086:
						case 0x01078088:
						case 0x01038088:
						case 0x15838086:
						case 0x18908086:
						case 0x18978086:
						case 0x189a8086:

							slot_info->pci_value[i]=(char*)malloc(24*sizeof(char));
							sprintf(slot_info->pci_value[i],"Bus %02x Dev %x Fun %x",bus,dev,fun);
							// slot_info->mac_addr[i]=(char*)malloc(24*sizeof(char));
							// ret = find_net_mac((void*)slot_info->mac_addr[i], bus, dev, fun);
							// if (ret < 0) {
							// 	sprintf(slot_info->mac_addr[i], "%s", g_unkw_mac);
							// }
							i++;
							if ( i>= 8 )
								goto ret;
							break;
						default :
							break;			
					}

				 }
			}
ret:
	return i;
}

void pci_slot_info_show(struct st_slot_info *slot_info, unsigned char ports)
{
	int i = 0, index;

	if (ports == 0) {
		printf("%s is Unknown extend cards\n", slot_info->card_posit);
	}

	for (i = 0; i < ports; i++) {
		index = i;
		if (slot_info->port_squ) {
			if (ports < 8) {
				index = ports - i - 1;
			} else {
				index = (i % 2) ? (i - 1) : (i + 1);
			}
		}
		printf("%s %s\n",slot_info->eth_id, slot_info->pci_value[index]);
		if (slot_info->pci_value[index])
			free(slot_info->pci_value[index]);

	}

	if (slot_info->eth_id)
		free(slot_info->eth_id);

	if (slot_info->card_posit)
		free(slot_info->card_posit);

}

unsigned char slot_log_fill(struct st_slot_info *slot_info, unsigned char slot_log, unsigned char slots)
{
	unsigned char i, port_num, bus_l, bus_h, tmp_slotlog = 0;
	char *slot_id;
	DWORD addr, data;

	memset(slot_info, 0, sizeof(struct st_slot_info));

	switch(slot_log) {
		case 0x16 :
		 	slot_info->card_name="WXC-814";
		 	slot_info->chip_name="WX1860A4";
			fprintf(stdout, "WXC-814\n");
		 	break;
		case 0x23 :
			slot_info->card_name="LM-IG802TA_Z";
			slot_info->chip_name="I350    ";
			slot_info->port_squ=1;
			break;
		case 0x24 :
			slot_info->card_name="LM-IG802TB_Z";
			slot_info->chip_name="I350    ";
			break;
		case 0x25 :
			slot_info->card_name="LM-IMM803TA_Z";
			slot_info->chip_name="I350    ";
			slot_info->port_squ=1;
			break;
		case 0x26 :
			slot_info->card_name="LM-IMM8031TB-Z";
			slot_info->chip_name="I350    ";
			slot_info->port_squ=1;
			break;
		case 0x27 :
			slot_info->card_name="LM-IS801TA-Z";
			slot_info->chip_name="I350    ";
			slot_info->port_squ=1;
			break;
		case 0x28 :
			slot_info->card_name="LM-IXM202TA-Z";
			slot_info->chip_name="X710    ";
			slot_info->port_squ=1;
			break;
		case 0x29 :
			slot_info->card_name="LM-IXM401T-Z";
			slot_info->chip_name="XL710   ";
			slot_info->port_squ=1;
			break;
		case 0x2a :
			slot_info->card_name="LQ-2001T";
			slot_info->chip_name="XL710   ";
			break;			
		case 0x2b :
			slot_info->card_name="LF-201T";//"LS-20001T";
			slot_info->chip_name="I350    ";
			break;	
		case 0x2c :
			slot_info->card_name="LX-201T";//"LX-20011T";
			slot_info->chip_name="X710    ";
			slot_info->port_squ=1;
			break;
		case 0x2d :
			slot_info->card_name="LC-400T";
			slot_info->chip_name="I350    ";
			break;	
		case 0x2e :
			slot_info->card_name="LF-400T";
			slot_info->chip_name="I350    ";
			break;	
		case 0x2f :
			slot_info->card_name="LC-402T";
			slot_info->chip_name="I350    ";
			break;	
		case 0x30 :
			slot_info->card_name="LF-402T";
			slot_info->chip_name="I350    ";
			break;	
		case 0x31 :
			slot_info->card_name="LF-402ST";
			slot_info->chip_name="I350    ";
			break;		
		case 0x32 :
			slot_info->card_name="LX-201ST";
			slot_info->chip_name="X710    ";
			slot_info->port_squ=1;
			break;
		case 0x3d :
			slot_info->card_name="LX-402T";
			slot_info->chip_name="XL710   ";
			break;
		case 0x3e :
			slot_info->card_name="LX-402ST";
			slot_info->chip_name="XL710   ";
			break;	
		case 0x3f :
			slot_info->card_name="LC-804T";
			slot_info->chip_name="I350    ";
			break;		
        default :
			port_num = 0;
			break;
	}

	switch(slots) {
		case 1 :
			slot_id = "SLOT_A";
			if (plat_model == PLAT_MODEL_2522)
				addr = MK_PCICONFaddr(0x14, 0x04, 0x00, PRIMARY_BUS_NUM_OFF);
			else if (plat_model == PLAT_MODEL_2521)
				addr = MK_PCICONFaddr(0x00, 0x09, 0x00, PRIMARY_BUS_NUM_OFF);
			break;
		case 2 :
			slot_id = "SLOT_B";
			if (plat_model == PLAT_MODEL_2522)
				addr = MK_PCICONFaddr(0x14, 0x06, 0x00, PRIMARY_BUS_NUM_OFF);
			else if (plat_model == PLAT_MODEL_2521)
				addr = MK_PCICONFaddr(0x00, 0x0b, 0x00, PRIMARY_BUS_NUM_OFF);
			break;
		case 3 :
			slot_id = "SLOT_C";
			if (plat_model == PLAT_MODEL_2522)
				addr = MK_PCICONFaddr(0x00, 0x09, 0x00, PRIMARY_BUS_NUM_OFF);
			else if (plat_model == PLAT_MODEL_2521)
				addr = MK_PCICONFaddr(0x00, 0x0c, 0x00, PRIMARY_BUS_NUM_OFF);
			break;
		case 4 :
			slot_id = "SLOT_D";
			if (plat_model == PLAT_MODEL_2522)
				addr = MK_PCICONFaddr(0x00, 0x0b, 0x00, PRIMARY_BUS_NUM_OFF);
			else if (plat_model == PLAT_MODEL_2521)
				addr = MK_PCICONFaddr(0x00, 0x14, 0x00, PRIMARY_BUS_NUM_OFF);
			break;
		default :
			slot_id = "UNKNOW";
			data = 0x00;
			return 0;
	}
	data = get_pci_data(addr);
	bus_l = (unsigned char)((data >> 8) & 0x000000ff);
	bus_h = (unsigned char)((data >> 16) & 0x000000ff);

	port_num = pci_bridge_devs(bus_l, bus_h, slot_info);
	// tmp_slotlog = slot_log;
	//printf("slot_log 0x%x, port_num 0x%x\n",slot_log,port_num);

	if (port_num) {
		slot_info->eth_id=(char*)malloc(5*sizeof(char));
		sprintf(slot_info->eth_id,"Slot%d",slots);
	}

	slot_info->card_posit=(char*)malloc(6*sizeof(char));
	sprintf(slot_info->card_posit,"BOARD %d",slots);

	return port_num ;
}

unsigned char card_type_get(int fd, uint8_t slots, uint8_t regindex)
{
	int channel = 0x00;
	uint8_t byte_val;

	if (i2c_smbus_write_byte(fd, SMBUS_SWITCH_1_ADDR, SLOT1234_SWITCH_DATA, 0, NULL)) {
		if (verbose)
			fprintf(stdout, "Get through SMBUS_SWITCH1 failed\n");
		return -1;
	}

	switch (slots) {
		case 1 :
			channel = SLOT1_SWITCH_DATA;
			break;
		case 2 :
			channel = SLOT2_SWITCH_DATA;
			break;
		case 3 :
			channel = SLOT3_SWITCH_DATA;
			break;
		case 4 :
			channel = SLOT4_SWITCH_DATA;
			break;
		default :
			return -1;
	}

	if (i2c_smbus_write_byte(fd, SMBUS_SWITCH_2_ADDR, channel, 0, NULL)) {//打开slot地址，可以读取eeprom地址0x00的数据了
		if (verbose)
			fprintf(stdout, "Get through SMBUS_SWITCH2 failed\n");
		return -1;
	}
	
	if (i2c_smbus_read_byte_data(fd, EEPROM_DEV_ADDR, regindex, &byte_val, 1))
		return -1;
	
	return byte_val;
}

unsigned char mother_board22_fill(struct st_slot_info *slot_info)
{

	unsigned char bus_l, bus_h;
	DWORD addr, data;

	memset(slot_info, 0, sizeof(struct st_slot_info));

	addr = MK_PCICONFaddr(0x00, 0x14, 0x00, PRIMARY_BUS_NUM_OFF);
	data = get_pci_data(addr);
	bus_l = (unsigned char)((data >> 8) & 0x000000ff);
	addr = MK_PCICONFaddr(0x00, 0x15, 0x00, PRIMARY_BUS_NUM_OFF);
	data = get_pci_data(addr);	
	bus_h = (unsigned char)((data >> 16) & 0x000000ff);

	s_pci_num = pci_bridge_devs(bus_l, bus_h, slot_info);

	slot_info->eth_id=(char*)malloc(8*sizeof(char));
	sprintf(slot_info->eth_id,"On board");

	return s_pci_num;
}
unsigned char mother_board_cpu_fill(struct st_slot_info *slot_info)
{

	unsigned char bus_l, bus_h;
	DWORD addr = 0, data;

	memset(slot_info, 0, sizeof(struct st_slot_info));
	if (plat_model == PLAT_MODEL_2522)
		addr = MK_PCICONFaddr(0xEB, 0x04, 0x00, PRIMARY_BUS_NUM_OFF);
	else if (plat_model == PLAT_MODEL_2521)
		addr = MK_PCICONFaddr(0xF3, 0x04, 0x00, PRIMARY_BUS_NUM_OFF);
	else
		return 0;
	data = get_pci_data(addr);
	bus_l = (unsigned char)((data >> 8) & 0x000000ff);
	bus_h = (unsigned char)((data >> 16) & 0x000000ff);

	s_pci_num = pci_bridge_devs(bus_l, bus_h, slot_info);

	slot_info->eth_id=(char*)malloc(8*sizeof(char));
	sprintf(slot_info->eth_id,"On board");

	return s_pci_num;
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
	int fd = 0;

	//+V1.2.6 Enable SMbus Memory and IO Space 
	addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x04;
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
main函数
*/
int main(int argc, char **argv)
{
	int fd = 0x3000;
	unsigned char i, slot_log = 0,  port_num;
	struct st_slot_info *pslot_info = NULL;
	
	iopl(3);
#if 1
	//fprintf(stdout, "probe_smbus_controller\n");
	/* 1. adapter_number is meaning for base address of SMBUS controller */
 	fd = probe_smbus_controller();  
  	if ( fd == 0 ) {
        fprintf(stderr, "Failed to probe SMBUS controller\n");
        return -1;
  	}
  	if (verbose) {
        fprintf(stdout, "Found SMBUS controller, base address = 0x%4x\n", fd);
		//return 0;
	}
#endif
	
	if (host_try_get_lock(fd)) {
		return -1;
	}

	pslot_info = (struct st_slot_info*)malloc(sizeof(struct st_slot_info));
	if (pslot_info == NULL) {
		host_release_lock(fd);
		return -1;
	}
	get_plat_model();
	
	if (plat_model == PLAT_MODEL_2522) {
		port_num = mother_board22_fill(pslot_info);
		pci_slot_info_show(pslot_info, port_num);
	}
	port_num = mother_board_cpu_fill(pslot_info);
	pci_slot_info_show(pslot_info, port_num);

	for (i = 1; i <= SLOT_NUM; i++) {
		s_pci_num = 0;
		slot_log = card_type_get(fd, i, EEPROM_REG0_ADDR);
		port_num = slot_log_fill(pslot_info, slot_log, i);
		pci_slot_info_show(pslot_info, port_num);
	}

	if (pslot_info != NULL) {
		free(pslot_info);
		pslot_info = NULL;
	}
	host_release_lock(fd);
	return 0;
}
                                























