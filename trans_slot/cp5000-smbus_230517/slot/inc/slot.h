#ifndef __SLOT_H_
#define __SLOT_H_


enum plat_model {
	PLAT_MODEL_UNKW = 0,
    PLAT_MODEL_2522,
    PLAT_MODEL_2521
};

struct st_slot_info {
	char *eth_id;
	char *card_name;
    char *slot_id;
	char *pci_value[12];
	char *card_type;
	char *chip_name;
	char *card_what;
	// char *mac_addr[12];
	char *card_posit;
	// char *lan_chip;
	unsigned char slot_num;
	unsigned char port_squ; //0:Func read from small to large;  Non 0:Customer required;
};

#define inportb(x)	inb(x)
#define outportb(x, y)	outb(y, x)
#define inportw(x)	inw(x)
#define outportw(x, y)	outw(y, x)
#define inportl(x)	inl(x)
#define outportl(x, y)	outl(y, x)
// #define delay(x)	usleep(x*1000)
// #define sleep(x)	usleep(x*1000000)




/*PCI configuration space definition */
#define PCI_INDEX_PORT 0xCF8
#define PCI_DATA_PORT  0xCFC
#define PCIADDR        0x80000000

/* PMIO for AMD */
#define PMIO_INDEX_PORT   0xCD6
#define PMIO_DATA_PORT    0xCD7
#define SmBus0En          0x2c


#define PCI_MAX_BUS 255
#define PCI_MAX_DEV 31
#define PCI_MAX_FUN 7
#define PCI_BASE_ADDR 0x80000000L
#define CONFIG_ADDR 0xcf8
#define CONFIG_DATA 0xcfc


#define SLOT_NUM 4
#define PRIMARY_BUS_NUM_OFF     0x18
#define SECONDARY_BUS_NUM_OFF   0x19
#define SUBORDINATE_BUS_NUM_OFF 0x1a

#define MK_PDI(bus,dev,func) (WORD)((bus<<16) | (dev<<11) | (func<<8))
#define MK_PCIaddr(bus,dev,func) (DWORD)(PCI_BASE_ADDR | (DWORD)MK_PDI(bus,dev,func))
#define MK_PCICONFaddr(bus,dev,func,off) (DWORD)(MK_PCIaddr(bus,dev,func) | off)

#define SMBUS_SWITCH_1_ADDR 0x73 /* 7bits 1110_011X */
#define SMBUS_SWITCH_2_ADDR 0x70 /* 7bits 1110_000X */

#define EEPROM_DEV_ADDR  0x56 /* 7bits 1010_110X */
#define EEPROM_REG0_ADDR  0x00
#define EEPROM_REGF_ADDR  0x0F 


/* smbus switch1 */
#define SLOT1234_SWITCH_DATA 0x01

/* smbus switch2 */
#define SLOT1_SWITCH_DATA   0x01
#define SLOT2_SWITCH_DATA   0x02
#define SLOT3_SWITCH_DATA   0x04
#define SLOT4_SWITCH_DATA   0x08 


#endif


