#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/io.h>
#include <ctype.h>
#include <malloc.h>
#include <net/if.h>
#include <sys/types.h>
#include <dirent.h>

#include "../inc/ioaccess.h"


// PMBUS COMMAND
#define READ_PIN 0x97
#define READ_VIN 0x88
#define STATUS_BYTE 0x78
#define STATUS_WORD 0x79
#define STATUS_VOUT 0x7a
#define STATUS_IOUT 0x7b
#define STATUS_INPUT 0x7c
#define STATUS_TEMPERATURE 0x7d
#define STATUS_CML 0x7e
#define STATUS_OTHER 0x7f

#define STATUS_MFR_SPECIFIC 0x80
#define STATUS_FANS_1_2 0x81

#define PMBUS_REVISION 0x98
#define MFR_ID 0x99
#define MFR_MODEL 0x9a
#define MFR_REVISION 0x9b
#define MFR_LOCATION 0x9c
#define MFR_DATE 0x9d
#define MFR_SERIAL 0x9e
#define MFR_FW_ID 0xd1

#define VOUT_MODE 0x20
#define READ_VOUT 0x8B
#define READ_IOUT 0x8c
#define READ_TEMPTURE_1 0x8d

/*PCI configuration space definition */
#define PCI_INDEX_PORT 0xCF8
#define PCI_DATA_PORT 0xCFC
#define PCIADDR 0x80000000

#define inportb(x) inb(x)
#define outportb(x, y) outb(y, x)
#define inportw(x) inw(x)
#define outportw(x, y) outw(y, x)
#define inportl(x) inl(x)
#define outportl(x, y) outl(y, x)

#define SMBUS_SWITCH_1_ADDR 0x73 /* 7bits 1110_011X */
#define PMBUS_SWITCH_DATA 0x02
static int verbose = 0;
unsigned char Pwr_add[2] = {0x58, 0x59};

#if 1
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
#endif
/*
main函数
*/
int main(int argc, char **argv)
{
	unsigned short WordValue = 0;
	unsigned char pec_byte;
	unsigned char block_d[32] = {0};
	int ret = 0;
	int smbus_fd = 0x3000;

	iopl(3);
	#if 1
	/* 1. adapter_number is meaning for base address of SMBUS controller */
	smbus_fd = probe_smbus_controller();
	if (smbus_fd == 0)
	{
		fprintf(stderr, "Failed to probe SMBUS controller\n");
		return -1;
	}
	#endif
	if (host_try_get_lock(smbus_fd))
		return -1;

	if (i2c_smbus_write_byte(smbus_fd, SMBUS_SWITCH_1_ADDR, PMBUS_SWITCH_DATA, 0, NULL))
	{
		if (verbose)
			fprintf(stdout, "Get through SMBUS_SWITCH1 failed\n");
		goto rt;
	}

	ret = i2c_smbus_read_word_data(smbus_fd, Pwr_add[0], READ_VOUT, &WordValue);
	if (ret){
		printf("1\n");
		goto rt;
	}

	i2c_smbus_read_word_data(smbus_fd, Pwr_add[0], READ_VOUT, &WordValue);

	if (WordValue & 0xffff)
	{
		printf("1\n");
	}
	else
	{
		printf("0\n");
	}
	WordValue = 0;
	i2c_smbus_read_word_data(smbus_fd, Pwr_add[1], READ_VOUT, &WordValue);

	if (WordValue & 0xffff)
	{
		printf("1\n");
	}
	else
	{
		printf("0\n");
	}

rt:
	host_release_lock(smbus_fd);
	return 0;
}
