#ifndef __SMI_H
#define __SMI_H

#include <stdint.h>

/* Offset 0x00: SMI Command Register */
#define MV88E6XXX_SMI_CMD			0x00
#define MV88E6XXX_SMI_CMD_BUSY			0x8000
#define MV88E6XXX_SMI_CMD_MODE_MASK		0x1000
#define MV88E6XXX_SMI_CMD_MODE_45		0x0000
#define MV88E6XXX_SMI_CMD_MODE_22		0x1000
#define MV88E6XXX_SMI_CMD_OP_MASK		0x0c00
#define MV88E6XXX_SMI_CMD_OP_22_WRITE		0x0400
#define MV88E6XXX_SMI_CMD_OP_22_READ		0x0800
#define MV88E6XXX_SMI_CMD_OP_45_WRITE_ADDR	0x0000
#define MV88E6XXX_SMI_CMD_OP_45_WRITE_DATA	0x0400
#define MV88E6XXX_SMI_CMD_OP_45_READ_DATA	0x0800
#define MV88E6XXX_SMI_CMD_OP_45_READ_DATA_INC	0x0c00
#define MV88E6XXX_SMI_CMD_DEV_ADDR_MASK		0x003e
#define MV88E6XXX_SMI_CMD_REG_ADDR_MASK		0x001f

/* Offset 0x01: SMI Data Register */
#define MV88E6XXX_SMI_DATA			0x01

#define MV88E6XXX_SMI_PHY_CMD      0x18
#define MV88E6XXX_SMI_PHY_CMD_BUSY			0x8000
#define MV88E6XXX_SMI_PHY_CMD_FUNC_INTER    0x0000
#define MV88E6XXX_SMI_PHY_CMD_FUNC_EXTER    0x2000
#define MV88E6XXX_SMI_PHY_CMD_MODE_45		0x0000
#define MV88E6XXX_SMI_PHY_CMD_MODE_22		0x1000
#define MV88E6XXX_SMI_PHY_CMD_OP_22_WRITE		0x0400
#define MV88E6XXX_SMI_PHY_CMD_OP_22_READ		0x0800
#define MV88E6XXX_SMI_PHY_CMD_OP_45_WRITE_ADDR	0x0000
#define MV88E6XXX_SMI_PHY_CMD_OP_45_WRITE_DATA	0x0400
#define MV88E6XXX_SMI_PHY_CMD_OP_45_READ_DATA	0x0800
#define MV88E6XXX_SMI_PHY_CMD_OP_45_READ_DATA_INC	0x0c00


#define MV88E6XXX_SMI_PHY_DATA     0x19



#define MDC   (gpio_reg_c2 + 0x0b90)
#define MDIO  (gpio_reg_c2 + 0x0b80)
#define RESET (gpio_reg_c2 + 0x0950)
#define INT   (gpio_reg_c2 + 0x0960)


#define SMI_DIR_MASK 0x00001f00
#define SMI_DIR_OUT  0x00000200
#define SMI_DIR_IN   0x00000100
#define SMI_OUT_HIGH 0x00000001

enum op_code {
	RESETn = 0,
	WRITE,
	READ,
	INITn
};


struct frame_t{
	uint32_t preamble;
	uint8_t start;
	uint8_t op_code;
	uint8_t p_addr;
	uint8_t r_addr;
	uint8_t turn_around;
	uint16_t data;
}  frame;


struct mv88e6xxx_chip {

	struct mv88e6xxx_bus_ops *smi_ops;
	pthread_mutex_t reg_lock;
	int sw_addr;

};

struct mv88e6xxx_bus_ops {
	int (*read)(int , int , int , uint16_t *);
	int (*write)(int , int , int , uint16_t );
	int (*phy_read)(int , int, int, uint16_t *);
	int (*phy_write)(int, int, int, uint16_t);
	int (*serdes_read)(int , int, int, int, uint16_t *);
	int (*serdes_write)(int, int, int, int, uint16_t);
	int (*indir_read)(int , int , int , uint16_t *);
	int (*indir_write)(int , int , int , uint16_t );
	int (*indir_c45read)(int , int , int , int , uint16_t , uint16_t *);
	int (*indir_c45write)(int , int , int , int , uint16_t , uint16_t );

};


int mv_multi_chip_read(int phy_addr, int reg_addr, int reg_num, uint16_t *val);
int mv_multi_chip_write(int phy_addr, int reg_addr, int reg_num, uint16_t val);
void mv_multi_chip_init(struct mv88e6xxx_chip *chip, int sw_addr);
void mv_multi_chip_destroy(void);
#endif 
