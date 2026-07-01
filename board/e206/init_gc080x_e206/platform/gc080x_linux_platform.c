#include "./gc080x_linux_platform.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define GC080X_SPI_MODE                      SPI_MODE_1
#define GC080X_SPI_BITS_PER_WORD             8u
#define GC080X_SPI_DEFAULT_SPEED_HZ          10000000u

#define GC080X_SPI_READ_CMD                  (0u << 15)
#define GC080X_SPI_WRITE_CMD                 (1u << 15)
#define GC080X_SPI_CNT(x)                    ((((x) - 1u) & 0x7u) << 12)
#define GC080X_SPI_ADDR(x)                   ((x) & 0x0FFFu)

static int gc080x_linux_spi_configure(gc080x_linux_ctx_t *ctx)
{
    uint8_t mode = GC080X_SPI_MODE;
    uint8_t bits = GC080X_SPI_BITS_PER_WORD;

    if (ioctl(ctx->spi_fd, SPI_IOC_WR_MODE, &mode) < 0) {
        return -errno;
    }
    if (ioctl(ctx->spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) {
        return -errno;
    }
    if (ioctl(ctx->spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &ctx->spi_speed_hz) < 0) {
        return -errno;
    }

    return 0;
}

int gc080x_linux_open(gc080x_linux_ctx_t *ctx, const char *spi_device, uint32_t axi_base_addr)
{
    return gc080x_linux_open_ex(
        ctx,
        spi_device,
        axi_base_addr,
        GC080X_AXI_MAP_SIZE_DEFAULT,
        GC080X_SPI_DEFAULT_SPEED_HZ);
}

int gc080x_linux_open_ex(gc080x_linux_ctx_t *ctx,
                         const char *spi_device,
                         uint32_t axi_base_addr,
                         size_t axi_map_size,
                         uint32_t spi_speed_hz)
{
    int ret;

    if (ctx == NULL || spi_device == NULL || axi_map_size == 0u) {
        return -EINVAL;
    }

    memset(ctx, 0, sizeof(*ctx));
    ctx->spi_fd = -1;
    ctx->mem_fd = -1;
    ctx->axi_base_addr = axi_base_addr;
    ctx->axi_map_size = axi_map_size;
    ctx->spi_speed_hz = spi_speed_hz;

    ctx->spi_fd = open(spi_device, O_RDWR);
    if (ctx->spi_fd < 0) {
        return -errno;
    }

    ret = gc080x_linux_spi_configure(ctx);
    if (ret != 0) {
        gc080x_linux_close(ctx);
        return ret;
    }

    ctx->mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (ctx->mem_fd < 0) {
        ret = -errno;
        gc080x_linux_close(ctx);
        return ret;
    }

    ctx->axi_base = mmap(
        NULL,
        ctx->axi_map_size,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        ctx->mem_fd,
        ctx->axi_base_addr);
    if (ctx->axi_base == MAP_FAILED) {
        ret = -errno;
        ctx->axi_base = NULL;
        gc080x_linux_close(ctx);
        return ret;
    }

    return 0;
}

void gc080x_linux_close(gc080x_linux_ctx_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    if (ctx->axi_base != NULL) {
        munmap((void *)ctx->axi_base, ctx->axi_map_size);
        ctx->axi_base = NULL;
    }

    if (ctx->mem_fd >= 0) {
        close(ctx->mem_fd);
        ctx->mem_fd = -1;
    }

    if (ctx->spi_fd >= 0) {
        close(ctx->spi_fd);
        ctx->spi_fd = -1;
    }
}

int gc080x_linux_spi_write(gc080x_linux_ctx_t *ctx, uint16_t reg_addr, uint8_t value)
{
    uint8_t tx_buf[3];
    uint8_t rx_buf[3] = {0};
    uint16_t cmd;
    struct spi_ioc_transfer transfer;

    if (ctx == NULL || ctx->spi_fd < 0) {
        return -ENODEV;
    }

    cmd = (uint16_t)(GC080X_SPI_WRITE_CMD | GC080X_SPI_CNT(1u) | GC080X_SPI_ADDR(reg_addr));
    tx_buf[0] = (uint8_t)(cmd >> 8);
    tx_buf[1] = (uint8_t)(cmd & 0xFFu);
    tx_buf[2] = value;

    memset(&transfer, 0, sizeof(transfer));
    transfer.tx_buf = (uintptr_t)tx_buf;
    transfer.rx_buf = (uintptr_t)rx_buf;
    transfer.len = sizeof(tx_buf);
    transfer.bits_per_word = GC080X_SPI_BITS_PER_WORD;

    if (ioctl(ctx->spi_fd, SPI_IOC_MESSAGE(1), &transfer) < 1) {
        return -errno;
    }

    return 0;
}

int gc080x_linux_spi_read(gc080x_linux_ctx_t *ctx, uint16_t reg_addr, uint8_t *value)
{
    uint8_t tx_buf[3];
    uint8_t rx_buf[3] = {0};
    uint16_t cmd;
    struct spi_ioc_transfer transfer;

    if (ctx == NULL || value == NULL || ctx->spi_fd < 0) {
        return -ENODEV;
    }

    cmd = (uint16_t)(GC080X_SPI_READ_CMD | GC080X_SPI_CNT(1u) | GC080X_SPI_ADDR(reg_addr));
    tx_buf[0] = (uint8_t)(cmd >> 8);
    tx_buf[1] = (uint8_t)(cmd & 0xFFu);
    tx_buf[2] = 0u;

    memset(&transfer, 0, sizeof(transfer));
    transfer.tx_buf = (uintptr_t)tx_buf;
    transfer.rx_buf = (uintptr_t)rx_buf;
    transfer.len = sizeof(tx_buf);
    transfer.bits_per_word = GC080X_SPI_BITS_PER_WORD;

    if (ioctl(ctx->spi_fd, SPI_IOC_MESSAGE(1), &transfer) < 1) {
        return -errno;
    }

    *value = rx_buf[2];
    return 0;
}

int gc080x_linux_axi_write(gc080x_linux_ctx_t *ctx, uint32_t reg_addr, uint32_t value)
{
    if (ctx == NULL || ctx->axi_base == NULL || reg_addr >= ctx->axi_map_size) {
        return -ENODEV;
    }

    ctx->axi_base[reg_addr / sizeof(uint32_t)] = value;
    return 0;
}

int gc080x_linux_axi_read(gc080x_linux_ctx_t *ctx, uint32_t reg_addr, uint32_t *value)
{
    if (ctx == NULL || value == NULL || ctx->axi_base == NULL || reg_addr >= ctx->axi_map_size) {
        return -ENODEV;
    }

    *value = ctx->axi_base[reg_addr / sizeof(uint32_t)];
    return 0;
}

int gc080x_linux_set_spi_timing_enable(gc080x_linux_ctx_t *ctx, uint32_t enable)
{
    return gc080x_linux_axi_write(ctx, GC080X_AXI_REG_SPI_TIMING_CTRL, enable);
}

int gc080x_linux_set_idelay(gc080x_linux_ctx_t *ctx, uint32_t value)
{
    return gc080x_linux_axi_write(ctx, GC080X_AXI_REG_IDELAY_VALUE, value);
}

int gc080x_linux_set_prbs_check_start(gc080x_linux_ctx_t *ctx, uint32_t start)
{
    return gc080x_linux_axi_write(ctx, GC080X_AXI_REG_PRBS_CHECK_START, start);
}

int gc080x_linux_get_prbs_checker(gc080x_linux_ctx_t *ctx, uint32_t *ch1_status, uint32_t *ch2_status)
{
    int ret;

    if (ctx == NULL || ch1_status == NULL || ch2_status == NULL) {
        return -EINVAL;
    }

    ret = gc080x_linux_axi_read(ctx, GC080X_AXI_REG_CH1_PRBS_CHECKER, ch1_status);
    if (ret != 0) {
        return ret;
    }

    return gc080x_linux_axi_read(ctx, GC080X_AXI_REG_CH2_PRBS_CHECKER, ch2_status);
}

int gc080x_linux_set_tx_data_sel(gc080x_linux_ctx_t *ctx, uint32_t enable)
{
    return gc080x_linux_axi_write(ctx, GC080X_AXI_REG_TX_DATA_SEL, enable);
}

int gc080x_linux_set_tx_reset(gc080x_linux_ctx_t *ctx, uint32_t enable)
{
    return gc080x_linux_axi_write(ctx, GC080X_AXI_REG_TX_RST, enable);
}

int gc080x_linux_mark_init_done(gc080x_linux_ctx_t *ctx, uint32_t value)
{
    return gc080x_linux_axi_write(ctx, GC080X_AXI_REG_INIT_DONE, value);
}
