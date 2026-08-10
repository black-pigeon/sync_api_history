#include "legacy_rate_profiles.h"

#include <stdio.h>

int main(void)
{
    const legacy_rate_profile_t *profile;
    size_t i;
    int ret;

    ret = legacy_rate_profiles_validate();
    if (ret != 0) {
        fprintf(stderr, "legacy rate profile validation failed: %d\n", ret);
        return 1;
    }

    for (i = 0; i < legacy_rate_profile_count(); ++i) {
        profile = legacy_rate_profile_at(i);
        printf("rate=%u bandwidth=%d legacy_analog=%u target_analog=%u "
               "stock_3db_full=%ld "
               "adc=%u dac=%u rx_os=%u tx_os=%u lvds=%u\n",
               profile->sample_rate_hz,
               (int)profile->bandwidth,
               profile->legacy_analog_bandwidth_hz,
               profile->target_analog_bandwidth_hz,
               g_3db_band[profile->bandwidth] * 2L,
               profile->rx_adc_rate_hz,
               profile->tx_dac_rate_hz,
               (unsigned int)profile->rx_oversample_ratio,
               (unsigned int)profile->tx_oversample_ratio,
               profile->lvds_bit_rate_hz);
    }
    return 0;
}
