#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/sockios.h>
#include <linux/types.h>
#include <linux/mii.h>
#include <netinet/in.h>
#include <net/if.h>

#include "../inc/e6193_wr.h"

static char *platform_tool = "./LB-2522";

static struct loc_st *p_loc_st = NULL;

int _system_(const char *cmd, char *pRetMsg, int msg_len)
{
    FILE *fp;
    int ret = -1;

    if (cmd == NULL || pRetMsg == NULL || msg_len <= 0)
        return -1;
    
    if ((fp = popen(cmd, "r")) == NULL)
        return -2;
    else {
        memset(pRetMsg, 0, msg_len);
        fgets(pRetMsg, msg_len, fp);
    }

    if ((ret = pclose(fp)) == -1)
        return -3;

    pRetMsg[strlen(pRetMsg)-1] = '\0';

    return 0;
}


/* @description    : phy read and write instance
*
* @param - loc     : loc_st pointer
* @param - cmd     : read or write
* @return          : read and write result
*/
#ifdef SYSTEM_SMI
static int _phy_wr_inst(struct loc_st *loc, int cmd)
{
    int sd = -1, err;
    struct ifreq ifr;
    struct mii_ioctl_data *mii = (struct mii_ioctl_data*)(&ifr.ifr_data);

    
    strncpy(ifr.ifr_name, loc->ifname, IFNAMSIZ - 1);

    sd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sd < 0)
        return sd;
    printf("sd =%d\n", sd);
    
    /* get phy address in smi bus */
    err = ioctl(sd, SIOCGMIIPHY, &ifr);
    if (err) {
        //err = -errno;
        printf("get phy errON: %d, errMsg: %s\n",errno,strerror(errno));
        printf("loc->reg = %x, loc->phy_id = %x, loc->ifanme = %s\n",
                loc->reg, loc->phy_id, loc->ifname);
        goto ret_err;
    }
    printf("mii->phy_id = %d\n", mii->phy_id);
    //mii->phy_id = 16;//loc->phy_id;
    mii->reg_num = loc->reg;
    if (cmd == SIOCGMIIREG)
        mii->val_out = 0;
    else if (cmd == SIOCSMIIREG)
        mii->val_in = loc->val;

    err = ioctl(sd, cmd, &ifr); 
    if (err) {
        //err = -errno;
        printf("wr data errON: %d, errMsg: %s\n",errno,strerror(errno));
        goto ret_err;
    }
    if (cmd == SIOCGMIIREG) {
        loc->val = mii->val_out;
        printf("loc-val = %d \n",loc->val);
    }

    if (sd)
        close(sd);
    return 0;

ret_err:
    if (sd)
        close(sd);
    
    return err;
}
#else   
static int _phy_wr_inst(struct loc_st *loc, int cmd)
{
    char *wr_cmd = NULL;
    char ret_msg[200] = {0};
    char sub_msg[10] = {0};
    unsigned short val;
    FILE *fp;
    int ret = 0;

    wr_cmd = malloc(50*sizeof(char));
    if (wr_cmd == NULL)
        return -1;

    if (cmd == SIOCSMIIREG) {//W
        if (loc->op)
            sprintf(wr_cmd, "%s WRITE 0x%x 0x%x 0x%2x", platform_tool,  loc->phy_id, loc->op, loc->val);
        else
            sprintf(wr_cmd, "%s WRITE 0x%x 0x%x 0x%2x", platform_tool,  loc->phy_id, loc->op, loc->reg);
        
    } else if (cmd == SIOCGMIIREG) {//R
        if (loc->op == 0)
            sprintf(wr_cmd, "%s WRITE 0x%x 0x%x 0x%2x",platform_tool, loc->phy_id, loc->op, loc->reg);
        else
            sprintf(wr_cmd, "%s READ 0x%x 0x%x",platform_tool, loc->phy_id, loc->op);
    } else {
        ret = -1;
        goto system_err;
    }

    ret = _system_(wr_cmd, ret_msg, sizeof(ret_msg));
    if (ret < 0) {
        printf("_system_ commamd execution error\n");
        goto system_err;
    }

    //printf("ret_msg : %s",ret_msg);
    if (cmd == SIOCGMIIREG && loc->op == 1) {//R
        //substr(sub_msg, ret_msg, 9, 13);
        sscanf(ret_msg, "%*[^x]x%s", sub_msg);
        printf("Read str :%s\n", sub_msg);
        sscanf(sub_msg, "%4x", &val);
        printf("Read value :0x%2x\n", val);
        loc->val = val;
    }

system_err:
    free(wr_cmd);
    return ret;
}
#endif
/* @description    : read phy register
*
* @param - loc     : loc_st pointer
* @return          : read result
*/
static int phy_read(struct loc_st *loc)
{
    int ret;

    loc->op = 0x00;
    ret = _phy_wr_inst(loc, SIOCGMIIREG);
    if (ret) {
        return -1;
    }
    loc->op = 0x01;
    ret = _phy_wr_inst(loc, SIOCGMIIREG);
    if (ret)
        return -1;

    return 0;
}
/* @description    : write phy register
*
* @param - loc     : loc_st pointer
* @return          : write result
*/
static int phy_write(struct loc_st *loc)
{
    int ret;

    loc->op = 1;
    ret = _phy_wr_inst(loc, SIOCSMIIREG); 
    if (ret) {
        return -1;
    }
    loc->op = 0;
    ret = _phy_wr_inst(loc, SIOCSMIIREG); 
    if (ret)
        return -1;

    return 0;
}


/* @description     : read and write switch 88e61193
*
* @param - p_loc    : struct loc_st pointer
* @param - inst     : related instructions
* @return           : write results and read data
*/
static int sw_88e6193_wr(struct loc_st *p_loc, uint8_t instr)
{
    int ret = -1;

    if (p_loc->port <= 8)
        p_loc->phy_id = 0x02;
    else if (8 < p_loc->port && p_loc->port <= 16) {
        p_loc->phy_id = 0x06;
        p_loc->port %= 8;    
    }

    printf("p_loc->phy_id 0x%x\n",p_loc->phy_id);
    if (p_loc->w_r == 0) {//read
        ret = phy_read(p_loc);
        // if (ret == 0) {
        //     switch (instr) {
        //         case INSTR_LINK_STA:
        //             ret = PORT_LINK_STA(p_loc->val);
        //         break;
        //         case INSTR_DUP_MODE:
        //             ret = PORT_DUP_MODE(p_loc->val);
        //         break;
        //         case INSTR_SPD_MODE:
        //             ret = PORT_SPD_MODE(p_loc->val);
        //         break;
        //         case INSTR_DF_VID:
        //             ret = DF_VLAN_ID_R(p_loc->val);
        //         break;
        //         case INSTR_SWT_ID:
        //             ret = PORT_NUM_ID(p_loc->val);
        //         default :
        //             return -1;
        //     }
        // } 
    } else { //write
        switch (instr) {
            case INSTR_DF_VID:
                p_loc->val = DF_VLAN_ID_W(p_loc->val) | FR_DF_VLAN_ID(1);
            break;
        }

        if (0 != phy_write(p_loc)) {
            return -1;
        }
    }
    return ret;
}
/* @description     : Allocate memory for struct loc_st
*
* @param - p_ifname : network interface name
* @return           : write results and read data
*/
static struct loc_st * sw_88e6193_open(char *p_ifname)
{
    if (p_loc_st == NULL) {
        p_loc_st = (struct loc_st*)malloc(sizeof(struct loc_st));
        if (p_loc_st == NULL){
            printf("malloc failed\n");
            return NULL;
        }
    }

    memset((void *)p_loc_st, 0, sizeof(struct loc_st));

    if (p_ifname != NULL) {
        strncpy(p_loc_st->ifname, p_ifname, IFNAMSIZ - 1);
    }

    return p_loc_st;
}
/* @description     : free loc_st struct pointer
*
* @param - p        : void pointer
* @return           : NULL
*/
static void sw_88e6193_close(void *p)
{

    if (p != NULL)
        free(p);

}

/* @description     : Get the link status of the network port
*
* @param - p_sw     : struct sw6193_st pointer
* @return           : link status
*/
int get_port_link_sta(void *p_sw) 
{
    int ret = -1;
    int val = 0;
    struct loc_st *tp_loc = NULL;
    struct sw_6193x_st *tp_sw = (struct sw_6193x_st*)p_sw;
    
    tp_loc = sw_88e6193_open(tp_sw->ifname);
    if (tp_loc == NULL)
        return ret;
    
    tp_loc->port = tp_sw->sw_port;
    tp_loc->w_r = SWITCH_READ_REG;
    tp_loc->reg = ETH_READ_PHYREG(tp_loc->port % 8, PORT_STATUS_OFF);
    printf("reg offset: 0x%2x\n",tp_loc->reg);
    
    ret = sw_88e6193_wr(tp_loc, INSTR_LINK_STA);
    if (ret < 0)
        return -1;

    //val = (int)tp_loc->val;   
    val = PORT_LINK_STA(tp_loc->val);
    sw_88e6193_close(tp_loc);

    return val;
}

/* @description     : Get the speed mode of the network port
*
* @param - p_sw     : struct sw6193_st pointer
* @return           : speed mode
*/
int get_port_speed_mode(void *p_sw)
{
    int ret = -1;
    int val = 0;
    struct loc_st *tp_loc = NULL;
    struct sw_6193x_st *tp_sw = (struct sw_6193x_st*)p_sw;
    
    tp_loc = sw_88e6193_open(tp_sw->ifname);
    if (tp_loc == NULL)
        return ret;
    
    tp_loc->port = tp_sw->sw_port;
    tp_loc->w_r = SWITCH_READ_REG;
    tp_loc->reg = ETH_READ_PHYREG(tp_loc->port % 8, PORT_STATUS_OFF);
    printf("reg offset: 0x%2x\n",tp_loc->reg);
    
    ret = sw_88e6193_wr(tp_loc, INSTR_SPD_MODE);
    if (ret < 0)
        return -1;

    //val = (int)tp_loc->val;   
    val = PORT_SPD_MODE(tp_loc->val);
    sw_88e6193_close(tp_loc);

    return val;
}

/* @description     : Get the duplex mode of the network port
*
* @param - p_sw     : struct sw6193_st pointer
* @return           : duplex mode
*/
int get_port_duplex_mode(void *p_sw)
{
    int ret = -1;
    int val = 0;
    struct loc_st *tp_loc = NULL;
    struct sw_6193x_st *tp_sw = (struct sw_6193x_st*)p_sw;
    
    tp_loc = sw_88e6193_open(tp_sw->ifname);
    if (tp_loc == NULL)
        return ret;
    
    tp_loc->port = tp_sw->sw_port;
    tp_loc->w_r = SWITCH_READ_REG;
    tp_loc->reg = ETH_READ_PHYREG(tp_loc->port % 8, PORT_STATUS_OFF);
    printf("reg offset: 0x%2x\n",tp_loc->reg);
    
    ret = sw_88e6193_wr(tp_loc, INSTR_DUP_MODE);
    if (ret < 0)
        return -1;

    //val = (int)tp_loc->val;
    val = PORT_DUP_MODE(tp_loc->val); 
    sw_88e6193_close(tp_loc);

    return val;
}
/* @description     : read and write switch 88e61193
*
* @param - sw_index : which switch
* @param -          : variable parameter (para2 : instruction, para3 : wr<1:r, 0:w>, para4 : data to write)
* @return           : write results and read data
*/
int set_port_vlan_tag(void *p_sw)
{
    int ret = -1;
    int val = 0;
    struct loc_st *tp_loc = NULL;
    struct sw_6193x_st *tp_sw = (struct sw_6193x_st*)p_sw;
    
    tp_loc = sw_88e6193_open(tp_sw->ifname);
    if (tp_loc == NULL)
        return ret;
    
    tp_loc->port = tp_sw->sw_port;
    tp_loc->w_r = SWITCH_WRIT_REG;
    tp_loc->val = tp_sw->vlan_tag;
    tp_loc->reg = ETH_WRITE_PHYREG(tp_loc->port % 8, DF_PVLAN_ID_OFF);
    
    ret = sw_88e6193_wr(tp_loc, INSTR_DF_VID);
    if (ret < 0)
        return -1;

    //val = (int)tp_loc->val;
    
    sw_88e6193_close(tp_loc);

    return ret;
}
/* @description     : read and write switch 88e61193
*
* @param - sw_index : which switch
* @param -          : variable parameter (para2 : instruction, para3 : wr<1:r, 0:w>, para4 : data to write)
* @return           : write results and read data
*/
int get_switch_id(void *p_sw)
{
    int ret = -1;
    int val = 0;
    struct loc_st *tp_loc = NULL;
    struct sw_6193x_st *tp_sw = (struct sw_6193x_st*)p_sw;
    

    printf("get_switch_id\n");
    tp_loc = sw_88e6193_open(tp_sw->ifname);
    if (tp_loc == NULL){
        return ret;
    }
    tp_loc->port = tp_sw->sw_port;
    tp_loc->w_r = SWITCH_READ_REG;
    tp_loc->reg = ETH_READ_PHYREG(tp_loc->port % 8, SWITCH_ID_OFF);
    
    ret = sw_88e6193_wr(tp_loc, INSTR_SWT_ID);
    if (ret < 0)
        return -1;
    
    val = (int)tp_loc->val;
    sw_88e6193_close(tp_loc);

    return val;

}
/* @description     : read and write switch 88e61193
*
* @param - sw_index : which switch
* @param -          : variable parameter (para2 : instruction, para3 : wr<1:r, 0:w>, para4 : data to write)
* @return           : write results and read data
*/
int register_func(callback_t f, void *p)
{
    int ret = -1;

    ret = f(p);

    return ret;
}

int main(int argc, char **argv)
{
    int rt_val;
    int port; 

    struct sw_6193x_st *tp_sw = NULL;


    tp_sw = (struct sw_6193x_st*)malloc(sizeof(struct sw_6193x_st));
    memset((void*)tp_sw, 0, sizeof(struct sw_6193x_st));

    port =strtoul(argv[1], 0, 10);
    tp_sw->sw_port = port;
    rt_val = register_func(get_port_link_sta, (void*)tp_sw);

    printf("get_port%d_link_sta = %x\n", port, rt_val);
    free(tp_sw);
    return 0;

}