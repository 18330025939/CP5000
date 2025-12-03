#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>


#include "../inc/smi.h"
#include "../inc/chip.h"



struct mv88e6xxx_chip *g_sw = NULL;
mvSwitchPortStatistic_t *g_mv_stats = NULL;


static int mv88e6xxx_wait(struct mv88e6xxx_chip *sw, u16 addr, u16 reg, u16 mask)
{
	int i;
	u16 val;
	int err;

	for (i = 0; i < 16; i++) {

		err = sw->smi_ops->read(sw->sw_addr, addr, reg, &val); /* smi_read: SwitchPortRegRead */
		if (err)
			return err;

		if (!(val & mask)) {
			//printf("val: 0x%2x\n", val);
			return 0;
		}
		usleep(1000);
	}

	printf("Timeout while waiting for switch: %d 0x%x 0x%x 0x%x, val 0x%x\n", sw->sw_addr, addr, reg, mask, val);
	return -1;
}


static int mv88e6xxx_g1_read(struct mv88e6xxx_chip *sw, int reg, u16 *val)
{
	return sw->smi_ops->read(sw->sw_addr, MV88E6XXX_G1_ADDR, reg, val);    /* smi_read: SwitchPortRegRead */
}

static int mv88e6xxx_g1_write(struct mv88e6xxx_chip *sw, int reg, u16 val)
{
	return sw->smi_ops->write(sw->sw_addr, MV88E6XXX_G1_ADDR, reg, val);   /* smi_write: SwitchPortRegWrite */
}

static int mv88e6xxx_g1_wait(struct mv88e6xxx_chip *sw, int reg, u16 mask)
{
	return mv88e6xxx_wait(sw, MV88E6XXX_G1_ADDR, reg, mask);
}

static int mv88e6xxx_g1_stats_wait(struct mv88e6xxx_chip *chip)
{
	return mv88e6xxx_g1_wait(chip, MV88E6XXX_G1_STATS_OP,
				 MV88E6XXX_G1_STATS_OP_BUSY);
}

/* Offset 0x1d: Statistics Operation 2 */

static void mv88e6xxx_g1_stats_read(struct mv88e6xxx_chip *chip, int stat, u32 *val)
{
	u32 value;
	u16 reg;
	int err;

	*val = 0;

	err = mv88e6xxx_g1_write(chip, MV88E6XXX_G1_STATS_OP,
				 MV88E6XXX_G1_STATS_OP_BUSY |
				 MV88E6XXX_G1_STATS_OP_READ_CAPTURED | stat);
	if (err)
		return;

	err = mv88e6xxx_g1_stats_wait(chip);
	if (err)
		return;

	err = mv88e6xxx_g1_read(chip, MV88E6XXX_G1_STATS_COUNTER_32, &reg);
	if (err)
		return;

	value = reg << 16;

	err = mv88e6xxx_g1_read(chip, MV88E6XXX_G1_STATS_COUNTER_01, &reg);
	if (err)
		return;

	*val = value | reg;
}

static int mv_switch_stats_get(struct mv88e6xxx_chip *chip, int port, int type, u32 *val)
{
	int ret = 0; 
	int stat = 0;

	
	pthread_mutex_lock(&chip->reg_lock);
	stat = ((port + 1) << 5) | type;
	mv88e6xxx_g1_stats_read(chip, stat, val);
	pthread_mutex_unlock(&chip->reg_lock);
	
	return ret;
}


#define MV_STATS_GET(UNIT, PORT, TYPE, VALUE)  \
        ret = mv_switch_stats_get(UNIT, PORT, TYPE, &retValue);  \
        if (ret != 0)  \
        {  \
            printf("Call statsPortCounterGet return (%d), port=%d, type=%d",  \
                               ret, PORT, TYPE);  \
      \
            return ret;  \
        }\
        *(VALUE)=(unsigned long long)retValue;

int mv_switch_port_hw_statis_get(struct mv88e6xxx_chip *chip , int port, mvSwitchPortStatistic_t *pStat)
{
    int ret = 0;
    u64 data = 0;
    u32 retValue = 0;
        
    memset((void *)pStat, 0x0, sizeof(mvSwitchPortStatistic_t));
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InGoodOctetsLo, &pStat->ifInOctets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InGoodOctetsHi, &data);
    pStat->ifInOctets += data << 32;
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InUnicasts, &pStat->ifInUcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InBroadcasts, &pStat->ifInBcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InMulticasts, &pStat->ifInMcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InDiscards, &pStat->ifInDiscards);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InRxErr, &pStat->ifInErrors);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutOctetsLo,	&pStat->ifOutOctets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutOctetsHi, &data);
    pStat->ifOutOctets += data << 32;
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutUnicasts, &pStat->ifOutUcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutBroadcasts, &pStat->ifOutBcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutMulticasts, &pStat->ifOutMcastPkts);
   
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutDiscards, &pStat->ifOutDiscards);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutFCSErr, &pStat->ifOutFcsErrors);

    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InUndersize, &pStat->ifInUndersizePkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InFragments, &pStat->ifInFragments);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_64Octets, &pStat->etherStatsPkts64Octets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_127Octets, &pStat->etherStatsPkts65to127Octets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_255Octets, &pStat->etherStatsPkts128to255Octets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_511Octets, &pStat->etherStatsPkts256to511Octets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_1023Octets, &pStat->etherStatsPkts512to1023Octets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_MaxOctets, &pStat->etherStatsPkts1024to1518Octets);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InOversize, &pStat->ifInOversizePkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InJabber, &pStat->ifInJabbers);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Collisions, &pStat->etherStatsCollisions);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InFCSErr, &pStat->ifInFcsErrors);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InPause, &pStat->ifInPause);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutPause, &pStat->ifOutPause);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Collisions, &pStat->etherStatsCollisions);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Late, &pStat->etherStatsLate);
    /*MV_STATS_GET(chip, port, MV_SWITCH_STATS_InFCSErr, &pStat->dot3StatsFCSErrors);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Single, &pStat->dot3StatsSingleCollisionFrames);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Multiple, &pStat->dot3StatsMultipleCollisionFrames);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Deferred, &pStat->dot3StatsDeferredTransmissions);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Late, &pStat->dot3StatsLateCollisions);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_Excessive, &pStat->dot3StatsExcessiveCollisions);

    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InPause, &pStat->dot3InPauseFrames);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutPause, &pStat->dot3OutPauseFrames);
    pStat->ifHCInOctets = pStat->ifInOctets;
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InUnicasts, &pStat->ifHCInUcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InMulticasts, &pStat->ifHCInMulticastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_InBroadcasts, &pStat->ifHCInBroadcastPkts);
    pStat->ifHCOutOctets = pStat->ifOutOctets;
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutUnicasts, &pStat->ifHCOutUcastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutMulticasts, &pStat->ifHCOutMulticastPkts);
    MV_STATS_GET(chip, port, MV_SWITCH_STATS_OutBroadcasts, &pStat->ifHCOutBroadcastPckts);*/

    return 0;
}



static struct mv88e6xxx_chip *sw_instance(void)
{
	if (g_sw == NULL) {
		g_sw = malloc(sizeof(struct mv88e6xxx_chip));
		if (g_sw != NULL) {
			memset(g_sw, 0, sizeof(struct mv88e6xxx_chip));
			pthread_mutex_init(&g_sw->reg_lock, NULL);
		}
	}

	return g_sw;
}

static mvSwitchPortStatistic_t *mv_stats_instance(void)
{
	if (g_mv_stats == NULL) {
		g_mv_stats = malloc(sizeof(mvSwitchPortStatistic_t));
		if (g_mv_stats != NULL)
			memset(g_mv_stats, 0, sizeof(mvSwitchPortStatistic_t));
	}
	
	return g_mv_stats;
}

int switch_reg_dump(struct mv88e6xxx_chip * chip, int switch_addr, int phy_addr)
{
	// char sta_str[20] = {0};
	uint16_t val, reg_addr;
	// mvSwitchPortStatistic_t *sw_port_stats = mv_stats_instance();

	printf("---------------Switch Port Register--------------\n");
	for (reg_addr = 0; reg_addr <= 0x1F; reg_addr++) {

		if (reg_addr == 0x12 || reg_addr == 0x13 || 
			reg_addr == 0x14 || reg_addr == 0x15 ||
			reg_addr == 0x0F || reg_addr == 0x1A)
			continue;

		 chip->smi_ops->read(switch_addr, phy_addr, reg_addr, &val);
		 printf("reg_addr: 0x%x, reg_val: 0x%04x\n", reg_addr, val);
	}
	if (phy_addr < 8)
		goto rte;
	printf("---------------SERDES Common Register--------------\n");
	for (reg_addr = 0xF002; reg_addr <= 0xF047; reg_addr++) {

		if ((reg_addr > 0xF003 && reg_addr < 0xF030)|| 
			(reg_addr > 0xF039 && reg_addr < 0xF040)) 
			continue;

		 chip->smi_ops->serdes_read(switch_addr, 0x04, phy_addr, reg_addr, &val);
		 printf("reg_addr: 0x%x, reg_val: 0x%04x\n", reg_addr, val);
	}


	printf("---------------SERDES 10GBASE-R Register--------------\n");
	for (reg_addr = 0x1000; reg_addr <= 0x102B; reg_addr++) {

	if (reg_addr == 0x1002 || reg_addr == 0x1003 || 
		reg_addr == 0x1007 || (reg_addr > 0x1008 && reg_addr < 0x1020))
		continue;

		chip->smi_ops->serdes_read(switch_addr, 0x04, phy_addr, reg_addr, &val);
		printf("reg_addr: 0x%x, reg_val: 0x%04x\n", reg_addr, val);
	}
rte:
	// if (sw_port_stats) {
	// 	free(sw_port_stats);
	// 	sw_port_stats = NULL;
	// }

	return 0;
}


int phy_reg_dump(struct mv88e6xxx_chip * chip, int switch_addr, int phy_addr)
{
	uint16_t val, reg_addr;
	
	if (phy_addr > 7)
		return 0;
	chip->smi_ops->write(switch_addr, 0x1c, 0x1a, 0x8200);//enable phy
	chip->smi_ops->indir_c45read(switch_addr, phy_addr, 0x1e, 0x1f, 0xa005, &val);
	chip->smi_ops->indir_c45write(switch_addr, phy_addr, 0x1e, 0x1f, 0xa005, val & 0xFFBF);

	printf("---------------UTP MII Register--------------\n");
	chip->smi_ops->indir_c45write(switch_addr, phy_addr, 0x1e, 0x1f, 0xa000, 0x0002); 
	for (reg_addr = 0; reg_addr <= 0x15; reg_addr++) {
		chip->smi_ops->indir_read(switch_addr, phy_addr, reg_addr, &val);
		printf("reg_addr: 0x%x, reg_val: 0x%04x\n", reg_addr, val);
	} 
	chip->smi_ops->indir_c45write(switch_addr, phy_addr, 0x1e, 0x1f, 0xa000, 0x0000);
	printf("---------------SDS MII Register----------------\n");
	for (reg_addr = 0; reg_addr <= 0x15; reg_addr++) {
		chip->smi_ops->indir_read(switch_addr, phy_addr, reg_addr, &val);
		printf("reg_addr: 0x%x, reg_val: 0x%04x\n", reg_addr, val);
	}
	chip->smi_ops->indir_c45write(switch_addr, phy_addr, 0x1e, 0x1f, 0xa000, 0x0002);
	printf("---------------Common Register----------------\n"); 
	for (reg_addr = 0xA000; reg_addr <= 0xA009; reg_addr++) {
		chip->smi_ops->indir_c45read(switch_addr, phy_addr, 0x1e, 0x1f, reg_addr, &val);
		printf("reg_addr: 0x%x, reg_val: 0x%04x\n", reg_addr, val);
	}

	return 0;
}

int port_reg_dump(int sw_addr, int phy_addr, char * port_name)
{

    struct mv88e6xxx_chip *chip = sw_instance();

    
	mv_multi_chip_init(chip, 0);

	printf("Network port name: %s\n", port_name);

	switch_reg_dump(chip, sw_addr, phy_addr);

	phy_reg_dump(chip, sw_addr, phy_addr);

	mv_multi_chip_destroy();
	if (chip != NULL) {
		free(chip);
		chip = NULL;
	}
	return 0;

}
