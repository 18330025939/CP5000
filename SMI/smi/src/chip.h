#ifndef __MV88E6XXX_CHIP_H
#define __MV88E6XXX_CHIP_H

typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned short u16;
#define MV_SWITCH_TYPE_BANK 0x400
typedef enum
{
	/* Bank 0 */
	MV_SWITCH_STATS_InGoodOctetsLo = 0,
	MV_SWITCH_STATS_InGoodOctetsHi,
	MV_SWITCH_STATS_InBadOctets,

	MV_SWITCH_STATS_OutFCSErr,
	MV_SWITCH_STATS_InUnicasts,
	MV_SWITCH_STATS_Deferred,             /* offset 5 */
	MV_SWITCH_STATS_InBroadcasts,
	MV_SWITCH_STATS_InMulticasts,
	MV_SWITCH_STATS_64Octets,
	MV_SWITCH_STATS_127Octets,
	MV_SWITCH_STATS_255Octets,            /* offset 10 */
	MV_SWITCH_STATS_511Octets,
	MV_SWITCH_STATS_1023Octets,
	MV_SWITCH_STATS_MaxOctets,
	MV_SWITCH_STATS_OutOctetsLo,
	MV_SWITCH_STATS_OutOctetsHi,
	MV_SWITCH_STATS_OutUnicasts,          /* offset 16 */
	MV_SWITCH_STATS_Excessive,
	MV_SWITCH_STATS_OutMulticasts,
	MV_SWITCH_STATS_OutBroadcasts,
	MV_SWITCH_STATS_Single,
	MV_SWITCH_STATS_OutPause,
	MV_SWITCH_STATS_InPause,
	MV_SWITCH_STATS_Multiple,
	MV_SWITCH_STATS_InUndersize,          /* offset 24 */
	MV_SWITCH_STATS_InFragments,
	MV_SWITCH_STATS_InOversize,
	MV_SWITCH_STATS_InJabber,
	MV_SWITCH_STATS_InRxErr,
	MV_SWITCH_STATS_InFCSErr,
	MV_SWITCH_STATS_Collisions,
	MV_SWITCH_STATS_Late,                 /* offset 31 */
	/* Bank 1 */
	MV_SWITCH_STATS_InDiscards = MV_SWITCH_TYPE_BANK + 0x00,
	MV_SWITCH_STATS_InFiltered = MV_SWITCH_TYPE_BANK + 0x01,
	MV_SWITCH_STATS_InAccepted = MV_SWITCH_TYPE_BANK + 0x02,
	MV_SWITCH_STATS_InBadAccepted = MV_SWITCH_TYPE_BANK + 0x03,
	MV_SWITCH_STATS_InGoodAvbClassA = MV_SWITCH_TYPE_BANK + 0x04,
	MV_SWITCH_STATS_InGoodAvbClassB = MV_SWITCH_TYPE_BANK + 0x05,
	MV_SWITCH_STATS_InBadAvbClassA = MV_SWITCH_TYPE_BANK + 0x06,
	MV_SWITCH_STATS_InBadAvbClassB = MV_SWITCH_TYPE_BANK + 0x07,
	MV_SWITCH_STATS_TCAMCounter0 = MV_SWITCH_TYPE_BANK + 0x08,
	MV_SWITCH_STATS_TCAMCounter1 = MV_SWITCH_TYPE_BANK + 0x09,
	MV_SWITCH_STATS_TCAMCounter2 = MV_SWITCH_TYPE_BANK + 0x0a,
	MV_SWITCH_STATS_TCAMCounter3 = MV_SWITCH_TYPE_BANK + 0x0b,
	MV_SWITCH_STATS_InDroppedAvbA = MV_SWITCH_TYPE_BANK + 0x0c,
	MV_SWITCH_STATS_InDroppedAvbB = MV_SWITCH_TYPE_BANK + 0x0d,
	MV_SWITCH_STATS_InDaUnknown = MV_SWITCH_TYPE_BANK + 0x0e,
	MV_SWITCH_STATS_InMGMT = MV_SWITCH_TYPE_BANK + 0x0f,
	MV_SWITCH_STATS_OutQueue0 = MV_SWITCH_TYPE_BANK + 0x10,
	MV_SWITCH_STATS_OutQueue1 = MV_SWITCH_TYPE_BANK + 0x11,
	MV_SWITCH_STATS_OutQueue2 = MV_SWITCH_TYPE_BANK + 0x12,
	MV_SWITCH_STATS_OutQueue3 = MV_SWITCH_TYPE_BANK + 0x13,
	MV_SWITCH_STATS_OutQueue4 = MV_SWITCH_TYPE_BANK + 0x14,
	MV_SWITCH_STATS_OutQueue5 = MV_SWITCH_TYPE_BANK + 0x15,
	MV_SWITCH_STATS_OutQueue6 = MV_SWITCH_TYPE_BANK + 0x16,
	MV_SWITCH_STATS_OutQueue7 = MV_SWITCH_TYPE_BANK + 0x17,
	MV_SWITCH_STATS_OutCutThrough = MV_SWITCH_TYPE_BANK + 0x18,
	MV_SWITCH_STATS_OutOctetsA = MV_SWITCH_TYPE_BANK + 0x1a,
	MV_SWITCH_STATS_OutOctetsB = MV_SWITCH_TYPE_BANK + 0x1b,
	MV_SWITCH_STATS_OutYel = MV_SWITCH_TYPE_BANK + 0x1c,
	MV_SWITCH_STATS_OutDroppedYel = MV_SWITCH_TYPE_BANK + 0x1d,
	MV_SWITCH_STATS_OutDiscards = MV_SWITCH_TYPE_BANK + 0x1e,
	MV_SWITCH_STATS_OutMGMT = MV_SWITCH_TYPE_BANK + 0x1f

} MV_SWITCH_STATS_COUNTERS;


#define MV88E6XXX_G1_ADDR				0x1b
/* Offset 0x00: Switch Global Status Register */
#define MV88E6XXX_G1_STS				0x00
#define MV88E6352_G1_STS_PPU_STATE			0x8000
#define MV88E6185_G1_STS_PPU_STATE_MASK			0xc000
#define MV88E6185_G1_STS_PPU_STATE_DISABLED_RST		0x0000
#define MV88E6185_G1_STS_PPU_STATE_INITIALIZING		0x4000
#define MV88E6185_G1_STS_PPU_STATE_DISABLED		0x8000
#define MV88E6185_G1_STS_PPU_STATE_POLLING		0xc000
#define MV88E6XXX_G1_STS_INIT_READY			0x0800
#define MV88E6XXX_G1_STS_IRQ_AVB			8
#define MV88E6XXX_G1_STS_IRQ_DEVICE			7
#define MV88E6XXX_G1_STS_IRQ_STATS			6
#define MV88E6XXX_G1_STS_IRQ_VTU_PROBLEM		5
#define MV88E6XXX_G1_STS_IRQ_VTU_DONE			4
#define MV88E6XXX_G1_STS_IRQ_ATU_PROBLEM		3
#define MV88E6XXX_G1_STS_IRQ_ATU_DONE			2
#define MV88E6XXX_G1_STS_IRQ_TCAM_DONE			1
#define MV88E6XXX_G1_STS_IRQ_EEPROM_DONE		0

/* Offset 0x1D: Stats Operation Register */
#define MV88E6XXX_G1_STATS_OP			0x1d
#define MV88E6XXX_G1_STATS_OP_BUSY		0x8000
#define MV88E6XXX_G1_STATS_OP_NOP		0x0000
#define MV88E6XXX_G1_STATS_OP_FLUSH_ALL		0x1000
#define MV88E6XXX_G1_STATS_OP_FLUSH_PORT	0x2000
#define MV88E6XXX_G1_STATS_OP_READ_CAPTURED	0x4000
#define MV88E6XXX_G1_STATS_OP_CAPTURE_PORT	0x5000
#define MV88E6XXX_G1_STATS_OP_HIST_RX		0x0400
#define MV88E6XXX_G1_STATS_OP_HIST_TX		0x0800
#define MV88E6XXX_G1_STATS_OP_HIST_RX_TX	0x0c00
#define MV88E6XXX_G1_STATS_OP_BANK_1_BIT_9	0x0200
#define MV88E6XXX_G1_STATS_OP_BANK_1_BIT_10	0x0400

/* Offset 0x1E: Stats Counter Register Bytes 3 & 2
 * Offset 0x1F: Stats Counter Register Bytes 1 & 0
 */
#define MV88E6XXX_G1_STATS_COUNTER_32	0x1e
#define MV88E6XXX_G1_STATS_COUNTER_01	0x1f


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


/*port statistics*/
typedef struct
{
    u64 ifInOctets;
    u64 ifInUcastPkts;
    u64 ifInMcastPkts;
    u64 ifInBcastPkts;
    u64 ifInDiscards;
    u64 ifInErrors;
    u64 ifOutOctets;
    u64 ifOutUcastPkts;
    u64 ifOutMcastPkts;
    u64 ifOutBcastPkts;
    u64 ifOutDiscards;
    u64 ifOutFcsErrors;
    u64 ifOutQLen;
    u64 ipInReceives;
    u64 ipInHdrErrors;
    u64 ipForwDatagrams;
    u64 ipInDiscards;
    u64 dot1dBasePortDelayExceededDiscards;
    u64 dot1dBasePortMtuExceededDiscards;
    u64 dot1dTpPortInFrames;
    u64 dot1dTpPortOutFrames;
    u64 dot1dPortInDiscards;
    u64 etherStatsDropEvents;
    u64 ifInUndersizePkts;
    u64 ifInFragments;
    u64 etherStatsPkts64Octets;
    u64 etherStatsPkts65to127Octets;
    u64 etherStatsPkts128to255Octets;
    u64 etherStatsPkts256to511Octets;
    u64 etherStatsPkts512to1023Octets;
    u64 etherStatsPkts1024to1518Octets;
    u64 ifInOversizePkts;
    u64 ifInJabbers;
    u64 ifInPause;
    u64 ifOutPause;
    u64 etherStatsCollisions;
    u64 ifInFcsErrors;
    u64 etherStatsLate;
    u64 dot3StatsAlignmentErrors;
    u64 dot3StatsFCSErrors;
    u64 dot3StatsSingleCollisionFrames;
    u64 dot3StatsMultipleCollisionFrames;
    u64 dot3StatsSQETestErrors;
    u64 dot3StatsDeferredTransmissions;
    u64 dot3StatsLateCollisions;
    u64 dot3StatsExcessiveCollisions;
    u64 dot3StatsInternalMacTransmitErrors;
    u64 dot3StatsCarrierSenseErrors;
    u64 dot3StatsFrameTooLongs;
    u64 dot3StatsInternalMacReceiveErrors;
    u64 dot3StatsSymbolErrors;
    u64 dot3ControlInUnknownOpcodes;
    u64 dot3InPauseFrames;
    u64 dot3OutPauseFrames;
    u64 ifHCInOctets;
    u64 ifHCInUcastPkts;
    u64 ifHCInMulticastPkts;
    u64 ifHCInBroadcastPkts;
    u64 ifHCOutOctets;
    u64 ifHCOutUcastPkts;
    u64 ifHCOutMulticastPkts;
    u64 ifHCOutBroadcastPckts;
}mvSwitchPortStatistic_t;


struct mv88e6xxx_chip {

	struct mv88e6xxx_bus_ops *smi_ops;
	pthread_mutex_t reg_lock;
	int sw_addr;

};

struct mv88e6xxx_bus_ops {
	int (*read)(int , int , int , u16 *);
	int (*write)(int , int , int , u16 );
	int (*phy_read)(int , int, int, u16 *);
	int (*phy_write)(int, int, int, u16);
	int (*serdes_read)(int , int, int, int, u16 *);
	int (*serdes_write)(int, int, int, int, u16);
	int (*indir_read)(int , int , int , u16 *);
	int (*indir_write)(int , int , int , u16 );
	int (*indir_extread)(int , int , int , int , u16 , u16 *);
	int (*indir_extwrite)(int , int , int , int , u16 , u16 );

};



#endif 

