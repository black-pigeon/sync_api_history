#include "./e100_rf_adapter.h"
#include "../include/axi_sdr_ctrl.h"

#include <math.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#define E100_DEFAULT_SAMPLE_RATE_HZ 15360000u
#define E100_DEFAULT_TX_LO_HZ 1000000000ULL
#define E100_DEFAULT_TX_ATTEN 45u
#define E100_DEFAULT_DDS_TONE_HZ 200000.0
#define E100_DEFAULT_CHIP_TONE_DIV64 1
#define E100_DEFAULT_LOG_PATH "e100_v25_dds_tone.log"

typedef enum tone_source {
    TONE_SOURCE_FPGA_DDS = 0,
    TONE_SOURCE_CHIP_TONE = 1,
} tone_source_t;

typedef struct tone_config {
    uint32_t sample_rate_hz;
    uint64_t tx_lo_hz;
    uint32_t tx_atten;
    double dds_tone_hz;
    int chip_tone_div64;
    tone_source_t source;
    char log_path[256];
} tone_config_t;

static volatile sig_atomic_t keep_running = 1;

static void signal_handler(int signum)
{
    (void)signum;
    keep_running = 0;
}

static uint32_t sample_rate_hb_enable_from_hz(uint32_t sample_rate_hz)
{
    switch (sample_rate_hz) {
    case 122880000u:
    case 61440000u:
    case 30720000u:
    case 15360000u:
    case 7680000u:
    case 3840000u:
    case 1920000u:
    case 46080000u:
    case 23040000u:
    case 11520000u:
    case 5760000u:
    case 80000000u:
    case 40000000u:
    case 20000000u:
    case 10000000u:
    case 5000000u:
    case 64000000u:
    case 32000000u:
    case 16000000u:
    case 8000000u:
    case 4000000u:
    case 2000000u:
        return 0u;
    default:
        return UINT32_MAX;
    }
}

static uint32_t dds_ctrl_word_from_freq(double tone_hz, double sample_rate_hz)
{
    const double ratio = tone_hz / sample_rate_hz;
    const double scaled = ratio * 4294967296.0;
    const double wrapped = fmod(scaled, 4294967296.0);
    const double normalized = (wrapped < 0.0) ? (wrapped + 4294967296.0) : wrapped;
    return (uint32_t)llround(normalized);
}

static const char *tone_source_to_label(tone_source_t source)
{
    switch (source) {
    case TONE_SOURCE_CHIP_TONE:
        return "chip-tone";
    case TONE_SOURCE_FPGA_DDS:
    default:
        return "fpga-dds";
    }
}

static double chip_tone_hz_from_div64(int chip_tone_div64, uint32_t sample_rate_hz)
{
    return ((double)chip_tone_div64 * (double)sample_rate_hz) / 64.0;
}

static void print_usage(const char *prog)
{
    fprintf(stderr,
            "Usage: %s [options]\n"
            "  --sample-rate <hz>   direct GC080x rate, e.g. 122880000, 61440000, 30720000, 15360000\n"
            "  --tx-lo <hz>         TX LO frequency, default 1000000000\n"
            "  --tx-gain <idx>      TX gain index, default 45\n"
            "  --source <mode>      fpga-dds or chip-tone, default fpga-dds\n"
            "  --tone <hz>          FPGA DDS tone frequency, default 200000\n"
            "  --chip-tone-div64 <n>\n"
            "                       GC080X chip tone frequency index in Fs/64, default 1\n"
            "  --log-file <path>    save stdout/stderr and GC080X debug to file\n"
            "  --help               show this message\n",
            prog);
}

static int configure_logging(const char *log_path)
{
    int log_fd;

    log_fd = open(log_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (log_fd < 0) {
        fprintf(stderr, "failed to open log file %s\n", log_path);
        return -1;
    }

    if (dup2(log_fd, STDOUT_FILENO) < 0) {
        fprintf(stderr, "failed to redirect stdout to %s\n", log_path);
        close(log_fd);
        return -1;
    }
    if (dup2(log_fd, STDERR_FILENO) < 0) {
        fprintf(stderr, "failed to redirect stderr to %s\n", log_path);
        close(log_fd);
        return -1;
    }

    if (log_fd > STDERR_FILENO) {
        close(log_fd);
    }

    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);
    return 0;
}

static void enable_gc080x_debug_logs(void)
{
    debug_module_e module;

    for (module = GC080X_DBG_R_CAL; module <= GC080X_DBG_RX_IQ_CAL;
         module = (debug_module_e)((int)module + 1)) {
        gc080x_api_debug_set(module, ENA_ON);
    }
}

static int parse_args(tone_config_t *cfg, int argc, char **argv)
{
    int i;

    for (i = 1; i < argc; ++i) {
        const char *arg = argv[i];

        if (strcmp(arg, "--sample-rate") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --sample-rate\n");
                return -1;
            }
            cfg->sample_rate_hz = (uint32_t)strtoul(argv[++i], NULL, 0);
        } else if (strcmp(arg, "--tx-lo") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --tx-lo\n");
                return -1;
            }
            cfg->tx_lo_hz = (uint64_t)strtoull(argv[++i], NULL, 0);
        } else if (strcmp(arg, "--tx-gain") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --tx-gain\n");
                return -1;
            }
            cfg->tx_atten = (uint32_t)strtoul(argv[++i], NULL, 0);
        } else if (strcmp(arg, "--tone") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --tone\n");
                return -1;
            }
            cfg->dds_tone_hz = strtod(argv[++i], NULL);
        } else if (strcmp(arg, "--chip-tone-div64") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --chip-tone-div64\n");
                return -1;
            }
            cfg->chip_tone_div64 = (int)strtol(argv[++i], NULL, 0);
        } else if (strcmp(arg, "--source") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --source\n");
                return -1;
            }
            ++i;
            if (strcmp(argv[i], "fpga-dds") == 0) {
                cfg->source = TONE_SOURCE_FPGA_DDS;
            } else if (strcmp(argv[i], "chip-tone") == 0) {
                cfg->source = TONE_SOURCE_CHIP_TONE;
            } else {
                fprintf(stderr, "unsupported source: %s\n", argv[i]);
                return -1;
            }
        } else if (strcmp(arg, "--log-file") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "missing value for --log-file\n");
                return -1;
            }
            ++i;
            if (snprintf(cfg->log_path, sizeof(cfg->log_path), "%s", argv[i]) >= (int)sizeof(cfg->log_path)) {
                fprintf(stderr, "log file path too long: %s\n", argv[i]);
                return -1;
            }
        } else if (strcmp(arg, "--help") == 0) {
            print_usage(argv[0]);
            return 1;
        } else {
            fprintf(stderr, "unknown argument: %s\n", arg);
            print_usage(argv[0]);
            return -1;
        }
    }

    if (sample_rate_hb_enable_from_hz(cfg->sample_rate_hz) == UINT32_MAX) {
        fprintf(stderr, "unsupported sample rate: %u\n", cfg->sample_rate_hz);
        return -1;
    }
    if (cfg->source == TONE_SOURCE_FPGA_DDS
        && (cfg->dds_tone_hz <= 0.0 || cfg->dds_tone_hz >= (double)cfg->sample_rate_hz / 2.0)) {
        fprintf(stderr, "tone must be in (0, Fs/2), got %.3f Hz with Fs=%u\n",
                cfg->dds_tone_hz, cfg->sample_rate_hz);
        return -1;
    }
    if (cfg->source == TONE_SOURCE_CHIP_TONE
        && (cfg->chip_tone_div64 < -64 || cfg->chip_tone_div64 > 63 || cfg->chip_tone_div64 == 0)) {
        fprintf(stderr, "chip tone div64 must be in [-64,63] and not 0, got %d\n",
                cfg->chip_tone_div64);
        return -1;
    }

    return 0;
}

int main(int argc, char **argv)
{
    tone_config_t cfg;
    axi_sdr_ctrl sdr_ctrl;
    e100_rf_adapter_t rf;
    uint32_t sample_rate_hb_enable;
    uint32_t dds_ctrl_word;
    int ret;

    cfg.sample_rate_hz = E100_DEFAULT_SAMPLE_RATE_HZ;
    cfg.tx_lo_hz = E100_DEFAULT_TX_LO_HZ;
    cfg.tx_atten = E100_DEFAULT_TX_ATTEN;
    cfg.dds_tone_hz = E100_DEFAULT_DDS_TONE_HZ;
    cfg.chip_tone_div64 = E100_DEFAULT_CHIP_TONE_DIV64;
    cfg.source = TONE_SOURCE_FPGA_DDS;
    snprintf(cfg.log_path, sizeof(cfg.log_path), "%s", E100_DEFAULT_LOG_PATH);

    ret = parse_args(&cfg, argc, argv);
    if (ret != 0) {
        return (ret > 0) ? 0 : 1;
    }

    sample_rate_hb_enable = sample_rate_hb_enable_from_hz(cfg.sample_rate_hz);
    dds_ctrl_word = dds_ctrl_word_from_freq(cfg.dds_tone_hz, (double)cfg.sample_rate_hz);

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    ret = configure_logging(cfg.log_path);
    if (ret != 0) {
        return 1;
    }

    printf("GC080X tone test log redirected to %s\n", cfg.log_path);
    enable_gc080x_debug_logs();
    printf("GC080X debug modules enabled before chip init\n");

    ret = e100_rf_init(&rf);
    if (ret != 0) {
        fprintf(stderr, "e100_rf_init failed: %d\n", ret);
        return 1;
    }

    ret = axi_sdr_ctrl_init(&sdr_ctrl, AXI_SDR_CTRL_BASE_ADDR, AXI_SDR_CTRL_RANGE);
    if (ret != 0) {
        fprintf(stderr, "axi_sdr_ctrl_init failed\n");
        e100_rf_deinit(&rf);
        return 1;
    }

    ret = e100_rf_set_sample_rate(&rf, cfg.sample_rate_hz);
    if (ret != 0) {
        fprintf(stderr, "e100_rf_set_sample_rate failed: %d\n", ret);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }

    ret = e100_rf_set_tx_lo(&rf, cfg.tx_lo_hz);
    if (ret != 0) {
        fprintf(stderr, "e100_rf_set_tx_lo failed: %d\n", ret);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }

    ret = e100_rf_set_tx_attenuation(&rf, TRX_CHN1, (uint8_t)cfg.tx_atten);
    if (ret != 0) {
        fprintf(stderr, "e100_rf_set_tx_attenuation failed: %d\n", ret);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }

    axi_sdr_ctrl_set_swap_iq(&sdr_ctrl, 1u, 1u);
    axi_sdr_ctrl_set_channel_enable(&sdr_ctrl, 1u);
    axi_sdr_ctrl_set_sample_rate_hb_enable(&sdr_ctrl, sample_rate_hb_enable);
    axi_sdr_ctrl_set_tx_ignore_timestamps(&sdr_ctrl, 1u);
    if (cfg.source == TONE_SOURCE_CHIP_TONE) {
        printf("--------- chip tone mode, press enter to contine\r\n");
        getchar();
        ret = gc080x_api_tx_tone_ena(rf.phy.dev_handle, TRX_CHN1, ENA_ON, (int8_t)cfg.chip_tone_div64);
        if (ret != 0) {
            fprintf(stderr, "gc080x_api_tx_tone_ena failed: %d\n", ret);
            axi_sdr_ctrl_exit(&sdr_ctrl);
            e100_rf_deinit(&rf);
            return 1;
        }
        axi_sdr_ctrl_set_tx_source_sel(&sdr_ctrl, TX_SOURCE_IQ);
    } else {
        printf("--------- fpga dds mode, press enter to contine\r\n");
        getchar();
        axi_sdr_ctrl_set_tx_dds_ctrl_word(&sdr_ctrl, dds_ctrl_word);
        axi_sdr_ctrl_set_tx_source_sel(&sdr_ctrl, TX_SOURCE_DDS);
    }

    printf("GC080X tone test started\n");
    printf("  source      : %s\n", tone_source_to_label(cfg.source));
    printf("  sample rate : %u Hz\n", cfg.sample_rate_hz);
    printf("  tx lo       : %llu Hz\n", (unsigned long long)cfg.tx_lo_hz);
    printf("  tx gain     : %u\n", cfg.tx_atten);
    if (cfg.source == TONE_SOURCE_CHIP_TONE) {
        printf("  chip tone   : div64=%d, offset=%.3f Hz, rf=%.3f Hz\n",
               cfg.chip_tone_div64,
               chip_tone_hz_from_div64(cfg.chip_tone_div64, cfg.sample_rate_hz),
               (double)cfg.tx_lo_hz + chip_tone_hz_from_div64(cfg.chip_tone_div64, cfg.sample_rate_hz));
    } else {
        printf("  dds tone    : %.3f Hz\n", cfg.dds_tone_hz);
        printf("  ctrl word   : 0x%08x\n", dds_ctrl_word);
    }
    printf("Press Ctrl+C to stop.\n");

    while (keep_running) {
        sleep(1);
    }

    if (cfg.source == TONE_SOURCE_CHIP_TONE) {
        (void)gc080x_api_tx_tone_ena(rf.phy.dev_handle, TRX_CHN1, ENA_OFF, 0);
    }
    axi_sdr_ctrl_set_tx_source_sel(&sdr_ctrl, TX_SOURCE_IQ);
    axi_sdr_ctrl_exit(&sdr_ctrl);
    e100_rf_deinit(&rf);
    return 0;
}
