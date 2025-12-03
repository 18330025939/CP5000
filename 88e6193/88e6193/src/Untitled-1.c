#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/io.h>
#include <stdint.h>



/*PCI configuration space definition */
#define PCI_INDEX_PORT 0xCF8
#define PCI_DATA_PORT  0xCFC
#define PCIADDR        0x80000000

/* PMIO for AMD */
#define PMIO_INDEX_PORT   0xCD6
#define PMIO_DATA_PORT    0xCD7
#define SmBus0En          0x2c



int main(void)
{	
    unsigned long addr, data_tmp,amd_base=0; //V1.2.6 +amd_base init value

    addr= (PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8 | 0x08);
    fprintf(stdout, "2222\n");
    outportl(PCI_INDEX_PORT, addr);
    fprintf(stdout, "3333\n");
    data_tmp=inportl(PCI_DATA_PORT);
    if((data_tmp!=0xffffffff)&&( (data_tmp>>16)==(0x0c05)))
    {
        //+V1.2.6 Enable SMbus Memory and IO Space 
        addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x04;
        outportl(PCI_INDEX_PORT, addr);
        data_tmp=inportl(PCI_DATA_PORT);
        outportl(PCI_DATA_PORT, data_tmp | 0x03);
        //try to get smbus base address
        addr=(PCIADDR) | ((0x1F <<3)<<8) | (0x04<<8)|0x20;
        outportl(PCI_INDEX_PORT, addr);
        data_tmp=inportl(PCI_DATA_PORT);
        return (data_tmp&0x0000fffe);
    }

    return 0;
}