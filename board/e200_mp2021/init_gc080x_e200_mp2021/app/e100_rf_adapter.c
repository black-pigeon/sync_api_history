#include "./e100_rf_adapter.h"
#include "./e100_rf_profiles.h"
#include "../driver/gc080x_util.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define E100_LVDS_DELAY_TAP_NUM             16
#define E100_LVDS_RETRY_TIMES               16
#define E100_LVDS_PASS_THRESHOLD            10
#define E100_LVDS_DEFAULT_IDELAY            10u
#define E100_LVDS_DELAY_SHIFT               4u
#define E100_RF_SPI_SPEED_HZ                20000000u

#define E100_GC080X_REG_DIG_TEST_CTRL       0x070u
#define E100_GC080X_REG_RX_DATA_DELAY       0x06Au
#define E100_GC080X_REG_TX_FBCLK_DELAY      0x06Bu
#define E100_LO_LOCK_CHECK_RETRIES          20
#define E100_LO_LOCK_CHECK_INTERVAL_US      1000u
#define E100_LO_FULL_SWITCH_SETTLE_US       5000u
#define TRACE_STAGE(fmt, ...)                          \
    do {                                               \
        gc080x_print("TRACE: " fmt "\n", ##__VA_ARGS__); \
        fflush(stdout);                                \
    } while (0)

#if defined(__GNUC__)
#define E100_MAYBE_UNUSED                   __attribute__((unused))
#else
#define E100_MAYBE_UNUSED
#endif

static void e100_rf_fill_default_config(e100_rf_adapter_t *adapter);
static int e100_rf_open_hw(e100_rf_adapter_t *adapter);
static int e100_rf_chip_init_bootstrap(e100_rf_adapter_t *adapter);
static void e100_rf_prepare_boot_fallback_calibration(e100_rf_adapter_t *adapter);
static int e100_rf_check_lo_lock(e100_rf_adapter_t *adapter,
                                 int8_t *rx_lock_ret,
                                 int8_t *tx_lock_ret);
static int e100_rf_restore_rx_gain_after_lo_switch(e100_rf_adapter_t *adapter);

static bool e100_rf_is_lvds_mode(const e100_rf_adapter_t *adapter)
{
    switch (adapter->phy.config.cfg_basic.dig_if) {
    case LVDS_2R2T_DP_FDD_DDR:
    case LVDS_2R2T_DP_TDD_DDR:
    case LVDS_1R1T_DP_FDD_DDR:
    case LVDS_1R1T_DP_TDD_DDR:
        return true;
    default:
        return false;
    }
}

static bool e100_rf_is_dual_channel_mode(const e100_rf_adapter_t *adapter)
{
    return adapter->phy.config.cfg_basic.mode == CH1_CH2_FDD;
}

static bool e100_rf_is_rx_channel_enabled(const e100_rf_adapter_t *adapter, trx_chn_e chn)
{
    switch (adapter->phy.config.cfg_basic.mode) {
    case CH1_FDD:
    case CH1_TDD:
    case RX1_TX2_FDD:
        return chn == TRX_CHN1;
    case CH2_FDD:
    case CH2_TDD:
    case RX2_TX1_FDD:
        return chn == TRX_CHN2;
    case CH1_CH2_FDD:
    case CH1_CH2_TDD:
        return true;
    default:
        return false;
    }
}

static int e100_rf_apply_bw_group_config(e100_rf_adapter_t *adapter,
                                         uint8_t group_index,
                                         uint32_t sample_rate_hz,
                                         uint64_t rx_lo_hz,
                                         uint64_t tx_lo_hz)
{
    uint8_t resolved_group_index;
    uint8_t bw_index;

    if (e100_rf_group_for_sample_rate(sample_rate_hz, &resolved_group_index, &bw_index) != 0) {
        return -1;
    }

    if (resolved_group_index != group_index) {
        return -1;
    }

    e100_rf_fill_default_config(adapter);

    adapter->active_bw_group = resolved_group_index;
    adapter->sample_rate = sample_rate_hz;
    adapter->phy.config.cfg_basic.init_bw_index = bw_index;
    adapter->phy.config.cfg_basic.rx_flo_hz = rx_lo_hz;
    adapter->phy.config.cfg_basic.tx_flo_hz = tx_lo_hz;

    return e100_rf_configure_bw_group_profiles(adapter, resolved_group_index);
}

static int e100_rf_apply_single_bw_config(e100_rf_adapter_t *adapter,
                                          uint32_t sample_rate_hz,
                                          uint64_t rx_lo_hz,
                                          uint64_t tx_lo_hz)
{
    e100_rf_fill_default_config(adapter);

    adapter->active_bw_group = E100_RF_BW_GROUP_NONE;
    adapter->sample_rate = sample_rate_hz;
    adapter->phy.config.cfg_basic.init_bw_index = 0u;
    adapter->phy.config.cfg_basic.rx_flo_hz = rx_lo_hz;
    adapter->phy.config.cfg_basic.tx_flo_hz = tx_lo_hz;

    return e100_rf_configure_single_profile(adapter, sample_rate_hz);
}

static void e100_rf_prepare_dynamic_sample_rate_calibration(e100_rf_adapter_t *adapter)
{
    /*
     * Cross-group sample-rate switching still benefits from a lighter policy
     * than cold boot, but leaving DC/IQ-related calibrations too loose causes
     * visible DC spur and IQ imbalance after retune. Keep the slow global
     * bias/range calibrations on preset values, and re-enable the signal-
     * quality-sensitive RX/TX bandwidth/DC/IQ paths for runtime switching.
     */
    adapter->phy.config.cfg_calib.cfg_r_cal.calib_ena = CALIB_USE_PRESET_VAL;
    adapter->phy.config.cfg_calib.cfg_ldo_cal.calib_ena = CALIB_USE_PRESET_VAL;
    adapter->phy.config.cfg_calib.cfg_sx_range_cal.calib_ena = CALIB_USE_PRESET_VAL;
    adapter->phy.config.cfg_calib.cfg_rx_bw_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_rx_dc_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_rx_iq_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_tx_dc_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_tx_iq_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_tx_lol_cal.calib_ena = CALIB_ENABLE;
}

static void e100_rf_prepare_boot_fallback_calibration(e100_rf_adapter_t *adapter)
{
    /*
     * RX DC calibration can occasionally fail to converge during cold boot.
     * Keep the rest of the bring-up calibration active, but use the driver's
     * neutral RX DC/IQ defaults as a last-resort path so the service can start.
     */
    adapter->phy.config.cfg_calib.cfg_rx_dc_cal.calib_ena = CALIB_USE_DEFAULT_VAL;
    adapter->phy.config.cfg_calib.cfg_rx_iq_cal.calib_ena = CALIB_USE_DEFAULT_VAL;
}

static int e100_rf_open_hw(e100_rf_adapter_t *adapter)
{
    int ret;

    ret = gc080x_linux_open_ex(
        &adapter->hw,
        "/dev/spidev0.0",
        0x43C00000u,
        GC080X_AXI_MAP_SIZE_DEFAULT,
        E100_RF_SPI_SPEED_HZ);
    if (ret != 0) {
        gc080x_print("gc080x_linux_open failed: %d\n", ret);
        return ret;
    }

    ret = gc080x_linux_set_spi_timing_enable(&adapter->hw, 1u);
    if (ret != 0) {
        gc080x_print("gc080x_linux_set_spi_timing_enable failed: %d\n", ret);
        gc080x_linux_close(&adapter->hw);
    }

    return ret;
}

static int e100_rf_chip_init_bootstrap(e100_rf_adapter_t *adapter)
{
    int ret;

    e100_rf_fill_default_config(adapter);
    e100_rf_prepare_boot_fallback_calibration(adapter);

    ret = e100_rf_open_hw(adapter);
    if (ret != 0) {
        return ret;
    }

    gc080x_print("boot init uses default RX DC/IQ calibration\n");

    ret = gc080x_api_chip_init(&adapter->phy);
    if (ret != 0) {
        gc080x_print("gc080x_api_chip_init failed: %d\n", ret);
        gc080x_linux_close(&adapter->hw);
        return ret;
    }

    return 0;
}

static int e100_rf_spi_reg_read(e100_rf_adapter_t *adapter, uint16_t reg, uint8_t *value)
{
    return gc080x_linux_spi_read(&adapter->hw, reg, value);
}

static int e100_rf_spi_reg_write(e100_rf_adapter_t *adapter, uint16_t reg, uint8_t value)
{
    return gc080x_linux_spi_write(&adapter->hw, reg, value);
}

static int E100_MAYBE_UNUSED e100_rf_fpga_axi_write(e100_rf_adapter_t *adapter, uint32_t reg, uint32_t value)
{
    return gc080x_linux_axi_write(&adapter->hw, reg, value);
}

static int E100_MAYBE_UNUSED e100_rf_fpga_axi_read(e100_rf_adapter_t *adapter, uint32_t reg, uint32_t *value)
{
    return gc080x_linux_axi_read(&adapter->hw, reg, value);
}

static bool e100_rf_has_lvds_profile(const e100_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    uint8_t profile_index;

    if (adapter == NULL) {
        return false;
    }

    if (e100_rf_profile_index_from_sample_rate(sample_rate_hz, &profile_index) != 0) {
        return false;
    }

    return adapter->lvds_cal_valid_table[profile_index] != 0u;
}

static int e100_rf_load_lvds_profile(e100_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    uint8_t profile_index;
    int ret;

    ret = e100_rf_profile_index_from_sample_rate(sample_rate_hz, &profile_index);
    if (ret != 0) {
        return ret;
    }

    if (adapter->lvds_cal_valid_table[profile_index] == 0u) {
        gc080x_print("LVDS delay table miss: sample_rate=%u profile_index=%u\n",
                     sample_rate_hz,
                     profile_index);
        adapter->lvds_cal_valid = 0u;
        return -1;
    }

    adapter->lvds_rx = adapter->lvds_rx_table[profile_index];
    adapter->lvds_tx = adapter->lvds_tx_table[profile_index];
    adapter->lvds_cal_valid = 1u;

    return 0;
}

static int e100_rf_store_lvds_profile_for_rate(e100_rf_adapter_t *adapter,
                                               uint32_t sample_rate_hz)
{
    uint8_t profile_index;
    int ret;

    ret = e100_rf_profile_index_from_sample_rate(sample_rate_hz, &profile_index);
    if (ret != 0) {
        return ret;
    }

    adapter->lvds_rx_table[profile_index] = adapter->lvds_rx;
    adapter->lvds_tx_table[profile_index] = adapter->lvds_tx;
    adapter->lvds_cal_valid_table[profile_index] = 1u;

    gc080x_print("LVDS delay saved: sample_rate=%u rx_tap=%u tx_tap=%u\n",
                 sample_rate_hz,
                 (unsigned int)(adapter->lvds_rx >> E100_LVDS_DELAY_SHIFT),
                 (unsigned int)(adapter->lvds_tx >> E100_LVDS_DELAY_SHIFT));

    return 0;
}

static int e100_rf_fill_all_lvds_profiles_from_current(e100_rf_adapter_t *adapter)
{
    size_t i;
    const e100_rf_base_profile_t *profile;
    int ret;

    TRACE_STAGE("rf: fill_all_lvds_profiles: enter");
    for (i = 0; i < e100_rf_profile_count(); ++i) {
        profile = e100_rf_profile_at(i);
        if (profile == NULL) {
            return -1;
        }
        TRACE_STAGE("rf: fill_all_lvds_profiles: store index=%zu rate=%u",
                    i,
                    profile->sample_rate_hz);
        ret = e100_rf_store_lvds_profile_for_rate(adapter, profile->sample_rate_hz);
        if (ret != 0) {
            return ret;
        }
    }

    TRACE_STAGE("rf: fill_all_lvds_profiles: exit");
    return 0;
}

static int e100_rf_apply_lvds_calibration(e100_rf_adapter_t *adapter)
{
    int ret;

    ret = gc080x_linux_set_idelay(&adapter->hw, E100_LVDS_DEFAULT_IDELAY);
    if (ret != 0) {
        return ret;
    }

    gc080x_api_dif_dataclk_delay_set(adapter->phy.dev_handle,
                                     (uint8_t)(adapter->lvds_rx >> E100_LVDS_DELAY_SHIFT));
    gc080x_api_dif_fbclk_delay_set(adapter->phy.dev_handle,
                                   (uint8_t)(adapter->lvds_tx >> E100_LVDS_DELAY_SHIFT));

    gc080x_print("LVDS delay applied: sample_rate=%u rx_tap=%u tx_tap=%u\n",
                 adapter->sample_rate,
                 (unsigned int)(adapter->lvds_rx >> E100_LVDS_DELAY_SHIFT),
                 (unsigned int)(adapter->lvds_tx >> E100_LVDS_DELAY_SHIFT));

    return 0;
}

static int e100_rf_apply_lvds_calibration_for_rate(e100_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    int ret;

    ret = e100_rf_load_lvds_profile(adapter, sample_rate_hz);
    if (ret != 0) {
        return ret;
    }

    return e100_rf_apply_lvds_calibration(adapter);
}

static int e100_rf_set_sample_rate_internal(e100_rf_adapter_t *adapter,
                                            uint32_t sample_rate_hz,
                                            bool apply_lvds_delay)
{
    const e100_rf_base_profile_t *profile;
    e100_rf_adapter_t saved_adapter;
    bool has_saved_adapter = false;
    uint8_t target_group;
    uint8_t target_bw_index;
    uint64_t rx_lo_hz;
    uint64_t tx_lo_hz;
    int ret;

    profile = e100_rf_find_base_profile(sample_rate_hz);
    if (profile == NULL) {
        return -1;
    }

    if (e100_rf_group_for_sample_rate(sample_rate_hz, &target_group, &target_bw_index) != 0) {
        return -1;
    }

    if (adapter->sample_rate == sample_rate_hz) {
        if (apply_lvds_delay && e100_rf_is_lvds_mode(adapter)) {
            return e100_rf_apply_lvds_calibration_for_rate(adapter, sample_rate_hz);
        }
        return 0;
    }

    /*
     * Same-group change: GC080x already calibrated all bw_index entries in this
     * group, so only a fast bw_index switch is required.
     */
    if (adapter->active_bw_group == target_group) {
        ret = gc080x_api_bw_index_switch(&adapter->phy, target_bw_index);
        if (ret != 0) {
            return ret;
        }

        ret = gc080x_api_ensm_state_spi_set(adapter->phy.dev_handle, ALERT);
        if (ret != 0) {
            return ret;
        }

        ret = gc080x_api_ensm_state_spi_set(adapter->phy.dev_handle, FDD);
        if (ret != 0) {
            return ret;
        }

        e100_rf_lvds_if_rst(adapter);
        usleep(100u);
        adapter->phy.config.cfg_basic.init_bw_index = target_bw_index;
        adapter->sample_rate = sample_rate_hz;
    } else {
        /*
         * Cross-group change: the target sample rate lives in another sys_nco
         * family, so reload that group and re-run chip init.
         */
        saved_adapter = *adapter;
        has_saved_adapter = true;
        rx_lo_hz = adapter->phy.config.cfg_basic.rx_flo_hz;
        tx_lo_hz = adapter->phy.config.cfg_basic.tx_flo_hz;

        ret = e100_rf_apply_bw_group_config(adapter, target_group, sample_rate_hz, rx_lo_hz, tx_lo_hz);
        if (ret != 0) {
            *adapter = saved_adapter;
            return ret;
        }
        e100_rf_prepare_dynamic_sample_rate_calibration(adapter);

        ret = gc080x_api_chip_init(&adapter->phy);
        if (ret != 0) {
            gc080x_print(
                "cross-group full bw init failed: ret=%d target=%u group=%u, retry single profile\n",
                ret,
                sample_rate_hz,
                target_group);

            ret = e100_rf_apply_single_bw_config(adapter, sample_rate_hz, rx_lo_hz, tx_lo_hz);
            if (ret != 0) {
                *adapter = saved_adapter;
                return ret;
            }
            e100_rf_prepare_dynamic_sample_rate_calibration(adapter);

            ret = gc080x_api_chip_init(&adapter->phy);
        }
        if (ret != 0) {
            *adapter = saved_adapter;
            return ret;
        }

        gc080x_linux_mark_init_done(&adapter->hw, 0u);
        gc080x_linux_mark_init_done(&adapter->hw, 1u);

        ret = gc080x_api_ensm_state_spi_set(adapter->phy.dev_handle, FDD);
        if (ret != 0) {
            *adapter = saved_adapter;
            return ret;
        }

        e100_rf_lvds_if_rst(adapter);
        usleep(100u);
    }

    ret = e100_rf_set_rx_gain(adapter, TRX_CHN1, adapter->rx_gain_index[TRX_CHN1]);
    if (ret != 0) {
        if (has_saved_adapter) {
            *adapter = saved_adapter;
        }
        return ret;
    }
    ret = e100_rf_set_tx_attenuation(adapter, TRX_CHN1, adapter->tx_atten_user[TRX_CHN1]);
    if (ret != 0) {
        if (has_saved_adapter) {
            *adapter = saved_adapter;
        }
        return ret;
    }

    if (apply_lvds_delay && e100_rf_is_lvds_mode(adapter)) {
        ret = e100_rf_apply_lvds_calibration_for_rate(adapter, sample_rate_hz);
        if (ret != 0) {
            if (has_saved_adapter) {
                *adapter = saved_adapter;
            }
            return ret;
        }
    }
    e100_rf_lvds_if_rst(adapter);

    return 0;
}


static int e100_rf_find_best_delay(const int pass_times[E100_LVDS_DELAY_TAP_NUM])
{
    int current_start = -1;
    int best_start = -1;
    int best_end = -1;
    int max_length = 0;
    int i;

    for (i = 0; i < E100_LVDS_DELAY_TAP_NUM; ++i) {
        if (pass_times[i] >= E100_LVDS_PASS_THRESHOLD) {
            if (current_start < 0) {
                current_start = i;
            }
            continue;
        }

        if (current_start >= 0) {
            int current_length = i - current_start;
            if (current_length > max_length) {
                max_length = current_length;
                best_start = current_start;
                best_end = i - 1;
            }
            current_start = -1;
        }
    }

    if (current_start >= 0) {
        int current_length = E100_LVDS_DELAY_TAP_NUM - current_start;
        if (current_length > max_length) {
            max_length = current_length;
            best_start = current_start;
            best_end = E100_LVDS_DELAY_TAP_NUM - 1;
        }
    }

    if (max_length <= 0) {
        return -1;
    }

    return best_start + ((best_end - best_start) / 2);
}

static int e100_rf_trigger_prbs_and_read(e100_rf_adapter_t *adapter,
                                         useconds_t wait_us,
                                         uint32_t *ch1_status,
                                         uint32_t *ch2_status)
{
    int ret;

    ret = gc080x_linux_set_prbs_check_start(&adapter->hw, 0u);
    if (ret != 0) {
        return ret;
    }

    ret = gc080x_linux_set_prbs_check_start(&adapter->hw, 1u);
    if (ret != 0) {
        return ret;
    }

    usleep(wait_us);
    return gc080x_linux_get_prbs_checker(&adapter->hw, ch1_status, ch2_status);
}

static int e100_rf_lvds_rx_calibrate(e100_rf_adapter_t *adapter)
{
    int pass_times[E100_LVDS_DELAY_TAP_NUM] = {0};
    uint8_t original_reg70;
    int best_index;
    int i;
    int times;
    int ret;

    TRACE_STAGE("rf: lvds_rx_calibrate: enter");
    ret = e100_rf_spi_reg_read(adapter, E100_GC080X_REG_DIG_TEST_CTRL, &original_reg70);
    if (ret != 0) {
        return ret;
    }

    ret = e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x04u);
    if (ret != 0) {
        return ret;
    }

    /* Sweep all RX delay taps and choose the center of the longest passing window. */
    for (i = 0; i < E100_LVDS_DELAY_TAP_NUM; ++i) {
        for (times = 0; times < E100_LVDS_RETRY_TIMES; ++times) {
            uint32_t ch1_status = 0u;
            uint32_t ch2_status = 0u;
            bool pass;

            gc080x_api_dif_dataclk_delay_set(adapter->phy.dev_handle, (uint8_t)i);
            ret = e100_rf_trigger_prbs_and_read(adapter, 10000u, &ch1_status, &ch2_status);
            if (ret != 0) {
                (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, original_reg70);
                return ret;
            }

            pass = ((ch1_status & 0x3u) == 0x3u);
            if (pass && e100_rf_is_dual_channel_mode(adapter)) {
                pass = ((ch2_status & 0x3u) == 0x3u);
            }

            if (pass) {
                pass_times[i]++;
            }
        }

        gc080x_print("LVDS RX delay scan: tap=%d pass_times=%d\n", i, pass_times[i]);
    }

    best_index = e100_rf_find_best_delay(pass_times);
    if (best_index < 0) {
        (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, original_reg70);
        return -1;
    }

    TRACE_STAGE("rf: lvds_rx_calibrate: best_tap=%d", best_index);
    gc080x_api_dif_dataclk_delay_set(adapter->phy.dev_handle, (uint8_t)best_index);
    ret = e100_rf_spi_reg_read(adapter, E100_GC080X_REG_RX_DATA_DELAY, &adapter->lvds_rx);
    if (ret == 0) {
        gc080x_print("LVDS RX delay calibrated: tap=%d reg=0x%02x\n", best_index, adapter->lvds_rx);
    }

    if (e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, original_reg70) != 0 && ret == 0) {
        ret = -1;
    }
    TRACE_STAGE("rf: lvds_rx_calibrate: exit ret=%d", ret);
    return ret;
}

static int e100_rf_lvds_tx_calibrate(e100_rf_adapter_t *adapter)
{
    int pass_times[E100_LVDS_DELAY_TAP_NUM] = {0};
    int best_index;
    int i;
    int times;
    int ret;

    TRACE_STAGE("rf: lvds_tx_calibrate: enter");
    ret = e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x10u);
    if (ret != 0) {
        return ret;
    }

    ret = gc080x_linux_set_tx_data_sel(&adapter->hw, 1u);
    if (ret != 0) {
        (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x00u);
        return ret;
    }

    /* TX feedback clock delay uses the same window-search strategy as RX. */
    for (i = 0; i < E100_LVDS_DELAY_TAP_NUM; ++i) {
        for (times = 0; times < E100_LVDS_RETRY_TIMES; ++times) {
            uint32_t ch1_status = 0u;
            uint32_t ch2_status = 0u;
            bool pass;

            ret = e100_rf_spi_reg_write(adapter, E100_GC080X_REG_TX_FBCLK_DELAY, (uint8_t)(i << 4));
            if (ret != 0) {
                (void)gc080x_linux_set_tx_data_sel(&adapter->hw, 0u);
                (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x00u);
                return ret;
            }
            ret = e100_rf_trigger_prbs_and_read(adapter, 10000u, &ch1_status, &ch2_status);
            if (ret != 0) {
                (void)gc080x_linux_set_tx_data_sel(&adapter->hw, 0u);
                (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x00u);
                return ret;
            }

            pass = ((ch1_status & 0x3u) == 0x3u);
            if (pass && e100_rf_is_dual_channel_mode(adapter)) {
                pass = ((ch2_status & 0x3u) == 0x3u);
            }

            if (pass) {
                pass_times[i]++;
            }
        }

        gc080x_print("LVDS TX delay scan: tap=%d pass_times=%d\n", i, pass_times[i]);
    }

    best_index = e100_rf_find_best_delay(pass_times);
    if (best_index < 0) {
        (void)gc080x_linux_set_tx_data_sel(&adapter->hw, 0u);
        (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x00u);
        return -1;
    }

    TRACE_STAGE("rf: lvds_tx_calibrate: best_tap=%d", best_index);
    ret = e100_rf_spi_reg_write(adapter, E100_GC080X_REG_TX_FBCLK_DELAY, (uint8_t)(best_index << 4));
    if (ret != 0) {
        (void)gc080x_linux_set_tx_data_sel(&adapter->hw, 0u);
        (void)e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x00u);
        return ret;
    }

    ret = e100_rf_spi_reg_read(adapter, E100_GC080X_REG_TX_FBCLK_DELAY, &adapter->lvds_tx);
    if (ret == 0) {
        gc080x_print("LVDS TX delay calibrated: tap=%d reg=0x%02x\n", best_index, adapter->lvds_tx);
    }

    if (gc080x_linux_set_tx_data_sel(&adapter->hw, 0u) != 0 && ret == 0) {
        ret = -1;
    }
    if (e100_rf_spi_reg_write(adapter, E100_GC080X_REG_DIG_TEST_CTRL, 0x00u) != 0 && ret == 0) {
        ret = -1;
    }
    TRACE_STAGE("rf: lvds_tx_calibrate: exit ret=%d", ret);
    return ret;
}

static void e100_rf_fill_default_config(e100_rf_adapter_t *adapter)
{
    gc080x_api_phy_init(&adapter->phy);

    /*
     * Default boot configuration uses the group that contains
     * 122.88 / 30.72 / 7.68 / 1.92 MSPS. This keeps the common LTE-style rates
     * available through bw_index switching immediately after init.
     */
    adapter->sample_rate = E100_RF_DEFAULT_SAMPLE_RATE_HZ;
    adapter->active_bw_group = E100_RF_DEFAULT_BW_GROUP;
    adapter->rx_port[0] = MIXA_DIFF;
    adapter->rx_port[1] = MIXA_DIFF;
    adapter->tx_port[0] = TX_PORT_A;
    adapter->tx_port[1] = TX_PORT_A;
    adapter->tx_atten_user[TRX_CHN1] = 40u;
    adapter->tx_atten_user[TRX_CHN2] = 40u;

    adapter->phy.dev_handle = &adapter->hw;
    adapter->phy.config.cfg_basic.mode = CH1_FDD;
    adapter->phy.config.cfg_basic.vdd_if = VDD_INTERFACE_2P5V;
    adapter->phy.config.cfg_basic.dig_if = LVDS_1R1T_DP_FDD_DDR;
    adapter->phy.config.cfg_basic.dev_freq = 30720000UL;
    adapter->phy.config.cfg_basic.ensm_ctrl_mode = ENSM_SWITCH_VIA_SPI;
    adapter->phy.config.cfg_basic.init_bw_index = E100_RF_DEFAULT_BW_INDEX;
    adapter->phy.config.cfg_basic.init_state = FDD;
    adapter->phy.config.cfg_basic.rx_port[0] = adapter->rx_port[0];
    adapter->phy.config.cfg_basic.rx_port[1] = adapter->rx_port[1];
    adapter->phy.config.cfg_basic.tx_port[0] = adapter->tx_port[0];
    adapter->phy.config.cfg_basic.tx_port[1] = adapter->tx_port[1];
    adapter->phy.config.cfg_basic.rx_flo_hz = 2400000000ULL;
    adapter->phy.config.cfg_basic.tx_flo_hz = 1000000000ULL;
    (void)e100_rf_configure_bw_group_profiles(adapter, adapter->active_bw_group);

    adapter->phy.config.cfg_basic.tx_gctrl_cfg.init_pa_index = 0u;
    adapter->phy.config.cfg_basic.tx_gctrl_cfg.init_bb_index = 0u;
    adapter->phy.config.cfg_basic.tx_gctrl_cfg.init_dig_index_0 = 0u;
    adapter->phy.config.cfg_basic.tx_gctrl_cfg.init_dig_index_1 = 0u;

    /*
     * Keep the synthesizer/reference-clock path aligned with the vendor
     * all-parameter example. For a 30.72 MHz device clock, XO_MUL_AUTO maps to
     * a 61.44 MHz reference, while the previous fixed XO_MUL_4 forced 122.88
     * MHz. That changes the LO synthesizer reference plan and can shift spur
     * behavior at specific TX LO frequencies.
     */
    adapter->phy.config.cfg_advance.xo_mul_num = XO_MUL_AUTO;
    adapter->phy.config.cfg_advance.lo_hybrid_mode = LO_AUTO_SEL;
    adapter->phy.config.cfg_advance.sx_man_fcal_mode = FCAL_HW;
    adapter->phy.config.cfg_advance.sx_fsm_fcal_mode = NORMAL_LOCK;
    adapter->phy.config.cfg_advance.force_rg_lut_algin = ENA_ON;
    adapter->phy.config.cfg_basic.rx_gctrl_cfg.basic.cfg_agc_mode = MANUAL_CTRL;
    adapter->phy.config.cfg_basic.rx_gctrl_cfg.basic.cfg_gain_table_mode = RX_GCTRL_FULL_TABLE;
    adapter->phy.config.cfg_calib.cfg_r_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_ldo_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_sx_range_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_rx_bw_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_rx_dc_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_rx_iq_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_tx_dc_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_tx_iq_cal.calib_ena = CALIB_ENABLE;
    adapter->phy.config.cfg_calib.cfg_tx_lol_cal.calib_ena = CALIB_ENABLE;
}

int e100_rf_init(e100_rf_adapter_t *adapter)
{
    int ret;

    if (adapter == NULL) {
        return -1;
    }

    TRACE_STAGE("rf: e100_rf_init: enter");
    memset(adapter, 0, sizeof(*adapter));
    TRACE_STAGE("rf: e100_rf_init: before chip_init_bootstrap");
    ret = e100_rf_chip_init_bootstrap(adapter);
    TRACE_STAGE("rf: e100_rf_init: after chip_init_bootstrap ret=%d", ret);
    if (ret != 0) {
        return ret;
    }

    // gc080x_api_dif_dataclk_delay_set(adapter->phy.dev_handle,7);
    // gc080x_api_dif_fbclk_delay_set  (adapter->phy.dev_handle,9);

    TRACE_STAGE("rf: e100_rf_init: before mark_init_done");
    gc080x_linux_mark_init_done(&adapter->hw, 0u);
    gc080x_linux_mark_init_done(&adapter->hw, 1u);
    TRACE_STAGE("rf: e100_rf_init: after mark_init_done");

    TRACE_STAGE("rf: e100_rf_init: before ENSM FDD");
    ret = gc080x_api_ensm_state_spi_set(adapter->phy.dev_handle, FDD);
    TRACE_STAGE("rf: e100_rf_init: after ENSM FDD ret=%d", ret);
    if (ret != 0) {
        gc080x_print("gc080x_api_ensm_state_spi_set failed: %d\n", ret);
        e100_rf_deinit(adapter);
        return ret;
    }


    usleep(100u);

    /*
     * Calibrate LVDS once at startup using the 122.88 MSPS reference profile.
     * Later sample-rate changes only look up and re-apply that cached delay.
     */
    TRACE_STAGE("rf: e100_rf_init: before lvds_calibrate");
    ret = e100_rf_lvds_calibrate(adapter);
    TRACE_STAGE("rf: e100_rf_init: after lvds_calibrate ret=%d", ret);
    if (ret != 0) {
        gc080x_print("e100_rf_lvds_calibrate failed: %d\n", ret);
        e100_rf_deinit(adapter);
        return ret;
    }

    TRACE_STAGE("rf: e100_rf_init: before default rx gain");
    ret = e100_rf_set_rx_gain(adapter, TRX_CHN1, 20u);
    if (ret != 0) {
        gc080x_print("default rx gain set failed: %d\n", ret);
    }
    TRACE_STAGE("rf: e100_rf_init: exit ret=%d", ret);

    return ret;
}

void e100_rf_deinit(e100_rf_adapter_t *adapter)
{
    if (adapter == NULL) {
        return;
    }

    gc080x_linux_close(&adapter->hw);
}

static int e100_rf_check_lo_lock(e100_rf_adapter_t *adapter,
                                 int8_t *rx_lock_ret,
                                 int8_t *tx_lock_ret)
{
    int i;
    int8_t rx_ret = GC080X_ERR_UNDEFINED;
    int8_t tx_ret = GC080X_ERR_UNDEFINED;

    for (i = 0; i < E100_LO_LOCK_CHECK_RETRIES; ++i) {
        usleep(E100_LO_LOCK_CHECK_INTERVAL_US);
        rx_ret = gc080x_api_sx_lock_det(adapter->phy.dev_handle, SX_RX);
        tx_ret = gc080x_api_sx_lock_det(adapter->phy.dev_handle, SX_TX);
        if (rx_ret == 0 && tx_ret == 0) {
            break;
        }
    }

    if (rx_lock_ret != NULL) {
        *rx_lock_ret = rx_ret;
    }
    if (tx_lock_ret != NULL) {
        *tx_lock_ret = tx_ret;
    }

    return (rx_ret == 0 && tx_ret == 0) ? 0 : -1;
}

static int e100_rf_restore_rx_gain_after_lo_switch(e100_rf_adapter_t *adapter)
{
    int gain_ret;

    if (adapter->phy.config.cfg_basic.rx_gctrl_cfg.basic.cfg_agc_mode != MANUAL_CTRL) {
        return 0;
    }

    if (e100_rf_is_rx_channel_enabled(adapter, TRX_CHN1)) {
        gain_ret = e100_rf_set_rx_gain(adapter, TRX_CHN1, adapter->rx_gain_index[TRX_CHN1]);
        if (gain_ret != 0) {
            gc080x_print("LO switch restore RX1 gain failed: %d\n", gain_ret);
            return gain_ret;
        }
    }

    if (e100_rf_is_rx_channel_enabled(adapter, TRX_CHN2)) {
        gain_ret = e100_rf_set_rx_gain(adapter, TRX_CHN2, adapter->rx_gain_index[TRX_CHN2]);
        if (gain_ret != 0) {
            gc080x_print("LO switch restore RX2 gain failed: %d\n", gain_ret);
            return gain_ret;
        }
    }

    return 0;
}

static int e100_rf_switch_lo_freq(e100_rf_adapter_t *adapter, uint64_t rx_hz, uint64_t tx_hz)
{
    int ret;
    int fastlock_ret;
    int8_t rx_lock_ret = GC080X_ERR_UNDEFINED;
    int8_t tx_lock_ret = GC080X_ERR_UNDEFINED;
    ensm_state_e state_before;
    ensm_state_e state_after;

    if (adapter->phy.config.cfg_basic.rx_flo_hz == rx_hz
        && adapter->phy.config.cfg_basic.tx_flo_hz == tx_hz) {
        return 0;
    }

    state_before = gc080x_api_ensm_state_get(adapter->phy.dev_handle);
    gc080x_print(
        "LO switch request: rx=%llu -> %llu, tx=%llu -> %llu, sample_rate=%u, ensm_before=%d\n",
        (unsigned long long)adapter->phy.config.cfg_basic.rx_flo_hz,
        (unsigned long long)rx_hz,
        (unsigned long long)adapter->phy.config.cfg_basic.tx_flo_hz,
        (unsigned long long)tx_hz,
        adapter->sample_rate,
        (int)state_before);

    if (adapter->phy.config.cfg_basic.mode <= CH1_CH2_FDD) {
        fastlock_ret = gc080x_api_fastlock_2lo_switch(&adapter->phy, rx_hz, tx_hz);
        gc080x_print("LO switch fastlock_2lo ret=%d\n", fastlock_ret);
    } else {
        fastlock_ret = gc080x_api_fastlock_1lo_switch(&adapter->phy, rx_hz);
        gc080x_print("LO switch fastlock_1lo ret=%d\n", fastlock_ret);
    }

    ret = fastlock_ret;
    if (fastlock_ret == 0) {
        /*
         * Fastlock returning 0 does not guarantee the synthesizer has really
         * re-locked. Verify both LOs and fail directly when lock detection
         * says the switch did not settle.
         */
        ret = e100_rf_check_lo_lock(adapter, &rx_lock_ret, &tx_lock_ret);
        gc080x_print("LO switch post-fastlock lock_det: sxrx=%d, sxtx=%d\n",
                     (int)rx_lock_ret, (int)tx_lock_ret);
        if (ret != 0) {
            gc080x_print("LO switch fastlock lock check failed, falling back to full band switch\n");
        }
    }

    if (ret != 0) {
        if (adapter->phy.config.cfg_basic.mode <= CH1_CH2_FDD) {
            ret = gc080x_api_fastlock_2lo_mode_set(&adapter->phy, NORMAL_LOCK);
        } else {
            ret = gc080x_api_fastlock_1lo_mode_set(&adapter->phy, NORMAL_LOCK);
        }
        if (ret != 0) {
            gc080x_print("LO switch fallback normal-lock config failed: %d\n", ret);
        } else {
            ret = gc080x_api_band_switch(
                &adapter->phy,
                rx_hz,
                tx_hz,
                adapter->rx_port,
                adapter->tx_port,
                ENA_OFF);
            gc080x_print("LO switch full band_switch ret=%d\n", ret);
        }

        if (ret == 0) {
            ret = gc080x_api_ensm_state_spi_set(adapter->phy.dev_handle, FDD);
        }
        if (ret == 0) {
            usleep(E100_LO_FULL_SWITCH_SETTLE_US);
            ret = e100_rf_check_lo_lock(adapter, &rx_lock_ret, &tx_lock_ret);
            gc080x_print("LO switch post-fallback lock_det: sxrx=%d, sxtx=%d\n",
                         (int)rx_lock_ret, (int)tx_lock_ret);
        }
    }

    if (ret == 0) {
        adapter->phy.config.cfg_basic.rx_flo_hz = rx_hz;
        adapter->phy.config.cfg_basic.tx_flo_hz = tx_hz;

        ret = e100_rf_restore_rx_gain_after_lo_switch(adapter);

        state_after = gc080x_api_ensm_state_get(adapter->phy.dev_handle);
        gc080x_print(
            "LO switch success: rx=%llu, tx=%llu, ensm_after=%d, sxrx_lock=%d, sxtx_lock=%d\n",
            (unsigned long long)adapter->phy.config.cfg_basic.rx_flo_hz,
            (unsigned long long)adapter->phy.config.cfg_basic.tx_flo_hz,
            (int)state_after,
            (int)rx_lock_ret,
            (int)tx_lock_ret);
    } else {
        state_after = gc080x_api_ensm_state_get(adapter->phy.dev_handle);
        gc080x_print(
            "LO switch failed: ret=%d, request_rx=%llu, request_tx=%llu, current_rx=%llu, current_tx=%llu, ensm_after=%d\n",
            ret,
            (unsigned long long)rx_hz,
            (unsigned long long)tx_hz,
            (unsigned long long)adapter->phy.config.cfg_basic.rx_flo_hz,
            (unsigned long long)adapter->phy.config.cfg_basic.tx_flo_hz,
            (int)state_after);
    }

    
    e100_rf_lvds_if_rst(adapter);

    return ret;
}

int e100_rf_set_rx_lo(e100_rf_adapter_t *adapter, uint64_t freq_hz)
{
    if (adapter == NULL) {
        return -1;
    }

    return e100_rf_switch_lo_freq(adapter, freq_hz, adapter->phy.config.cfg_basic.tx_flo_hz);
}

int e100_rf_set_tx_lo(e100_rf_adapter_t *adapter, uint64_t freq_hz)
{
    if (adapter == NULL) {
        return -1;
    }

    return e100_rf_switch_lo_freq(adapter, adapter->phy.config.cfg_basic.rx_flo_hz, freq_hz);

}

int e100_rf_set_sample_rate(e100_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    if (adapter == NULL) {
        return -1;
    }

    return e100_rf_set_sample_rate_internal(adapter, sample_rate_hz, true);
}

int e100_rf_set_rx_gain(e100_rf_adapter_t *adapter, trx_chn_e chn, uint8_t index)
{
    rx_gctrl_cfg_t *gctrl_cfg;
    uint8_t lmt_index;
    uint8_t lpf_index;

    if (adapter == NULL) {
        return -1;
    }

    adapter->rx_gain_index[chn] = index;

    /*
     * Frequency changes can rebuild or re-apply gain-related state from
     * phy.config.cfg_basic.rx_gctrl_cfg. If we only touch the live gain
     * register here, a later LO/sample-rate transition may restore the default
     * init_index. Keep the config-side init gain in sync with the user's last
     * manual setting so frequency changes preserve RX gain.
     */
    gctrl_cfg = &adapter->phy.config.cfg_basic.rx_gctrl_cfg;
    if (gctrl_cfg->basic.cfg_gain_table_mode == RX_GCTRL_FULL_TABLE) {
        if (index > gctrl_cfg->gain_full.max_index) {
            index = gctrl_cfg->gain_full.max_index;
        }
        gctrl_cfg->gain_full.init_index = index;
        return gc080x_api_rx_mgc_full_gain_set(adapter->phy.dev_handle, chn, index);
    } else {
        lmt_index = index / 6u;
        if (lmt_index > gctrl_cfg->gain_split.cfg_split_lmt_index_limit) {
            lmt_index = gctrl_cfg->gain_split.cfg_split_lmt_index_limit;
        }
        lpf_index = (uint8_t)(index - (lmt_index * 6u));
        if (lpf_index > 12u) {
            lpf_index = 12u;
        }

        gctrl_cfg->gain_split.cfg_split_init_lna_index = 0u;
        gctrl_cfg->gain_split.cfg_split_init_lmt_index = lmt_index;
        gctrl_cfg->gain_split.cfg_split_init_lpf_index = lpf_index;
        return gc080x_api_rx_mgc_split_gain_set(adapter->phy.dev_handle, chn, lmt_index, lpf_index);
    }
}

int e100_rf_set_tx_attenuation(e100_rf_adapter_t *adapter, trx_chn_e chn, uint8_t attenuation_db)
{
    uint8_t pa_index;
    uint8_t bb_index;
    int ret;

    if (adapter == NULL) {
        return -1;
    }

    adapter->tx_atten_user[chn] = attenuation_db;

    pa_index = attenuation_db / 3u;
    if (pa_index > 8u) {
        pa_index = 8u;
    }
    bb_index = (uint8_t)(attenuation_db - (pa_index * 3u));
    if (bb_index > 24u) {
        bb_index = 24u;
    }

    adapter->phy.config.cfg_basic.tx_gctrl_cfg.init_pa_index = pa_index;
    adapter->phy.config.cfg_basic.tx_gctrl_cfg.init_bb_index = bb_index;

    ret = gc080x_api_tx_pa_atten_set(adapter->phy.dev_handle, pa_index);
    if (ret != 0) {
        return ret;
    }

    (void)chn;
    return gc080x_api_tx_bb_atten_set(adapter->phy.dev_handle, bb_index);
}

int e100_rf_get_rssi(e100_rf_adapter_t *adapter, trx_chn_e chn, int16_t *rssi_p125db)
{
    if (adapter == NULL || rssi_p125db == NULL) {
        return -1;
    }

    return gc080x_api_rx_rssi_get(adapter->phy.dev_handle, chn, 1u, rssi_p125db);
}

void e100_rf_lvds_if_rst(e100_rf_adapter_t *adapter){

    gc080x_linux_set_tx_reset(&adapter->hw, 0u);
    gc080x_linux_set_tx_reset(&adapter->hw, 1u);
    usleep(10);
    gc080x_linux_set_tx_reset(&adapter->hw, 0u);
}

static int e100_rf_lvds_calibrate_current_sample_rate(e100_rf_adapter_t *adapter)
{
    int ret;

    ret = gc080x_linux_set_idelay(&adapter->hw, E100_LVDS_DEFAULT_IDELAY);
    if (ret != 0) {
        return ret;
    }

    ret = gc080x_linux_set_tx_reset(&adapter->hw, 1u);
    if (ret != 0) {
        return ret;
    }

    ret = e100_rf_lvds_rx_calibrate(adapter);
    if (ret != 0) {
        (void)gc080x_linux_set_tx_reset(&adapter->hw, 0u);
        return ret;
    }

    usleep(100u);

    ret = gc080x_linux_set_tx_reset(&adapter->hw, 0u);
    if (ret != 0) {
        return ret;
    }
    usleep(100u);

    ret = e100_rf_lvds_tx_calibrate(adapter);
    if (ret != 0) {
        return ret;
    }

    adapter->lvds_cal_valid = 1u;
    return e100_rf_store_lvds_profile_for_rate(adapter, adapter->sample_rate);
}

int e100_rf_lvds_calibrate(e100_rf_adapter_t *adapter)
{
    uint32_t original_sample_rate;
    const uint32_t reference_sample_rate_hz = E100_RF_LVDS_REFERENCE_SAMPLE_RATE_HZ;
    int restore_ret;
    int ret = 0;

    TRACE_STAGE("rf: lvds_calibrate: enter");
    if (adapter == NULL) {
        return -1;
    }

    if (!e100_rf_is_lvds_mode(adapter)) {
        TRACE_STAGE("rf: lvds_calibrate: skip non-lvds mode");
        return 0;
    }

    if (adapter->phy.config.cfg_basic.mode != CH1_FDD &&
        adapter->phy.config.cfg_basic.mode != CH1_CH2_FDD) {
        gc080x_print("skip LVDS calibration for unsupported mode %d\n", adapter->phy.config.cfg_basic.mode);
        return 0;
    }

    original_sample_rate = adapter->sample_rate;
    TRACE_STAGE("rf: lvds_calibrate: original_sample_rate=%u reference=%u",
                original_sample_rate,
                reference_sample_rate_hz);

    /*
     * Calibrate LVDS once at the highest GC080x base rate and reuse that delay
     * pair for every base-rate slot. Runtime switching still goes through the
     * per-rate lookup path, but the whole table resolves to the 122.88 MSPS
     * reference result.
     */
    gc080x_print("LVDS calibration start: sample_rate=%u\n", reference_sample_rate_hz);
    TRACE_STAGE("rf: lvds_calibrate: before set reference sample rate");
    ret = e100_rf_set_sample_rate_internal(adapter, reference_sample_rate_hz, false);
    TRACE_STAGE("rf: lvds_calibrate: after set reference sample rate ret=%d", ret);
    if (ret == 0) {
        TRACE_STAGE("rf: lvds_calibrate: before calibrate current sample rate");
        ret = e100_rf_lvds_calibrate_current_sample_rate(adapter);
        TRACE_STAGE("rf: lvds_calibrate: after calibrate current sample rate ret=%d", ret);
    }
    if (ret == 0) {
        TRACE_STAGE("rf: lvds_calibrate: before fill all profiles");
        ret = e100_rf_fill_all_lvds_profiles_from_current(adapter);
        TRACE_STAGE("rf: lvds_calibrate: after fill all profiles ret=%d", ret);
    }
    if (ret != 0) {
        gc080x_print("LVDS calibration failed: sample_rate=%u ret=%d\n",
                     reference_sample_rate_hz,
                     ret);
    }

    TRACE_STAGE("rf: lvds_calibrate: before restore original sample rate");
    restore_ret = e100_rf_set_sample_rate_internal(adapter, original_sample_rate, false);
    TRACE_STAGE("rf: lvds_calibrate: after restore original sample rate ret=%d", restore_ret);
    if (restore_ret != 0 && ret == 0) {
        ret = restore_ret;
    }

    if (ret == 0 || e100_rf_has_lvds_profile(adapter, original_sample_rate)) {
        TRACE_STAGE("rf: lvds_calibrate: before apply original lvds profile");
        restore_ret = e100_rf_apply_lvds_calibration_for_rate(adapter, original_sample_rate);
        TRACE_STAGE("rf: lvds_calibrate: after apply original lvds profile ret=%d", restore_ret);
        if (restore_ret != 0 && ret == 0) {
            ret = restore_ret;
        }
    } else {
        adapter->lvds_cal_valid = 0u;
    }

    TRACE_STAGE("rf: lvds_calibrate: exit ret=%d", ret);
    return ret;
}
