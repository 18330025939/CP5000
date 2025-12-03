#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#include "../inc/chip.h"
#include "../inc/sfp_trasr.h"

struct st_network_inter {

    const char *pstr_network;
    const char *cstr_network;
    unsigned char port_num;
	unsigned char switch_addr;
	unsigned char phy_addr;
};


extern int _system_(const char *cmd, char *pRetMsg, int msg_len);
static int switch_addr = 0;
static int phy_addr = 0;
static uint8_t plat_model = PLAT_MODEL_UNKW;


static void get_sys_time(void);

#define LOG_DEBUG(format,...)	\
do {							\
	get_sys_time();	\
	printf("[%6s %6d]  "format"\n", __FILE__, __LINE__, ##__VA_ARGS__);	\
} while(0)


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
static int parse_argument(int argc, char** argv)
{
	int ret = -1;
	struct st_network_inter *p_inter = (struct st_network_inter*)network_inter_table;

    if (argc < 2)
        return -1;
	do {
	
		if (((strcmp(argv[1], p_inter->cstr_network) == 0) && plat_model == PLAT_MODEL_2521)
			|| ((strcmp(argv[1], p_inter->pstr_network) == 0) && plat_model == PLAT_MODEL_2522)) {
			ret =  p_inter->port_num;
			switch_addr = p_inter->switch_addr;
			phy_addr = p_inter->phy_addr;
			break;
		}
		p_inter++;

	} while (p_inter->port_num != 0);


	return ret;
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
		LOG_DEBUG("Unkown platform device\n");
		return;
	}
	if ((1 < strlen(ret_msg)) && (strstr(ret_msg, str_2522) != NULL)) {
		plat_model = PLAT_MODEL_2522;
		return ;
	}
	if ((1 < strlen(ret_msg)) && (strstr(ret_msg, str_2521) != NULL))
		plat_model = PLAT_MODEL_2521;

}

 
static void get_sys_time(void)
{
    struct timeval    tv;
    struct tm         *tm_ptr;
    
    gettimeofday(&tv, NULL);
 
    tm_ptr = localtime(&tv.tv_sec);
    printf("[%d-%02d-%02d %02d:%02d:%02d.%ld] ", 1900+tm_ptr->tm_year, 1+tm_ptr->tm_mon, 
		tm_ptr->tm_mday, tm_ptr->tm_hour, tm_ptr->tm_min, tm_ptr->tm_sec, tv.tv_usec/1000);
}


int main(int argc, char ** argv)
{
    int ret = 0;
    char port_str[20] = {0};

    ret = parse_argument(argc, argv);
    if (ret < 0)
        return -1;
    sprintf(port_str, "%s", argv[1]);
    
    get_plat_model();

    port_reg_dump(switch_addr, phy_addr, port_str);
    sfp_trasr(ret, plat_model);

    return 0;

}