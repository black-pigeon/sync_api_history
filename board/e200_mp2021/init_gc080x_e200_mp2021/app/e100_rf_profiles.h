#ifndef E100_RF_PROFILES_H_
#define E100_RF_PROFILES_H_

#include "./e100_rf_adapter.h"

#include <stddef.h>
#include <stdint.h>

#define E100_RF_DEFAULT_SAMPLE_RATE_HZ        30720000u
#define E100_RF_LVDS_REFERENCE_SAMPLE_RATE_HZ 122880000u
#define E100_RF_DEFAULT_BW_GROUP              0u
#define E100_RF_DEFAULT_BW_INDEX              2u
#define E100_RF_BW_GROUP_NONE                 0xffu

typedef struct e100_rf_base_profile {
    uint32_t sample_rate_hz;
    uint32_t rx_ana_bw_hz;
    uint32_t tx_ana_bw_hz;
    const int16_t *rx_fir_coeff;
    uint8_t rx_fir_tap_n;
    const int16_t *tx_fir_coeff;
    uint8_t tx_fir_tap_n;
} e100_rf_base_profile_t;

size_t e100_rf_profile_count(void);
const e100_rf_base_profile_t *e100_rf_profile_at(size_t index);
int e100_rf_profile_index_from_sample_rate(uint32_t sample_rate_hz, uint8_t *profile_index);
const e100_rf_base_profile_t *e100_rf_find_base_profile(uint32_t sample_rate_hz);
int e100_rf_group_for_sample_rate(uint32_t sample_rate_hz, uint8_t *group_index, uint8_t *bw_index);
int e100_rf_configure_bw_group_profiles(e100_rf_adapter_t *adapter, uint8_t group_index);
int e100_rf_configure_single_profile(e100_rf_adapter_t *adapter, uint32_t sample_rate_hz);

#endif /* E100_RF_PROFILES_H_ */
