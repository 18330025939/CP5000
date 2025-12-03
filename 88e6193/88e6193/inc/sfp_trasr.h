#ifndef __SFP_TRASR_H__
#define __SFP_TRASR_H__


/*PCI configuration space definition */
#define PCI_INDEX_PORT 0xCF8
#define PCI_DATA_PORT  0xCFC
#define PCIADDR        0x80000000

/* PMIO for AMD */
#define PMIO_INDEX_PORT   0xCD6
#define PMIO_DATA_PORT    0xCD7
#define SmBus0En          0x2c

struct st_sfp_msa {
    uint8_t dev_addr;
    uint8_t reg_maddr;
    uint8_t reg_laddr;
    uint8_t data_msb;
    uint8_t data_lsb;
};



enum en_instr_list {
    INSTR_TEMP = 0,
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
    SFP_PORT21 = 21,
    SFP_PORT22,
    SFP_PORT23,
    SFP_PORT24,
    SFP_PORT25,
    SFP_PORT26,
    SFP_PORT27,
    SFP_PORT28,
    SFP_PORT29,
    SFP_PORT30,
    SFP_PORT31,
    SFP_PORT32,
    SFP_PORT33,
    SFP_PORT34,
    SFP_PORT35,
    SFP_PORT36
};

struct st_sfp_port {
    struct st_sfp_msa;
    enum en_sfp_port;
};

/* SFP device slave address */
#define SFP_DEV_HO_ADDR   0xA2
#define SFP_DEV_LO_ADDR   0xA0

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

/* hight_order related register address */
#define TEMP_MSB_ADDR      (96)
#define TEMP_LSB_ADDR      (97)
#define VCC_MSB_ADDR       (98)
#define VCC_LSB_ADDR       (99)
#define TX_BIAS_MSB_ADDR   (100)
#define TX_BIAS_LSB_ADDR   (101)
#define TX_POW_MSB_ADDR    (102)
#define TX_POW_LSB_ADDR    (103)
#define RX_POW_MSB_ADDR    (104)
#define RX_POW_LSB_ADDR    (105)

/* internal measurement conversion relationship */
#define TEMP_VAL(TEMP_M, TEMP_L)  ((double)((TEMP_M << 8) + TEMP_L) / 256)
#define VCC_VAL(VCC_M, VCC_L)     ((double)((VCC_M << 8) + VCC_L) * 100)
#define TXB_VAL(TXB_M, TXB_L)     ((double)((TXB_M << 8) + TXB_L) * 2)
#define TX_POW_VAL(TX_M, TX_L)    ((double)((TX_M << 8) + TX_L) * 0.0001)
#define RX_POW_VAL(RX_M, RX_L)    ((double)((RX_M << 8) + RX_L) * 0.0001)


struct st_smbus_switch {
    uint8_t sw_addr;
    uint8_t sw_data;
    struct st_sfp_msa  sfp;
    enum en_sfp_port port;
};



#define SMBUS_SWITCH1_ADDR   0x70 /* 7bits 1110_000 */
#define SMBUS_SWITCH2_ADDR   0x71 /* 7bits 1110_001 */
#define SMBUS_SWITCH3_ADDR   0x72 /* 7bits 1110_010 */
#define SMBUS_SWITCH4_ADDR   0x73 /* 7bits 1110_011 */ 
/* smbus switch4 onboard*/
#define PORT1_SWITCH_DATA    0x01
#define PORT2_SWITCH_DATA    0x02
#define PORT3_SWITCH_DATA    0x04
#define PORT4_SWITCH_DATA    0x08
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



#endif
