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

#include "../inc/sfp.h"
#include "../inc/ioaccess.h"

static int verbose = 0;

/* Try to get Base/Sub class code from pci configuration register */
/* In this case I Just probe Intel ICH Bus0 Dev1F Fun3 */
int probe_smbus_controller(void)
{
	unsigned long addr, data_tmp, amd_base = 0; // V1.2.6 +amd_base init value
	unsigned char ret_val;
	int ret_value = 0;
	// check if the smbus is AMD
	addr = (PCIADDR) | ((0x14 << 3) << 8) | (0x00 << 8 | 0x00);
	outportl(PCI_INDEX_PORT, addr);
	data_tmp = inportl(PCI_DATA_PORT);
	if (data_tmp == 0x43851002)
	{
		outportb(PMIO_INDEX_PORT, SmBus0En + 1);
		data_tmp = inportb(PMIO_DATA_PORT);
		amd_base = data_tmp;
		// fprintf(stdout, "AMD base address:0x%x\n",amd_base);
		outportb(PMIO_INDEX_PORT, SmBus0En + 2);
		data_tmp = inportb(PMIO_DATA_PORT);
		amd_base = (amd_base << 4) | data_tmp;
		// fprintf(stdout, "AMD base address:0x%x\n",amd_base);
		outportb(PMIO_INDEX_PORT, SmBus0En + 3);
		data_tmp = inportb(PMIO_DATA_PORT);
		amd_base = (amd_base << 4) | data_tmp;
		// fprintf(stdout, "AMD base address:0x%x\n",amd_base);
		// check the amd i2c base address
		ret_value = i2c_smbus_read_byte_data(amd_base, 0x37, 0, &ret_val, 1);
		if (ret_value == 0)
			return amd_base;
		amd_base = (amd_base | 0x20);
		ret_value = i2c_smbus_read_byte_data(amd_base, 0x37, 0, &ret_val, 1);
		if (ret_value == 0)
			return amd_base;
		return 0;
	}
	else
	{
		// check the chipset smbus controller is working?  Bus0, Dev31, Fun3
		addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x03 << 8 | 0x08);
		outportl(PCI_INDEX_PORT, addr);
		data_tmp = inportl(PCI_DATA_PORT);
		if ((data_tmp != 0xffffffff) && ((data_tmp >> 16) == (0x0c05)))
		{
			//+V1.2.6 Enable SMbus Memory and IO Space
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x03 << 8) | 0x04;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp = inportl(PCI_DATA_PORT);
			outportl(PCI_DATA_PORT, data_tmp | 0x03);

			// try to get smbus base address
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x03 << 8) | 0x20;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp = inportl(PCI_DATA_PORT);
			return (data_tmp & 0x0000fffe);
		}
		else
			// check the chipset smbus controller is working?  skylake platform Bus0, Dev31, Fun4
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x04 << 8 | 0x08);
		outportl(PCI_INDEX_PORT, addr);
		data_tmp = inportl(PCI_DATA_PORT);
		if ((data_tmp != 0xffffffff) && ((data_tmp >> 16) == (0x0c05)))
		{
			//+V1.2.6 Enable SMbus Memory and IO Space
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x04 << 8) | 0x04;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp = inportl(PCI_DATA_PORT);
			outportl(PCI_DATA_PORT, data_tmp | 0x03);
			// try to get smbus base address
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x04 << 8) | 0x20;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp = inportl(PCI_DATA_PORT);
			return (data_tmp & 0x0000fffe);
		}
		else
			// check the chipset smbus controller is working?  apollo lake platform Bus0, Dev31, Fun1
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x01 << 8 | 0x08);
		outportl(PCI_INDEX_PORT, addr);
		data_tmp = inportl(PCI_DATA_PORT);
		if ((data_tmp != 0xffffffff) && ((data_tmp >> 16) == (0x0c05)))
		{
			//+V1.2.6 Enable SMbus Memory and IO Space
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x01 << 8) | 0x04;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp = inportl(PCI_DATA_PORT);
			outportl(PCI_DATA_PORT, data_tmp | 0x03);

			// try to get smbus base address
			addr = (PCIADDR) | ((0x1F << 3) << 8) | (0x01 << 8) | 0x20;
			outportl(PCI_INDEX_PORT, addr);
			data_tmp = inportl(PCI_DATA_PORT);
			return (data_tmp & 0x0000fffe);
		}
		else
			return 0;
	}
}

int set_sfp_high(int smbus_fd, int group, unsigned int sfpNum)
{
	int smb_err;
	char port = 0x02;
	char channl = 0x06;

	if (sfpNum > 7)
	{
		port = 0x03;
		channl = 0x07;
	}

	if (i2c_smbus_write_byte(smbus_fd, SMBUS_SWITCH_1_ADDR, SFP_SWITCH_DATA, 0, NULL))
	{
		if (verbose)
			fprintf(stdout, "Get through SMBUS_SWITCH1 failed\n");
		return -1;
	}

	uint8_t byte_val;
	if (0 == group)
		i2c_smbus_read_byte_data(smbus_fd, TCA9555_Slave_Address1, channl, &byte_val, 1);
	else
		i2c_smbus_read_byte_data(smbus_fd, TCA9555_Slave_Address2, channl, &byte_val, 1);

	char portAddr = 0x01;
	switch (sfpNum)
	{
	case 0:
	case 8:
		portAddr = 0x01;
		break;
	case 1:
	case 9:
		portAddr = 0x02;
		break;
	case 2:
	case 10:
		portAddr = 0x04;
		break;
	case 3:
	case 11:
		portAddr = 0x08;
		break;
	case 4:
	case 12:
		portAddr = 0x10;
		break;
	case 5:
	case 13:
		portAddr = 0x20;
		break;
	case 6:
	case 14:
		portAddr = 0x40;
		break;
	case 7:
	case 15:
		portAddr = 0x80;
		break;
	}

	if (0 == group)
	{
		if (i2c_smbus_write_byte_data(smbus_fd, TCA9555_Slave_Address1, channl, byte_val | portAddr))
		{ //打开slot地址，可以读取eeprom地址0x00的数据了
			if (verbose)
				fprintf(stdout, "Get through SMBUS_SWITCH2 failed\n");
			return -1;
		}
	}
	else
	{
		if (i2c_smbus_write_byte_data(smbus_fd, TCA9555_Slave_Address2, channl, byte_val | portAddr))
		{ //打开slot地址，可以读取eeprom地址0x00的数据了
			if (verbose)
				fprintf(stdout, "Get through SMBUS_SWITCH2 failed\n");
			return -1;
		}
	}

	return 0;
}

int set_sfp_low(int smbus_fd, int group, unsigned int sfpNum)
{
	int smb_err;
	char port = 0x02;
	char channl = 0x06;

	if (sfpNum > 7)
	{
		port = 0x03;
		channl = 0x07;
	}

	if (i2c_smbus_write_byte(smbus_fd, SMBUS_SWITCH_1_ADDR, SFP_SWITCH_DATA, 0, NULL))
	{
		if (verbose)
			fprintf(stdout, "Get through SMBUS_SWITCH1 failed\n");
		return -1;
	}

	uint8_t byte_val;
	if (0 == group)
		i2c_smbus_read_byte_data(smbus_fd, TCA9555_Slave_Address1, port, &byte_val, 1);
	else
		i2c_smbus_read_byte_data(smbus_fd, TCA9555_Slave_Address2, port, &byte_val, 1);

	char portAddr = 0x01;
	switch (sfpNum)
	{
	case 0:
	case 8:
		portAddr = 0xfe;
		break;
	case 1:
	case 9:
		portAddr = 0xfd;
		break;
	case 2:
	case 10:
		portAddr = 0xfb;
		break;
	case 3:
	case 11:
		portAddr = 0xf7;
		break;
	case 4:
	case 12:
		portAddr = 0xef;
		break;
	case 5:
	case 13:
		portAddr = 0xdf;
		break;
	case 6:
	case 14:
		portAddr = 0xbf;
		break;
	case 7:
	case 15:
		portAddr = 0x7f;
		break;
	}

	if (0 == group)
	{
		if (i2c_smbus_write_byte_data(smbus_fd, TCA9555_Slave_Address1, channl, byte_val & portAddr))
		{ //打开slot地址，可以读取eeprom地址0x00的数据了
			if (verbose)
				fprintf(stdout, "Get through SMBUS_SWITCH2 failed\n");
			return -1;
		}
	}
	else
	{
		if (i2c_smbus_write_byte_data(smbus_fd, TCA9555_Slave_Address2, channl, byte_val & portAddr))
		{ //打开slot地址，可以读取eeprom地址0x00的数据了
			if (verbose)
				fprintf(stdout, "Get through SMBUS_SWITCH2 failed\n");
			return -1;
		}
	}

	return 0;
}

void help()
{

	printf("sfp [low] [group] [sfpnum] : set port group sfpnum low\n");
	printf("sfp [high] [group] [sfpnum] : set port group sfpnum high\n");
	printf("=========================================================\n");
	printf("[group]: 0~1\n");
	printf("group 0  [sfpnum]: 0~15\n");
	printf("group 1  [sfpnum]: 0~11\n");

	printf("Example: \n");
	printf("sfp low 0 0: set port [group] 0 [sfpnum] 0 low\n");
}

/*
main函数
*/
int main(int argc, char **argv)
{
	int group, sfpnum;
	int smbus_fd = 0x3000;
	iopl(3);

	if (argc < 4)
	{
		help();
		return -1;
	}
	printf("****************************************************\n");
	printf("**  Lanner Electronics Inc.  2022-11-07         **\n");
	printf("**  SFP utility Ver, 1.1 for LB-2521/22         **\n");
	printf("****************************************************\n");
#if 0
	// fprintf(stderr, "probe_smbus_controller\n");
	/* 1. adapter_number is meaning for base address of SMBUS controller */
	smbus_fd = probe_smbus_controller();
	if (smbus_fd == 0)
	{
		fprintf(stderr, "Failed to probe SMBUS controller\n");
		return -1;
	}
	if (verbose)
	{
		fprintf(stdout, "Found SMBUS controller, base address = 0x%4x\n", smbus_fd);
		// return 0;
	}
#endif
	group = strtoul(argv[2], 0, 0x10);
	sfpnum = strtoul(argv[3], 0, 0x10);
	if (host_get_lock(smbus_fd))
		return -1;
	if (strcmp(argv[1], "low") == 0)
	{
		printf("set sfp low,group:%d, sfpNUm:%d\n", group, sfpnum);
		set_sfp_low(smbus_fd, group, sfpnum);
	}
	else if (strcmp(argv[1], "high") == 0)
	{
		printf("set sfp high,group:%d, sfpNUm:%d\n", group, sfpnum);
		set_sfp_high(smbus_fd, group, sfpnum);
	}
	host_release_lock(smbus_fd);
	return 1;
}
