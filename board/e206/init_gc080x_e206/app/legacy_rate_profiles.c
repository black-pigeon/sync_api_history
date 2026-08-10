#include "legacy_rate_profiles.h"

/*
 * These are direct entries from the legacy API's g_trx_sample_rate_table.
 * Keeping this small public table avoids exposing the V25 bandwidth-group
 * model to the stable legacy SX/PLL implementation.
 */
static const legacy_rate_profile_t g_legacy_rate_profiles[] = {
    {7680000u,   BW_LTE5,   LTE5,   5000000u,   6912000u,   122880000u, 122880000u, 16u, 16u,  30720000u, 0u},
    {15360000u,  BW_LTE10,  LTE10,  10000000u,  13824000u,  245760000u, 245760000u, 16u, 16u,  61440000u, 0u},
    {30720000u,  BW_LTE20,  LTE20,  20000000u,  27648000u,  245760000u, 245760000u,  8u,  8u, 122880000u, 0u},
    {61440000u,  BW_LTE40,  LTE40,  40000000u,  55296000u,  245760000u, 491520000u,  4u,  8u, 245760000u, 0u},
    {122880000u, BW_LTE100, LTE100, 100000000u, 100000000u, 245760000u, 491520000u,  2u,  4u, 491520000u, 0u},
};

size_t legacy_rate_profile_count(void)
{
    return sizeof(g_legacy_rate_profiles) / sizeof(g_legacy_rate_profiles[0]);
}

const legacy_rate_profile_t *legacy_rate_profile_at(size_t index)
{
    if (index >= legacy_rate_profile_count()) {
        return NULL;
    }
    return &g_legacy_rate_profiles[index];
}

const legacy_rate_profile_t *legacy_rate_profile_find(uint32_t sample_rate_hz)
{
    size_t i;

    for (i = 0; i < legacy_rate_profile_count(); ++i) {
        if (g_legacy_rate_profiles[i].sample_rate_hz == sample_rate_hz) {
            return &g_legacy_rate_profiles[i];
        }
    }
    return NULL;
}

const legacy_rate_profile_t *legacy_rate_profile_from_bandwidth(BANDWITH_ENUM bandwidth)
{
    size_t i;

    for (i = 0; i < legacy_rate_profile_count(); ++i) {
        if (g_legacy_rate_profiles[i].bandwidth == bandwidth) {
            return &g_legacy_rate_profiles[i];
        }
    }
    return NULL;
}

int legacy_rate_profiles_validate(void)
{
    const legacy_rate_profile_t *profile;
    const trx_sample_table_t *legacy;
    size_t i;

    if (legacy_rate_profile_count() != LEGACY_RATE_PROFILE_COUNT) {
        return -1;
    }

    for (i = 0; i < legacy_rate_profile_count(); ++i) {
        profile = &g_legacy_rate_profiles[i];
        legacy = &g_trx_sample_rate_table[profile->standard_bandwidth];
        if (legacy->bb_sample_rate != profile->sample_rate_hz ||
            legacy->rxadc_sample_rate != profile->rx_adc_rate_hz ||
            legacy->txdac_sample_rate != profile->tx_dac_rate_hz ||
            legacy->rx_oversample_ratio != profile->rx_oversample_ratio ||
            legacy->tx_oversample_ratio != profile->tx_oversample_ratio) {
            return -2;
        }

        if (g_data_rate[LVDS_2R2T_DP_FDD_DDR][profile->standard_bandwidth] !=
            profile->lvds_bit_rate_hz) {
            return -3;
        }

        if ((uint32_t)g_bandwith[profile->bandwidth] !=
                profile->legacy_analog_bandwidth_hz ||
            g_3db_band[profile->bandwidth] <= 0 ||
            profile->target_analog_bandwidth_hz == 0u ||
            profile->target_analog_bandwidth_hz > profile->sample_rate_hz ||
            profile->target_analog_bandwidth_hz > 100000000u) {
            return -4;
        }
    }
    return 0;
}
