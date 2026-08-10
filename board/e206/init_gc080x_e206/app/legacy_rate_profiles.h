#ifndef LEGACY_RATE_PROFILES_H_
#define LEGACY_RATE_PROFILES_H_

#include "common.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LEGACY_RATE_PROFILE_COUNT 5u
#define LEGACY_DEFAULT_SAMPLE_RATE_HZ 122880000u

typedef struct legacy_rate_profile {
    uint32_t sample_rate_hz;
    BANDWITH_ENUM bandwidth;
    STANDARD_BW_ENUM standard_bandwidth;
    /* Stock V2.8.25 LUT bandwidth and the wider E100 runtime target. */
    uint32_t legacy_analog_bandwidth_hz;
    uint32_t target_analog_bandwidth_hz;
    uint32_t rx_adc_rate_hz;
    uint32_t tx_dac_rate_hz;
    uint16_t rx_oversample_ratio;
    uint16_t tx_oversample_ratio;
    uint32_t lvds_bit_rate_hz;
    uint8_t fpga_halfband_enable;
} legacy_rate_profile_t;

size_t legacy_rate_profile_count(void);
const legacy_rate_profile_t *legacy_rate_profile_at(size_t index);
const legacy_rate_profile_t *legacy_rate_profile_find(uint32_t sample_rate_hz);
const legacy_rate_profile_t *legacy_rate_profile_from_bandwidth(BANDWITH_ENUM bandwidth);
int legacy_rate_profiles_validate(void);

#ifdef __cplusplus
}
#endif

#endif /* LEGACY_RATE_PROFILES_H_ */
