#include "legacy_rf_adapter.h"

#include "custom_cfg.h"
#include "digtal.h"
#include "driver.h"
#include "efuse.h"
#include "main_init.h"
#include "qec_chip.h"
#include "spi_rw.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define LEGACY_FPGA_TX_RESET_PULSE_US 10u
#define LEGACY_FPGA_TX_RESET_SETTLE_US 100u
#define LEGACY_FIR_TAP_COUNT 128
#define LEGACY_FIR_UNIQUE_COEFF_COUNT (LEGACY_FIR_TAP_COUNT / 2)

/* The V25 E100 profile uses this 128-tap wideband FIR at every supported
 * sample rate.  Keep the coefficients local and copy them before calling the
 * old API: its writer converts negative values in-place. */
static const int16_t g_legacy_wideband_fir[LEGACY_FIR_UNIQUE_COEFF_COUNT] = {
    -1, 1, 2, -1, -4, 0, 6, 3, -7, -8, 5, 14, 1, -18, -11, 18,
    23, -12, -36, -3, 43, 26, -41, -52, 24, 76, 8, -88, -54, 80, 104, -44,
    -146, -19, 163, 103, -143, -192, 74, 262, 41, -288, -190, 247, 345, -122,
    -468, -86, 514, 357, -441, -651, 213, 911, 196, -1059, -804, 995, 1654,
    -541, -2952, -890, 6269, 12978
};

static uint32_t legacy_rf_wideband_fir_hash(void)
{
    uint32_t hash = 2166136261u;
    size_t i;

    for (i = 0; i < LEGACY_FIR_UNIQUE_COEFF_COUNT; ++i) {
        /* Hash the signed coefficient as the readback function hashes the
         * corresponding 16-bit LUT word. */
        uint16_t raw = (uint16_t)g_legacy_wideband_fir[i];
        hash ^= raw;
        hash *= 16777619u;
    }
    return hash;
}

static const char *legacy_rf_lut_version(int chip_version)
{
    switch (chip_version) {
    case CHIP_VERSION_D1:
        return LUT_VERSION_D1;
    case CHIP_VERSION_D2:
        return LUT_VERSION_D2F1;
    case CHIP_VERSION_E1:
        return LUT_VERSION_E1;
    case CHIP_VERSION_GSREDA1:
    case CHIP_VERSION_GSREDB1:
        return LUT_VERSION_GSREDA1B1;
    default:
        return "unknown";
    }
}

static void legacy_rf_configure_bandwidth_loop(legacy_rf_adapter_t *adapter,
                                                BANDWITH_ENUM initial_bandwidth)
{
    size_t dst = 0;
    size_t i;

    /* The old API requires the active bandwidth to be the last entry. */
    for (i = 0; i < legacy_rate_profile_count(); ++i) {
        const legacy_rate_profile_t *profile = legacy_rate_profile_at(i);
        if (profile->bandwidth != initial_bandwidth) {
            adapter->bandwidth_loop[dst] = profile->bandwidth;
            adapter->custom_bandwidth_loop[dst] =
                profile->target_analog_bandwidth_hz;
            dst++;
        }
    }
    adapter->bandwidth_loop[dst] = initial_bandwidth;
    adapter->custom_bandwidth_loop[dst] =
        legacy_rate_profile_from_bandwidth(initial_bandwidth)
            ->target_analog_bandwidth_hz;
    adapter->config.bandwidthswitch_flag = 1;
    adapter->config.bandwidthswitch_length = LEGACY_RATE_PROFILE_COUNT;
    adapter->config.pBandwidthloop = adapter->bandwidth_loop;
    adapter->config.bandwidthswitch_custom_bw_flag = 1;
    adapter->config.pCustomBandwidthloop = adapter->custom_bandwidth_loop;
    adapter->config.rx_dc_bandwidth_cache_flag = 1;
}

static void legacy_rf_lvds_if_reset(legacy_rf_adapter_t *adapter)
{
    /* Match the V25 E100 pulse on AXI offset 0x20.  In the current FPGA RTL
     * this resets the TX valid generator/FIFO/serializer only; the RX LVDS
     * deserializer is reset exclusively by the global radio reset. */
    printf("legacy FPGA TX reset pulse: reg=0x%02x sequence=0->1->0 "
           "pulse_us=%u\n",
           REG_TX_RST, LEGACY_FPGA_TX_RESET_PULSE_US);
    hal_fpga_write_reg(&adapter->phy, REG_TX_RST, 0u);
    hal_fpga_write_reg(&adapter->phy, REG_TX_RST, 1u);
    usleep(LEGACY_FPGA_TX_RESET_PULSE_US);
    hal_fpga_write_reg(&adapter->phy, REG_TX_RST, 0u);
    usleep(LEGACY_FPGA_TX_RESET_SETTLE_US);
    printf("legacy FPGA TX reset complete: reg=0x%02x readback=0x%08x\n",
           REG_TX_RST,
           hal_fpga_read_reg(&adapter->phy, REG_TX_RST));
    fflush(stdout);
}

static void legacy_rf_log_tx_qec_state(legacy_rf_adapter_t *adapter,
                                       const char *reason)
{
    rf_chip_phy_t *phy;
    int dc_i;
    int dc_q;
    int active_dc_i;
    int active_dc_q;
    unsigned int reg_200;
    unsigned int reg_240;
    unsigned int reg_241;
    unsigned int reg_244;
    unsigned int reg_245;
    unsigned int reg_0c1;
    unsigned int reg_0cb;

    if (adapter == NULL) {
        return;
    }
    phy = &adapter->phy;
    dc_i = phy->tx_qec[TRX_CHN1][0].dc_i;
    dc_q = phy->tx_qec[TRX_CHN1][0].dc_q;
    reg_200 = hal_spi_read_reg(phy, 0x200);
    reg_240 = hal_spi_read_reg(phy, 0x240);
    reg_241 = hal_spi_read_reg(phy, 0x241);
    reg_244 = hal_spi_read_reg(phy, 0x244);
    reg_245 = hal_spi_read_reg(phy, 0x245);
    reg_0c1 = hal_spi_read_reg(phy, 0x0c1);
    reg_0cb = hal_spi_read_reg(phy, 0x0cb);
    active_dc_i = (int16_t)((reg_241 << 8) | reg_240);
    active_dc_q = (int16_t)((reg_245 << 8) | reg_244);
    printf("legacy TX QEC/LOL state: reason=%s flag=%d lut_dc_i=%d "
           "lut_dc_q=%d reg200=0x%02x reg0c1=0x%02x reg0cb=0x%02x "
           "active_dc_i=%d active_dc_q=%d\n",
           reason != NULL ? reason : "unknown",
           phy->tx_qec_flag[TRX_CHN1], dc_i, dc_q, reg_200,
           reg_0c1, reg_0cb,
           active_dc_i, active_dc_q);
    fflush(stdout);
}

/* The bandwidth FSM may leave the live TX DC/QEC words out of sync with the
 * calibrated LUT cache.  Restore the calibrated channel-1 DC/QEC words
 * without starting a disruptive, online QEC measurement. */
static void legacy_rf_restore_tx_qec_dc(legacy_rf_adapter_t *adapter,
                                        const char *reason)
{
    if (adapter == NULL || adapter->phy.tx_qec_flag[TRX_CHN1] == 0) {
        return;
    }
    real_time_update_tx_qec(&adapter->phy, TRX_CHN1,
                            &adapter->phy.tx_qec[TRX_CHN1][0]);
    legacy_rf_log_tx_qec_state(adapter, reason);
}

static int legacy_rf_lock_status_unlocked(legacy_rf_adapter_t *adapter,
                                           int *rx_vctrl_mv,
                                           int *tx_vctrl_mv)
{
    int rx_voltage = 0;
    int tx_voltage = 0;
    int rx_ret;
    int tx_ret;

    rx_ret = sxtrx_lock_status(&adapter->phy, RX_DIR, &rx_voltage);
    tx_ret = sxtrx_lock_status(&adapter->phy, TX_DIR, &tx_voltage);

    if (rx_vctrl_mv != NULL) {
        *rx_vctrl_mv = rx_voltage;
    }
    if (tx_vctrl_mv != NULL) {
        *tx_vctrl_mv = tx_voltage;
    }

    return (rx_ret == 0 && tx_ret == 0) ? 0 : -EIO;
}

/* Runtime rate changes must not start LVDS calibration or turn PRBS
 * diagnostics into a transaction failure.  Preserve the single delay found
 * during gc080x_init(), matching the original legacy API behaviour. */
static void legacy_rf_lvds_apply_fixed(legacy_rf_adapter_t *adapter,
                                        const legacy_rate_profile_t *profile)
{
    if (adapter == NULL || profile == NULL ||
        adapter->lvds_fixed_valid == 0u) {
        return;
    }

    adapter->phy.lvds_rx = adapter->lvds_fixed_rx;
    adapter->phy.lvds_tx = adapter->lvds_fixed_tx;
    hal_spi_write_reg(&adapter->phy, 0x06a, adapter->lvds_fixed_rx);
    hal_spi_write_reg(&adapter->phy, 0x06b, adapter->lvds_fixed_tx);
    printf("legacy LVDS fixed delay reused: rate=%u rx=0x%02x tx=0x%02x "
           "calibration=skipped prbs_gate=disabled\n",
           profile->sample_rate_hz,
           adapter->lvds_fixed_rx, adapter->lvds_fixed_tx);
}

static void legacy_rf_log_rate_registers(legacy_rf_adapter_t *adapter,
                                          const legacy_rate_profile_t *profile)
{
    static const unsigned short core_regs[] = {
        0x003, 0x005, 0x009, 0x00a, 0x0de, 0x604, 0x6f0, 0x79f
    };
    unsigned int prbs_ch1;
    unsigned int prbs_ch2;
    unsigned long full_3db_hz;
    size_t i;

    full_3db_hz = (unsigned long)profile->target_analog_bandwidth_hz;
    printf("legacy rate path: rate=%u bw=%d analog_3db_full=%lu "
           "rx_os=%u tx_os=%u rx_filter=0x%02x rx_fir=0x%02x "
           "tx_filter=0x%02x intf_div=0x%02x lvds_delay=0x%02x/0x%02x\n",
           profile->sample_rate_hz,
           (int)profile->bandwidth,
           full_3db_hz,
           profile->rx_oversample_ratio,
           profile->tx_oversample_ratio,
           hal_spi_read_reg(&adapter->phy, 0x003),
           hal_spi_read_reg(&adapter->phy, 0x005),
           hal_spi_read_reg(&adapter->phy, 0x79f),
           hal_spi_read_reg(&adapter->phy, 0x0de),
           hal_spi_read_reg(&adapter->phy, 0x06a),
           hal_spi_read_reg(&adapter->phy, 0x06b));

    printf("legacy rate snapshot core:");
    for (i = 0; i < sizeof(core_regs) / sizeof(core_regs[0]); ++i) {
        printf(" %03x=%02x", core_regs[i],
               hal_spi_read_reg(&adapter->phy, core_regs[i]));
    }
    printf("\nlegacy rate snapshot RX 651..65b:");
    for (i = 0x651; i <= 0x65b; ++i) {
        printf(" %03zx=%02x", i,
               hal_spi_read_reg(&adapter->phy, (unsigned short)i));
    }
    printf("\nlegacy rate snapshot RX 66f..679:");
    for (i = 0x66f; i <= 0x679; ++i) {
        printf(" %03zx=%02x", i,
               hal_spi_read_reg(&adapter->phy, (unsigned short)i));
    }
    prbs_ch1 = hal_fpga_read_reg(&adapter->phy, REG_CH1_PRBS_CHECKER);
    prbs_ch2 = hal_fpga_read_reg(&adapter->phy, REG_CH2_PRBS_CHECKER);
    printf("\nlegacy rate snapshot PRBS: ch1_raw=0x%08x status=%u matched=%u "
           "ch2_raw=0x%08x status=%u matched=%u\n",
           prbs_ch1, prbs_ch1 & 0x3u, (prbs_ch1 >> 4) & 0x1ffffu,
           prbs_ch2, prbs_ch2 & 0x3u, (prbs_ch2 >> 4) & 0x1ffffu);
    fflush(stdout);
}

static int legacy_rf_read_profile_fir_hash(legacy_rf_adapter_t *adapter,
                                            const legacy_rate_profile_t *profile,
                                            short dir,
                                            TRX_CHN_ENUM channel,
                                            uint32_t *checksum)
{
    unsigned short raw[LEGACY_FIR_UNIQUE_COEFF_COUNT];
    uint32_t hash = 2166136261u;
    int i;
    int ret;

    /* The 128-tap FIR is symmetric.  Only 64 independent coefficients are
     * stored per channel (32 LUT words); the next 32 words belong to CH2. */
    ret = DIG_FIR_FILTER_READ(&adapter->phy, dir, channel,
                              profile->bandwidth,
                              LEGACY_FIR_UNIQUE_COEFF_COUNT, raw);
    if (ret != 0) {
        return ret;
    }
    for (i = 0; i < LEGACY_FIR_UNIQUE_COEFF_COUNT; ++i) {
        hash ^= raw[i];
        hash *= 16777619u;
    }
    if (checksum != NULL) {
        *checksum = hash;
    }
    return 0;
}

static int legacy_rf_install_wideband_fir(legacy_rf_adapter_t *adapter,
                                           const legacy_rate_profile_t *profile,
                                           int activate_now)
{
    int rx_coeff[LEGACY_FIR_UNIQUE_COEFF_COUNT];
    int tx_coeff[LEGACY_FIR_UNIQUE_COEFF_COUNT];
    int manual_on;
    int i;
    int ret;

    if (adapter == NULL || profile == NULL) {
        return -EINVAL;
    }
    for (i = 0; i < LEGACY_FIR_UNIQUE_COEFF_COUNT; ++i) {
        rx_coeff[i] = g_legacy_wideband_fir[i];
        tx_coeff[i] = g_legacy_wideband_fir[i];
    }
    manual_on = activate_now ? 1 : 0;
    ret = DIG_FIR_FILTER_CFG(&adapter->phy, manual_on, RX_DIR, TRX_CHN1,
                             profile->bandwidth, LEGACY_FIR_TAP_COUNT,
                             rx_coeff, 1);
    if (ret == 0) {
        ret = DIG_FIR_FILTER_CFG(&adapter->phy, manual_on, TX_DIR, TRX_CHN1,
                                 profile->bandwidth, LEGACY_FIR_TAP_COUNT,
                                 tx_coeff, 1);
    }
    if (ret == 0 && activate_now) {
        /* The old API's automatic bandwidth FSM remains the owner of FIR
         * selection.  Manual mode is used only momentarily to make the
         * startup profile active; clearing it leaves the newly written LUT
         * coefficients in place for the next transition. */
        ret = DIG_FIR_FILTER_CFG_WITH_MANUAL(&adapter->phy, 0);
    }
    if (ret == 0) {
        printf("legacy wideband FIR installed: rate=%u bw=%d analog_target=%lu "
               "active=%d hash=0x%08x\n",
               profile->sample_rate_hz, (int)profile->bandwidth,
               (unsigned long)profile->target_analog_bandwidth_hz,
               activate_now, legacy_rf_wideband_fir_hash());
        fflush(stdout);
    }
    return ret;
}

/* Custom analog bandwidth is installed and RX-BW/DC calibrated inside the
 * cold-start bandwidth loop.  Runtime code must not rewrite those registers
 * while FDD is active; it only selects the calibrated target LUT entry. */
static int legacy_rf_log_precalibrated_analog(legacy_rf_adapter_t *adapter,
                                               const legacy_rate_profile_t *profile)
{
    if (adapter == NULL || profile == NULL) {
        return -EINVAL;
    }

    printf("legacy wideband analog selected: rate=%u bw=%d custom=%lu "
           "source=startup_calibrated_lut dc_cache=%u\n",
           profile->sample_rate_hz, (int)profile->bandwidth,
           (unsigned long)profile->target_analog_bandwidth_hz,
           adapter->phy.rx_dc_bw_cache_valid[profile->bandwidth][TRX_CHN1]);
    fflush(stdout);
    return adapter->phy.rx_dc_bw_cache_valid[profile->bandwidth][TRX_CHN1]
               ? 0 : -EIO;
}

/* Manual mode stays disabled and the bandwidth FSM selects coefficients from
 * TRX_BW_LUT.  Every profile uses the validated E100 wideband FIR. */
static int legacy_rf_verify_profile_fir(legacy_rf_adapter_t *adapter,
                                         const legacy_rate_profile_t *profile)
{
    uint32_t rx_hash = 0u;
    uint32_t tx_hash = 0u;
    uint32_t wide_hash;
    int reference_match;
    int ret;

    ret = DIG_FIR_FILTER_CFG_WITH_MANUAL(&adapter->phy, 0);
    if (ret == 0) {
        ret = legacy_rf_read_profile_fir_hash(adapter, profile, RX_DIR,
                                               TRX_CHN1, &rx_hash);
    }
    if (ret == 0) {
        ret = legacy_rf_read_profile_fir_hash(adapter, profile, TX_DIR,
                                               TRX_CHN1, &tx_hash);
    }
    if (ret == 0) {
        unsigned int manual_reg = hal_spi_read_reg(&adapter->phy, 0x00a);
        wide_hash = legacy_rf_wideband_fir_hash();
        reference_match = (rx_hash == wide_hash && tx_hash == wide_hash);

        printf("legacy FIR profile selected: rate=%u bw=%d unique_coeff=%d "
               "rx_hash=0x%08x tx_hash=0x%08x expected_rx=0x%08x "
               "expected_tx=0x%08x source=%s manual_reg=0x%02x "
               "profile_ref_match=%d\n",
               profile->sample_rate_hz, (int)profile->bandwidth,
               LEGACY_FIR_UNIQUE_COEFF_COUNT, rx_hash, tx_hash,
               wide_hash, wide_hash, "e100_wideband_lut",
               manual_reg, reference_match);
        fflush(stdout);
        if ((manual_reg & 0x80u) != 0u) {
            fprintf(stderr, "legacy FIR LUT selection failed: manual bit remains set\n");
            return -EIO;
        }
        if (!reference_match) {
            fprintf(stderr,
                    "legacy FIR readback mismatch: rate=%u rx=0x%08x "
                    "tx=0x%08x\n",
                    profile->sample_rate_hz, rx_hash, tx_hash);
            return -EIO;
        }
    }
    return ret;
}

int legacy_rf_init(legacy_rf_adapter_t *adapter, const chip_config_t *config)
{
    const legacy_rate_profile_t *initial_profile;
    int gc080x_temperature;
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    if (legacy_rate_profiles_validate() != 0) {
        return -EINVAL;
    }

    memset(adapter, 0, sizeof(*adapter));
    ret = pthread_mutex_init(&adapter->mutex, NULL);
    if (ret != 0) {
        return -ret;
    }

    adapter->config = (config != NULL) ? *config : g_phy_config[0];
    initial_profile = legacy_rate_profile_from_bandwidth(adapter->config.bandwith);
    if (initial_profile == NULL) {
        initial_profile = legacy_rate_profile_find(LEGACY_DEFAULT_SAMPLE_RATE_HZ);
        adapter->config.bandwith = initial_profile->bandwidth;
    }
    /* Keep the legacy calibration/logging view consistent before gc080x_init;
     * custom_cfg.c still carries the historical 92.16 MHz placeholder. */
    adapter->config.bb_sample_rate = initial_profile->sample_rate_hz;
    legacy_rf_configure_bandwidth_loop(adapter, initial_profile->bandwidth);

    ret = gc080x_spi_init();
    if (ret != 0) {
        pthread_mutex_destroy(&adapter->mutex);
        return -EIO;
    }
    adapter->hw_open = 1u;

    printf("legacy GC080X init: rate=%u bandwidth=%d xtal=%lu x4=%d rx_lo=%llu tx_lo=%llu\n",
           initial_profile->sample_rate_hz,
           (int)initial_profile->bandwidth,
           adapter->config.xtal_freq,
           (int)adapter->config.x4_enable,
           (unsigned long long)adapter->config.rx_flo,
           (unsigned long long)adapter->config.tx_flo);
    printf("legacy build features: lvds_stdout_trace=2 "
           "fir_bandwidth_lut_auto=1 sx_temp_recovery_v2=1 "
           "rate_lock_isolation=1 lvds_startup_only=1 "
           "lvds_runtime_prbs_gate=0 e100_wideband_all_rates=1 "
           "startup_custom_bw_cal=1 rx_dc_bw_cache=1 built=%s_%s\n",
           __DATE__, __TIME__);
    fflush(stdout);

    ret = gc080x_init(&adapter->phy, &adapter->config);
    if (ret != 0) {
        legacy_rf_deinit(adapter);
        return ret;
    }

    printf("legacy API identity: driver=%s chip_ver=%d lut=%s\n",
           DEVICE_VERSION, adapter->config.chip_ver,
           legacy_rf_lut_version(adapter->config.chip_ver));
    gc080x_temperature = chip_temp_get(&adapter->phy);
    printf("E206 GC080x temperature at init: estimate=%dC "
           "source=on_chip_auxadc\n", gc080x_temperature);
    fflush(stdout);

    /* The analog profiles and their RX DC tables were calibrated in the
     * startup bandwidth loop.  Install only the active digital FIR here; do
     * not rewrite analog filter registers in FDD. */
    ret = legacy_rf_install_wideband_fir(adapter, initial_profile, 1);
    if (ret == 0) {
        ret = legacy_rf_log_precalibrated_analog(adapter, initial_profile);
    }
    if (ret == 0) {
        ret = legacy_rf_verify_profile_fir(adapter, initial_profile);
    }
    if (ret != 0) {
        fprintf(stderr, "legacy initial FIR profile selection failed: %d\n", ret);
        legacy_rf_deinit(adapter);
        return ret;
    }

    hal_fpga_write_reg(&adapter->phy, REG_GC080X_INIT_DONE, 0u);
    hal_fpga_write_reg(&adapter->phy, REG_GC080X_INIT_DONE, 1u);
    adapter->sample_rate_hz = initial_profile->sample_rate_hz;
    adapter->config.bb_sample_rate = initial_profile->sample_rate_hz;
    adapter->lvds_fixed_rx = hal_spi_read_reg(&adapter->phy, 0x06a);
    adapter->lvds_fixed_tx = hal_spi_read_reg(&adapter->phy, 0x06b);
    adapter->lvds_fixed_valid = 1u;
    adapter->phy.lvds_rx = adapter->lvds_fixed_rx;
    adapter->phy.lvds_tx = adapter->lvds_fixed_tx;
    printf("legacy LVDS startup delay frozen: rx=0x%02x tx=0x%02x "
           "runtime_calibration=disabled\n",
           adapter->lvds_fixed_rx, adapter->lvds_fixed_tx);
    adapter->initialized = 1u;

    legacy_rf_log_rate_registers(adapter, initial_profile);
    legacy_rf_log_tx_qec_state(adapter, "startup");

    ret = legacy_rf_lock_status_unlocked(adapter, NULL, NULL);
    if (ret != 0) {
        fprintf(stderr, "legacy GC080X init completed but RX/TX SX lock check failed\n");
        legacy_rf_deinit(adapter);
        return ret;
    }
    return 0;
}

void legacy_rf_deinit(legacy_rf_adapter_t *adapter)
{
    if (adapter == NULL) {
        return;
    }
    adapter->initialized = 0u;
    if (adapter->hw_open != 0u) {
        gc080x_spi_exit();
        adapter->hw_open = 0u;
    }
    pthread_mutex_destroy(&adapter->mutex);
}

static void legacy_rf_log_sx_mmd(legacy_rf_adapter_t *adapter, int tx,
                                  uint64_t freq_hz)
{
    const unsigned short frac_base = tx ? 0x63c : 0x623;
    const unsigned short int_base = tx ? 0x63f : 0x626;
    const unsigned short ctrl_reg = tx ? 0x637 : 0x61e;
    const unsigned short enable_reg = tx ? 0x638 : 0x61f;
    uint32_t frac;
    uint32_t integer;

    frac = ((uint32_t)hal_spi_read_reg(&adapter->phy, frac_base) << 16) |
           ((uint32_t)hal_spi_read_reg(&adapter->phy, frac_base + 1) << 8) |
           (uint32_t)hal_spi_read_reg(&adapter->phy, frac_base + 2);
    integer = ((uint32_t)hal_spi_read_reg(&adapter->phy, int_base) << 8) |
              (uint32_t)hal_spi_read_reg(&adapter->phy, int_base + 1);

    printf("legacy %s SX MMD: freq=%llu int=%u frac=0x%06x "
           "ctrl=0x%02x enable=0x%02x ref=%lu x4=%d\n",
           tx ? "TX" : "RX", (unsigned long long)freq_hz,
           integer, frac,
           hal_spi_read_reg(&adapter->phy, ctrl_reg),
           hal_spi_read_reg(&adapter->phy, enable_reg),
           adapter->config.xtal_freq, (int)adapter->config.x4_enable);
    fflush(stdout);
}

/* V23R1 added this bounded three-step tracker for the documented case where
 * temperature moves SX Vctrl outside its valid range.  V1 can walk a large
 * part of the SCAP range and is not suitable for a synchronous UHD control
 * request; V2 tests only three compensation settings. */
static int legacy_rf_temperature_recover(legacy_rf_adapter_t *adapter, int tx,
                                          uint64_t freq_hz,
                                          int voltage_before_mv,
                                          int *voltage_after_mv)
{
    const TRX_ENUM dir = tx ? TX_DIR : RX_DIR;
    const unsigned short track_reg = tx ? 0x01a : 0x00f;
    int temperature;
    int track_ret;
    int lock_ret;
    int voltage_mv = voltage_before_mv;

    temperature = chip_temp_get(&adapter->phy);
    printf("legacy %s LO temperature recovery start: freq=%llu temp=%d "
           "vctrl=%d track_reg=0x%02x\n",
           tx ? "TX" : "RX", (unsigned long long)freq_hz,
           temperature, voltage_before_mv,
           hal_spi_read_reg(&adapter->phy, track_reg));
    fflush(stdout);

    track_ret = sx_temperature_track_v2(&adapter->phy, dir);
    lock_ret = sxtrx_lock_status(&adapter->phy, dir, &voltage_mv);
    if (voltage_after_mv != NULL) {
        *voltage_after_mv = voltage_mv;
    }

    printf("legacy %s LO temperature recovery complete: freq=%llu "
           "track_ret=%d lock_ret=%d vctrl=%d track_reg=0x%02x\n",
           tx ? "TX" : "RX", (unsigned long long)freq_hz,
           track_ret, lock_ret, voltage_mv,
           hal_spi_read_reg(&adapter->phy, track_reg));
    fflush(stdout);

    if (track_ret != 0) {
        return track_ret;
    }
    return lock_ret;
}

int legacy_rf_set_sample_rate(legacy_rf_adapter_t *adapter, uint32_t sample_rate_hz)
{
    const legacy_rate_profile_t *target;
    const legacy_rate_profile_t *previous;
    int before_rx_mv = 0;
    int before_tx_mv = 0;
    int after_rx_mv = 0;
    int after_tx_mv = 0;
    int before_lock;
    int before_rx_lock;
    int before_tx_lock;
    int after_rx_lock = 0;
    int after_tx_lock = 0;
    int recover_ret;
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    target = legacy_rate_profile_find(sample_rate_hz);
    if (target == NULL) {
        return -EINVAL;
    }

    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    if (adapter->sample_rate_hz == sample_rate_hz) {
        pthread_mutex_unlock(&adapter->mutex);
        return 0;
    }

    previous = legacy_rate_profile_find(adapter->sample_rate_hz);
    before_rx_lock = sxtrx_lock_status(&adapter->phy, RX_DIR, &before_rx_mv);
    before_tx_lock = sxtrx_lock_status(&adapter->phy, TX_DIR, &before_tx_mv);

    /* A temperature-induced SX unlock is independent of the baseband-rate
     * transaction. Try the bounded legacy tracker before touching the
     * bandwidth FSM. Previously this recovery existed only in set_lo(), so
     * every otherwise-successful rate switch was rejected when one LO had
     * already drifted out of range. */
    if (before_rx_lock != 0) {
        recover_ret = legacy_rf_temperature_recover(adapter, 0,
                                                     adapter->config.rx_flo,
                                                     before_rx_mv,
                                                     &before_rx_mv);
        if (recover_ret == 0) {
            before_rx_lock = 0;
        }
    }
    if (before_tx_lock != 0) {
        recover_ret = legacy_rf_temperature_recover(adapter, 1,
                                                     adapter->config.tx_flo,
                                                     before_tx_mv,
                                                     &before_tx_mv);
        if (recover_ret == 0) {
            before_tx_lock = 0;
        }
    }
    before_lock = (before_rx_lock == 0 && before_tx_lock == 0) ? 0 : -EIO;
    printf("legacy rate switch: %u -> %u, bw=%d -> %d, "
           "lock_before=%d rx_status=%d tx_status=%d "
           "vctrl_rx=%d vctrl_tx=%d\n",
           adapter->sample_rate_hz,
           sample_rate_hz,
           previous != NULL ? (int)previous->bandwidth : -1,
           (int)target->bandwidth,
           before_lock,
           before_rx_lock,
           before_tx_lock,
           before_rx_mv,
           before_tx_mv);

    /* Legacy calibration and LVDS diagnostics consume this field. Publish
     * the target rate before entering the bandwidth FSM, and restore it with
     * the old bandwidth if the transaction is rolled back. */
    adapter->config.bb_sample_rate = target->sample_rate_hz;

    /* Manual FIR would prevent the bandwidth FSM from selecting the target
     * profile.  Match the original API by returning control to TRX_BW_LUT
     * before entering the bandwidth transition. */
    ret = legacy_rf_install_wideband_fir(adapter, target, 0);
    if (ret == 0) {
        ret = DIG_FIR_FILTER_CFG_WITH_MANUAL(&adapter->phy, 0);
    }
    if (ret == 0) {
        ret = rf_bandwith_change(&adapter->phy, target->bandwidth);
    }
    if (ret == 0) {
        legacy_rf_restore_tx_qec_dc(adapter, "sample-rate");
    }
    if (ret == 0) {
        ret = legacy_rf_verify_profile_fir(adapter, target);
    }
    if (ret == 0) {
        ret = legacy_rf_log_precalibrated_analog(adapter, target);
    }
    if (ret == 0) {
        legacy_rf_lvds_apply_fixed(adapter, target);
        /* The bandwidth change also changes the TX LVDS/data-clock ratio.
         * Restart the FPGA-side valid generator, async FIFO and serializer
         * only after the calibrated fixed delays have been restored. */
        legacy_rf_lvds_if_reset(adapter);
    }
    if (ret == 0) {
        after_rx_lock = sxtrx_lock_status(&adapter->phy, RX_DIR, &after_rx_mv);
        after_tx_lock = sxtrx_lock_status(&adapter->phy, TX_DIR, &after_tx_mv);

        if (after_rx_lock != 0) {
            recover_ret = legacy_rf_temperature_recover(adapter, 0,
                                                         adapter->config.rx_flo,
                                                         after_rx_mv,
                                                         &after_rx_mv);
            if (recover_ret == 0) {
                after_rx_lock = 0;
            }
        }
        if (after_tx_lock != 0) {
            recover_ret = legacy_rf_temperature_recover(adapter, 1,
                                                         adapter->config.tx_flo,
                                                         after_tx_mv,
                                                         &after_tx_mv);
            if (recover_ret == 0) {
                after_tx_lock = 0;
            }
        }

        /* Only attribute a lock failure to this rate transaction when a side
         * that was healthy before the switch became unhealthy afterwards.
         * A pre-existing unlock remains visible but must not undo a
         * successfully-applied sample-rate/FIR/LVDS profile. */
        if ((before_rx_lock == 0 && after_rx_lock != 0) ||
            (before_tx_lock == 0 && after_tx_lock != 0)) {
            ret = -EIO;
        } else if (after_rx_lock != 0 || after_tx_lock != 0) {
            fprintf(stderr,
                    "legacy rate switch warning: rate applied with "
                    "pre-existing SX unlock rx_status=%d tx_status=%d "
                    "vctrl=%d/%d\n",
                    after_rx_lock, after_tx_lock,
                    after_rx_mv, after_tx_mv);
        }
    }

    if (ret != 0) {
        fprintf(stderr,
                "legacy rate switch failed: target=%u ret=%d lock_after_vctrl=%d/%d; rolling back\n",
                sample_rate_hz, ret, after_rx_mv, after_tx_mv);
        if (previous != NULL) {
            adapter->config.bb_sample_rate = previous->sample_rate_hz;
            (void)DIG_FIR_FILTER_CFG_WITH_MANUAL(&adapter->phy, 0);
            (void)rf_bandwith_change(&adapter->phy, previous->bandwidth);
            (void)legacy_rf_verify_profile_fir(adapter, previous);
            (void)legacy_rf_log_precalibrated_analog(adapter, previous);
            legacy_rf_lvds_apply_fixed(adapter, previous);
            /* Rollback is another bandwidth/data-clock transition, so do
             * not leave the FPGA TX pipeline carrying state from the failed
             * target profile. */
            legacy_rf_lvds_if_reset(adapter);
        }
        pthread_mutex_unlock(&adapter->mutex);
        return ret;
    }

    adapter->sample_rate_hz = sample_rate_hz;
    legacy_rf_log_rate_registers(adapter, target);
    printf("legacy rate switch complete: rate=%u adc=%u dac=%u lvds=%u "
           "rx_status=%d tx_status=%d vctrl_rx=%d vctrl_tx=%d\n",
           target->sample_rate_hz,
           target->rx_adc_rate_hz,
           target->tx_dac_rate_hz,
           target->lvds_bit_rate_hz,
           after_rx_lock,
           after_tx_lock,
           after_rx_mv,
           after_tx_mv);
    pthread_mutex_unlock(&adapter->mutex);
    return 0;
}

static int legacy_rf_set_lo(legacy_rf_adapter_t *adapter, uint64_t freq_hz, int tx)
{
    uint64_t previous_rx_hz;
    uint64_t previous_tx_hz;
    int voltage_mv = 0;
    int temperature_before;
    int temperature_after;
    int lock_checked = 0;
    int programmed = 0;
    int ret;

    if (adapter == NULL || freq_hz == 0u) {
        return -EINVAL;
    }

    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }

    previous_rx_hz = adapter->config.rx_flo;
    previous_tx_hz = adapter->config.tx_flo;
    if ((tx ? previous_tx_hz : previous_rx_hz) == freq_hz) {
        pthread_mutex_unlock(&adapter->mutex);
        return 0;
    }

    temperature_before = chip_temp_get(&adapter->phy);
    printf("E206 legacy %s LO switch start: freq=%llu->%llu "
           "gc080x_temperature=%dC source=on_chip_auxadc\n",
           tx ? "TX" : "RX",
           (unsigned long long)(tx ? previous_tx_hz : previous_rx_hz),
           (unsigned long long)freq_hz, temperature_before);
    fflush(stdout);

    printf("legacy %s LO path=direct_sx_band_fsm: rx=%llu->%llu tx=%llu->%llu\n",
           tx ? "TX" : "RX",
           (unsigned long long)previous_rx_hz,
           (unsigned long long)(tx ? previous_rx_hz : freq_hz),
           (unsigned long long)previous_tx_hz,
           (unsigned long long)(tx ? freq_hz : previous_tx_hz));

    /* Match the field-proven F1 command path: program only the SX that
     * changed, then perform the explicit FDD -> ALERT -> FDD transition.  The
     * complete trx_lo_change() path is intentionally not used here because it
     * re-enters analog calibration while the E100 service is already running.
     */
    fsm_status_get_only(&adapter->phy);
    if (adapter->phy.st != AT_FSM_FDD && adapter->phy.st != AT_FSM_ALERT) {
        ret = -EIO;
    } else if (tx) {
        ret = sxtx_band_fsm(&adapter->phy, freq_hz,
                            adapter->config.core2_enable);
        programmed = (ret == 0);
    } else {
        ret = sxrx_band_fsm(&adapter->phy, freq_hz);
        programmed = (ret == 0);
    }
    if (ret == 0 && adapter->phy.st == AT_FSM_FDD) {
        ret = fdd_fsm_to_alert(&adapter->phy);
        if (ret == 0)
            ret = fsm_status_get(&adapter->phy, AT_FSM_ALERT);
    }
    if (ret == 0) {
        ret = fdd_alert_to_fsm(&adapter->phy);
        if (ret == 0)
            ret = fsm_status_get(&adapter->phy, AT_FSM_FDD);
    }
    if (ret == 0 && tx) {
        legacy_rf_restore_tx_qec_dc(adapter, "tx-lo");
    }
    if (ret == 0) {
        lock_checked = 1;
        ret = sxtrx_lock_status(&adapter->phy, tx ? TX_DIR : RX_DIR, &voltage_mv);
    }
    if (programmed) {
        legacy_rf_log_sx_mmd(adapter, tx, freq_hz);
    }
    if (ret != 0 && lock_checked) {
        ret = legacy_rf_temperature_recover(adapter, tx, freq_hz,
                                             voltage_mv, &voltage_mv);
    }
    if (ret != 0) {
        temperature_after = chip_temp_get(&adapter->phy);
        fprintf(stderr, "E206 legacy %s LO change failed: target=%llu "
                "vctrl=%d gc080x_temperature=%dC->%dC; rolling back\n",
                tx ? "TX" : "RX", (unsigned long long)freq_hz,
                voltage_mv, temperature_before, temperature_after);
        /* sxrx/sxtx update config before the hardware result is known. */
        adapter->config.rx_flo = previous_rx_hz;
        adapter->config.tx_flo = previous_tx_hz;
        if (programmed) {
            if (tx)
                (void)sxtx_band_fsm(&adapter->phy, previous_tx_hz,
                                    adapter->config.core2_enable);
            else
                (void)sxrx_band_fsm(&adapter->phy, previous_rx_hz);
            (void)fdd_fsm_to_alert(&adapter->phy);
            (void)fsm_status_get(&adapter->phy, AT_FSM_ALERT);
            (void)fdd_alert_to_fsm(&adapter->phy);
            (void)fsm_status_get(&adapter->phy, AT_FSM_FDD);
        }
        pthread_mutex_unlock(&adapter->mutex);
        return ret;
    }

    /* Keep the software state in step with the last confirmed hardware LO.
     * The full E100 compatibility facade uses these fields when it mirrors
     * state to the business server and when the next one-sided LO change
     * needs to preserve the other side. */
    if (tx) {
        adapter->config.tx_flo = freq_hz;
    } else {
        adapter->config.rx_flo = freq_hz;
    }

    temperature_after = chip_temp_get(&adapter->phy);
    printf("E206 legacy %s LO change complete: freq=%llu vctrl=%d "
           "gc080x_temperature=%dC->%dC source=on_chip_auxadc\n",
           tx ? "TX" : "RX", (unsigned long long)freq_hz, voltage_mv,
           temperature_before, temperature_after);
    pthread_mutex_unlock(&adapter->mutex);
    return 0;
}

int legacy_rf_set_rx_lo(legacy_rf_adapter_t *adapter, uint64_t freq_hz)
{
    return legacy_rf_set_lo(adapter, freq_hz, 0);
}

int legacy_rf_set_tx_lo(legacy_rf_adapter_t *adapter, uint64_t freq_hz)
{
    return legacy_rf_set_lo(adapter, freq_hz, 1);
}

int legacy_rf_set_rx_gain(legacy_rf_adapter_t *adapter, uint8_t gain_index)
{
    if (adapter == NULL || gain_index > 42u) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    rx_gain_mgc_full_tab_index_set(&adapter->phy, TRX_CHN1, (short)gain_index);
    pthread_mutex_unlock(&adapter->mutex);
    return 0;
}

int legacy_rf_set_tx_attenuation(legacy_rf_adapter_t *adapter, uint8_t attenuation_db)
{
    int ret;

    if (adapter == NULL || attenuation_db > 50u) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    ret = tx_atten_change(&adapter->phy, TRX_CHN1, attenuation_db, 1);
    if (ret == 0) {
        legacy_rf_restore_tx_qec_dc(adapter, "tx-attenuation");
    }
    pthread_mutex_unlock(&adapter->mutex);
    return ret;
}

int legacy_rf_set_tx_tone(legacy_rf_adapter_t *adapter, int enable, int tone_div64)
{
    int ret;

    if (adapter == NULL || tone_div64 < -64 || tone_div64 > 63) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    ret = fn_tx_send_tone(&adapter->phy, TRX_CHN1,
                          enable != 0, tone_div64);
    pthread_mutex_unlock(&adapter->mutex);
    return ret;
}

int legacy_rf_get_rssi(legacy_rf_adapter_t *adapter, int *rssi_value)
{
    if (adapter == NULL || rssi_value == NULL) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    *rssi_value = rx_rssi_get(&adapter->phy, TRX_CHN1);
    pthread_mutex_unlock(&adapter->mutex);
    return 0;
}

int legacy_rf_get_temperature(legacy_rf_adapter_t *adapter, int *temperature_c)
{
    if (adapter == NULL || temperature_c == NULL) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    *temperature_c = chip_temp_get(&adapter->phy);
    pthread_mutex_unlock(&adapter->mutex);
    return 0;
}

int legacy_rf_reset_lvds_if(legacy_rf_adapter_t *adapter)
{
    if (adapter == NULL) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    legacy_rf_lvds_if_reset(adapter);
    pthread_mutex_unlock(&adapter->mutex);
    return 0;
}

int legacy_rf_get_lock_status(legacy_rf_adapter_t *adapter,
                              int *rx_vctrl_mv,
                              int *tx_vctrl_mv)
{
    int ret;

    if (adapter == NULL) {
        return -EINVAL;
    }
    pthread_mutex_lock(&adapter->mutex);
    if (adapter->initialized == 0u) {
        pthread_mutex_unlock(&adapter->mutex);
        return -ENODEV;
    }
    ret = legacy_rf_lock_status_unlocked(adapter, rx_vctrl_mv, tx_vctrl_mv);
    pthread_mutex_unlock(&adapter->mutex);
    return ret;
}

rf_chip_phy_t *legacy_rf_phy(legacy_rf_adapter_t *adapter)
{
    return adapter != NULL ? &adapter->phy : NULL;
}

const legacy_rate_profile_t *legacy_rf_active_rate(const legacy_rf_adapter_t *adapter)
{
    return adapter != NULL ? legacy_rate_profile_find(adapter->sample_rate_hz) : NULL;
}
