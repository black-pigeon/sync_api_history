#include "./e100_rf_adapter.h"
#include "../include/axi_dma_control.h"
#include "../include/axi_sdr_ctrl.h"
#include "../include/e100_manager.h"
#include "../include/epoll_loop.h"
#include "../include/ip_listen.h"
#include "../include/uhd_discover.h"
#include "../include/initial_check.h"
#include "../include/legacy_auth.h"
#include "../include/uoe_net_config.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

#define CMD_PORT 49208
#define DATA_PORT 49209
#define DEFAULT_IP_ADDRESS ((192u << 24) | (168u << 16) | (1u << 8) | 10u)
#define DEFAULT_MAC_ADDRESS 0xE078A3000011ULL
#define E206_FIXED_SAMPLE_RATE_HZ 15360000u
#define STATE_PARAMS_MAGIC 0x53544154u
#define STATE_PARAMS_PATH "./gc080x_state_params"
#define DEFAULT_RUNTIME_LO_HZ 1000000000ULL
#define DEFAULT_RUNTIME_RX_GAIN 30u
#define DEFAULT_RUNTIME_TX_ATTEN 40u
#define E206_UDP_MAX_SAMPLE_BYTES_PER_PACKET 1456u
#define E206_DMA_MAX_SAMPLE_BYTES_PER_PACKET ((4u * 1024u * 1024u) - E100_PACKET_HEADER_BYTES)
#define DEFAULT_MAX_SAMPLE_BYTES_PER_PACKET E206_UDP_MAX_SAMPLE_BYTES_PER_PACKET
#define DEFAULT_RECORD_DMA_BLOCK_SIZE (4u * 1024u * 1024u)
#define E206_RECORD_LENGTH_MAX_BYTES (240u * 1024u * 1024u)
#define E206_RECORD_STATUS_DONE 0x1u
#define E206_RECORD_STATUS_ACTIVE 0x2u
#define E206_RECORD_STATUS_ERROR 0x4u
#define E206_READY_FILE "/var/run/e206-v25-server.ready"
#define E206_STATUS_LED_TOOL "/usr/sbin/e206-status-led"
#define E206_ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#define TRACE_STAGE(fmt, ...) do { } while (0)

typedef struct e100_sample_rate_profile
{
    uint32_t final_sample_rate_hz;
    uint32_t rf_sample_rate_hz;
    uint8_t halfband_enabled;
} e100_sample_rate_profile_t;

/*
 * GUI sample rates now map directly to GC080x rates. The FPGA halfband path is
 * kept disabled so the server only switches the RF base profile.
 */
static const e100_sample_rate_profile_t g_sample_rate_profiles[] = {
    {122880000u, 122880000u, 0u},
    {61440000u, 61440000u, 0u},
    {30720000u, 30720000u, 0u},
    {15360000u, 15360000u, 0u},
    {7680000u, 7680000u, 0u},
    {3840000u, 3840000u, 0u},
    {1920000u, 1920000u, 0u},
    {46080000u, 46080000u, 0u},
    {23040000u, 23040000u, 0u},
    {11520000u, 11520000u, 0u},
    {5760000u, 5760000u, 0u},
    {80000000u, 80000000u, 0u},
    {40000000u, 40000000u, 0u},
    {20000000u, 20000000u, 0u},
    {10000000u, 10000000u, 0u},
    {5000000u, 5000000u, 0u},
    {64000000u, 64000000u, 0u},
    {32000000u, 32000000u, 0u},
    {16000000u, 16000000u, 0u},
    {8000000u, 8000000u, 0u},
    {4000000u, 4000000u, 0u},
    {2000000u, 2000000u, 0u},
};

typedef struct state_params
{
    uint32_t rx_gain;
    uint32_t tx_atten;
    uint64_t rx_lo_freq;
    uint64_t tx_lo_freq;
    uint32_t sample_rate;
    uint32_t enabled_channel;
    short ch1_cfg_agc_mode;
    uint32_t magic;
} state_params_t;

typedef struct server_state
{
    e100_manager *e100_dev;
    axi_sdr_ctrl *sdr_ctrl;
    axi_dma_control *record_dma;
    e100_rf_adapter_t *rf;

    short ch1_cfg_agc_mode;
    bool set_tx_lo_low_flag;
    bool set_rx_lo_low_flag;
    uint32_t pending_rx_lo_low;
    uint32_t pending_tx_lo_low;

    uint32_t rx_lo_low;
    uint32_t rx_lo_high;
    uint64_t rx_lo_freq;

    uint32_t tx_lo_low;
    uint32_t tx_lo_high;
    uint64_t tx_lo_freq;

    uint32_t tx_atten;
    uint32_t rx_gain;
    uint32_t sample_rate;
    uint32_t sample_rate_dy;
    uint32_t enabled_channel;
    uint32_t rx1_rssi;
    uint32_t rx_rffront_dsa_att;
    uint64_t vita_time;
    uint64_t vita_time_last_pps;
    uint64_t hw_rx_timestamp;
    uint64_t set_vita_time;
    uint64_t set_vita_time_low;
    uint64_t set_vita_time_high;
    uint64_t set_tx_timestamp;
    uint64_t set_tx_timestamp_low;
    uint64_t set_tx_timestamp_high;
    uint32_t time_mode;
    uint32_t rx_mode;
    uint32_t dma_mode;
    uint32_t rx_sample_nums;
    uint32_t max_sample_bytes_per_packet;
    uint32_t rx_sample_bytes;
    uint32_t tx_sample_nums;
    uint32_t tx_sample_bytes;

    uint32_t record_length_bytes;
    uint32_t record_dma_block_size;
    uint32_t record_status;
    uint32_t record_transfered_len;
    uint32_t record_dma_offset;
    uint32_t record_dma_last_bytes;

    uint32_t replay_length_bytes;
    uint32_t replay_dma_offset;
    uint32_t replay_dma_last_bytes;

    uoe_net_config_t uoe_net_config;
} server_state_t;

static int handle_control(void *args);
static int handle_data(void *args);
static void signal_handler(int signum);
static void server_state_init(server_state_t *state, e100_manager *e100_dev, axi_sdr_ctrl *sdr_ctrl, axi_dma_control *record_dma, e100_rf_adapter_t *rf);
static void update_sample_bytes(server_state_t *state);
static void update_tx_packet_bytes(server_state_t *state);
static uint32_t clamp_rx_packet_sample_bytes(uint32_t bytes, uint32_t dma_mode);
static void apply_rx_packet_sample_bytes(server_state_t *state);
static void state_sync_rx_lo(server_state_t *state, uint64_t flo_hz);
static void state_sync_tx_lo(server_state_t *state, uint64_t flo_hz);
static void state_apply_runtime_defaults(server_state_t *state);
static void apply_fpga_static_defaults(axi_sdr_ctrl *sdr_ctrl);
static int save_state_params(const server_state_t *state);
static int load_state_params(server_state_t *state);
static int apply_runtime_state(server_state_t *state);
static int set_rx_freq(server_state_t *state, uint64_t flo_hz);
static int set_rx_gain(server_state_t *state, uint32_t gain_index);
static int set_tx_freq(server_state_t *state, uint64_t flo_hz);
static int handle_rx_lo_high_write(server_state_t *state, uint32_t high_word);
static int handle_tx_lo_high_write(server_state_t *state, uint32_t high_word);
static int set_sample_rate(server_state_t *state, uint32_t sample_rate_hz);
static uint64_t command_status_to_response(int status_code);
static uint8_t tx_user_gain_from_atten(uint32_t tx_atten);
static const e100_sample_rate_profile_t *find_sample_rate_profile(uint32_t sample_rate_hz);
static uint32_t normalize_sample_rate_request(uint32_t sample_rate_hz);
static void mark_server_ready(void);
static void set_status_led(const char *mode);
static bool e100_record_config_valid(const server_state_t *state);
static uint32_t e100_record_refresh_status(server_state_t *state);
static int e100_record_start(server_state_t *state);
static int e100_record_dma_read_next(server_state_t *state, uint32_t *chunk_bytes);
static bool e100_replay_config_valid(const server_state_t *state);
static int e100_replay_start(server_state_t *state);
static int e100_replay_dma_write_next(server_state_t *state, uint32_t chunk_bytes);

volatile sig_atomic_t keep_running = 1;

static void mark_server_ready(void)
{
    int fd = open(E206_READY_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd < 0)
    {
        perror("open ready file");
        return;
    }

    (void)write(fd, "ready\n", 6);
    close(fd);
}

static void set_status_led(const char *mode)
{
    pid_t pid;

    if (mode == NULL || access(E206_STATUS_LED_TOOL, X_OK) != 0)
    {
        return;
    }

    pid = fork();
    if (pid < 0)
    {
        return;
    }
    if (pid == 0)
    {
        execl(E206_STATUS_LED_TOOL, E206_STATUS_LED_TOOL, mode, (char *)NULL);
        _exit(127);
    }
    while (waitpid(pid, NULL, 0) < 0)
    {
        if (errno != EINTR)
        {
            break;
        }
    }
}

static const e100_sample_rate_profile_t *find_sample_rate_profile(uint32_t sample_rate_hz)
{
    size_t i;

    for (i = 0; i < E206_ARRAY_SIZE(g_sample_rate_profiles); ++i)
    {
        if (g_sample_rate_profiles[i].final_sample_rate_hz == sample_rate_hz)
        {
            return &g_sample_rate_profiles[i];
        }
    }

    return NULL;
}

static void server_state_init(server_state_t *state, e100_manager *e100_dev, axi_sdr_ctrl *sdr_ctrl, axi_dma_control *record_dma, e100_rf_adapter_t *rf)
{
    memset(state, 0, sizeof(*state));
    state->e100_dev = e100_dev;
    state->sdr_ctrl = sdr_ctrl;
    state->record_dma = record_dma;
    state->rf = rf;
    state->sample_rate = E206_FIXED_SAMPLE_RATE_HZ;
    state->enabled_channel = 1u;
    state_sync_rx_lo(state, rf->phy.config.cfg_basic.rx_flo_hz);
    state_sync_tx_lo(state, rf->phy.config.cfg_basic.tx_flo_hz);
    state->tx_atten = DEFAULT_RUNTIME_TX_ATTEN;
    state->rx_gain = DEFAULT_RUNTIME_RX_GAIN;
    state->max_sample_bytes_per_packet = DEFAULT_MAX_SAMPLE_BYTES_PER_PACKET;
    state->record_dma_block_size = DEFAULT_RECORD_DMA_BLOCK_SIZE;
}

static void update_sample_bytes(server_state_t *state)
{
    state->rx_sample_bytes = state->rx_sample_nums * 4u;
}

static void update_tx_packet_bytes(server_state_t *state)
{
    state->tx_sample_bytes = state->tx_sample_nums * 4u + 8u;
}

static uint32_t rx_packet_sample_bytes_limit(uint32_t dma_mode)
{
    return dma_mode == 1u ? E206_DMA_MAX_SAMPLE_BYTES_PER_PACKET :
                            E206_UDP_MAX_SAMPLE_BYTES_PER_PACKET;
}

static uint32_t clamp_rx_packet_sample_bytes(uint32_t bytes, uint32_t dma_mode)
{
    uint32_t limit = rx_packet_sample_bytes_limit(dma_mode);

    if (bytes == 0u)
        return 0u;
    if (bytes > limit)
        return limit;
    return bytes;
}

static void apply_rx_packet_sample_bytes(server_state_t *state)
{
    state->max_sample_bytes_per_packet =
        clamp_rx_packet_sample_bytes(state->max_sample_bytes_per_packet,
                                     state->dma_mode);
    axi_sdr_ctrl_set_max_sample_bytes_per_packet(state->sdr_ctrl,
                                                 state->max_sample_bytes_per_packet);
}

static void state_sync_rx_lo(server_state_t *state, uint64_t flo_hz)
{
    state->rx_lo_freq = flo_hz;
    state->rx_lo_low = (uint32_t)(flo_hz & 0xFFFFFFFFu);
    state->rx_lo_high = (uint32_t)(flo_hz >> 32);
    state->pending_rx_lo_low = state->rx_lo_low;
}

static void state_sync_tx_lo(server_state_t *state, uint64_t flo_hz)
{
    state->tx_lo_freq = flo_hz;
    state->tx_lo_low = (uint32_t)(flo_hz & 0xFFFFFFFFu);
    state->tx_lo_high = (uint32_t)(flo_hz >> 32);
    state->pending_tx_lo_low = state->tx_lo_low;
}

static void state_apply_runtime_defaults(server_state_t *state)
{
    state_sync_rx_lo(state, DEFAULT_RUNTIME_LO_HZ);
    state_sync_tx_lo(state, DEFAULT_RUNTIME_LO_HZ);
    state->rx_gain = DEFAULT_RUNTIME_RX_GAIN;
    state->tx_atten = DEFAULT_RUNTIME_TX_ATTEN;
    state->sample_rate = E206_FIXED_SAMPLE_RATE_HZ;
    state->enabled_channel = 1u;
}

/*
 * Only the command socket is handled by the PS server. Data-plane UDP packets
 * are forwarded by FPGA/UOE, so static FPGA defaults are programmed here once.
 */
static void apply_fpga_static_defaults(axi_sdr_ctrl *sdr_ctrl)
{

    uint64_t dna = axi_sdr_ctrl_get_dna(sdr_ctrl);

    axi_sdr_ctrl_set_swap_iq(sdr_ctrl, 1u, 1u);
    axi_sdr_ctrl_set_channel_enable(sdr_ctrl, 1u);
    axi_sdr_ctrl_set_tx_source_sel(sdr_ctrl, TX_SOURCE_IQ);
    axi_sdr_ctrl_set_tx_ignore_timestamps(sdr_ctrl, 1u);
    axi_sdr_ctrl_set_mac_address(sdr_ctrl, DEFAULT_MAC_ADDRESS);
    axi_sdr_ctrl_set_ip_address(sdr_ctrl, DEFAULT_IP_ADDRESS);
    axi_sdr_ctrl_set_dma_mode(sdr_ctrl, 0u);
    axi_sdr_ctrl_configure_lmx2594_lo(sdr_ctrl, 10000, 1, 0, 1);
    printf("FPGA DNA = 0x%016llX\r\n", (unsigned long long)dna);
    axi_sdr_ctrl_set_vcxo_dac_mode(sdr_ctrl, 0);
    axi_sdr_ctrl_set_vcxo_dac_user_value(sdr_ctrl, 16383);
    axi_sdr_ctrl_set_vcxo_dac_ref_sel(sdr_ctrl, 0);

    axi_sdr_ctrl_set_rx_mode_exit(sdr_ctrl, 1u);
    axi_sdr_ctrl_poke(sdr_ctrl, SET_RX_MODE_STROBE, 1u);
}

static int save_state_params(const server_state_t *state)
{
    state_params_t params;
    int fd;

    if (state == NULL)
    {
        return -1;
    }

    params.rx_gain = state->rx_gain;
    params.tx_atten = state->tx_atten;
    params.rx_lo_freq = state->rx_lo_freq;
    params.tx_lo_freq = state->tx_lo_freq;
    params.sample_rate = state->sample_rate;
    params.enabled_channel = state->enabled_channel;
    params.ch1_cfg_agc_mode = state->ch1_cfg_agc_mode;
    params.magic = STATE_PARAMS_MAGIC;

    fd = open(STATE_PARAMS_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
    {
        perror("open gc080x_state_params");
        return -1;
    }

    if (write(fd, &params, sizeof(params)) != (ssize_t)sizeof(params))
    {
        perror("write gc080x_state_params");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

static int load_state_params(server_state_t *state)
{
    state_params_t params;
    int fd;

    if (state == NULL)
    {
        return -1;
    }

    fd = open(STATE_PARAMS_PATH, O_RDONLY);
    if (fd < 0)
    {
        return -1;
    }

    if (read(fd, &params, sizeof(params)) != (ssize_t)sizeof(params))
    {
        close(fd);
        return -1;
    }
    close(fd);

    if (params.magic != STATE_PARAMS_MAGIC)
    {
        return -1;
    }

    state->rx_gain = params.rx_gain;
    state->tx_atten = params.tx_atten;
    state->sample_rate = normalize_sample_rate_request(params.sample_rate);
    state->enabled_channel = 1u;
    state->ch1_cfg_agc_mode = params.ch1_cfg_agc_mode;
    state_sync_rx_lo(state, params.rx_lo_freq);
    state_sync_tx_lo(state, params.tx_lo_freq);
    return 0;
}

static int set_rx_freq(server_state_t *state, uint64_t flo_hz)
{
    int ret;

    ret = e100_rf_set_rx_lo(state->rf, flo_hz);
    if (ret == 0)
    {
        state_sync_rx_lo(state, flo_hz);
        /* The LO has now been changed successfully.  Discard samples
         * captured at the previous frequency from the FPGA RX deepfifo. */
        axi_sdr_ctrl_clear_rx_deepfifo(state->sdr_ctrl);
    }

    return ret;
}

static int set_rx_gain(server_state_t *state, uint32_t gain_index)
{
    int ret;

    ret = e100_rf_set_rx_gain(state->rf, TRX_CHN1, (uint8_t)gain_index);
    if (ret == 0)
    {
        state->rx_gain = state->rf->rx_gain_index[TRX_CHN1];
        /* Discard samples captured with the previous gain from the FPGA RX
         * deepfifo before acknowledging the runtime gain change. */
        axi_sdr_ctrl_clear_rx_deepfifo(state->sdr_ctrl);
    }

    return ret;
}

static int set_tx_freq(server_state_t *state, uint64_t flo_hz)
{
    int ret;

    ret = e100_rf_set_tx_lo(state->rf, flo_hz);
    if (ret == 0)
    {
        state_sync_tx_lo(state, flo_hz);
    }

    return ret;
}

static int apply_runtime_state(server_state_t *state)
{
    if (load_state_params(state) != 0)
    {
        state_apply_runtime_defaults(state);
    }

    if (set_sample_rate(state, state->sample_rate) != 0)
    {
        state->sample_rate = state->rf->sample_rate;
    }
    (void)set_rx_freq(state, state->rx_lo_freq);
    (void)set_tx_freq(state, state->tx_lo_freq);
    (void)e100_rf_set_rx_gain(state->rf, TRX_CHN1, (uint8_t)state->rx_gain);
    (void)e100_rf_set_tx_attenuation(state->rf, TRX_CHN1, (uint8_t)state->tx_atten);
    axi_sdr_ctrl_set_channel_enable(state->sdr_ctrl, 1u);
    return 0;
}

static uint32_t normalize_sample_rate_request(uint32_t sample_rate_hz)
{
    if (find_sample_rate_profile(sample_rate_hz) != NULL)
    {
        return sample_rate_hz;
    }

    fprintf(stderr,
            "unsupported sample-rate request %u, fallback to default %u\n",
            sample_rate_hz,
            E206_FIXED_SAMPLE_RATE_HZ);
    return E206_FIXED_SAMPLE_RATE_HZ;
}

static int set_sample_rate(server_state_t *state, uint32_t sample_rate_hz)
{
    const e100_sample_rate_profile_t *profile;
    const uint32_t previous_sample_rate_hz = state->sample_rate;
    int ret;
    uint32_t effective_sample_rate_hz;

    effective_sample_rate_hz = normalize_sample_rate_request(sample_rate_hz);
    profile = find_sample_rate_profile(effective_sample_rate_hz);
    if (profile == NULL)
    {
        return -1;
    }

    if (state->rf->sample_rate != profile->rf_sample_rate_hz)
    {
        ret = e100_rf_set_sample_rate(state->rf, profile->rf_sample_rate_hz);
        if (ret != 0)
        {
            state->sample_rate = previous_sample_rate_hz;
            return ret;
        }
    }

    state->sample_rate = effective_sample_rate_hz;
    axi_sdr_ctrl_set_sample_rate_hb_enable(state->sdr_ctrl, profile->halfband_enabled);
    printf("sample rate configured: request=%u final=%u rf=%u halfband=%u\n",
           sample_rate_hz,
           effective_sample_rate_hz,
           profile->rf_sample_rate_hz,
           profile->halfband_enabled);
    return 0;
}

static bool e100_record_config_valid(const server_state_t *state)
{
    if (state->record_length_bytes == 0u || state->record_dma_block_size == 0u)
    {
        return false;
    }
    if ((state->record_length_bytes & 0x3u) != 0u ||
        (state->record_dma_block_size & 0x3u) != 0u)
    {
        return false;
    }
    if (state->record_dma_block_size > E100_DMA_BLOCK_SIZE_MAX)
    {
        return false;
    }
    if (state->record_length_bytes > E206_RECORD_LENGTH_MAX_BYTES)
    {
        return false;
    }
    return true;
}

static uint32_t e100_record_refresh_status(server_state_t *state)
{
    uint32_t ready = axi_sdr_ctrl_get_dma_is_ready(state->sdr_ctrl);

    state->record_transfered_len =
        axi_sdr_ctrl_get_transfered_len_samp(state->sdr_ctrl);

    if (ready != 0u)
    {
        state->record_status |= E206_RECORD_STATUS_DONE;
        state->record_status &= ~E206_RECORD_STATUS_ACTIVE;
    }
    else if ((state->record_status & E206_RECORD_STATUS_ACTIVE) != 0u)
    {
        state->record_status &= ~E206_RECORD_STATUS_DONE;
    }

    return state->record_status;
}

static int e100_record_start(server_state_t *state)
{
    if (!e100_record_config_valid(state))
    {
        state->record_status = E206_RECORD_STATUS_ERROR;
        return -1;
    }

    state->record_status = E206_RECORD_STATUS_ACTIVE;
    state->record_transfered_len = 0u;
    state->record_dma_offset = 0u;
    state->record_dma_last_bytes = 0u;
    return axi_sdr_ctrl_set_capture_start(state->sdr_ctrl,
                                          state->record_length_bytes,
                                          state->record_dma_block_size);
}

static int e100_record_dma_read_next(server_state_t *state, uint32_t *chunk_bytes)
{
    uint32_t remaining;
    uint32_t chunk;
    int ret;

    if (!state->record_dma || state->record_dma->fd < 0)
        return -1;

    if ((e100_record_refresh_status(state) & E206_RECORD_STATUS_DONE) == 0u)
        return -1;

    if (state->record_dma_offset >= state->record_length_bytes)
    {
        state->record_dma_last_bytes = 0u;
        *chunk_bytes = 0u;
        return 0;
    }

    remaining = state->record_length_bytes - state->record_dma_offset;
    chunk = remaining > state->record_dma_block_size ?
        state->record_dma_block_size : remaining;
    if (chunk > E100_DMA_BLOCK_SIZE_MAX)
        chunk = E100_DMA_BLOCK_SIZE_MAX;

    ret = axi_dma_control_s2mm_transfer(state->record_dma, chunk);
    if (ret != 0)
    {
        (void)axi_dma_control_reset(state->record_dma);
        state->record_status |= E206_RECORD_STATUS_ERROR;
        return ret;
    }

    state->record_dma_offset += chunk;
    state->record_dma_last_bytes = chunk;
    *chunk_bytes = chunk;
    return 0;
}

static bool e100_replay_config_valid(const server_state_t *state)
{
    if (state->replay_length_bytes == 0u)
        return false;
    if ((state->replay_length_bytes & 0x3u) != 0u)
        return false;
    if (state->replay_length_bytes > E206_RECORD_LENGTH_MAX_BYTES)
        return false;
    return true;
}

static int e100_replay_start(server_state_t *state)
{
    if (!e100_replay_config_valid(state))
        return -1;

    state->replay_dma_offset = 0u;
    state->replay_dma_last_bytes = 0u;
    return axi_sdr_ctrl_set_replay_start(state->sdr_ctrl,
                                         state->replay_length_bytes);
}

static int e100_replay_dma_write_next(server_state_t *state, uint32_t chunk_bytes)
{
    uint64_t seqno = 0;
    int ret;

    if (!state->record_dma || state->record_dma->fd < 0 ||
        !state->record_dma->mm2s_buffers)
        return -1;
    if (!e100_replay_config_valid(state))
        return -1;
    if (chunk_bytes == 0u || (chunk_bytes & 0x3u) != 0u ||
        chunk_bytes > E100_DMA_BLOCK_SIZE_MAX)
        return -1;
    if (state->replay_dma_offset + chunk_bytes > state->replay_length_bytes)
        return -1;

    ret = e100_udp_data_recv_iq(state->e100_dev,
                                (void *)state->record_dma->mm2s_buffers,
                                chunk_bytes, &seqno);
    if (ret != 0)
        return ret;

    ret = axi_dma_control_mm2s_transfer(state->record_dma, chunk_bytes);
    if (ret != 0)
    {
        (void)axi_dma_control_reset(state->record_dma);
        return ret;
    }

    state->replay_dma_offset += chunk_bytes;
    state->replay_dma_last_bytes = chunk_bytes;
    return 0;
}

static uint64_t command_status_to_response(int status_code)
{
    if (status_code == 0)
    {
        return 0u;
    }

    return (uint64_t)(uint32_t)(int32_t)status_code;
}

static int handle_rx_lo_high_write(server_state_t *state, uint32_t high_word)
{
    uint32_t target_low =
        state->set_rx_lo_low_flag ? state->pending_rx_lo_low : state->rx_lo_low;
    uint64_t target_freq = (((uint64_t)high_word) << 32) | target_low;
    int ret = set_rx_freq(state, target_freq);

    state->set_rx_lo_low_flag = false;
    if (ret == 0)
    {
        (void)save_state_params(state);
    }
    else
    {
        fprintf(stderr, "set_rx_freq failed: %d, target=%llu\n",
                ret, (unsigned long long)target_freq);
    }

    return ret;
}

static int handle_tx_lo_high_write(server_state_t *state, uint32_t high_word)
{
    uint32_t target_low =
        state->set_tx_lo_low_flag ? state->pending_tx_lo_low : state->tx_lo_low;
    uint64_t target_freq = (((uint64_t)high_word) << 32) | target_low;
    int ret = set_tx_freq(state, target_freq);

    state->set_tx_lo_low_flag = false;
    if (ret == 0)
    {
        (void)save_state_params(state);
    }
    else
    {
        fprintf(stderr, "set_tx_freq failed: %d, target=%llu\n",
                ret, (unsigned long long)target_freq);
    }

    return ret;
}

int main(void)
{
    pthread_t uhd_discover_thread;
    pthread_t ip_listen_thread;
    struct epoll_event epoll_event;
    server_state_t state;
    e100_rf_adapter_t rf;
    axi_sdr_ctrl sdr_ctrl;
    axi_dma_control record_dma;
    e100_manager e100_dev;
    uoe_net_config_t boot_uoe_net_config;
    uint8_t auth_serial[LEGACY_AUTH_SERIAL_LEN];
    uint8_t auth_version[LEGACY_AUTH_VERSION_LEN];
    int epoll_fd;
    int ret;
    size_t i;
    bool record_dma_ready = false;

    TRACE_STAGE("main: before axi_sdr_ctrl_init base=0x%08x range=0x%x",
                AXI_SDR_CTRL_BASE_ADDR,
                AXI_SDR_CTRL_RANGE);
    if (axi_sdr_ctrl_init(&sdr_ctrl, AXI_SDR_CTRL_BASE_ADDR, AXI_SDR_CTRL_RANGE) < 0)
    {
        fprintf(stderr, "axi_sdr_ctrl_init failed\n");
        return 1;
    }
    TRACE_STAGE("main: after axi_sdr_ctrl_init");

    TRACE_STAGE("main: before legacy_auth_check");
    if (!legacy_auth_check(&sdr_ctrl, auth_serial, auth_version))
    {
        fprintf(stderr, "E206 legacy authentication failed\n");
        axi_sdr_ctrl_exit(&sdr_ctrl);
        return 1;
    }
    TRACE_STAGE("main: after legacy_auth_check");
    uhd_discover_set_identity(auth_serial, auth_version);

    if (uoe_net_config_load_or_init(&boot_uoe_net_config,
                                    DEFAULT_IP_ADDRESS,
                                    DEFAULT_MAC_ADDRESS) == 0)
    {
        (void)uoe_net_config_apply_linux(&boot_uoe_net_config);
    }
    else
    {
        memset(&boot_uoe_net_config, 0, sizeof(boot_uoe_net_config));
        boot_uoe_net_config.ip = DEFAULT_IP_ADDRESS;
        boot_uoe_net_config.mac = DEFAULT_MAC_ADDRESS;
        boot_uoe_net_config.prefix_len = UOE_NETCFG_DEFAULT_PREFIX_LEN;
        boot_uoe_net_config.valid = true;
        (void)uoe_net_config_apply_linux(&boot_uoe_net_config);
    }

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    TRACE_STAGE("main: before e100_rf_init");
    ret = e100_rf_init(&rf);
    TRACE_STAGE("main: after e100_rf_init ret=%d", ret);
    if (ret != 0)
    {
        fprintf(stderr, "e100_rf_init failed: %d\n", ret);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        return 1;
    }

    TRACE_STAGE("main: before e100_manager_init");
    if (e100_manager_init(&e100_dev, CMD_PORT, DATA_PORT) < 0) {
        fprintf(stderr, "e100_manager_init failed\n");
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }
    TRACE_STAGE("main: after e100_manager_init");

    if (axi_dma_control_init(&record_dma, E100_RECORD_DMA_NODE) == 0)
    {
        record_dma_ready = true;
        printf("E206 record/replay DMA ready on %s\n", E100_RECORD_DMA_NODE);
    }
    else
    {
        memset(&record_dma, 0, sizeof(record_dma));
        record_dma.fd = -1;
        printf("E206 record/replay DMA node unavailable; record/replay data commands disabled\n");
    }

    TRACE_STAGE("main: before apply_fpga_static_defaults");
    apply_fpga_static_defaults(&sdr_ctrl);
    uoe_net_config_apply_pl(&boot_uoe_net_config, &sdr_ctrl);
    TRACE_STAGE("main: after apply_fpga_static_defaults");

    TRACE_STAGE("main: before server_state_init/apply_runtime_state");
    server_state_init(&state, &e100_dev, &sdr_ctrl, &record_dma, &rf);
    state.uoe_net_config = boot_uoe_net_config;
    (void)apply_runtime_state(&state);
    TRACE_STAGE("main: after apply_runtime_state");

    for (i = 0; i < 10u; i++)
    {
        printf("readback vita time: 0x%llx\n", (unsigned long long)axi_sdr_ctrl_get_vita_time(&sdr_ctrl));
        usleep(100u);
    }

    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0)
    {
        perror("epoll_create1");
        if (record_dma_ready)
        {
            axi_dma_control_exit(&record_dma);
        }
        e100_exit(&e100_dev);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }

    epoll_event.events = EPOLLIN;
    epoll_event.data.ptr = handle_control;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, e100_dev.sockfd_cmd, &epoll_event) < 0)
    {
        perror("epoll_ctl");
        close(epoll_fd);
        if (record_dma_ready)
        {
            axi_dma_control_exit(&record_dma);
        }
        e100_exit(&e100_dev);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }

    epoll_event.events = EPOLLIN;
    epoll_event.data.ptr = handle_data;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, e100_dev.sockfd_data, &epoll_event) < 0)
    {
        perror("epoll_ctl data");
        close(epoll_fd);
        if (record_dma_ready)
        {
            axi_dma_control_exit(&record_dma);
        }
        e100_exit(&e100_dev);
        axi_sdr_ctrl_exit(&sdr_ctrl);
        e100_rf_deinit(&rf);
        return 1;
    }

    mark_server_ready();
    set_status_led("heartbeat");

    pthread_create(&uhd_discover_thread, NULL, udp_check_thread, NULL);
    pthread_create(&ip_listen_thread, NULL, ip_listen, &sdr_ctrl);

    while (keep_running)
    {
        if (EPOLL_LOOP_Run(epoll_fd, 30000, &state) < 0)
        {
            break;
        }
    }

    close(epoll_fd);
    if (record_dma_ready)
    {
        axi_dma_control_exit(&record_dma);
    }
    keep_running = 0;
    pthread_cancel(uhd_discover_thread);
    pthread_cancel(ip_listen_thread);
    pthread_join(uhd_discover_thread, NULL);
    pthread_join(ip_listen_thread, NULL);

    e100_exit(&e100_dev);
    axi_sdr_ctrl_exit(&sdr_ctrl);
    e100_rf_deinit(&rf);
    unlink(E206_READY_FILE);
    set_status_led("stop");
    return 0;
}

static int handle_control(void *args)
{
    server_state_t *state = (server_state_t *)args;
    commad_config_t command;
    int ret;
    int16_t rssi = 0;

    ret = e100_cmd_wait_for_command(state->e100_dev, &command);
    if (ret < 0)
    {
        return 0;
    }

    switch (command.addr)
    {
    case CUSTOM_SET_CMD_PORT:
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RB_ADDR:
        switch (command.data)
        {
        case CUSTOM_RB_GET_RX_CH1_GAIN_ADDR:
            e100_cmd_send_response(state->e100_dev, state->rx_gain);
            break;
        case CUSTOM_RB_GET_TX_CH1_ATTEN_ADDR:
            e100_cmd_send_response(state->e100_dev, state->tx_atten);
            break;
        case CUSTOM_RB_GET_RX_CH1_AGC_MODE_ADDR:
            e100_cmd_send_response(state->e100_dev, (uint64_t)state->ch1_cfg_agc_mode);
            break;
        case CUSTOM_RB_GET_SAMPLE_CLOCK_RATE_ADDR:
            e100_cmd_send_response(state->e100_dev, state->sample_rate);
            break;
        case CUSTOM_RB_GET_ACTIVE_CHANNEL_ADDR:
            e100_cmd_send_response(state->e100_dev, state->enabled_channel);
            break;
        case CUSTOM_RB_GET_TIMING_MODE_ADDR:
            e100_cmd_send_response(state->e100_dev, state->time_mode);
            break;
        case CUSTOM_RB_GET_RX_CH1_LO_FREQ_LOW_ADDR:
            e100_cmd_send_response(state->e100_dev, state->rx_lo_low);
            break;
        case CUSTOM_RB_GET_RX_CH1_LO_FREQ_HIGH_ADDR:
            e100_cmd_send_response(state->e100_dev, state->rx_lo_high);
            break;
        case CUSTOM_RB_GET_TX_CH1_LO_FREQ_LOW_ADDR:
            e100_cmd_send_response(state->e100_dev, state->tx_lo_low);
            break;
        case CUSTOM_RB_GET_TX_CH1_LO_FREQ_HIGH_ADDR:
            e100_cmd_send_response(state->e100_dev, state->tx_lo_high);
            break;
        case CUSTOM_RB_GET_RX_CH1_RSSI_ADDR:
            if (e100_rf_get_rssi(state->rf, TRX_CHN1, &rssi) == 0)
            {
                state->rx1_rssi = (uint32_t)rssi;
            }
            e100_cmd_send_response(state->e100_dev, state->rx1_rssi);
            break;
        case CUSTOM_RB_GET_VITA_TIME_ADDR:
            state->vita_time = axi_sdr_ctrl_get_vita_time(state->sdr_ctrl);
            e100_cmd_send_response(state->e100_dev, state->vita_time);
            break;
        case CUSTOM_RB_GET_VITA_TIME_LAST_PPS_ADDR:
            state->vita_time_last_pps = axi_sdr_ctrl_get_vita_time_last_pps(state->sdr_ctrl);
            e100_cmd_send_response(state->e100_dev, state->vita_time_last_pps);
            break;
        case CUSTOM_RB_GET_RX_PACKET:
            e100_cmd_send_response(state->e100_dev, state->hw_rx_timestamp);
            break;
        case CUSTOM_RB_GET_RECORD_STATUS:
            e100_cmd_send_response(state->e100_dev, e100_record_refresh_status(state));
            break;
        case CUSTOM_RB_GET_RECORD_LENGTH_BYTES:
            e100_cmd_send_response(state->e100_dev, state->record_length_bytes);
            break;
        case CUSTOM_RB_GET_RECORD_DMA_BLOCK_SIZE:
            e100_cmd_send_response(state->e100_dev, state->record_dma_block_size);
            break;
        case CUSTOM_RB_GET_RECORD_TRANSFERED_LEN:
            e100_cmd_send_response(state->e100_dev,
                                   axi_sdr_ctrl_get_transfered_len_samp(state->sdr_ctrl));
            break;
        case CUSTOM_RB_GET_RECORD_DMA_OFFSET:
            e100_cmd_send_response(state->e100_dev, state->record_dma_offset);
            break;
        case CUSTOM_RB_GET_RECORD_DMA_LAST_BYTES:
            e100_cmd_send_response(state->e100_dev, state->record_dma_last_bytes);
            break;
        case CUSTOM_RB_GET_REPLAY_LENGTH_BYTES:
            e100_cmd_send_response(state->e100_dev, state->replay_length_bytes);
            break;
        case CUSTOM_RB_GET_REPLAY_DMA_OFFSET:
            e100_cmd_send_response(state->e100_dev, state->replay_dma_offset);
            break;
        case CUSTOM_RB_GET_REPLAY_DMA_LAST_BYTES:
            e100_cmd_send_response(state->e100_dev, state->replay_dma_last_bytes);
            break;
        case CUSTOM_RB_XFFT_ONE_BLOCK_ADDR:
        case CUSTOM_RB_TX_STREAM_BUFFER_STATUS:
            e100_cmd_send_response(state->e100_dev, 0u);
            break;
        default:
            e100_cmd_send_response(state->e100_dev, 0u);
            break;
        }
        break;

    case CUSTOM_SET_RX_CH1_GAIN_ADDR:
    {
        int gain_ret;

        gain_ret = set_rx_gain(state, command.data);
        if (gain_ret == 0)
        {
            (void)save_state_params(state);
        }
        e100_cmd_send_response(state->e100_dev,
                               command_status_to_response(gain_ret));
        break;
    }

    case CUSTOM_SET_TX_CH1_ATTEN_ADDR:
        state->tx_atten = command.data;
        (void)e100_rf_set_tx_attenuation(state->rf, TRX_CHN1, (uint8_t)command.data);
        (void)save_state_params(state);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_CH1_AGC_MODE_ADDR:
        state->ch1_cfg_agc_mode = (short)command.data;
        (void)save_state_params(state);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR:
    {
        int switch_ret;
        switch_ret = set_sample_rate(state, command.data);
        if (switch_ret == 0)
        {
            (void)save_state_params(state);
            e100_cmd_send_response(state->e100_dev, state->sample_rate);
        }
        else
        {
            fprintf(stderr, "set_sample_rate failed: %d, target=%u\n", switch_ret, command.data);
            e100_cmd_send_response(state->e100_dev, (uint64_t)(uint32_t)(int32_t)switch_ret);
        }
        break;
    }

    case CUSTOM_SET_ACTIVE_CHANNEL_ADDR:
    case CUSTOM_SET_CHANNEL_ENABLE_ADDR:
        state->enabled_channel = 1u;
        axi_sdr_ctrl_set_channel_enable(state->sdr_ctrl, 1u);
        (void)save_state_params(state);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TIMING_MODE_ADDR:
        state->time_mode = command.data;
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_CH1_LO_FREQ_LOW_ADDR:
        state->set_rx_lo_low_flag = true;
        state->pending_rx_lo_low = command.data;
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_CH1_LO_FREQ_HIGH_ADDR:
    {
        int switch_ret = handle_rx_lo_high_write(state, command.data);
        e100_cmd_send_response(state->e100_dev, command_status_to_response(switch_ret));
        break;
    }

    case CUSTOM_SET_RX_CH1_LO_FREQ_ADDR:
    {
        int switch_ret = set_rx_freq(state, command.data64);
        if (switch_ret == 0)
        {
            (void)save_state_params(state);
        }
        else
        {
            fprintf(stderr, "set_rx_freq failed: %d, target=%llu\n",
                    switch_ret, (unsigned long long)command.data64);
        }
        e100_cmd_send_response(state->e100_dev, command_status_to_response(switch_ret));
        break;
    }

    case CUSTOM_SET_TX_CH1_LO_FREQ_LOW_ADDR:
        state->set_tx_lo_low_flag = true;
        state->pending_tx_lo_low = command.data;
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_CH1_LO_FREQ_HIGH_ADDR:
    {
        int switch_ret = handle_tx_lo_high_write(state, command.data);
        e100_cmd_send_response(state->e100_dev, command_status_to_response(switch_ret));
        break;
    }

    case CUSTOM_SET_TX_CH1_LO_FREQ_ADDR:
    {
        int switch_ret = set_tx_freq(state, command.data64);
        if (switch_ret == 0)
        {
            (void)save_state_params(state);
        }
        else
        {
            fprintf(stderr, "set_tx_freq failed: %d, target=%llu\n",
                    switch_ret, (unsigned long long)command.data64);
        }
        e100_cmd_send_response(state->e100_dev, command_status_to_response(switch_ret));
        break;
    }

    case CUSTOM_SET_VITA_TIMESTAMP_LOW_ADDR:
        state->set_vita_time_low = command.data;
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_VITA_TIMESTAMP_HIGH_ADDR:
        state->set_vita_time_high = command.data;
        state->set_vita_time = (((uint64_t)state->set_vita_time_high) << 32) | state->set_vita_time_low;
        axi_sdr_ctrl_set_vita_timestamp(state->sdr_ctrl, state->set_vita_time);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_VITA_TIMESTAMP_ADDR:
        state->set_vita_time = command.data64;
        state->set_vita_time_low = (uint32_t)(command.data64 & 0xFFFFFFFFu);
        state->set_vita_time_high = (uint32_t)(command.data64 >> 32);
        axi_sdr_ctrl_set_vita_timestamp(state->sdr_ctrl, state->set_vita_time);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TIME_MODE_ADDR:
        state->time_mode = command.data;
        axi_sdr_ctrl_set_time_mode(state->sdr_ctrl, state->time_mode);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TIME_SYNC:
        axi_sdr_ctrl_set_time_sync(state->sdr_ctrl, command.data);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_TIMESTAMP_LOW_ADDR:
        state->set_tx_timestamp_low = command.data;
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_TIMESTAMP_HIGH_ADDR:
        state->set_tx_timestamp_high = command.data;
        state->set_tx_timestamp = (((uint64_t)state->set_tx_timestamp_high) << 32) | state->set_tx_timestamp_low;
        axi_sdr_ctrl_set_tx_timestamp(state->sdr_ctrl, state->set_tx_timestamp);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_TIMESTAMP_ADDR:
        state->set_tx_timestamp = command.data64;
        state->set_tx_timestamp_low = (uint32_t)(command.data64 & 0xFFFFFFFFu);
        state->set_tx_timestamp_high = (uint32_t)(command.data64 >> 32);
        axi_sdr_ctrl_set_tx_timestamp(state->sdr_ctrl, state->set_tx_timestamp);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_MODE:
        axi_sdr_ctrl_set_rx_mode_exit(state->sdr_ctrl, 1u);
        axi_sdr_ctrl_set_dma_s2mm_pkt_per_burst(state->sdr_ctrl, 1u);
        axi_sdr_ctrl_reset_pl(state->sdr_ctrl);
        axi_sdr_ctrl_set_rx_mode(state->sdr_ctrl, command.data);
        state->rx_mode = command.data;
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_MODE_EXIT:
    case CUSTOM_SET_STOP_RX:
        axi_sdr_ctrl_set_rx_mode_exit(state->sdr_ctrl, 1u);
        axi_sdr_ctrl_set_dma_s2mm_pkt_per_burst(state->sdr_ctrl, 1u);
        usleep(100000u);
        axi_sdr_ctrl_reset_pl(state->sdr_ctrl);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_STREAM_START:
    case CUSTOM_SET_START_RX:
        axi_sdr_ctrl_set_rx_stream_start(state->sdr_ctrl, 1u);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_MAX_PACKET_BYTES:
        state->max_sample_bytes_per_packet =
            clamp_rx_packet_sample_bytes(command.data, state->dma_mode);
        apply_rx_packet_sample_bytes(state);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_DMA_S2MM_PKT_PER_BURST:
        if (command.data > 1u)
        {
            printf("dma s2mm burst is unsupported by this FPGA image, force 1\n");
            fflush(stdout);
        }
        axi_sdr_ctrl_set_dma_s2mm_pkt_per_burst(state->sdr_ctrl, 1u);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RX_SAMPLE_NUMS_ADDR:
        state->rx_sample_nums = command.data;
        update_sample_bytes(state);
        axi_sdr_ctrl_set_rx_sample_bytes(state->sdr_ctrl, state->rx_sample_bytes);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_CAPTURE_START_ADDR:
        axi_sdr_ctrl_set_packet_capture_start(state->sdr_ctrl, 1u);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_SAMPLES_PER_PACKET:
        state->tx_sample_nums = command.data;
        update_tx_packet_bytes(state);
        axi_sdr_ctrl_set_tx_samples_per_packet(state->sdr_ctrl, state->tx_sample_bytes);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_SOURCE_SEL:
        axi_sdr_ctrl_set_tx_source_sel(state->sdr_ctrl, command.data);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_IGNORE_TIMESTAMPS:
        axi_sdr_ctrl_set_tx_ignore_timestamps(state->sdr_ctrl, command.data);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_TX_DDS_CTRL_WORD:
        axi_sdr_ctrl_set_tx_source_sel(state->sdr_ctrl, TX_SOURCE_DDS);
        axi_sdr_ctrl_set_tx_dds_ctrl_word(state->sdr_ctrl, command.data);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_SWAP_IQ:
        axi_sdr_ctrl_set_swap_iq(state->sdr_ctrl, command.data & 0x1u, (command.data >> 1) & 0x1u);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_START_TX:
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_STOP_TX:
        axi_sdr_ctrl_set_tx_source_sel(state->sdr_ctrl, TX_SOURCE_IQ);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_XFFT_ENABLE_ADDR:
    case CUSTOM_SET_XFFT_OVERLAP_ADDR:
    case CUSTOM_SET_XFFT_FFT_LEN:
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_SAMPLE_RATE_DY:
    {
        int switch_ret;
        state->sample_rate_dy = command.data;
        switch_ret = set_sample_rate(state, command.data);
        if (switch_ret == 0)
        {
            (void)save_state_params(state);
        }
        else
        {
            fprintf(stderr, "set_sample_rate_dy failed: %d, target=%u\n", switch_ret, command.data);
        }
        e100_cmd_send_response(state->e100_dev, command_status_to_response(switch_ret));
        break;
    }

    case CUSTOM_SET_RF_FRONT_DSA_ATT:
        state->rx_rffront_dsa_att = command.data;
        axi_sdr_ctrl_set_rffront_rdsa_att(state->sdr_ctrl, command.data);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_DMA_MODE:
        state->dma_mode = command.data;
        if (command.data == 0)
        {
            printf("dma uoe mode\n");
        }
        else if (command.data == 1)
        {
            printf("dma mode\n");
        }
        else if (command.data == 3)
        {
            printf("sample/replay dma mode\n");
        }
        else
        {
            printf("invalid dma command\n");
        }
        fflush(stdout);
        axi_sdr_ctrl_set_dma_mode(state->sdr_ctrl, command.data);
        apply_rx_packet_sample_bytes(state);
        printf("dma mode readback: %u\n",
               axi_sdr_ctrl_peek(state->sdr_ctrl, SET_DMA_MODE));
        fflush(stdout);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_LVDS_IF_RST:
        e100_rf_lvds_if_rst(state->rf);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;

    case CUSTOM_SET_RECORD_DMA_BLOCK_SIZE:
        state->record_dma_block_size = command.data;
        e100_cmd_send_response(state->e100_dev,
                               e100_record_config_valid(state) ||
                               state->record_length_bytes == 0u ? 0u : 1u);
        break;

    case CUSTOM_SET_RECORD_LENGTH_BYTES:
        state->record_length_bytes = command.data;
        e100_cmd_send_response(state->e100_dev,
                               e100_record_config_valid(state) ? 0u : 1u);
        break;

    case CUSTOM_SET_RECORD_START:
        if (command.data != 0u)
        {
            state->record_length_bytes = command.data;
        }
        ret = e100_record_start(state);
        e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
        break;

    case CUSTOM_SET_RECORD_DMA_READ_NEXT:
    {
        uint32_t chunk_bytes = 0u;
        uint64_t chunk_offset = state->record_dma_offset;

        ret = e100_record_dma_read_next(state, &chunk_bytes);
        e100_cmd_send_response(state->e100_dev,
                               ret == 0 ? chunk_bytes : command_status_to_response(ret));
        if (ret == 0 && chunk_bytes != 0u)
        {
            (void)e100_udp_data_drain_iq_hello(state->e100_dev);
            ret = e100_udp_data_send_iq(state->e100_dev,
                                        (const void *)state->record_dma->s2mm_buffers,
                                        chunk_bytes, chunk_offset);
            if (ret != 0)
            {
                fprintf(stderr, "record IQ UDP send failed\n");
            }
        }
        break;
    }

    case CUSTOM_SET_REPLAY_LENGTH_BYTES:
        state->replay_length_bytes = command.data;
        state->replay_dma_offset = 0u;
        state->replay_dma_last_bytes = 0u;
        e100_cmd_send_response(state->e100_dev,
                               e100_replay_config_valid(state) ? 0u : 1u);
        break;

    case CUSTOM_SET_REPLAY_START:
        if (command.data != 0u)
        {
            state->replay_length_bytes = command.data;
        }
        ret = e100_replay_start(state);
        e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
        break;

    case CUSTOM_SET_REPLAY_STOP:
        ret = axi_sdr_ctrl_set_replay_stop(state->sdr_ctrl);
        e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
        break;

    case CUSTOM_SET_REPLAY_DMA_WRITE_NEXT:
        ret = e100_replay_dma_write_next(state, command.data);
        e100_cmd_send_response(state->e100_dev,
                               ret == 0 ? command.data : command_status_to_response(ret));
        break;

    default:
        printf("Warning: unsupported control addr 0x%08x data 0x%08x cmd_id 0x%04x\n",
               command.addr, command.data, command.cmd_id);
        e100_cmd_send_response(state->e100_dev, 0u);
        break;
    }

    return 0;
}

static int handle_data(void *args)
{
    server_state_t *state = (server_state_t *)args;
    commad_config_t command;
    int ret;

    ret = e100_data_wait_for_command(state->e100_dev, &command);
    if (ret < 0)
    {
        return 0;
    }

    switch (command.addr)
    {
    case CUSTOM_SET_RECORD_DMA_READ_NEXT:
    {
        uint32_t chunk_bytes = 0u;
        uint64_t chunk_offset = state->record_dma_offset;

        ret = e100_record_dma_read_next(state, &chunk_bytes);
        e100_data_send_response(state->e100_dev,
                                ret == 0 ? chunk_bytes : command_status_to_response(ret));
        if (ret == 0 && chunk_bytes != 0u)
        {
            ret = e100_udp_data_send_iq(state->e100_dev,
                                        (const void *)state->record_dma->s2mm_buffers,
                                        chunk_bytes, chunk_offset);
            if (ret != 0)
            {
                fprintf(stderr, "record IQ UDP send failed\n");
            }
        }
        break;
    }

    case CUSTOM_SET_REPLAY_LENGTH_BYTES:
        state->replay_length_bytes = command.data;
        state->replay_dma_offset = 0u;
        state->replay_dma_last_bytes = 0u;
        e100_data_send_response(state->e100_dev,
                                e100_replay_config_valid(state) ? 0u : 1u);
        break;

    case CUSTOM_SET_REPLAY_START:
        if (command.data != 0u)
        {
            state->replay_length_bytes = command.data;
        }
        ret = e100_replay_start(state);
        e100_data_send_response(state->e100_dev, command_status_to_response(ret));
        break;

    case CUSTOM_SET_REPLAY_STOP:
        ret = axi_sdr_ctrl_set_replay_stop(state->sdr_ctrl);
        e100_data_send_response(state->e100_dev, command_status_to_response(ret));
        break;

    case CUSTOM_SET_REPLAY_DMA_WRITE_NEXT:
        ret = e100_replay_dma_write_next(state, command.data);
        e100_data_send_response(state->e100_dev,
                                ret == 0 ? command.data : command_status_to_response(ret));
        break;

    default:
        printf("Warning: unsupported data port addr 0x%08x data 0x%08x cmd_id 0x%04x\n",
               command.addr, command.data, command.cmd_id);
        e100_data_send_response(state->e100_dev, 0u);
        break;
    }

    return 0;
}

static void signal_handler(int signum)
{
    (void)signum;
    keep_running = 0;
}
