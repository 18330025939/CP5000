#ifndef __E6193_WR_H__
#define __E6193_WR_H__

#include <stdint.h>


typedef int (*callback_t) (void *);
extern int register_func(callback_t f, void *p);

struct sw_6193x_st {
    
    char ifname[IFNAMSIZ];
    uint8_t  sw_index;
    uint8_t  sw_port;
    uint16_t vlan_tag;
};

enum instr_list{
    INSTR_LINK_STA = 0,
    INSTR_DUP_MODE,
    INSTR_SPD_MODE,
    INSTR_DF_VID,
    INSTR_SWT_ID
};

struct loc_st {
    
    char ifname[IFNAMSIZ];
    uint16_t phy_id;
    uint8_t  port;
    uint8_t  w_r;
    uint8_t  op; //cmd or data
    uint16_t reg;
    uint16_t val;
};


#define SWITCH_READ_REG   0x00
#define SWITCH_WRIT_REG   0x01

#define SW1_88E6193_ADDR  0x10 /* ADDR[4:1] 1000 */
#define SW2_88E6193_ADDR  0x18
#define SW3_88E6193_ADDR  0x1C
#define SW4_88E6193_ADDR  0x1E


#define SMI_UNIT_BUSY   0x8000
#define SMI_INTER_ACCE  0x0000
#define SMI_EXTER_ACCE  0x2000
#define SMI_MODE_CLA22  0x1000
#define SMI_OP_WRITE    0x0400  /* clause 22 */
#define SMI_OP_READ     0x0800  /* clause 22 */
#define SMI_DEV_ADDR    0x0020

//#define ETH_BASE_PHYREG(dev_addr, reg_addr)
#define ETH_READ_PHYREG(dev_addr, reg_addr)   (SMI_UNIT_BUSY + SMI_MODE_CLA22 + SMI_OP_READ + (SMI_DEV_ADDR * (dev_addr & 0x001F)) + (reg_addr & 0x001F))
#define ETH_WRITE_PHYREG(dev_addr, reg_addr)  (SMI_UNIT_BUSY + SMI_MODE_CLA22 + SMI_OP_WRITE + (SMI_DEV_ADDR * (dev_addr & 0x001F)) + (reg_addr & 0x001F))

/* SMI device addr */
#define PORT_0_ADDR       0x00
#define PORT_1_ADDR       0x01
#define PORT_2_ADDR       0x02
#define PORT_3_ADDR       0x03
#define PORT_4_ADDR       0x04
#define PORT_5_ADDR       0x05
#define PORT_6_ADDR       0x06
#define PORT_7_ADDR       0x07
#define PORT_8_ADDR       0x08
#define PORT_9_ADDR       0x09
#define PORT_10_ADDR      0x0A
#define GLOBAL_1_ADDR     0x1B
#define GLOBAL_2_ADDR     0x1C
#define INTER_CPU_ADDR    0x1E


/* switch port register */
#define PORT_STATUS_OFF         0x00
#define PHY_CONTROL_OFF         0x01
#define SWITCH_ID_OFF           0x03
#define PB_VLAN_MAP_OFF         0x06
#define DF_PVLAN_ID_OFF         0x07
#define PORT_CTRL2_OFF          0x08


#define PORT_LINK_STA_BITSF     (11)
#define PORT_LINK_STA_MASK      0x0800
#define PORT_LINK_STA(REG_VAL)  (((REG_VAL) & PORT_LINK_STA_MASK) >> PORT_LINK_STA_BITSF)

#define PORT_DUP_MODE_BITSF     (10)
#define PORT_DUP_MODE_MASK      0x0400
#define PORT_DUP_MODE(REG_VAL)  (((REG_VAL) & PORT_DUP_MODE_MASK) >> PORT_DUP_MODE_BITSF)

#define PORT_SPD_MODE_BITSF     (8)
#define PORT_SPD_MODE_MASK      0x0300
#define PORT_SPD_MODE(REG_VAL)  (((REG_VAL) & PORT_SPD_MODE_MASK) >> PORT_SPD_MODE_BITSF)

#define PB_VLAN_TAB_BITSF       (0)
#define PB_VLAN_TAB_MASK        0x07FF
#define PB_VLAN_TAB_W(TABLE)    ((TABLE << PB_VLAN_TAB_BITSF) & PB_VLAN_TAB_MASK)
#define PB_VLAN_TAB_R(REG_VAL)  ((REG_VAL & PB_VLAN_TAB_MASK) >> PB_VLAN_TAB_BITSF)

#define FR_DF_VLAN_ID_BITSF     (12)
#define FR_DF_VLAN_ID_MASK      0x1000
#define FR_DF_VLAN_ID(EN)       ((EN << FR_DF_VLAN_ID_BITSF) & FR_DF_VLAN_ID_MASK)

#define DF_VLAN_ID_BITSF        (0)
#define DF_VLAN_ID_MASK         0x0FFF
#define DF_VLAN_ID_R(REG_VAL)   ((REG_VAL & DF_VLAN_ID_MASK) >> DF_VLAN_ID_BITSF)
#define DF_VLAN_ID_W(DF_VID)    ((DF_VID << DF_VLAN_ID_BITSF) & DF_VLAN_ID_MASK)

#define PT_IEEE_MODE_BITSF      (10)
#define PT_IEEE_MODE_MASK       0x0C00
#define PT_IEEE_MODE(MODE)      ((MODE << PT_IEEE_MODE_BITSF) & PT_IEEE_MODE_MASK)

#define PORT_NUM_ID_BITSF          (4)
#define PORT_NUM_ID_MASK           0xFFF0        
#define PORT_NUM_ID(REG_VAL)       ((REG_VAL & PORT_NUM_ID_MASK) >> PORT_NUM_ID_BITSF)
/* switch global 1 register */
#define GLOBAL_STATUS_OFF        0x00
#define GLOBAL_CONTRL_OFF        0x04
#define GLOBAL_VTU_VID_OFF       0x06

#define GLOBAL_INIT_STA_BITSF    (15)
#define GLOBAL_INIT_STA_MASK     0x8000
#define GLOBAL_INIT_STA(REG_VAL) ((REG_VAL & GLOBAL_INIT_STA_MASK) >> GLOBAL_INIT_STA_BITSF)

#define GLOBAL_SW_RDY_BITSF      (11)
#define GLOBAL_SW_RDY_MASK       0x0800
#define GLOBAL_SW_RDY(REG_VAL)   ((REG_VAL & GLOBAL_SW_RDY_MASK) >> GLOBAL_SW_RDY_BITSF)

#define GLOBAL_DEV2_INT_BITSF    (9)
#define GLOBAL_DEV2_INT_MASK     0x0200
#define GLOBAL_DEV2_INT(REG_VAL) ((REG_VAL & GLOBAL_DEV2_INT_MASK) >> GLOBAL_SW_RDY_BITSF)

#define GLOBAL_DEV_INT_MASK     0x0080

#define GLOBAL_VID_VAL_BITSF     (12)
#define GLOBAL_VID_VAL_MASK      0x1000
#define GLOBAL_VID_VAL(VALID)    ((VALID << GLOBAL_VID_VAL_BITSF) & GLOBAL_VID_VAL_MASK)

#define GLOBAL_VTU_VID_BITSF      (0)
#define GLOBAL_VTU_VID_MASK       0x0FFF
#define GLOBAL_VTU_VID_W(VID)     ((VID << GLOBAL_VTU_VID_BITSF) & GLOBAL_VTU_VID_MASK)
#define GLOBAL_VTU_VID_R(REG_VAL) ((REG_VAL & GLOBAL_VTU_VID_MASK) >> GLOBAL_VTU_VID_BITSF)



/* switch global 2 register */
#define INTER_SOURCE_OFF        0x00
#define INTER_MASKS_OFF         0x01
#define INTER2_SOURCE_OFF       0x02
#define INTER2_MASKS_OFF        0x03
#define PHY_COMMAND_OFF         0x18
#define PHY_DATA_OFF            0x19


#define MAC_LINK_CHG_BITSF      0
#define MAC_LINK_CHG_MASK       0x07FF
#define MAC_LINK_CHG_S(LK_BIT)  ((LK_BIT << MAC_LINK_CHG_BITSF) & MAC_LINK_CHG_MASK)
#define MAC_LINK_CHG_C(REG_VAL) ((REG_VAL & MAC_LINK_CHG_MASK) >> MAC_LINK_CHG_BITSF)


extern int get_port_link_sta(void *p_sw);
extern int get_port_speed_mode(void *p_sw);
extern int get_port_duplex_mode(void *p_sw);
extern int set_port_vlan_tag(void *p_sw);
extern int get_switch_id(void *p_sw);

#endif
