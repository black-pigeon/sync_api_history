#ifndef E100_RF_ADAPTER_H_
#define E100_RF_ADAPTER_H_

#include "../driver/gc080x_api.h"
#include "../platform/gc080x_linux_platform.h"

#include <stdint.h>

#define E100_LVDS_PROFILE_NUM 22u

typedef struct e100_rf_adapter {
    gc080x_phy_t phy;
    gc080x_linux_ctx_t hw;
    rx_port_e rx_port[2];
    tx_port_e tx_port[2];
    uint8_t rx_gain_index[2];
    uint8_t tx_atten_user[2];
    uint8_t active_bw_group;
    uint32_t sample_rate;
    uint8_t lvds_rx;
    uint8_t lvds_tx;
    uint8_t lvds_cal_valid;
    uint8_t lvds_rx_table[E100_LVDS_PROFILE_NUM];
    uint8_t lvds_tx_table[E100_LVDS_PROFILE_NUM];
    uint8_t lvds_cal_valid_table[E100_LVDS_PROFILE_NUM];
} e100_rf_adapter_t;

int e100_rf_init(e100_rf_adapter_t *adapter);
void e100_rf_deinit(e100_rf_adapter_t *adapter);

int e100_rf_set_rx_lo(e100_rf_adapter_t *adapter, uint64_t freq_hz);
int e100_rf_set_tx_lo(e100_rf_adapter_t *adapter, uint64_t freq_hz);
int e100_rf_set_sample_rate(e100_rf_adapter_t *adapter, uint32_t sample_rate_hz);
int e100_rf_set_rx_gain(e100_rf_adapter_t *adapter, trx_chn_e chn, uint8_t index);
int e100_rf_set_tx_attenuation(e100_rf_adapter_t *adapter, trx_chn_e chn, uint8_t attenuation_db);
int e100_rf_get_rssi(e100_rf_adapter_t *adapter, trx_chn_e chn, int16_t *rssi_p125db);
int e100_rf_lvds_calibrate(e100_rf_adapter_t *adapter);
void e100_rf_lvds_if_rst(e100_rf_adapter_t *adapter);

#endif /* E100_RF_ADAPTER_H_ */
