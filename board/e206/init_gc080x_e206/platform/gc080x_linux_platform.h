#ifndef GC080X_LINUX_PLATFORM_H_
#define GC080X_LINUX_PLATFORM_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GC080X_AXI_MAP_SIZE_DEFAULT         (0x10000u)

#define GC080X_AXI_REG_CAT_RESET_B          (0x00u)
#define GC080X_AXI_REG_SPI_TIMING_CTRL      (0x04u)
#define GC080X_AXI_REG_PRBS_CHECK_START     (0x08u)
#define GC080X_AXI_REG_CH1_PRBS_CHECKER     (0x0Cu)
#define GC080X_AXI_REG_CH2_PRBS_CHECKER     (0x10u)
#define GC080X_AXI_REG_TX_DATA_SEL          (0x14u)
#define GC080X_AXI_REG_IDELAY_VALUE         (0x18u)
#define GC080X_AXI_REG_INIT_DONE            (0x1Cu)
#define GC080X_AXI_REG_TX_RST               (0x20u)

#define GC080X_AXI_REG_WIRE_CTRL            (0x24u)

#define GC080X_WIRE_CTRL_ENABLE_MASK        (1u << 4)
#define GC080X_WIRE_CTRL_TXNRX_MASK         (1u << 5)

typedef struct gc080x_linux_ctx {
    int spi_fd;
    int mem_fd;
    volatile uint32_t *axi_base;
    size_t axi_map_size;
    uint32_t axi_base_addr;
    uint32_t spi_speed_hz;
    uint8_t wire_ctrl_shadow;
} gc080x_linux_ctx_t;

int gc080x_linux_open(gc080x_linux_ctx_t *ctx, const char *spi_device, uint32_t axi_base_addr);
int gc080x_linux_open_ex(gc080x_linux_ctx_t *ctx,
                         const char *spi_device,
                         uint32_t axi_base_addr,
                         size_t axi_map_size,
                         uint32_t spi_speed_hz);
void gc080x_linux_close(gc080x_linux_ctx_t *ctx);

int gc080x_linux_spi_write(gc080x_linux_ctx_t *ctx, uint16_t reg_addr, uint8_t value);
int gc080x_linux_spi_read(gc080x_linux_ctx_t *ctx, uint16_t reg_addr, uint8_t *value);

int gc080x_linux_axi_write(gc080x_linux_ctx_t *ctx, uint32_t reg_addr, uint32_t value);
int gc080x_linux_axi_read(gc080x_linux_ctx_t *ctx, uint32_t reg_addr, uint32_t *value);

int gc080x_linux_set_spi_timing_enable(gc080x_linux_ctx_t *ctx, uint32_t enable);
int gc080x_linux_set_idelay(gc080x_linux_ctx_t *ctx, uint32_t value);
int gc080x_linux_set_prbs_check_start(gc080x_linux_ctx_t *ctx, uint32_t start);
int gc080x_linux_get_prbs_checker(gc080x_linux_ctx_t *ctx, uint32_t *ch1_status, uint32_t *ch2_status);
int gc080x_linux_set_tx_data_sel(gc080x_linux_ctx_t *ctx, uint32_t enable);
int gc080x_linux_set_tx_reset(gc080x_linux_ctx_t *ctx, uint32_t enable);
int gc080x_linux_mark_init_done(gc080x_linux_ctx_t *ctx, uint32_t value);

#ifdef __cplusplus
}
#endif

#endif /* GC080X_LINUX_PLATFORM_H_ */
