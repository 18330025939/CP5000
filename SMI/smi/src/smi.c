/*
BSD 3-Clause License
Copyright (c) 2022, Lanner Inc.
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:
1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.
THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#include <sys/io.h>

#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <time.h>
#include <sys/time.h>

#include "chip.h"
#include "smi.h"

#define VERSION "0.0.3"
#define DEBUG 0
#define DELAY 5
#define INTERVAL 256 /* must be 2,4,8, ... */
#define PRINT_ERROR \
	do { \
		fprintf(stderr, "Error at line %d, file %s (%d) [%s]\n", \
		__LINE__, __FILE__, errno, strerror(errno)); exit(1); \
	} while(0)



static void * gpio_reg_c2;
static void * gpio_reg_c5;
static uint32_t tMDC = 0, tMDIO = 0;
static int    fd = -1;
static int init_flag = 0;
static uint64_t g_cpu_freq = 0;

#ifndef SLEEP_TSC
#define SLEEP_TSC 
#endif
#ifndef SLEEP_TSC
#if 0
void _sleep(void)
{
	unsigned long long usec = 0;
	struct timeval ustime_bef, ustime_cur;

	gettimeofday(&ustime_bef, NULL);
	do {
		gettimeofday(&ustime_cur, NULL);
		usec = (ustime_cur.tv_sec - ustime_bef.tv_sec) * 1000000 + (ustime_cur.tv_usec - ustime_bef.tv_usec);
		
	} while(usec <= 2);
       
}
#endif
void _sleep(uint16_t num)
{
	unsigned long nsec = 0;
	struct timespec remaining , request;
	clock_gettime(CLOCK_MONOTONIC, &remaining);
	do{
        	clock_gettime(CLOCK_MONOTONIC, &request);
        	if (request.tv_sec == remaining.tv_sec)
			nsec = request.tv_nsec - remaining.tv_nsec;
        	else
			nsec = (request.tv_sec - remaining.tv_sec) * 1000000000 + request.tv_nsec - remaining.tv_nsec;
	} while (nsec <= num);
}

#else

static uint64_t get_cpu_freq(void)
{
    uint64_t temp_freq = 0;
    FILE *fp=popen("lscpu | grep \"CPU MHz\" | awk  {'print $3'}","r");
    if(fp == NULL)
        return 0;
 
    char cpu_mhz_str[200] = { 0 };
    fgets(cpu_mhz_str,80,fp);
    fclose(fp);
    
    temp_freq = atof(cpu_mhz_str);
    return temp_freq * 1000 * 1000;
}

unsigned long long get_tsc(void)
{
    unsigned long long reth, retl;

    __asm__ __volatile__(
        "rdtsc" :
        "=d" (reth),
        "=a" (retl)
    );

    return ((reth << 32) | (retl));
}

inline uint64_t cycles_2_ns(uint64_t cycles, uint64_t hz)
{
  return (cycles * 1000000000) / hz;
}

void _sleep(uint16_t num)
{
    uint64_t beg_tsc, end_tsc, sum = 0;

    beg_tsc = get_tsc();
    while (sum < num) {   
        end_tsc = (get_tsc() - beg_tsc);
        sum = cycles_2_ns(end_tsc, g_cpu_freq);
    }
  
    return ;
}

#endif


static void mdio_set_bit(unsigned char value)
{
    //*((unsigned int *) MDIO) &= ~SMI_DIR_MASK; // MDIO as a GPIO output
	//*((unsigned int *) MDIO) |=  SMI_DIR_OUT;
    //*((unsigned int *) MDC) &= ~SMI_DIR_MASK; // MDC always as a GPIO output
    //*((unsigned int *) MDC) |=  SMI_DIR_OUT;


	if(value == 0) // One Data Bit
		tMDIO &= ~SMI_OUT_HIGH;//*((volatile unsigned int *) MDIO) &= ~SMI_OUT_HIGH;
	else if(value == 1)
		tMDIO |= SMI_OUT_HIGH;//*((volatile unsigned int *) MDIO) |= SMI_OUT_HIGH;
	*((volatile unsigned int *)MDIO) = tMDIO;
	_sleep(20);
	tMDC |= SMI_OUT_HIGH;
	*((volatile unsigned int *) MDC) = tMDC;//|= SMI_OUT_HIGH; // MDC=High
	_sleep(50);
	tMDC &= ~SMI_OUT_HIGH;
	*((volatile unsigned int *) MDC) = tMDC;//&= ~SMI_OUT_HIGH; // MDC=Low
	_sleep(50);
}

static unsigned char mdio_get_bit(void)
{
	unsigned char bit = 0;

	tMDIO &= ~SMI_DIR_MASK;
	tMDIO |= SMI_DIR_IN;
    	//*((unsigned int *) MDIO) &= ~SMI_DIR_MASK; // MDIO as a GPIO input
    	*((unsigned int *) MDIO) = tMDIO;//|=  SMI_DIR_IN;
    	//*((unsigned int *) MDC) &= ~SMI_DIR_MASK; // MDC always as a GPIO output
    	//*((unsigned int *) MDC) |=  SMI_DIR_OUT;
	
	//_sleep(250);
	tMDC |= SMI_OUT_HIGH;
	*((volatile unsigned int *) MDC) = tMDC;//|= SMI_OUT_HIGH;
	_sleep(20);
	bit = (*((volatile unsigned int *) MDIO) & 0x02) >> 1;
	_sleep(30);
	tMDC &= ~SMI_OUT_HIGH;
	*((volatile unsigned int *) MDC) = tMDC;//&= ~SMI_OUT_HIGH;
	_sleep(50);

    return bit;
}

void mdio_bus_init(void)
{
	tMDIO &= ~SMI_DIR_MASK;
	tMDIO = tMDIO | SMI_DIR_OUT | SMI_OUT_HIGH;
	//*((unsigned int *) MDIO) &= ~SMI_DIR_MASK; // MDIO as a GPIO output and High
	//*((unsigned int *) MDIO) |=  SMI_DIR_OUT;
	*((unsigned int *) MDIO) = tMDIO;//|=  SMI_OUT_HIGH;
	tMDC &= ~SMI_DIR_MASK;
	tMDC |= SMI_DIR_OUT;
	tMDC &= ~SMI_OUT_HIGH;
	//*((unsigned int *) MDC) &= ~SMI_DIR_MASK; // MDC always as a GPIO output and Low
	//*((unsigned int *) MDC) |=  SMI_DIR_OUT;
	*((unsigned int *) MDC) = tMDC;//&= ~SMI_OUT_HIGH;

	return;
}

int  mdio_write(int dev_addr, int reg_addr, uint16_t data)
{
	int  i = 0;

	frame.turn_around = 0x02;
	
	for(i=31; i>=0; i--) mdio_set_bit((frame.preamble & (1 << i)) >> i);
	for(i= 1; i>=0; i--) mdio_set_bit((frame.start & (1 << i)) >> i);
	for(i= 1; i>=0; i--) mdio_set_bit((WRITE & (1 << i)) >> i);
	for(i= 4; i>=0; i--) mdio_set_bit((dev_addr  & (1 << i)) >> i);
	for(i= 4; i>=0; i--) mdio_set_bit((reg_addr & (1 << i)) >> i);
	for(i= 1; i>=0; i--) mdio_set_bit((frame.turn_around & (1 << i)) >> i);
	for(i= 15; i>=0; i--) mdio_set_bit((data & (1 << i)) >> i);

	return 0;

}

int mdio_read(int dev_addr, int reg_addr, uint16_t *data)
{
	int  i = 0;

	frame.data = 0;

	for(i=31; i>=0; i--) mdio_set_bit((frame.preamble & (1 << i)) >> i);
	for(i= 1; i>=0; i--) mdio_set_bit((frame.start & (1 << i)) >> i);
	for(i= 1; i>=0; i--) mdio_set_bit((READ & (1 << i)) >> i);
	for(i= 4; i>=0; i--) mdio_set_bit((dev_addr & (1 << i)) >> i);
	for(i= 4; i>=0; i--) mdio_set_bit((reg_addr & (1 << i)) >> i);

	for(i= 1; i>=0; i--) {

		frame.turn_around = mdio_get_bit();
		if(frame.turn_around == 0) break;
	}
	for(i= 15; i>=0; i--) frame.data |= (mdio_get_bit() << i); 
	*data = frame.data; 
	return 0;
}

static int mv_multi_chip_port_read(int switch_addr, int phy_addr, int reg_off, uint16_t *val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_CMD, MV88E6XXX_SMI_CMD_BUSY | MV88E6XXX_SMI_CMD_MODE_22 | MV88E6XXX_SMI_CMD_OP_22_READ | (phy_addr << 5) | reg_off);
	mdio_bus_init();
	mdio_read(switch_addr, MV88E6XXX_SMI_DATA, val);
	return 0;
}

static int mv_multi_chip_port_write(int switch_addr, int phy_addr, int reg_off, uint16_t val)
{	

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_DATA, val);
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_CMD, MV88E6XXX_SMI_CMD_BUSY | MV88E6XXX_SMI_CMD_MODE_22 | MV88E6XXX_SMI_CMD_OP_22_WRITE | (phy_addr << 5) | reg_off);
	return 0;
}

static int mv_multi_chip_phy_read(int switch_addr, int phy_addr, int reg_off, uint16_t *val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_CMD_BUSY | 
	 			MV88E6XXX_SMI_CMD_MODE_22 | MV88E6XXX_SMI_CMD_OP_22_READ | (phy_addr << 5) | reg_off);
	mdio_bus_init();
	mdio_read(switch_addr, MV88E6XXX_SMI_PHY_DATA, val);

	return 0;
}

static int mv_multi_chip_phy_write(int switch_addr, int phy_addr, int reg_off, uint16_t val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, val);

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_CMD_BUSY | 
				MV88E6XXX_SMI_CMD_MODE_22 | MV88E6XXX_SMI_CMD_OP_22_WRITE | (phy_addr << 5) | reg_off);

	return 0;
}

static int mv_multi_chip_serdes_read(int switch_addr, int dev_addr, int serdes_addr, int reg_off, uint16_t *data_val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, reg_off);

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_CMD_BUSY | 
						 MV88E6XXX_SMI_CMD_MODE_45 | MV88E6XXX_SMI_CMD_OP_45_WRITE_ADDR	| (dev_addr<< 5) | serdes_addr);
	
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_CMD_BUSY | 
						 MV88E6XXX_SMI_CMD_MODE_45 | MV88E6XXX_SMI_CMD_OP_45_READ_DATA_INC | (dev_addr<< 5) | serdes_addr);
	mdio_bus_init();
	mdio_read(switch_addr, MV88E6XXX_SMI_PHY_DATA, data_val);

	return 0;
}

static int mv_multi_chip_serdes_write(int switch_addr, int dev_addr, int serdes_addr, int reg_off, uint16_t data_val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, reg_off);
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_CMD_BUSY |
						 MV88E6XXX_SMI_CMD_MODE_45 | MV88E6XXX_SMI_CMD_OP_45_WRITE_ADDR	| (dev_addr<< 5) | serdes_addr);

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, data_val);
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_CMD_BUSY | 
						 MV88E6XXX_SMI_CMD_MODE_45 | MV88E6XXX_SMI_CMD_OP_45_WRITE_DATA	| (dev_addr << 5) | serdes_addr);
						 
	return 0;
}

static int mv_multi_chip_indirect_extwrite(int switch_addr, int phy_addr, int addr_regoff, int data_regoff, uint16_t addr_val, uint16_t data_val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, addr_val);
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_PHY_CMD_BUSY | MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER | 
						 MV88E6XXX_SMI_PHY_CMD_MODE_22 | MV88E6XXX_SMI_PHY_CMD_OP_22_WRITE	| (phy_addr << 5) | addr_regoff);

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, data_val);
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_PHY_CMD_BUSY | MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER | 
						 MV88E6XXX_SMI_PHY_CMD_MODE_22 | MV88E6XXX_SMI_PHY_CMD_OP_22_WRITE	| (phy_addr << 5) | data_regoff);
						 
	return 0;
}

static int mv_multi_chip_indirect_extread(int switch_addr, int phy_addr, int addr_regoff, int data_regoff, uint16_t addr_val, uint16_t *data_val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, addr_val);

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_PHY_CMD_BUSY | MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER | 
						 MV88E6XXX_SMI_PHY_CMD_MODE_22 | MV88E6XXX_SMI_PHY_CMD_OP_22_WRITE	| (phy_addr << 5) | addr_regoff);
	
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_PHY_CMD_BUSY | MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER | 
						 MV88E6XXX_SMI_PHY_CMD_MODE_22 | MV88E6XXX_SMI_PHY_CMD_OP_22_READ	| (phy_addr << 5) | data_regoff);
	mdio_bus_init();
	mdio_read(switch_addr, MV88E6XXX_SMI_PHY_DATA, data_val);

	return 0;
}

static int mv_multi_chip_indirect_write(int switch_addr, int phy_addr, int reg_off, uint16_t val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_DATA, val);

	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_PHY_CMD_BUSY | MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER | 
						 MV88E6XXX_SMI_PHY_CMD_MODE_22 | MV88E6XXX_SMI_PHY_CMD_OP_22_WRITE	| (phy_addr << 5) | reg_off);

	return 0;
}

static int mv_multi_chip_indirect_read(int switch_addr, int phy_addr, int reg_off, uint16_t *val)
{
	mdio_bus_init();
	mdio_write(switch_addr, MV88E6XXX_SMI_PHY_CMD, MV88E6XXX_SMI_PHY_CMD_BUSY | MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER | 
						 MV88E6XXX_SMI_PHY_CMD_MODE_22 | MV88E6XXX_SMI_PHY_CMD_OP_22_READ	| (phy_addr << 5) | reg_off);

	mdio_bus_init();
	mdio_read(switch_addr, MV88E6XXX_SMI_PHY_DATA, val);

	return 0;
}


struct mv88e6xxx_bus_ops sw_smi_direct_ops = {
	.read = mv_multi_chip_port_read,
	.write = mv_multi_chip_port_write,
	.phy_read = mv_multi_chip_phy_read,
	.phy_write = mv_multi_chip_phy_write,
	.serdes_read = mv_multi_chip_serdes_read,
	.serdes_write = mv_multi_chip_serdes_write,
	.indir_read = mv_multi_chip_indirect_read,
	.indir_write = mv_multi_chip_indirect_write, 
	.indir_extread = mv_multi_chip_indirect_extread,
	.indir_extwrite = mv_multi_chip_indirect_extwrite,
};

void mv_multi_chip_init(struct mv88e6xxx_chip *chip, int sw_addr)
{
	if (init_flag == 0) {
		iopl(3);
		if((fd = open("/dev/mem", O_RDWR | O_SYNC)) == -1) PRINT_ERROR;
		gpio_reg_c2 = mmap(NULL, 4096 , PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0xfdc20000 & ~(4095));
		if(gpio_reg_c2 == (void *) -1) PRINT_ERROR;

		init_flag = 1;
		
		frame.preamble = 0xFFFFFFFF;
		frame.start = 0x01;
		frame.turn_around = 0x02;
	}
	chip->smi_ops = &sw_smi_direct_ops;
	chip->sw_addr = sw_addr;
	//mdio_bus_init();
#ifdef SLEEP_TSC
	g_cpu_freq = get_cpu_freq();
	printf("freq %ld\n", g_cpu_freq);
#endif
}

void mv_multi_chip_destroy(void)
{

	munmap(gpio_reg_c2, 4096);

	close(fd);
	iopl(0);
}

