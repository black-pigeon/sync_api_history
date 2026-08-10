/*
 * spi_rw.c
 *
 *  Created on: 2024年11月5日
 *      Author: jcc
 */
#include "spi_rw.h"
#include "fcntl.h"
#include "stdio.h"
#include "sys/ioctl.h"
#include <errno.h>
#include <sys/mman.h>

static uint32_t mode;
static uint32_t lsb;
static uint32_t speed = 10000000;
static uint8_t bits = 8;
static uint16_t delay;
static int fd_spi = -1;

static int fd_axi = -1;
static volatile uint32_t *map_base;

#define GC080X_AXI_MAP_SIZE 0x10000u

#define AD_READ		(0 << 15)
#define AD_WRITE		(1 << 15)
#define AD_CNT(x)	((((x) - 1) & 0x7) << 12)
#define AD_ADDR(x)	((x) & 0xFFF)

int fpga_read_reg(uint32_t reg)
{
    if (map_base == NULL || reg >= GC080X_AXI_MAP_SIZE) {
        return -ENODEV;
    }
    return (int)*(map_base + reg / 4u);
}

int fpga_write_reg(uint32_t reg,uint32_t val)
{
    if (map_base == NULL || reg >= GC080X_AXI_MAP_SIZE) {
        return -ENODEV;
    }
    *(map_base + reg / 4u) = val;
    return 0;
}

int gc080x_spi_init(){
    int ret;
    uint32_t request;

    gc080x_spi_exit();
    fd_spi = open(SPI_NAME,O_RDWR);
    if(fd_spi < 0)
    {
        return -errno;
    }
    mode = SPI_MODE_1;
    request = mode;
    ret = ioctl(fd_spi,SPI_IOC_WR_MODE,&mode);
    if(ret == -1) {
        fprintf(stderr,"cannot set spi mode\n");
        goto fail;
    }

    ret = ioctl(fd_spi, SPI_IOC_RD_MODE, &mode);
    if (ret == -1) {
        fprintf(stderr,"cannot get spi mode\n");
        goto fail;
    }

    if (request != mode){
        printf("WARNING device does not support requested mode 0x%x\n",
               request);
        ret = -EIO;
        goto fail;
    }

    ret = ioctl(fd_spi,SPI_IOC_WR_LSB_FIRST, &lsb);
    if (ret == -1) {
        fprintf(stderr,"cannot set SPI bit order\n");
        goto fail;
    }
//    ioctl(fd_spi,SPI_IOC_RD_LSB_FIRST, &lsb);


    ret = ioctl(fd_spi, SPI_IOC_WR_BITS_PER_WORD, &bits);
    if (ret == -1){
        printf("can't set bits per word");
        goto fail;
    }


    ret = ioctl(fd_spi, SPI_IOC_WR_MAX_SPEED_HZ, &speed);
    if (ret == -1){
        printf("can't set max speed hz");
        goto fail;
    }

    ret = ioctl(fd_spi, SPI_IOC_RD_MAX_SPEED_HZ, &speed);
    if (ret == -1){
        printf("can't get max speed hz");
        goto fail;
    }

    fd_axi = open("/dev/mem",O_RDWR | O_SYNC);
    if(fd_axi < 0) {
        ret = -1;
        goto fail;
    }
    map_base = mmap(NULL, GC080X_AXI_MAP_SIZE, PROT_READ | PROT_WRITE,
                    MAP_SHARED, fd_axi, AXI_GC080X_CTRL_BASE);
    if (map_base == MAP_FAILED) {
        map_base = NULL;
        ret = -1;
        goto fail;
    }
    printf("init spi and axi\n");

    return 0;

fail:
    ret = (ret == -1 && errno != 0) ? -errno : ret;
    gc080x_spi_exit();
    return ret != 0 ? ret : -EIO;
}

void gc080x_spi_exit()
{
    if (map_base != NULL) {
        munmap((void *)map_base, GC080X_AXI_MAP_SIZE);
        map_base = NULL;
    }
    if (fd_axi >= 0) {
        close(fd_axi);
        fd_axi = -1;
    }
    if (fd_spi >= 0) {
        close(fd_spi);
        fd_spi = -1;
    }
}

int spi_read_reg(uint32_t reg){
    uint8_t rx[] = {0x00,0x00,0x00};
    uint8_t tx[] = {0x00,0x00,0x00};

    uint16_t cmd;
    cmd = AD_READ | AD_CNT(1) | AD_ADDR(reg);
    tx[0] = cmd >> 8;
    tx[1] = cmd & 0xff;
    tx[2] = 0x0;
    int ret;
    if (fd_spi < 0) {
        return -ENODEV;
    }
    struct spi_ioc_transfer tr = {
            .tx_buf = (unsigned long)tx,
            .rx_buf = (unsigned long)rx,
            .len = 3,
            .delay_usecs = delay,
            .bits_per_word = bits,
    };
    ret = ioctl(fd_spi, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 1)
    {
        printf("can't read spi message\n");
        return -1;
    }
    return rx[2];
}

int spi_write_reg(uint32_t reg,uint32_t val)
{
    uint8_t rx[] = {0x00,0x00,0x00};
    uint8_t tx[] = {0x00,0x00,0x00};

    uint16_t cmd;
    if (fd_spi < 0) {
        return -ENODEV;
    }
    cmd = AD_WRITE | AD_CNT(1) | AD_ADDR(reg);
    tx[0] = cmd >> 8;
    tx[1] = cmd & 0xff;
    tx[2] = val;
    int ret;
    struct spi_ioc_transfer tr = {
            .tx_buf = (unsigned long)tx,
            .rx_buf = (unsigned long)rx,
            .len = 3,
            .delay_usecs = delay,
            .bits_per_word = bits,
    };
    ret = ioctl(fd_spi, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 1)
    {
        return -1;
    }
    return 0;
}



//#include "xparameters.h"
////#include "no_os_spi.h"
////#include "no_os_axi_io.h"
//#include "xilinx_spi.h"
//#include "spi_rw.h"
//
//#define SPI_DEVICE_ID			XPAR_PS7_SPI_0_DEVICE_ID
//#define SPI_CS                  0
//
//#define AD_READ		(0 << 15)
//#define AD_WRITE		(1 << 15)
//#define AD_CNT(x)	((((x) - 1) & 0x7) << 12)
//#define AD_ADDR(x)	((x) & 0xFFF)
//
//struct xil_spi_init_param xil_spi_param = {
//	.type = SPI_PS,
//	.flags = 0
//};
//
//
//
//
//int gc080x_spi_init(){
//	struct no_os_spi_init_param spi_param;
//	spi_param.device_id = SPI_DEVICE_ID;
//	spi_param.mode = NO_OS_SPI_MODE_1;
//	spi_param.chip_select = SPI_CS;
//	spi_param.max_speed_hz = 10000000;
//	spi_param.bit_order= NO_OS_SPI_BIT_ORDER_MSB_FIRST;
//	spi_param.extra = &xil_spi_param;
//	spi_param.platform_ops = &xil_spi_ops;
//	no_os_spi_init(&spi, &spi_param);
////	no_os_axi_io_write(AXI_REGISTER_CTRL_BASE, 0, 0);
//}
//
//
//int fpga_read_reg(uint32_t reg){
//	uint32_t data;
//	no_os_axi_io_read(AXI_REGISTER_CTRL_BASE, reg, &data);
//	return data;
//}
//int fpga_write_reg(uint32_t reg, uint32_t val){
//	no_os_axi_io_write(AXI_REGISTER_CTRL_BASE, reg, val);
//	return 0;
//}
//int spi_read_reg(uint32_t reg){
//	int32_t ret = 0;
//	uint16_t cmd;
//	uint8_t *rbuffer;
//
//	cmd = AD_READ | AD_CNT(1) | AD_ADDR(reg);
//	rbuffer = malloc(3);
//	if(!rbuffer)
//		return -1;
//	rbuffer[0] = cmd >> 8;
//	rbuffer[1] = cmd & 0xFF;
//	rbuffer[2] = 0;
//	ret = no_os_spi_write_and_read(spi, &rbuffer[0], 3);
//
//
//
//	free(rbuffer);
//
//	return rbuffer[2];
//}
//int spi_write_reg(uint32_t reg, uint32_t val){
//
//	uint8_t buf[3];
//	int32_t ret;
//	uint16_t cmd;
//
//	cmd = AD_WRITE | AD_CNT(1) | AD_ADDR(reg);
//	buf[0] = cmd >> 8;
//	buf[1] = cmd & 0xFF;
//	buf[2] = val;
//
//	ret = no_os_spi_write_and_read(spi, buf, 3);
//	if (ret < 0) {
//		return ret;
//	}
//
//}

