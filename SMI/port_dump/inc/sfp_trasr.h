#ifndef __SFP_TRASR_H__
#define __SFP_TRASR_H__

#include <stdint.h>
#include <net/if.h>
/*PCI configuration space definition */
#define PCI_INDEX_PORT 0xCF8
#define PCI_DATA_PORT  0xCFC
#define PCI_BASE_ADDR  0x80000000

/* PMIO for AMD */
#define PMIO_INDEX_PORT   0xCD6
#define PMIO_DATA_PORT    0xCD7
#define SmBus0En          0x2c


enum plat_model {
    PLAT_MODEL_UNKW = 0,
    PLAT_MODEL_2522,
    PLAT_MODEL_2521
};

struct st_sfp_msa {
    uint8_t data[20];
    uint8_t dev_addr;
    uint8_t reg_saddr;
    uint8_t reg_eaddr;
};


enum en_instr_list {

    TRANS_TYPE = 0,
    WAVE_LEN,
    VENDOR_NAME,
    INSTR_TEMP,
    INSTR_VCC,
    INSTR_TX_BIAS,
    INSTR_TX,
    INSTR_RX
};

enum en_sfp_port {
    SFP_PORT1 = 1,
    SFP_PORT2,
    SFP_PORT3,
    SFP_PORT4,
    SFP_PORT5,
    SFP_PORT6,
    SFP_PORT7,
    SFP_PORT8,
    SFP_PORT9,
    SFP_PORT10,
    SFP_PORT11,
    SFP_PORT12,
    SFP_PORT13,
    SFP_PORT14,
    SFP_PORT15,
    SFP_PORT16,
    SFP_PORT17,
    SFP_PORT18,
    SFP_PORT19,
    SFP_PORT20,
    SFP_PORT21,
    SFP_PORT22,
    SFP_PORT23,
    SFP_PORT24,
    SFP_PORT25,
    SFP_PORT26,
    SFP_PORT27,
    SFP_PORT28
};

/* SFP device slave address */
#define SFP_DEV_HO_ADDR   0xA2 //8bit
#define SFP_DEV_LO_ADDR   0xA0 //8bit

/* low-order related registers address */
#define SFP_MAS_SN_ADDR   (0)

/* DDM function register bits */
#define DDM_RESERVED_BITS    0x80 /* default 0 */
#define DDM_DIG_DIAG_BITS    0x40 /* default 1 */
#define DDM_INTER_COR_BITS   0x20
#define DDM_EXTEN_COR_BITS   0x10
#define DDM_POW_TYPE_BITS    0x08
#define DDM_ADDR_CHG_BITS    0x04
#define DDM_UNUSED_BITS      0x03

#define SFF8636_CTOR_OFFSET            (2)
#define SFF8636_CTOR_RJ45              (0x22)

/* low_order related register address */
#define TYPE_OF_TRANS_ADDR  (3)
/* Ethernet Compliance Codes */      
#define SFF8636_ETHERNET_COMP_OFFSET    (3) /* Ethernet Compliance Codes - 131 */
#define	SFF8636_ETHERNET_RSRVD			(1 << 7)
#define	SFF8636_ETHERNET_10G_LRM		(1 << 6)
#define	SFF8636_ETHERNET_10G_LR			(1 << 5)
#define	SFF8636_ETHERNET_10G_SR		    (1 << 4)
#define	SFF8636_ETHERNET_40G_CR4		(1 << 3)
#define	SFF8636_ETHERNET_40G_SR4		(1 << 2)
#define	SFF8636_ETHERNET_40G_LR4		(1 << 1)
#define	SFF8636_ETHERNET_40G_ACTIVE	    (1 << 0)

/* SONET Compliance Codes */
#define	SFF8636_SONET_COMP_OFFSET	    (4)  
#define	SFF8636_SONET_40G_OTN			(1 << 3)
#define	SFF8636_SONET_OC48_LR			(1 << 2)
#define	SFF8636_SONET_OC48_IR			(1 << 1)
#define	SFF8636_SONET_OC48_SR			(1 << 0)

/* SAS/SATA Complaince Codes */
#define	SFF8636_SAS_COMP_OFFSET		    (5)
#define	SFF8636_SAS_12G			        (1 << 6)
#define	SFF8636_SAS_6G				    (1 << 5)
#define	SFF8636_SAS_3G				    (1 << 4)

/* Gigabit Ethernet Compliance Codes */
#define	SFF8636_GIGE_COMP_OFFSET	    (6)
#define	SFF8636_GIGE_1000_BASE_T		(1 << 3)
#define	SFF8636_GIGE_1000_BASE_CX		(1 << 2)
#define	SFF8636_GIGE_1000_BASE_LX		(1 << 1)
#define	SFF8636_GIGE_1000_BASE_SX		(1 << 0)


#define SFF8636_VENDOR_NAME_ADDR        (20)
#define SFF8636_VENDOR_NAME_LEN         (16)
#define SFF8636_WAVE_LENGTH_HB_ADDR     (60)
#define SFF8636_WAVE_LENGTH_LB_ADDR     (61)

/* hight_order related register address */
#define SFF8636_TEMP_MSB_ADDR           (96)
#define SFF8636_TEMP_LSB_ADDR           (97)
#define SFF8636_VCC_MSB_ADDR            (98)
#define SFF8636_VCC_LSB_ADDR            (99)
#define SFF8636_TX_BIAS_MSB_ADDR        (100)
#define SFF8636_TX_BIAS_LSB_ADDR        (101)
#define SFF8636_TX_POW_MSB_ADDR         (102)
#define SFF8636_TX_POW_LSB_ADDR         (103)
#define SFF8636_RX_POW_MSB_ADDR         (104)
#define SFF8636_RX_POW_LSB_ADDR         (105)


/* EEPROM Standards for plug in modules */
#define ETH_MODULE_SFF_8079		0x1
#define ETH_MODULE_SFF_8079_LEN		256
#define ETH_MODULE_SFF_8472		0x2
#define ETH_MODULE_SFF_8472_LEN		512
#define ETH_MODULE_SFF_8636		0x3
#define ETH_MODULE_SFF_8636_LEN		256
#define ETH_MODULE_SFF_8436		0x4
#define ETH_MODULE_SFF_8436_LEN		256


/* Context for sub-commands */
struct cmd_context {
	const char *devname;	/* net device name */
	int fd;			/* socket suitable for ethtool ioctl */
	struct ifreq ifr;	/* ifreq suitable for ethtool ioctl */
	int argc;		/* number of arguments to the sub-command */
	char **argp;		/* arguments to the sub-command */
};

/* Channel Monitoring Fields */
struct sff_channel_diags {
	uint16_t bias_cur;      /* Measured bias current in 2uA units */
	uint16_t rx_power;      /* Measured RX Power */
	uint16_t tx_power;      /* Measured TX Power */
};

/* Module Monitoring Fields */
struct sff_diags {

#define MAX_CHANNEL_NUM 4
#define LWARN 0
#define HWARN 1
#define LALRM 2
#define HALRM 3
#define MCURR 4

	/* Supports DOM */
	uint8_t supports_dom;
	/* Supports alarm/warning thold */
	uint8_t supports_alarms;
	/* RX Power: 0 = OMA, 1 = Average power */
	uint8_t  rx_power_type;
	/* TX Power: 0 = Not supported, 1 = Average power */
	uint8_t  tx_power_type;

	uint8_t calibrated_ext;    /* Is externally calibrated */
	/* [5] tables are low/high warn, low/high alarm, current */
	/* SFP voltage in 0.1mV units */
	uint16_t sfp_voltage[5];
	/* SFP Temp in 16-bit signed 1/256 Celcius */
	int16_t sfp_temp[5];
	/* Measured bias current in 2uA units */
	uint16_t bias_cur[5];
	/* Measured TX Power */
	uint16_t tx_power[5];
	/* Measured RX Power */
	uint16_t rx_power[5];
	struct sff_channel_diags scd[MAX_CHANNEL_NUM];
};

#define SFF_A2_BASE   0x100

#define A2_OFFSET_TO_U8(offset) \
        (id[SFF_A2_BASE + (offset)])
#define A2_OFFSET_TO_U16(offset) \
        (id[SFF_A2_BASE + (offset)] << 8 | id[SFF_A2_BASE + (offset) + 1])

#define A2_OFFSET_TO_TEMP(offset) ((int16_t)A2_OFFSET_TO_U16(offset))


/* internal measurement conversion relationship */
#define TEMP_VAL(TEMP_M, TEMP_L)  ((double)((TEMP_M << 8) + TEMP_L) / 256)
#define VCC_VAL(VCC_M, VCC_L)     ((double)((VCC_M << 8) + VCC_L) / 10000)
#define TXB_VAL(TXB_M, TXB_L)     ((double)((TXB_M << 8) + TXB_L) / 500)
#define TX_POW_VAL(TX_M, TX_L)    ((double)((TX_M << 8) + TX_L) / 10000)
#define RX_POW_VAL(RX_M, RX_L)    ((double)((RX_M << 8) + RX_L) / 10000)


struct st_smbus_switch {
    uint8_t sw_addr;
    uint8_t sw_data;
    struct st_sfp_msa  sfp;
    enum en_sfp_port port;
};



#define SMBUS_SWITCH1_ADDR   0x70 /* 7bits 1110_000 */
#define SMBUS_SWITCH2_ADDR   0x71 /* 7bits 1110_001 */
#define SMBUS_SWITCH3_ADDR   0x72 /* 7bits 1110_010 */
#define SMBUS_SWITCH4_ADDR   0x70 /* 7bits 1110_000 */ //MotherBoard sfp
/* smbus switch4 onboard*/
#define PORT1_SWITCH_DATA    0x01 
#define PORT2_SWITCH_DATA    0x02
#define PORT3_SWITCH_DATA    0x04
#define PORT4_SWITCH_DATA    0x08 /* CPU straight out */
/* smbus switch1 */
#define PORT5_SWITCH_DATA    0x01
#define PORT6_SWITCH_DATA    0x02 /* 88e6193 1 */
#define PORT7_SWITCH_DATA    0x04
#define PORT8_SWITCH_DATA    0x08 /* 88e6193 2 */
#define PORT9_SWITCH_DATA    0x10
#define PORT10_SWITCH_DATA   0x20 /* 88e6193 3 */
#define PORT11_SWITCH_DATA   0x40
#define PORT12_SWITCH_DATA   0x80 /* 88e6193 4 */
/* smbus switch2 */
#define PORT13_SWITCH_DATA   0x01
#define PORT14_SWITCH_DATA   0x02
#define PORT15_SWITCH_DATA   0x04
#define PORT16_SWITCH_DATA   0x08
#define PORT17_SWITCH_DATA   0x10
#define PORT18_SWITCH_DATA   0x20
#define PORT19_SWITCH_DATA   0x40
#define PORT20_SWITCH_DATA   0x80 /* 88e6193 3 */
/* smbus switch3*/
#define PORT21_SWITCH_DATA   0x01
#define PORT22_SWITCH_DATA   0x02
#define PORT23_SWITCH_DATA   0x04
#define PORT24_SWITCH_DATA   0x08
#define PORT25_SWITCH_DATA   0x10
#define PORT26_SWITCH_DATA   0x20
#define PORT27_SWITCH_DATA   0x40
#define PORT28_SWITCH_DATA   0x80 /* 88e6193 4 */

int _system_(const char *cmd, char *pRetMsg, int msg_len);
int sfp_trasr(uint8_t port, uint8_t model);

#endif
