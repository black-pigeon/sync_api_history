#include "e206_rf_legacy.h"

#include <errno.h>
#include <string.h>

static void legacy_full_sync_view(e206_rf_adapter_t *adapter)
{
    adapter->sample_rate = adapter->legacy.sample_rate_hz;
    adapter->phy.config.cfg_basic.rx_flo_hz = adapter->legacy.config.rx_flo;
    adapter->phy.config.cfg_basic.tx_flo_hz = adapter->legacy.config.tx_flo;
}

int e206_rf_init(e206_rf_adapter_t *adapter)
{
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    memset(adapter, 0, sizeof(*adapter));
    ret = legacy_rf_init(&adapter->legacy, NULL);
    if (ret == 0) {
        legacy_full_sync_view(adapter);
    }
    return ret;
}

void e206_rf_deinit(e206_rf_adapter_t *adapter)
{
    if (adapter != NULL) {
        legacy_rf_deinit(&adapter->legacy);
    }
}

int e206_rf_set_rx_lo(e206_rf_adapter_t *adapter, uint64_t freq_hz)
{
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    ret = legacy_rf_set_rx_lo(&adapter->legacy, freq_hz);
    if (ret == 0) {
        legacy_full_sync_view(adapter);
    }
    return ret;
}

int e206_rf_set_tx_lo(e206_rf_adapter_t *adapter, uint64_t freq_hz)
{
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    ret = legacy_rf_set_tx_lo(&adapter->legacy, freq_hz);
    if (ret == 0) {
        legacy_full_sync_view(adapter);
    }
    return ret;
}

int e206_rf_set_sample_rate(e206_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    ret = legacy_rf_set_sample_rate(&adapter->legacy, sample_rate_hz);
    if (ret == 0) {
        legacy_full_sync_view(adapter);
    }
    return ret;
}

int e206_rf_set_rx_gain(e206_rf_adapter_t *adapter, TRX_CHN_ENUM chn, uint8_t index)
{
    int ret;

    if (adapter == NULL || chn != TRX_CHN1) {
        return -EINVAL;
    }
    ret = legacy_rf_set_rx_gain(&adapter->legacy, index);
    if (ret == 0) {
        adapter->rx_gain_index[TRX_CHN1] = index;
    }
    return ret;
}

int e206_rf_set_tx_attenuation(e206_rf_adapter_t *adapter,
                               TRX_CHN_ENUM chn,
                               uint8_t attenuation_db)
{
    int ret;

    if (adapter == NULL || chn != TRX_CHN1) {
        return -EINVAL;
    }
    ret = legacy_rf_set_tx_attenuation(&adapter->legacy, attenuation_db);
    if (ret == 0) {
        adapter->tx_atten_user[TRX_CHN1] = attenuation_db;
    }
    return ret;
}

int e206_rf_get_rssi(e206_rf_adapter_t *adapter,
                     TRX_CHN_ENUM chn,
                     int16_t *rssi_p125db)
{
    int rssi;
    int ret;

    if (adapter == NULL || rssi_p125db == NULL || chn != TRX_CHN1) {
        return -EINVAL;
    }
    ret = legacy_rf_get_rssi(&adapter->legacy, &rssi);
    if (ret == 0) {
        *rssi_p125db = (int16_t)rssi;
    }
    return ret;
}

int e206_rf_get_temperature(e206_rf_adapter_t *adapter, int *temperature_c)
{
    if (adapter == NULL || temperature_c == NULL) {
        return -EINVAL;
    }
    return legacy_rf_get_temperature(&adapter->legacy, temperature_c);
}

int e206_rf_set_tx_tone(e206_rf_adapter_t *adapter,
                        TRX_CHN_ENUM chn,
                        int enable,
                        int tone_div64)
{
    if (adapter == NULL || chn != TRX_CHN1) {
        return -EINVAL;
    }
    return legacy_rf_set_tx_tone(&adapter->legacy, enable, tone_div64);
}

void e206_rf_lvds_if_rst(e206_rf_adapter_t *adapter)
{
    if (adapter != NULL) {
        (void)legacy_rf_reset_lvds_if(&adapter->legacy);
    }
}
