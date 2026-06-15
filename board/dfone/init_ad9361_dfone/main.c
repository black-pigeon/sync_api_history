/******************************************************************************/
/***************************** Include Files **********************************/
/******************************************************************************/
#include <inttypes.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <inttypes.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <unistd.h>


#include "app_config.h"
#include "ad9361_api.h"
#include "parameters.h"
#include "no_os_spi.h"
#include "no_os_gpio.h"
#include "no_os_delay.h"
// #include "linux_spi.h"
#include "linux_gpio.h"
#include "axi_adc_core.h"
#include "axi_dac_core.h"
#include "no_os_error.h"

#include "axi_center_ctrl.h"
#include "axi_dma_control.h"
#include "utils.h"
#include "epoll_loop.h"
#include "dfone_manager.h"
#include "dfone_cal_table.h"
#include "dfone_cal_table_service.h"
#include "dfone_hardware_auth.h"
#include "adf4002.h"
#include "dfone_ad9361_config.h"


/******************************************************************************/
/************************ Variables Definitions *******************************/
/******************************************************************************/
#define AD9361_ADC_DAC_BYTES_PER_SAMPLE 2
#define CMD_PORT 49208
#define DATA_PORT 49209
#define CAL_PHASE_COUNT 7

#define TX_TEST 	0
#define TX_ACTIVE_PHY_INDEX 2
#define AD9361_MCS_MASTER_PHY_INDEX 0
#define TX_ACTIVE_CH TX1
#define TX_INACTIVE_CH TX2
#define TX_ACTIVE_RF_PORT TXA
#define TX_MUTE_ATTEN_MDB 89750U
#define TX_TEST_SWEEP_START_HZ 70000000ULL
#define TX_TEST_SWEEP_STOP_HZ 6000000000ULL
#define TX_TEST_SWEEP_STEP_HZ 3000000ULL
#define TX_TEST_SWEEP_DWELL_MS 600U
#define TX_TEST_ATTEN_MDB 3000
#define MAX_RF_BW_HZ 56000000U

extern struct ad9361_rf_phy *ad9361_phy[4];

static int check_init_step(const char *label, int ret)
{
	if (ret < 0) {
		fprintf(stderr, "%s failed: %d\n", label, ret);
		return -1;
	}

	return 0;
}

static int configure_active_tx_path(struct ad9361_rf_phy *phy,
				    uint32_t active_atten_mdb)
{
	if (!phy)
		return -1;

	if (check_init_step("Active TX RF port select",
			    ad9361_set_tx_rf_port_output(phy, TX_ACTIVE_RF_PORT)))
		return -1;
	if (check_init_step("Active TX channel attenuation",
			    ad9361_set_tx_attenuation(phy, TX_ACTIVE_CH,
						      active_atten_mdb)))
		return -1;
	if (check_init_step("Inactive TX channel mute",
			    ad9361_set_tx_attenuation(phy, TX_INACTIVE_CH,
						      TX_MUTE_ATTEN_MDB)))
		return -1;

	return 0;
}

static int dfone_set_tx_lo_powerdown(bool powerdown)
{
	struct ad9361_rf_phy *phy = ad9361_phy[TX_ACTIVE_PHY_INDEX];

	if (!phy)
		return -1;

	return ad9361_tx_lo_powerdown(phy, powerdown ? 1 : 0);
}

static uint32_t dfone_calibration_tx_atten_db(uint64_t freq_hz)
{
	if (freq_hz > 5200000000ULL) {
		return 0;
	}
	if (freq_hz < 1400000000ULL) {
		return 10;
	}
	if (freq_hz <= 2200000000ULL) {
		return 8;
	}
	return 3;
}

static int init_ad9361_device(size_t phy_index, const char *name,
			      uint8_t spi_cs, int32_t reset_gpio,
			      int32_t sync_gpio, uint32_t rx_base,
			      uint32_t tx_base)
{
	char step[64];
	int ret;

	default_init_param.spi_param.chip_select = spi_cs;
	default_init_param.gpio_resetb.number = reset_gpio;
	default_init_param.gpio_sync.number = sync_gpio;
	default_init_param.gpio_cal_sw1.number = -1;
	default_init_param.gpio_cal_sw2.number = -1;
	default_init_param.xo_disable_use_ext_refclk_enable = 1;
	default_init_param.digital_interface_tune_skip_mode = 1;
	// if (phy_index == 2)
	// {
	// 	default_init_param.digital_interface_tune_skip_mode = 0;
	// } else{
	// 	default_init_param.digital_interface_tune_skip_mode = 1;
	// }
	
	
	rx_adc_init.base = rx_base;
	tx_dac_init.base = tx_base;

	snprintf(step, sizeof(step), "%s init", name);
	ret = ad9361_init(&ad9361_phy[phy_index], &default_init_param);
	if (check_init_step(step, ret) || ad9361_phy[phy_index] == NULL)
		return -1;

	snprintf(step, sizeof(step), "%s TX FIR config", name);
	if (check_init_step(step, ad9361_set_tx_fir_config(ad9361_phy[phy_index],
							   tx_fir_config)))
		return -1;

	snprintf(step, sizeof(step), "%s RX FIR config", name);
	if (check_init_step(step, ad9361_set_rx_fir_config(ad9361_phy[phy_index],
							   rx_fir_config)))
		return -1;

	printf("%s initial ok \r\n", name);
	return 0;
}

static int ad9361_do_mcs_all(struct ad9361_rf_phy **phys, size_t count,
			     size_t master_index)
{
	uint32_t ensm_modes[4] = {0};
	struct ad9361_rf_phy *master;

	if (phys == NULL || count == 0 || count > 4 || master_index >= count)
		return -1;
	master = phys[master_index];
	if (master == NULL)
		return -1;

	// for (size_t i = 0; i < count; i++) {
	// 	int32_t reg;

	// 	if (phys[i] == NULL)
	// 		return -1;
	// 	if (i == master_index)
	// 		continue;

	// 	reg = ad9361_spi_read(master->spi, REG_RX_CLOCK_DATA_DELAY);
	// 	ad9361_spi_write(phys[i]->spi, REG_RX_CLOCK_DATA_DELAY, reg);
	// 	reg = ad9361_spi_read(master->spi, REG_TX_CLOCK_DATA_DELAY);
	// 	ad9361_spi_write(phys[i]->spi, REG_TX_CLOCK_DATA_DELAY, reg);
	// }

	for (size_t i = 0; i < count; i++) {
		ad9361_get_en_state_machine_mode(phys[i], &ensm_modes[i]);
		ad9361_set_en_state_machine_mode(phys[i], ENSM_MODE_ALERT);
	}

	for (int32_t step = 0; step <= 5; step++) {
		for (size_t i = 0; i < count; i++) {
			if (i == master_index)
				continue;
			ad9361_mcs(phys[i], step);
		}
		ad9361_mcs(master, step);
		no_os_mdelay(100);
	}

	for (size_t i = 0; i < count; i++)
		ad9361_set_en_state_machine_mode(phys[i], ensm_modes[i]);

	return 0;
}

typedef struct state_struct
{
	dfone_manager *dfone_dev;
	axi_dma_control *dma_dev;
	axi_dma_control *record_dma_dev;
	axi_center_ctrl *ctrl_dev;
	struct no_os_spi_desc *adf4002_spi;

	bool set_rx_lo_low_flag;
	bool set_cal_rx_lo_low_flag;
		
	uint32_t rx_lo_low;
	uint32_t rx_lo_high;
	uint64_t rx_lo_freq;
	uint32_t cal_rx_lo_low;
	uint32_t cal_rx_lo_high;
	uint64_t cal_rx_lo_freq;
	uint32_t rx_gain;
	uint32_t sample_rate;
	uint8_t phase_comp_mask;
	int16_t phase_comp[CAL_PHASE_COUNT];
	uint8_t record_chan_mask;
	bool record_has_ssd;
	dfone_cal_table cal_table;

} state_t;

static int dfone_tx_reference_start(state_t *state)
{
	if (!state || !state->ctrl_dev)
		return -1;

	if (dfone_set_tx_lo_powerdown(false) < 0) {
		fprintf(stderr, "failed to power up TX LO\r\n");
		return -1;
	}
	no_os_mdelay(10);
	axi_center_ctrl_set_tx_pa_en(state->ctrl_dev, 1);
	axi_center_ctrl_set_tx_cal_send_en(state->ctrl_dev, 1);
	return 0;
}

static void dfone_tx_reference_stop(state_t *state)
{
	if (state && state->ctrl_dev) {
		axi_center_ctrl_set_tx_cal_send_en(state->ctrl_dev, 0);
		axi_center_ctrl_set_tx_pa_en(state->ctrl_dev, 0);
	}

	if (dfone_set_tx_lo_powerdown(true) < 0)
		fprintf(stderr, "failed to power down TX LO\r\n");
}

/* Epoll event handler */
typedef int (*epoll_event_handler)(state_t *state);

/* Private variables */
volatile sig_atomic_t keep_running = 1;
#define STATE_PARAMS_MAGIC 0x53544154

/* Private function */
static int handle_control(void *args);
static void signal_handler(int signum);
static int apply_board_calibration_from_table(state_t *state, const char *reason);
static void board_calibration_table_updated(const char *path, void *ctx);

static uint32_t clamp_rf_bandwidth_hz(uint32_t sample_rate_hz)
{
	return sample_rate_hz > MAX_RF_BW_HZ ? MAX_RF_BW_HZ : sample_rate_hz;
}

static uint64_t monotonic_ms(void)
{
	struct timespec ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
		return 0;

	return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

static int apply_sample_rate_and_bandwidth(state_t *state, uint32_t sample_rate_hz)
{
	uint64_t t0 = monotonic_ms();
	uint32_t bandwidth_hz = clamp_rf_bandwidth_hz(sample_rate_hz);

	for (size_t i = 0; i < 4; i++) {
		if (ad9361_set_rx_sampling_freq(ad9361_phy[i], sample_rate_hz) < 0)
			return -1;
		if (ad9361_set_tx_sampling_freq(ad9361_phy[i], sample_rate_hz) < 0)
			return -1;
		if (ad9361_set_rx_rf_bandwidth(ad9361_phy[i], bandwidth_hz) < 0)
			return -1;
		if (ad9361_set_tx_rf_bandwidth(ad9361_phy[i], bandwidth_hz) < 0)
			return -1;
	}

	if (state) {
		state->sample_rate = sample_rate_hz;
	}

	printf("timing sample_rate_rf sample_rate=%u bw=%u elapsed_ms=%" PRIu64 "\r\n",
	       sample_rate_hz, bandwidth_hz, monotonic_ms() - t0);
	return 0;
}

static int apply_board_calibration_from_table(state_t *state, const char *reason)
{
	int16_t phase[CAL_PHASE_COUNT] = {0};
	dfone_cal_table_entry matched;
	uint64_t delta_hz = 0;

	if (!state || !state->ctrl_dev)
		return -1;
	if (state->sample_rate == 0 || state->rx_lo_freq == 0)
		return -1;

	if (dfone_cal_table_find(&state->cal_table,
				 state->sample_rate,
				 state->rx_lo_freq,
				 phase,
				 &matched,
				 &delta_hz) != 0) {
		fprintf(stderr,
			"board calibration table miss reason=%s sample_rate=%u rx_lo=%" PRIu64 "\r\n",
			reason ? reason : "unknown",
			state->sample_rate,
			state->rx_lo_freq);
		return -1;
	}

	memcpy(state->phase_comp, phase, sizeof(state->phase_comp));
	state->phase_comp_mask = 0x7F;
	axi_center_ctrl_set_switch_phase(state->ctrl_dev, state->phase_comp);
	printf("board calibration applied reason=%s requested_sr=%u requested_rx_lo=%" PRIu64
	       " matched_sr=%u matched_rx_lo=%" PRIu64 " delta_hz=%" PRIu64 "\r\n",
	       reason ? reason : "unknown",
	       state->sample_rate,
	       state->rx_lo_freq,
	       matched.sample_rate_hz,
	       matched.rx_lo_hz,
	       delta_hz);
	return 0;
}

static void board_calibration_table_updated(const char *path, void *ctx)
{
	state_t *state = (state_t *)ctx;

	if (!state || !path)
		return;
	if (strcmp(path, DFONE_CAL_TABLE_DEFAULT_PATH) != 0)
		return;

	if (dfone_cal_table_reload(&state->cal_table) == 0) {
		(void)apply_board_calibration_from_table(state, "table updated");
	} else {
		fprintf(stderr, "reload board calibration table failed: %s\r\n", path);
	}
}


#define  IQ_SIZE_BYTES        (4*1024*1024)
#define  IQ_FRAME_BYTES       32u
#define  SAMPLE_SIZE 			IQ_SIZE_BYTES/IQ_FRAME_BYTES
#define  CAL_CAPTURE_SAMPLES  65536u
#define  CAL_PHASE_MAX_BLOCKS 8u
#define  CAL_PHASE_MIN_BLOCK_SAMPLES 65536u
#define  RECORD_MB_BYTES      (1024ULL * 1024ULL)
#define  RECORD_MIN_STEP_MB   4u
#define  RECORD_NO_SSD_MAX_MB 1024u
#define  RECORD_SSD_MAX_MB    (1024u * 1024u)
#define  RECORD_DONE_STATUS_MASK 0x1u
#define  RECORD_DONE_SETTLE_US 1000u
#define  RECORD_DONE_POLL_US 1000u
// global struct
struct ad9361_rf_phy *ad9361_phy[4];
int16_t phase_switch0[7] = {0};
int16_t phase_switch1[7] = {0};
int16_t phase_diff[7] = {0};
int16_t phase_diff_mean = 0;

axi_center_ctrl ctrl_dev;
axi_dma_control dma_dev;
axi_dma_control record_dma_dev;



static int save_iq_cs16(const axi_dma_control *iq_dma, size_t bytes, const char *path)
{
    FILE *fp = fopen(path, "w+");
    if (!fp) {
        perror("open iq file failed");
        return -1;
    }

    size_t written = fwrite((const void *)iq_dma->s2mm_buffers, 1, bytes, fp);
    if (written != bytes) {
        fprintf(stderr, "write iq file failed, written=%zu, expect=%zu\n", written, bytes);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return 0;
}

static void dfone_pack_header(uint32_t *buf, const dfone_header_t *hdr)
{
	buf[0] = (((uint32_t)hdr->sid) << 24) | (hdr->packet_len);
	buf[1] = (((uint32_t)hdr->magic_type) << 16) | (hdr->seq);
	buf[2] = hdr->timestamp & 0xFFFFFFFF;
	buf[3] = (hdr->timestamp >> 32) & 0xFFFFFFFF;
	for (size_t i = 0; i < DFONE_PACKET_HEADER_EXTENSION_WORDS; ++i) {
		buf[4 + i] = hdr->extension_words[i];
	}
}


static int dfone_send_cal_result(state_t *state, const int16_t *phase_diff, size_t count)
{
	uint8_t payload[32] = {0};
	uint64_t freq = state->rx_lo_freq;

	if (count > CAL_PHASE_COUNT) {
		count = CAL_PHASE_COUNT;
	}

	memcpy(payload, &freq, sizeof(freq));
	for (size_t i = 0; i < count; ++i) {
		int16_t v = phase_diff[i];
		memcpy(payload + sizeof(freq) + i * sizeof(int16_t), &v, sizeof(int16_t));
	}

	dfone_header_t pkt = {0};
	uint32_t hdr_buf[DFONE_PACKET_HEADER_WORDS] = {};
	pkt.magic_type = PACKET_TYPE_CAL;
	pkt.seq = (uint16_t)(state->dfone_dev->tx_seqno & 0xFFFF);
	state->dfone_dev->tx_seqno += 1;
	pkt.sid = 0x70;
	pkt.packet_len = (uint32_t)(sizeof(hdr_buf) + sizeof(payload));
	pkt.timestamp = 0;
	dfone_pack_header(hdr_buf, &pkt);

	if (dfone_data_send_packet(state->dfone_dev, hdr_buf, sizeof(hdr_buf), payload, sizeof(payload)) < 0) {
		return -1;
	}
	return 0;
}

static size_t dfone_capture_bytes_for_samples(state_t *state, uint32_t requested_samples)
{
	size_t capture_bytes = IQ_SIZE_BYTES;

	if (requested_samples > 1) {
		capture_bytes = (size_t)requested_samples * IQ_FRAME_BYTES;
	}
	if (capture_bytes > state->dma_dev->s2mm_len) {
		capture_bytes = state->dma_dev->s2mm_len;
	}
	if (capture_bytes > IQ_SIZE_BYTES) {
		capture_bytes = IQ_SIZE_BYTES;
	}
	return (capture_bytes / IQ_FRAME_BYTES) * IQ_FRAME_BYTES;
}

static int dfone_capture_and_send_iq(state_t *state, uint32_t requested_samples)
{
	size_t capture_bytes = dfone_capture_bytes_for_samples(state, requested_samples);
	if (capture_bytes == 0) {
		return -1;
	}

	uint32_t capture_len = (uint32_t)(capture_bytes / IQ_FRAME_BYTES);
	axi_center_ctrl_set_sample_caprure_len(state->ctrl_dev, capture_len);
	axi_center_ctrl_set_sample_caprure_en(state->ctrl_dev);
	if (axi_dma_control_s2mm_transfer(state->dma_dev, (uint32_t)capture_bytes) != 0) {
		axi_dma_control_reset(state->dma_dev);
		return -1;
	}

	dfone_header_t pkt = {0};
	uint32_t hdr_buf[DFONE_PACKET_HEADER_WORDS] = {};
	pkt.magic_type = PACKET_TYPE_RX_IQ;
	pkt.seq = (uint16_t)(state->dfone_dev->tx_seqno & 0xFFFF);
	state->dfone_dev->tx_seqno += 1;
	pkt.sid = 0x70;
	pkt.packet_len = (uint32_t)(sizeof(hdr_buf) + capture_bytes);
	pkt.timestamp = 0;
	dfone_pack_header(hdr_buf, &pkt);

	if (dfone_data_send_packet(state->dfone_dev,
				     hdr_buf,
				     sizeof(hdr_buf),
				     (const void *)state->dma_dev->s2mm_buffers,
				     capture_bytes) < 0) {
		return -1;
	}

	return 0;
}

static int dfone_capture_internal_calibrated_without_switch_table(state_t *state,
								  uint32_t requested_samples)
{
	int16_t zero_phase[CAL_PHASE_COUNT] = {0};
	size_t capture_bytes = dfone_capture_bytes_for_samples(state, requested_samples);
	if (capture_bytes == 0) {
		return -1;
	}

	uint32_t capture_len = (uint32_t)(capture_bytes / IQ_FRAME_BYTES);
	axi_center_ctrl_set_dma_src(state->ctrl_dev, 1);
	axi_center_ctrl_set_switch_phase(state->ctrl_dev, zero_phase);
	axi_center_ctrl_set_sample_caprure_len(state->ctrl_dev, capture_len);
	axi_center_ctrl_set_sample_caprure_en(state->ctrl_dev);
	if (axi_dma_control_s2mm_transfer(state->dma_dev, (uint32_t)capture_bytes) != 0) {
		axi_center_ctrl_set_switch_phase(state->ctrl_dev, state->phase_comp);
		axi_dma_control_reset(state->dma_dev);
		return -1;
	}
	axi_center_ctrl_set_switch_phase(state->ctrl_dev, state->phase_comp);

	dfone_header_t pkt = {0};
	uint32_t hdr_buf[DFONE_PACKET_HEADER_WORDS] = {};
	pkt.magic_type = PACKET_TYPE_RX_IQ;
	pkt.seq = (uint16_t)(state->dfone_dev->tx_seqno & 0xFFFF);
	state->dfone_dev->tx_seqno += 1;
	pkt.sid = 0x70;
	pkt.packet_len = (uint32_t)(sizeof(hdr_buf) + capture_bytes);
	pkt.timestamp = 0;
	dfone_pack_header(hdr_buf, &pkt);

	return dfone_data_send_packet(state->dfone_dev,
				      hdr_buf,
				      sizeof(hdr_buf),
				      (const void *)state->dma_dev->s2mm_buffers,
				      capture_bytes);
}

static bool dfone_record_channel_mask_valid(uint8_t mask)
{
	return mask == 0x1 || mask == 0x3 || mask == 0xF;
}

static bool dfone_record_update_ssd_status(state_t *state)
{
	if (!state || !state->ctrl_dev)
		return false;

	state->record_has_ssd =
		(axi_center_ctrl_get_ssd_exist_status(state->ctrl_dev) & 0x1u) != 0;
	return state->record_has_ssd;
}

static int dfone_record_validate(state_t *state, uint32_t record_mb)
{
	if (!state || !state->record_dma_dev || !state->ctrl_dev)
		return -1;
	if (!dfone_record_channel_mask_valid(state->record_chan_mask))
		return -1;
	if (record_mb == 0 || (record_mb % RECORD_MIN_STEP_MB) != 0)
		return -1;

	dfone_record_update_ssd_status(state);
	const uint32_t max_mb = state->record_has_ssd ? RECORD_SSD_MAX_MB : RECORD_NO_SSD_MAX_MB;
	if (record_mb > max_mb)
		return -1;

	return 0;
}

static int dfone_record_wait_done(state_t *state)
{
	usleep(RECORD_DONE_SETTLE_US);

	while (keep_running) {
		uint32_t status = axi_center_ctrl_get_record_status(state->ctrl_dev);

		if ((status & RECORD_DONE_STATUS_MASK) != 0)
			return 0;

		usleep(RECORD_DONE_POLL_US);
	}

	return -1;
}

static int dfone_record_send_chunk(state_t *state, uint64_t offset_bytes, size_t chunk_bytes)
{
	dfone_header_t pkt = {0};
	uint32_t hdr_buf[DFONE_PACKET_HEADER_WORDS] = {};

	pkt.magic_type = PACKET_TYPE_RECORD_IQ;
	pkt.seq = (uint16_t)(state->dfone_dev->tx_seqno & 0xFFFF);
	state->dfone_dev->tx_seqno += 1;
	pkt.sid = 0x70;
	pkt.packet_len = (uint32_t)(sizeof(hdr_buf) + chunk_bytes);
	pkt.timestamp = offset_bytes;
	dfone_pack_header(hdr_buf, &pkt);

	return dfone_data_send_packet(state->dfone_dev,
				      hdr_buf,
				      sizeof(hdr_buf),
				      (const void *)state->record_dma_dev->s2mm_buffers,
				      chunk_bytes);
}

static int dfone_record_and_stream_iq(state_t *state, uint32_t record_mb)
{
	if (dfone_record_validate(state, record_mb) < 0)
		return -1;

	const uint64_t record_bytes = (uint64_t)record_mb * RECORD_MB_BYTES;
	uint64_t sent_bytes = 0;

	axi_center_ctrl_set_record_enable_chan(state->ctrl_dev, state->record_chan_mask);
	axi_center_ctrl_set_record_dma_block_size(state->ctrl_dev, BLOCK_SIZE_ONE_BURST);
	// axi_dma_control_reset(state->record_dma_dev);
	axi_center_ctrl_set_record_start(state->ctrl_dev, record_bytes);

	if (dfone_record_wait_done(state) < 0) {
		fprintf(stderr, "record wait done failed\r\n");
		return -1;
	}

	while (sent_bytes < record_bytes) {
		uint64_t remaining = record_bytes - sent_bytes;
		uint32_t chunk = remaining > BLOCK_SIZE_ONE_BURST ?
			BLOCK_SIZE_ONE_BURST : (uint32_t)remaining;

		if (axi_dma_control_s2mm_transfer(state->record_dma_dev, chunk) != 0) {
			axi_dma_control_reset(state->record_dma_dev);
			return -1;
		}

		if (dfone_record_send_chunk(state, sent_bytes, chunk) < 0) {
			return -1;
		}

		sent_bytes += chunk;
	}

	return 0;
}

static int16_t wrap_phase_counts(int32_t v)
{
	while (v > 8191) v -= 16384;
	while (v < -8192) v += 16384;
	if (v > 32767) v = 32767;
	if (v < -32768) v = -32768;
	return (int16_t)v;
}

static int compute_block_phase_dc_removed(const int16_t *raw,
					  size_t start_frame,
					  size_t end_frame,
					  int ch,
					  double *out_phase)
{
	const int channels = 8;
	const int stride = channels * 2; /* I/Q per channel */
	double ref_re_mean = 0.0;
	double ref_im_mean = 0.0;
	double sig_re_mean = 0.0;
	double sig_im_mean = 0.0;
	double sum_re = 0.0;
	double sum_im = 0.0;

	if (!raw || !out_phase || end_frame <= start_frame)
		return -1;

	const size_t count = end_frame - start_frame;

	for (size_t n = start_frame; n < end_frame; ++n) {
		size_t base = n * (size_t)stride;
		ref_re_mean += raw[base + 0];
		ref_im_mean += raw[base + 1];
		sig_re_mean += raw[base + (size_t)ch * 2];
		sig_im_mean += raw[base + (size_t)ch * 2 + 1];
	}

	ref_re_mean /= (double)count;
	ref_im_mean /= (double)count;
	sig_re_mean /= (double)count;
	sig_im_mean /= (double)count;

	for (size_t n = start_frame; n < end_frame; ++n) {
		size_t base = n * (size_t)stride;
		double ref_re = (double)raw[base + 0] - ref_re_mean;
		double ref_im = (double)raw[base + 1] - ref_im_mean;
		double sig_re = (double)raw[base + (size_t)ch * 2] - sig_re_mean;
		double sig_im = (double)raw[base + (size_t)ch * 2 + 1] - sig_im_mean;
		sum_re += sig_re * ref_re + sig_im * ref_im;
		sum_im += sig_im * ref_re - sig_re * ref_im;
	}

	if (sum_re == 0.0 && sum_im == 0.0)
		return -1;

	*out_phase = atan2(sum_im, sum_re);
	return 0;
}

static int compute_phase_from_dma(state_t *state, uint32_t requested_samples, int16_t out_phase[CAL_PHASE_COUNT])
{
	if (!state || !state->dma_dev || !out_phase) {
		return -1;
	}

	size_t capture_bytes = dfone_capture_bytes_for_samples(state, requested_samples);
	if (capture_bytes == 0) {
		return -1;
	}

	uint32_t capture_len = (uint32_t)(capture_bytes / IQ_FRAME_BYTES);
	axi_center_ctrl_set_sample_caprure_len(state->ctrl_dev, capture_len);
	axi_center_ctrl_set_sample_caprure_en(state->ctrl_dev);
	if (axi_dma_control_s2mm_transfer(state->dma_dev, (uint32_t)capture_bytes) != 0) {
		axi_dma_control_reset(state->dma_dev);
		return -1;
	}

	const int16_t *raw = (const int16_t *)(state->dma_dev->s2mm_buffers);
	size_t samples = capture_bytes / IQ_FRAME_BYTES;
	if (samples == 0) {
		return -1;
	}

	const double scale = 16384.0 / (2.0 * 3.141592653589793);
	size_t blocks = samples / CAL_PHASE_MIN_BLOCK_SAMPLES;
	if (blocks < 1)
		blocks = 1;
	if (blocks > CAL_PHASE_MAX_BLOCKS)
		blocks = CAL_PHASE_MAX_BLOCKS;

	for (int k = 0; k < CAL_PHASE_COUNT; ++k) {
		double phase_re = 0.0;
		double phase_im = 0.0;
		size_t valid_blocks = 0;
		int ch = k + 1;

		for (size_t b = 0; b < blocks; ++b) {
			size_t start = b * samples / blocks;
			size_t end = (b + 1) * samples / blocks;
			double block_phase = 0.0;

			if (compute_block_phase_dc_removed(raw, start, end, ch,
							   &block_phase) < 0)
				continue;

			phase_re += cos(block_phase);
			phase_im += sin(block_phase);
			valid_blocks++;
		}

		if (valid_blocks == 0 || (phase_re == 0.0 && phase_im == 0.0))
			return -1;

		double ang = atan2(phase_im, phase_re);
		int32_t v = (int32_t)lrint(ang * scale);
		out_phase[k] = wrap_phase_counts(v);
	}

	return 0;
}

static int dfone_calibrate_internal_phase_to_ch0(state_t *state,
						 int16_t out_phase[CAL_PHASE_COUNT])
{
	int ret = 0;

	if (!state || !state->ctrl_dev || !out_phase) {
		return -1;
	}

	uint64_t freq_hz = state->rx_lo_freq;
	if (freq_hz == 0) {
		freq_hz = default_init_param.rx_synthesizer_frequency_hz;
	}
	uint32_t atten_mdb = dfone_calibration_tx_atten_db(freq_hz) * 1000U;
	if (!ad9361_phy[TX_ACTIVE_PHY_INDEX] ||
	    ad9361_set_tx_attenuation(ad9361_phy[TX_ACTIVE_PHY_INDEX],
				      TX_ACTIVE_CH,
				      atten_mdb) < 0) {
		fprintf(stderr, "failed to set TX calibration attenuation\r\n");
		return -1;
	}
	no_os_mdelay(10);

	// 使能TX LO、PA和TX参考信号发送
	if (dfone_tx_reference_start(state) < 0) {
		ret = -1;
		goto cleanup;
	}
	// 设置RF SWITCH到内部
	axi_center_ctrl_set_rf_switch(state->ctrl_dev, 0);
	// 设置DMA源为未校准前的IQ信号
	axi_center_ctrl_set_dma_src(state->ctrl_dev, 0);
	no_os_mdelay(10);

	// 计算相位差
	if (compute_phase_from_dma(state, CAL_CAPTURE_SAMPLES, out_phase) < 0) {
		ret = -1;
		goto cleanup;
	}
	// 设置相位差
	axi_center_ctrl_set_cal_phase(state->ctrl_dev, out_phase);

	for (size_t i = 0; i < CAL_PHASE_COUNT; i++) {
		printf("cal_phase_internal_0_%zu:%d\r\n", i + 1, out_phase[i]);
	}

cleanup:
	// 校准结束，将射频开关切换到外部天线位置
	// 设置射频开关到通道1
	axi_center_ctrl_set_rf_switch(state->ctrl_dev, 1);
	// 设置DMA源未相位补偿之后的数据
	axi_center_ctrl_set_dma_src(state->ctrl_dev,1);

	// 停止发送并关闭TX LO
	dfone_tx_reference_stop(state);

	if (ad9361_phy[TX_ACTIVE_PHY_INDEX] &&
	    ad9361_set_tx_attenuation(ad9361_phy[TX_ACTIVE_PHY_INDEX],
				      TX_ACTIVE_CH,
				      TX_MUTE_ATTEN_MDB) < 0) {
		fprintf(stderr, "failed to set TX attenuation to mute after calibration\r\n");
		ret = -1;
	}

	return ret;
}

void ad9361_baseband_sync(){
	// if (ad9361_do_mcs_all(ad9361_phy, 4, AD9361_MCS_MASTER_PHY_INDEX))
	// 	fprintf(stderr, "AD9361 MCS failed\r\n");
	// usleep(1000);
	axi_center_ctrl_set_baseband_adc_sync(&ctrl_dev);
	no_os_mdelay(10);
}

void ad9361_baseband_mcs_sync(){
	if (ad9361_do_mcs_all(ad9361_phy, 4, AD9361_MCS_MASTER_PHY_INDEX))
		fprintf(stderr, "AD9361 MCS failed\r\n");
	usleep(1000);
	axi_center_ctrl_set_baseband_adc_sync(&ctrl_dev);
	no_os_mdelay(10);
}

static int dfone_set_all_rx_and_active_tx_lo(uint64_t lo_hz)
{
	for (size_t i = 0; i < 4; i++) {
		if (ad9361_set_rx_lo_freq(ad9361_phy[i], lo_hz) < 0)
			return -1;
	}

	if (ad9361_set_tx_lo_freq(ad9361_phy[TX_ACTIVE_PHY_INDEX], lo_hz) < 0)
		return -1;

	return 0;
}

static int dfone_apply_calibration_rx_lo(state_t *state, uint64_t lo_hz)
{
	uint64_t t0 = monotonic_ms();
	uint64_t t_set;
	if (!state)
		return -1;

	state->cal_rx_lo_freq = lo_hz;
	state->cal_rx_lo_low = (uint32_t)(lo_hz & 0xFFFFFFFFu);
	state->cal_rx_lo_high = (uint32_t)((lo_hz >> 32) & 0xFFFFFFFFu);
	state->set_cal_rx_lo_low_flag = false;

	if (dfone_set_all_rx_and_active_tx_lo(lo_hz) < 0)
		return -1;

	t_set = monotonic_ms();
	ad9361_baseband_sync();
	printf("timing cal_rx_lo lo_hz=%" PRIu64
	       " set_rf_ms=%" PRIu64
	       " sync_ms=%" PRIu64
	       " total_ms=%" PRIu64 "\r\n",
	       lo_hz,
	       t_set - t0,
	       monotonic_ms() - t_set,
	       monotonic_ms() - t0);
	return 0;
}

static int dfone_apply_rx_lo(state_t *state, uint64_t lo_hz)
{
	uint64_t t0 = monotonic_ms();
	uint64_t t_set;
	uint64_t t_sync;
	uint64_t t_table;
	uint64_t t_settle;
	if (!state)
		return -1;

	state->rx_lo_freq = lo_hz;
	state->rx_lo_low = (uint32_t)(lo_hz & 0xFFFFFFFFu);
	state->rx_lo_high = (uint32_t)((lo_hz >> 32) & 0xFFFFFFFFu);
	state->set_rx_lo_low_flag = false;

	if (dfone_set_all_rx_and_active_tx_lo(lo_hz) < 0)
		return -1;

	t_set = monotonic_ms();
	ad9361_baseband_mcs_sync();
	t_sync = monotonic_ms();
	(void)apply_board_calibration_from_table(state, "rx lo set");
	t_table = monotonic_ms();
	usleep(50000);
	t_settle = monotonic_ms();

	if (dfone_calibrate_internal_phase_to_ch0(state, phase_switch0) < 0) {
		dfone_tx_reference_stop(state);
		return -1;
	}

	printf("timing rx_lo lo_hz=%" PRIu64
	       " set_rf_ms=%" PRIu64
	       " mcs_sync_ms=%" PRIu64
	       " table_cal_ms=%" PRIu64
	       " settle_ms=%" PRIu64
	       " internal_cal_ms=%" PRIu64
	       " total_ms=%" PRIu64 "\r\n",
	       lo_hz,
	       t_set - t0,
	       t_sync - t_set,
	       t_table - t_sync,
	       t_settle - t_table,
	       monotonic_ms() - t_settle,
	       monotonic_ms() - t0);

	return 0;
}

/***************************************************************************//**
 * @brief main
*******************************************************************************/
#define DMA_BUFFER_SIZE 65536*4*2
int main(void)
{
	pthread_mutex_t  mutex_e100;
	struct no_os_spi_desc *adf4002_spi = NULL;
	state_t state;

	if (dfone_hardware_auth_check_default() != 0)
		return EXIT_FAILURE;

	pthread_mutex_init(&mutex_e100, NULL);
	memset(&state, 0, sizeof(state));
	if (dfone_cal_table_init(&state.cal_table, DFONE_CAL_TABLE_DEFAULT_PATH) != 0) {
		fprintf(stderr, "failed to initialize board calibration table\r\n");
		return EXIT_FAILURE;
	}
	if (dfone_cal_table_reload(&state.cal_table) != 0) {
		fprintf(stderr,
			"board calibration table not loaded yet: %s\r\n",
			DFONE_CAL_TABLE_DEFAULT_PATH);
	}

	// DFONE 与上位机沟通的对象
	dfone_manager dfone_dev;
	dfone_manager_init(&dfone_dev, CMD_PORT, DATA_PORT);

	// FPGA控制部分对象初始化
	axi_center_ctrl_init(&ctrl_dev, AXI_CENTER_CTRL_BASE_ADDR, AXI_CENTER_CTRL_RANGE);
	axi_center_ctrl_set_ref_clk_sel(&ctrl_dev, 0);

	// AXI DMA 对象初始化
	axi_dma_control_init(&dma_dev, CUSTOME_IQ_DMA_NODE);
	axi_dma_control_init(&record_dma_dev, CUSTOME_RECORD_DMA_NODE);
	

	state.dfone_dev = &dfone_dev;
	state.dma_dev = &dma_dev;
	state.record_dma_dev = &record_dma_dev;
	state.ctrl_dev = &ctrl_dev;
	state.adf4002_spi = adf4002_spi;
	state.rx_lo_freq = default_init_param.rx_synthesizer_frequency_hz;
	state.record_chan_mask = 0x1;
	dfone_record_update_ssd_status(&state);

	if (check_init_step("ADF4002 init", adf4002_init(&adf4002_spi)))
		return EXIT_FAILURE;
	state.adf4002_spi = adf4002_spi;
	printf("ADF4002 initial ok \r\n");

	if (init_ad9361_device(0, "AD9361_A", SPI_CS, GPIO_RESET_PIN,
			       GPIO_SYNC_PIN, AD9361_RX_0_BASEADDR,
			       AD9361_TX_0_BASEADDR))
		return EXIT_FAILURE;

	if (init_ad9361_device(1, "AD9361_B", SPI_CS_B, GPIO_RESET_PIN_B,
			       -1, AD9361_RX_1_BASEADDR, AD9361_TX_1_BASEADDR))
		return EXIT_FAILURE;

	if (init_ad9361_device(2, "AD9361_C", SPI_CS_C, GPIO_RESET_PIN_C,
			       -1, AD9361_RX_2_BASEADDR, AD9361_TX_2_BASEADDR))
		return EXIT_FAILURE;

	
	if (configure_active_tx_path(ad9361_phy[TX_ACTIVE_PHY_INDEX],
				     default_init_param.tx_attenuation_mdB))
		return EXIT_FAILURE;
	if (check_init_step("AD9361_C AXI DAC init",
			    axi_dac_init(&ad9361_phy[TX_ACTIVE_PHY_INDEX]->tx_dac,
					 &tx_dac_init)))
		return EXIT_FAILURE;
	axi_dac_set_datasel(ad9361_phy[TX_ACTIVE_PHY_INDEX]->tx_dac, -1,
			    AXI_DAC_DATA_SEL_DMA);
	if (check_init_step("TX LO powerdown idle",
			    dfone_set_tx_lo_powerdown(true)))
		return EXIT_FAILURE;

	if (init_ad9361_device(3, "AD9361_D", SPI_CS_D, GPIO_RESET_PIN_D,
			       -1, AD9361_RX_3_BASEADDR, AD9361_TX_3_BASEADDR))
		return EXIT_FAILURE;

	for (size_t i = 0; i < 4; i++)
	{
		for (size_t ch = 0; ch < 2; ch++)
		{
			ad9361_set_rx_gain_control_mode(ad9361_phy[i], ch, RF_GAIN_MGC);
		}
	}
	if (apply_sample_rate_and_bandwidth(&state, default_init_param.rx_path_clock_frequencies[5]) < 0)
		return EXIT_FAILURE;
	axi_center_ctrl_set_baseband_adc_sync(&ctrl_dev);
	axi_dma_control_reset(&dma_dev);
	axi_dma_control_reset(&record_dma_dev);
	axi_center_ctrl_set_record_dma_block_size(&ctrl_dev, BLOCK_SIZE_ONE_BURST);
	axi_center_ctrl_set_record_enable_chan(&ctrl_dev, state.record_chan_mask);

	/************************************************
	 * 下面这部分代码是用来测试输出单音信号的功率的
	*************************************************/
#if TX_TEST
	axi_center_ctrl_set_baseband_adc_sync(&ctrl_dev);
	if (check_init_step("TX test set TX1 attenuation",
			    ad9361_set_tx_attenuation(ad9361_phy[TX_ACTIVE_PHY_INDEX],
						      TX_ACTIVE_CH, TX_TEST_ATTEN_MDB)))
		return EXIT_FAILURE;
	// 射频开关切换到外部开关模式
	axi_center_ctrl_set_rf_switch(&ctrl_dev, 1);
	// 选择单音信号输出
	axi_center_ctrl_set_tx_cal_src_sel(&ctrl_dev, 1);
	// 使能TX LO、PA和单音信号输出
	if (dfone_tx_reference_start(&state) < 0)
		return EXIT_FAILURE;

	printf("TX test sweep phy[%d]: %" PRIu64 " Hz -> %" PRIu64
	       " Hz, step=%" PRIu64 " Hz, dwell=%u ms, atten=%d mdB\r\n",
	       TX_ACTIVE_PHY_INDEX, TX_TEST_SWEEP_START_HZ,
	       TX_TEST_SWEEP_STOP_HZ, TX_TEST_SWEEP_STEP_HZ,
	       TX_TEST_SWEEP_DWELL_MS, TX_TEST_ATTEN_MDB);
	for (uint64_t freq = TX_TEST_SWEEP_START_HZ;
	     freq <= TX_TEST_SWEEP_STOP_HZ;
	     freq += TX_TEST_SWEEP_STEP_HZ) {
		if (check_init_step("TX test sweep set LO",
				    ad9361_set_tx_lo_freq(
					    ad9361_phy[TX_ACTIVE_PHY_INDEX],
					    freq)))
			return EXIT_FAILURE;
		if (freq == TX_TEST_SWEEP_START_HZ ||
		    freq == TX_TEST_SWEEP_STOP_HZ ||
		    (freq % 100000000ULL) == 0) {
			printf("TX test sweep LO=%" PRIu64 " Hz\r\n", freq);
		}
		no_os_mdelay(TX_TEST_SWEEP_DWELL_MS);
	}
	printf("TX test sweep done\r\n");
	dfone_tx_reference_stop(&state);
#endif

	

#if 1
	/* Ensure stdout is line buffered */
	setlinebuf(stdout);
	printf("Welcome!\n");
	printf("--------\n");

	/* Register signal handler */
	signal(SIGINT, signal_handler);
	signal(SIGTERM, signal_handler);

	/* Create epoll instance */
	int epoll_fd = epoll_create1(0);
	if (epoll_fd < 0)
	{
		perror("Failed to create epoll instance");
		return 1;
	}
	else
	{
		printf("Opened epoll :-)\n");
	}
	state.dfone_dev->epoll_fd = epoll_fd;
	state.dfone_dev->cmd_epoll_handler = handle_control;

	struct epoll_event epoll_event;

	/* Register control socket with epoll */
	epoll_event.events = EPOLLIN;
	epoll_event.data.ptr = handle_control;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, state.dfone_dev->sockfd_cmd_listen, &epoll_event) < 0)
	{
		/* Failed to register control socket with epoll */
		perror("Failed to register control socket with epoll");
		return 1;
	}
	else
	{
		printf("Registered control socket with epoll :-)\n");
	}

	epoll_event.events = EPOLLIN;
	epoll_event.data.ptr = handle_control;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, state.dfone_dev->sockfd_data_listen, &epoll_event) < 0)
	{
		perror("Failed to register data socket with epoll");
		return 1;
	}
	else
	{
		printf("Registered data socket with epoll :-)\n");
	}

	/* Here we go */
	printf("Ready :-)\n");

	if (dfone_cal_table_service_start(&keep_running,
					  DFONE_CAL_TABLE_SERVICE_PORT,
					  board_calibration_table_updated,
					  &state) != 0) {
		fprintf(stderr, "failed to start calibration table TCP service\r\n");
	}
	/* Enter main loop */
	printf("Enter main loop..\n");
	while (keep_running)
	{
		/* Run epoll until it or one of its handlers fails */
		if (EPOLL_LOOP_Run(epoll_fd, 30000, &state) < 0)
		{
			break;
		}
	}
	printf("Exit main loop :-(\n");
	/* Close files */
	close(epoll_fd);
	printf("Exit main loop :-(\n");
	pthread_mutex_destroy(&mutex_e100);
	printf("Exit main loop :-(\n");

	for (size_t i = 0; i < 4; i++)
	{
		ad9361_remove(ad9361_phy[i]);
	}
	axi_center_ctrl_exit(&ctrl_dev);
	axi_dma_control_exit(&dma_dev);
	axi_dma_control_exit(&record_dma_dev);
	no_os_spi_remove(adf4002_spi);
	dfone_cal_table_destroy(&state.cal_table);

#endif 
	return 0;
}

static int handle_control(void *args)
{
	state_t *state = (state_t *)args;
	commad_config_t chdr_config;
	int ret = dfone_cmd_wait_for_command(state->dfone_dev, &chdr_config);
	if (ret < 0)
	{
		return 0;
	}

	switch (chdr_config.addr){
		case CUSTOM_SET_CMD_PORT: {
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_DATA_PORT: {
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR: {
			uint64_t t0 = monotonic_ms();
			uint64_t t_rf;
			uint64_t t_table;
			if (apply_sample_rate_and_bandwidth(state, chdr_config.data) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			t_rf = monotonic_ms();
			(void)apply_board_calibration_from_table(state, "sample rate set");
			t_table = monotonic_ms();

			if (dfone_calibrate_internal_phase_to_ch0(state, phase_switch0) < 0) {
				dfone_tx_reference_stop(state);
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			printf("timing sample_rate_total sample_rate=%u"
			       " set_rf_ms=%" PRIu64
			       " table_cal_ms=%" PRIu64
			       " internal_cal_ms=%" PRIu64
			       " total_ms=%" PRIu64 "\r\n",
			       chdr_config.data,
			       t_rf - t0,
			       t_table - t_rf,
			       monotonic_ms() - t_table,
			       monotonic_ms() - t0);
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_RX_GAIN_ADDR: {
			state->rx_gain = chdr_config.data;
			for (size_t i = 0; i < 4; i++) {
				for (size_t ch = 0; ch < 2; ch++) {
					ad9361_set_rx_gain_control_mode(ad9361_phy[i], ch, RF_GAIN_MGC);
					ad9361_set_rx_rf_gain(ad9361_phy[i], ch, (int32_t)state->rx_gain);
				}
			}
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_SWITCH_PHASE0:
		case CUSTOM_SET_SWITCH_PHASE1:
		case CUSTOM_SET_SWITCH_PHASE2:
		case CUSTOM_SET_SWITCH_PHASE3:
		case CUSTOM_SET_SWITCH_PHASE4:
		case CUSTOM_SET_SWITCH_PHASE5:
		case CUSTOM_SET_SWITCH_PHASE6: {
			uint32_t idx = chdr_config.addr - CUSTOM_SET_SWITCH_PHASE0;
			if (idx < CAL_PHASE_COUNT) {
				state->phase_comp[idx] = (int16_t)(chdr_config.data & 0xFFFF);
				state->phase_comp_mask |= (uint8_t)(1u << idx);
				dfone_cmd_send_response(state->dfone_dev, 0);
			} else {
				dfone_cmd_send_response(state->dfone_dev, 1);
			}

			if (state->phase_comp_mask == 0x7F) {
				axi_center_ctrl_set_switch_phase(state->ctrl_dev, state->phase_comp);
			}
			break;
		}
		
		

		case CUSTOM_SET_CAL_RX_LO_FREQ_LOW_ADDR: {
			state->cal_rx_lo_low = chdr_config.data;
			state->set_cal_rx_lo_low_flag = true;
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_CAL_RX_LO_FREQ_HIGH_ADDR: {
				state->cal_rx_lo_high = chdr_config.data;
				state->cal_rx_lo_freq = ((uint64_t)state->cal_rx_lo_high << 32) | state->cal_rx_lo_low;
				if (dfone_apply_calibration_rx_lo(state, state->cal_rx_lo_freq) < 0) {
					dfone_cmd_send_response(state->dfone_dev, 1);
					break;
				}
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_CAL_RX_LO_FREQ_ADDR: {
			if (dfone_apply_calibration_rx_lo(state, chdr_config.data64) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}


		case CUSTOM_SET_RX_LO_FREQ_LOW_ADDR: {
			state->rx_lo_low = chdr_config.data;
			state->set_rx_lo_low_flag = true;
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_RX_LO_FREQ_HIGH_ADDR: {
			state->rx_lo_high = chdr_config.data;
			state->rx_lo_freq = ((uint64_t)state->rx_lo_high << 32) | state->rx_lo_low;
			if (dfone_apply_rx_lo(state, state->rx_lo_freq) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_RX_LO_FREQ_ADDR: {
			if (dfone_apply_rx_lo(state, chdr_config.data64) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_DMA_SRC: {
			axi_center_ctrl_set_dma_src(state->ctrl_dev, (uint8_t)(chdr_config.data & 0xFF));
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_RF_SWITCH_ADDR: {
			axi_center_ctrl_set_rf_switch(state->ctrl_dev, chdr_config.data);
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_GET_INTERNAL_UNCAL_IQ: {
			if (state->rx_lo_freq == 0) {
				state->rx_lo_freq = default_init_param.rx_synthesizer_frequency_hz;
			}

			if (dfone_tx_reference_start(state) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			// 设置开关到内部RX
			axi_center_ctrl_set_rf_switch(state->ctrl_dev, 0);
			// 设置DMA源未进行补偿的数据
			axi_center_ctrl_set_dma_src(state->ctrl_dev,0);

			// 发送内部未校准IQ到上位机
			int cap_ret = dfone_capture_and_send_iq(state, chdr_config.data);

			dfone_tx_reference_stop(state);

			//发送response
			dfone_cmd_send_response(state->dfone_dev, cap_ret == 0 ? 0 : 1);
			break;
		}

		case CUSTOM_SET_GET_EXTERNAL_UNCAL_IQ:{
			if (state->rx_lo_freq == 0) {
				state->rx_lo_freq = default_init_param.rx_synthesizer_frequency_hz;
			}

			if (dfone_tx_reference_start(state) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}
			// 设置开关到外部RX
			axi_center_ctrl_set_rf_switch(state->ctrl_dev, 1);
			// 设置DMA源未进行补偿的数据
			axi_center_ctrl_set_dma_src(state->ctrl_dev,0);

			// 发送内部未校准IQ到上位机
			int cap_ret = dfone_capture_and_send_iq(state, chdr_config.data);
			dfone_tx_reference_stop(state);

			//发送response
			dfone_cmd_send_response(state->dfone_dev, cap_ret == 0 ? 0 : 1);
			break;

		}
		case CUSTOM_SET_GET_IQ: {
			if (state->rx_lo_freq == 0) {
				state->rx_lo_freq = default_init_param.rx_synthesizer_frequency_hz;
			}
			// printf("get sync iq\r\n");
			// 捕获一段IQ，并发送给上位机
			int cap_ret = dfone_capture_and_send_iq(state, chdr_config.data);
			dfone_cmd_send_response(state->dfone_dev, cap_ret == 0 ? 0 : 1);
			break;
		}
		case CUSTOM_SET_GET_INTERNAL_CAL_ONLY_IQ: {
			if (state->rx_lo_freq == 0) {
				state->rx_lo_freq = default_init_param.rx_synthesizer_frequency_hz;
			}
			printf("get internal-cal-only iq without switch calibration table\r\n");
			int cap_ret =
				dfone_capture_internal_calibrated_without_switch_table(state,
										       chdr_config.data);
			dfone_cmd_send_response(state->dfone_dev, cap_ret == 0 ? 0 : 1);
			break;
		}

		case CUSTOM_SET_GET_UNCORR_IQ :{
			if (state->rx_lo_freq == 0) {
				state->rx_lo_freq = default_init_param.rx_synthesizer_frequency_hz;
			}
			printf("get uncorr iq\r\n");
			// 捕获一段未校准IQ，并发送到上位机
			axi_center_ctrl_set_dma_src(state->ctrl_dev,0);
			int cap_ret = dfone_capture_and_send_iq(state, chdr_config.data);
			dfone_cmd_send_response(state->dfone_dev, cap_ret == 0 ? 0 : 1);
			axi_center_ctrl_set_dma_src(state->ctrl_dev,1);
			break;
		}
		case CUSTOM_SET_TX_ATTEN_ADDR: {
			uint32_t db = chdr_config.data;
			if (db > 60) {
				db = 60;
			}
			uint32_t mdB = db * 1000;
			int ret = ad9361_set_tx_attenuation(ad9361_phy[TX_ACTIVE_PHY_INDEX],
							    TX_ACTIVE_CH, mdB);
			if (ret == 0) {
				no_os_mdelay(10);
			}
			dfone_cmd_send_response(state->dfone_dev, ret == 0 ? 0 : 1);
			break;
		}
		case CUSTOM_SET_TX_CAL_SRC_SEL: {
			uint32_t src = (chdr_config.data != 0) ? 1u : 0u;
			axi_center_ctrl_set_tx_cal_src_sel(state->ctrl_dev, src);

			printf("tx_cal_src:%d\r\n", src);
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_REF_CLK_SEL: {
			uint32_t ref_clk_sel = chdr_config.data & 0x3u;
			axi_center_ctrl_set_ref_clk_sel(state->ctrl_dev, ref_clk_sel);

			printf("ref_clk_sel:%d\r\n", ref_clk_sel);
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_SET_RECORD_ENABLE_CHAN: {
			uint8_t mask = (uint8_t)(chdr_config.data & 0x0F);
			if (!dfone_record_channel_mask_valid(mask)) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}

			state->record_chan_mask = mask;
			axi_center_ctrl_set_record_enable_chan(state->ctrl_dev, mask);
			printf("record_enable_chan:0x%X\r\n", mask);
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
		}
		case CUSTOM_GET_RECORD_STORAGE_HAS_SSD: {
			dfone_record_update_ssd_status(state);
			printf("record_has_ssd:%u\r\n", state->record_has_ssd ? 1u : 0u);
			dfone_cmd_send_response(state->dfone_dev, state->record_has_ssd ? 1u : 0u);
			break;
		}
		case CUSTOM_SET_RECORD_START_MB: {
			uint32_t record_mb = chdr_config.data;
			if (dfone_record_validate(state, record_mb) < 0) {
				dfone_cmd_send_response(state->dfone_dev, 1);
				break;
			}

			dfone_cmd_send_response(state->dfone_dev, 0);
			printf("record_start mask=0x%X length_mb=%u has_ssd=%u\r\n",
			       state->record_chan_mask,
			       record_mb,
			       state->record_has_ssd ? 1u : 0u);
			if (dfone_record_and_stream_iq(state, record_mb) < 0) {
				fprintf(stderr, "record stream failed length_mb=%u\r\n", record_mb);
			}
			break;
		}
		default:
			dfone_cmd_send_response(state->dfone_dev, 0);
			break;
	}

	return 0;
}

static void signal_handler(int signum)
{
	(void)signum;

	/* Clear running flag */
	keep_running = 0;
}
