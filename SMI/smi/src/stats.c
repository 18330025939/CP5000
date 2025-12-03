#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include "chip.h"
#include "smi.h"


struct st_network_inter {

    const char *pstr_network;
    const char *cstr_network;
    unsigned char port_num;
	unsigned char switch_addr;
	unsigned char phy_addr;
};

enum plat_model {
    PLAT_MODEL_UNKW = 0,
    PLAT_MODEL_2522,
    PLAT_MODEL_2521
};

void get_sys_time(void);

#define LOG_DEBUG(format,...)	\
do {							\
	get_sys_time();	\
	printf("[%6s %6d]  "format"\n", __FILE__, __LINE__, ##__VA_ARGS__);	\
} while(0)

static int g_switch_addr = 0;
static int port_addr = 0;
static uint8_t plat_model = PLAT_MODEL_UNKW;

struct mv88e6xxx_chip *g_sw = NULL;
mvSwitchPortStatistic_t *g_mv_stats = NULL;

static struct st_network_inter network_inter_table[] = {
	{.cstr_network = "XG1",  .pstr_network = "XG5",  .port_num = 1, .switch_addr = 4, .phy_addr = 9},
	{.cstr_network = "XG2",  .pstr_network = "XG6",  .port_num = 2, .switch_addr = 4, .phy_addr = 10},
	{.cstr_network = "XG3",  .pstr_network = "XG7",  .port_num = 3, .switch_addr = 6, .phy_addr = 9},
	{.cstr_network = "XG4",  .pstr_network = "XG8",  .port_num = 4, .switch_addr = 6, .phy_addr = 10},
	{.cstr_network = "XG5",  .pstr_network = "XG9",  .port_num = 5, .switch_addr = 2, .phy_addr = 9},
	{.cstr_network = "XG6",  .pstr_network = "XG10", .port_num = 6, .switch_addr = 2, .phy_addr = 10},
	{.cstr_network = "XG7",  .pstr_network = "XG11", .port_num = 7, .switch_addr = 8, .phy_addr = 9},
	{.cstr_network = "XG8",  .pstr_network = "XG12", .port_num = 8, .switch_addr = 8, .phy_addr = 10},
	{.cstr_network = "GE19", .pstr_network = "GE17", .port_num = 9, .switch_addr = 2, .phy_addr = 0},
	{.cstr_network = "GE20", .pstr_network = "GE18", .port_num = 10, .switch_addr = 2, .phy_addr = 1},
	{.cstr_network = "GE21", .pstr_network = "GE19", .port_num = 11, .switch_addr = 2, .phy_addr = 2},
	{.cstr_network = "GE22", .pstr_network = "GE20", .port_num = 12, .switch_addr = 2, .phy_addr = 3},
	{.cstr_network = "GE23", .pstr_network = "GE21", .port_num = 13, .switch_addr = 2, .phy_addr = 4},
	{.cstr_network = "GE24", .pstr_network = "GE22", .port_num = 14, .switch_addr = 2, .phy_addr = 5},
	{.cstr_network = "GE25", .pstr_network = "GE23", .port_num = 15, .switch_addr = 2, .phy_addr = 6},
	{.cstr_network = "GE26", .pstr_network = "GE24", .port_num = 16, .switch_addr = 2, .phy_addr = 7},
	{.cstr_network = "GE27", .pstr_network = "GE25", .port_num = 17, .switch_addr = 8, .phy_addr = 0},
	{.cstr_network = "GE28", .pstr_network = "GE26", .port_num = 18, .switch_addr = 8, .phy_addr = 1},
	{.cstr_network = "GE29", .pstr_network = "GE27", .port_num = 19, .switch_addr = 8, .phy_addr = 2},
	{.cstr_network = "GE30", .pstr_network = "GE28", .port_num = 20, .switch_addr = 8, .phy_addr = 3},
	{.cstr_network = "GE31", .pstr_network = "GE29", .port_num = 21, .switch_addr = 8, .phy_addr = 4},
	{.cstr_network = "GE32", .pstr_network = "GE30", .port_num = 22, .switch_addr = 8, .phy_addr = 5},
	{.cstr_network = "GE33", .pstr_network = "GE31", .port_num = 23, .switch_addr = 8, .phy_addr = 6},
	{.cstr_network = "GE34", .pstr_network = "GE32", .port_num = 24, .switch_addr = 8, .phy_addr = 7},
	{.cstr_network = "NULL", .pstr_network = "XG1",  .port_num = 25, .switch_addr = 0, .phy_addr = 0},
	{.cstr_network = "NULL", .pstr_network = "XG2",  .port_num = 26, .switch_addr = 0, .phy_addr = 0},
	{.cstr_network = "NULL", .pstr_network = "XG3",  .port_num = 27, .switch_addr = 0, .phy_addr = 0},
	{.cstr_network = "NULL", .pstr_network = "XG4",  .port_num = 28, .switch_addr = 0, .phy_addr = 0},
	{.cstr_network = "NULL", .pstr_network = "NULL", .port_num = 0},
};

/*
 * Parse argument, if error, return -1
 */ 
int parse_argument(int argc, char** argv)
{
	int ret = -1;
	struct st_network_inter *p_inter = (struct st_network_inter*)network_inter_table;

	do {
	
		if (((strcmp(argv[2], p_inter->cstr_network) == 0) && plat_model == PLAT_MODEL_2521)
			|| ((strcmp(argv[2], p_inter->pstr_network) == 0) && plat_model == PLAT_MODEL_2522)) {
			ret =  p_inter->port_num;
			g_switch_addr = p_inter->switch_addr;
			port_addr = p_inter->phy_addr;
			break;
		}
		p_inter++;

	} while (p_inter->port_num != 0);


	return ret;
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
		do {}
		while (fgets(pRetMsg, msg_len, fp) != NULL);
	}

	if ((ret = pclose(fp)) == -1)
		return -3;

	pRetMsg[strlen(pRetMsg)-1] = '\0';

	return 0;

}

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

 

void get_sys_time(void)
{
    struct timeval    tv;
    struct tm         *tm_ptr;
    
    gettimeofday(&tv, NULL);
 
    tm_ptr = localtime(&tv.tv_sec);
    printf("[%d-%02d-%02d %02d:%02d:%02d.%ld] ", 1900+tm_ptr->tm_year, 1+tm_ptr->tm_mon, 
		tm_ptr->tm_mday, tm_ptr->tm_hour, tm_ptr->tm_min, tm_ptr->tm_sec, tv.tv_usec/1000);
}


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
			//LOG_DEBUG("val: 0x%2x\n", val);
			return 0;
		}

		//_sleep(1000);
		//LOG_DEBUG("usleep\n");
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

	
	//pthread_mutex_lock(&chip->reg_lock);
	stat = ((port + 1) << 5) | type;
	mv88e6xxx_g1_stats_read(chip, stat, val);
	//pthread_mutex_unlock(&chip->reg_lock);
	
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
			//pthread_mutex_init(&g_sw->reg_lock, NULL);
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




int main(int argc, char * argv[])
{
	enum op_code op;
	unsigned short int phyaddr = 0, regaddr = 0, data = 0;
    	int switch_addr[] = {0x04, 0x06, 0x02, 0x08};
   	int i, index,j;
	uint16_t val, tmp_val = 0, flg = 0;
	int port;
	uint64_t s_tsc, e_tsc;
	char sta_str[20] = {0}, port_str[20] = {0};
    	struct mv88e6xxx_chip *chip = sw_instance();
	mvSwitchPortStatistic_t *sw_port_stats = mv_stats_instance();
    
	mv_multi_chip_init(chip, 0);

	//get_plat_model();

	// sprintf(port_str, "%s", argv[2]);
	// port = parse_argument(argc, argv);
	// if (port < 0) {
	// 	LOG_DEBUG("Unknown network\n");
	// 	return 0;
		
	// }
	for (j = 1000; j <= 1000; j++) {
		
		LOG_DEBUG("mv_switch_port_hw_statis_show %d \n", j);
		s_tsc = get_tsc();
		for (index = 0; index < sizeof(switch_addr) / sizeof(switch_addr[0]); index++) {
	  	
			chip->sw_addr = switch_addr[index];
		#if 1
			for (i = 1; i <= 10; i++) {
	 			mv_switch_port_hw_statis_get(chip, i, sw_port_stats);
	 			//LOG_DEBUG("mv_switch_port_hw_statis_get s %d p %d\n",switch_addr[index], i);
			}
	
		#endif
			chip->smi_ops->read(chip->sw_addr, 0x03, 0x03, &val);
			if (val != 0x1930) {
				LOG_DEBUG("chip id error 0x%x\n", val);
				tmp_val ++;
			}
		}
		e_tsc = get_tsc();

		
	}
	LOG_DEBUG("time required to obtain stats %ld\n", cycles_2_ns(e_tsc - s_tsc, 2200000000));
	LOG_DEBUG("chip id error %d\n", tmp_val);
	mv_multi_chip_destroy();
	if (chip != NULL) {
		free(chip);
		chip = NULL;
		// pthread_mutex_unlock(&chip->reg_lock);
		// pthread_mutex_destroy(&chip->reg_lock);
	}
	if (sw_port_stats) {
		free(sw_port_stats);
		sw_port_stats = NULL;
	}
	return 0;
}
