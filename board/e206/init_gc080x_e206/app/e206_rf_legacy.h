#ifndef E206_RF_LEGACY_H_
#define E206_RF_LEGACY_H_

#include "legacy_rf_adapter.h"

#include <stdint.h>

/*
 * Compatibility facade consumed by the current E206 business server.
 * The nested phy/config fields only mirror runtime values needed by that
 * server. All actual RF operations remain in legacy_rf_adapter_t.
 */
typedef struct legacy_full_phy_basic_config {
    uint64_t rx_flo_hz;
    uint64_t tx_flo_hz;
} legacy_full_phy_basic_config_t;

typedef struct legacy_full_phy_config {
    legacy_full_phy_basic_config_t cfg_basic;
} legacy_full_phy_config_t;

typedef struct legacy_full_phy_view {
    legacy_full_phy_config_t config;
} legacy_full_phy_view_t;

typedef struct e206_rf_adapter {
    legacy_rf_adapter_t legacy;
    legacy_full_phy_view_t phy;
    uint32_t sample_rate;
    uint8_t rx_gain_index[2];
    uint8_t tx_atten_user[2];
} e206_rf_adapter_t;

int e206_rf_init(e206_rf_adapter_t *adapter);
void e206_rf_deinit(e206_rf_adapter_t *adapter);
int e206_rf_set_rx_lo(e206_rf_adapter_t *adapter, uint64_t freq_hz);
int e206_rf_set_tx_lo(e206_rf_adapter_t *adapter, uint64_t freq_hz);
int e206_rf_set_sample_rate(e206_rf_adapter_t *adapter, uint32_t sample_rate_hz);
int e206_rf_set_rx_gain(e206_rf_adapter_t *adapter, TRX_CHN_ENUM chn, uint8_t index);
int e206_rf_set_tx_attenuation(e206_rf_adapter_t *adapter,
                               TRX_CHN_ENUM chn,
                               uint8_t attenuation_db);
int e206_rf_get_rssi(e206_rf_adapter_t *adapter,
                     TRX_CHN_ENUM chn,
                     int16_t *rssi_p125db);
int e206_rf_get_temperature(e206_rf_adapter_t *adapter, int *temperature_c);
int e206_rf_set_tx_tone(e206_rf_adapter_t *adapter,
                        TRX_CHN_ENUM chn,
                        int enable,
                        int tone_div64);
void e206_rf_lvds_if_rst(e206_rf_adapter_t *adapter);

#endif /* E206_RF_LEGACY_H_ */
