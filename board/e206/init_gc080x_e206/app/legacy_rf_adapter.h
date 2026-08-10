#ifndef LEGACY_RF_ADAPTER_H_
#define LEGACY_RF_ADAPTER_H_

#include "legacy_rate_profiles.h"
#include "platform.h"

#include <pthread.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct legacy_rf_adapter {
    rf_chip_phy_t phy;
    chip_config_t config;
    BANDWITH_ENUM bandwidth_loop[LEGACY_RATE_PROFILE_COUNT];
    unsigned long custom_bandwidth_loop[LEGACY_RATE_PROFILE_COUNT];
    pthread_mutex_t mutex;
    uint32_t sample_rate_hz;
    uint8_t initialized;
    uint8_t hw_open;
    /* Calibrate once during GC080X initialization and keep that result for
     * all runtime rate changes.  These values are process-local only. */
    uint8_t lvds_fixed_valid;
    uint8_t lvds_fixed_rx;
    uint8_t lvds_fixed_tx;
} legacy_rf_adapter_t;

/* Passing NULL for config selects the field-proven F1 configuration. */
int legacy_rf_init(legacy_rf_adapter_t *adapter, const chip_config_t *config);
void legacy_rf_deinit(legacy_rf_adapter_t *adapter);

int legacy_rf_set_sample_rate(legacy_rf_adapter_t *adapter, uint32_t sample_rate_hz);
int legacy_rf_set_rx_lo(legacy_rf_adapter_t *adapter, uint64_t freq_hz);
int legacy_rf_set_tx_lo(legacy_rf_adapter_t *adapter, uint64_t freq_hz);
int legacy_rf_set_rx_gain(legacy_rf_adapter_t *adapter, uint8_t gain_index);
int legacy_rf_set_tx_attenuation(legacy_rf_adapter_t *adapter, uint8_t attenuation_db);
int legacy_rf_set_tx_tone(legacy_rf_adapter_t *adapter, int enable, int tone_div64);
int legacy_rf_get_rssi(legacy_rf_adapter_t *adapter, int *rssi_value);
int legacy_rf_get_temperature(legacy_rf_adapter_t *adapter, int *temperature_c);
int legacy_rf_reset_lvds_if(legacy_rf_adapter_t *adapter);
int legacy_rf_get_lock_status(legacy_rf_adapter_t *adapter,
                              int *rx_vctrl_mv,
                              int *tx_vctrl_mv);

rf_chip_phy_t *legacy_rf_phy(legacy_rf_adapter_t *adapter);
const legacy_rate_profile_t *legacy_rf_active_rate(const legacy_rf_adapter_t *adapter);

#ifdef __cplusplus
}
#endif

#endif /* LEGACY_RF_ADAPTER_H_ */
