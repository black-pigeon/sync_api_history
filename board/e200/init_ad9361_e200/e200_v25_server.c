#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ad9361_api.h"
#include "axi_dma_control.h"
#include "axi_dac_core.h"
#include "axi_sdr_ctrl.h"
#include "e100_manager.h"
#include "e200_ad9361_config.h"
#include "epoll_loop.h"
#include "legacy_auth.h"
#include "linux_gpio.h"
#include "no_os_delay.h"
#include "no_os_gpio.h"
#include "uoe_net_config.h"

#define CMD_PORT 49208
#define DATA_PORT 49209
#define DISCOVERY_PORT 49100
#define DISCOVERY_CHECK "MicroPhase"
#define DISCOVERY_REQUEST_NAME "e100"
#define DISCOVERY_RESPONSE_NAME "E200"
#define DEFAULT_IP_ADDRESS ((192u << 24) | (168u << 16) | (1u << 8) | 10u)
#define DEFAULT_MAC_ADDRESS 0xE078A3000011ULL
#define DEFAULT_RX_LO_HZ 2400000000ULL
#define DEFAULT_TX_LO_HZ 2400000000ULL
#define DEFAULT_SAMPLE_RATE_HZ 30720000u
#define E200_FIR_SWITCH_BRIDGE_SAMPLE_RATE_HZ DEFAULT_SAMPLE_RATE_HZ
#define E200_FIR4_MAX_SAMPLE_RATE_HZ 7680000u
#define E200_RUNTIME_FIR_TAPS 96u
#define E200_RUNTIME_FIR_COEF_OFFSET 16u
#define DEFAULT_BANDWIDTH_HZ 18000000u
#define DEFAULT_RX_GAIN_DB 20u
#define DEFAULT_TX_ATTEN_DB 10u
#define E200_RX_GAIN_MAX_DB 73u
#define E200_RF_CLK_MAX_LOW_RATE_DIV 12u
#define E200_UDP_MAX_SAMPLE_BYTES_PER_PACKET 1456u
#define E200_DMA_MAX_SAMPLE_BYTES_PER_PACKET ((4u * 1024u * 1024u) - E100_PACKET_HEADER_BYTES)
#define DEFAULT_MAX_SAMPLE_BYTES_PER_PACKET E200_UDP_MAX_SAMPLE_BYTES_PER_PACKET
#define DEFAULT_RECORD_DMA_BLOCK_SIZE (4u * 1024u * 1024u)
#define E200_DEFAULT_VCXO_DAC_VALUE 42580u
#define E200_RECORD_STATUS_DONE 0x1u
#define E200_RECORD_STATUS_ACTIVE 0x2u
#define E200_RECORD_STATUS_ERROR 0x4u
#define E200_READY_FILE "/var/run/e200-v25-server.ready"
#define E200_STATUS_LED_TOOL "/usr/sbin/e200-status-led"

typedef struct e200_rf {
	struct ad9361_rf_phy *phy;
	struct axi_dac *tx_dac;
	uint64_t rx_lo_freq;
	uint64_t tx_lo_freq;
	uint32_t sample_rate;
	uint32_t bandwidth;
	uint32_t rx_gain;
	uint32_t tx_atten;
	uint32_t fir_intdec;
	short agc_mode;
} e200_rf_t;

typedef struct server_state {
	e100_manager *e100_dev;
	axi_sdr_ctrl *sdr_ctrl;
	axi_dma_control *record_dma;
	e200_rf_t *rf;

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
	short ch1_cfg_agc_mode;
	int discovery_sock;
	uint8_t auth_serial[LEGACY_AUTH_SERIAL_LEN];
	uint8_t auth_version[LEGACY_AUTH_VERSION_LEN];
	uoe_net_config_t uoe_net_config;
} server_state_t;

typedef struct discovery_packet {
	char check[16];
	char name[16];
	uint8_t serial_number[32];
	uint8_t board_version[8];
} discovery_packet_t;

static volatile sig_atomic_t keep_running = 1;

static int handle_control(void *args);
static int handle_data(void *args);
static int handle_discovery(void *args);
static void signal_handler(int signum);

static uint32_t div_round_up_u32(uint32_t dividend, uint32_t divisor)
{
	return (dividend + divisor - 1u) / divisor;
}

static const int16_t e200_lpf_2msps_tx_coef[128] = {
	  -538,    702,   -880,    745,   -465,    641,   -126,    519,
	   -65,    246,   -231,    -54,   -345,   -106,   -162,    160,
	   201,    425,    325,    290,    -15,   -205,   -480,   -503,
	  -462,   -154,    158,    538,    706,    719,    421,     -1,
	  -530,   -890,  -1032,   -790,   -282,    425,   1040,   1403,
	  1295,    748,   -159,  -1110,  -1825,  -1983,  -1484,   -369,
	  1035,   2319,   2984,   2716,   1407,   -673,  -2990,  -4770,
	 -5272,  -3921,   -554,   4546,  10623,  16635,  21447,  24123,
	 24123,  21447,  16635,  10623,   4546,   -554,  -3921,  -5272,
	 -4770,  -2990,   -673,   1407,   2716,   2984,   2319,   1035,
	  -369,  -1484,  -1983,  -1825,  -1110,   -159,    748,   1295,
	  1403,   1040,    425,   -282,   -790,  -1032,   -890,   -530,
	    -1,    421,    719,    706,    538,    158,   -154,   -462,
	  -503,   -480,   -205,    -15,    290,    325,    425,    201,
	   160,   -162,   -106,   -345,    -54,   -231,    246,    -65,
	   519,   -126,    641,   -465,    745,   -880,    702,   -538
};

static const int16_t e200_lpf_2msps_rx_coef[128] = {
	  -298,   -441,    910,  -1640,   1615,  -1363,   1368,   -802,
	   947,   -589,    451,   -628,     86,   -557,     99,   -192,
	   402,    202,    540,    180,    193,   -290,   -356,   -643,
	  -440,   -327,    161,    433,    789,    729,    573,     43,
	  -430,   -936,  -1063,   -936,   -368,    312,   1052,   1438,
	  1441,    869,    -23,  -1088,  -1859,  -2136,  -1644,   -542,
	   973,   2345,   3151,   2933,   1644,   -543,  -2993,  -4969,
	 -5603,  -4330,   -901,   4359,  10697,  16985,  22043,  24855,
	 24855,  22043,  16985,  10697,   4359,   -901,  -4330,  -5603,
	 -4969,  -2993,   -543,   1644,   2933,   3151,   2345,    973,
	  -542,  -1644,  -2136,  -1859,  -1088,    -23,    869,   1441,
	  1438,   1052,    312,   -368,   -936,  -1063,   -936,   -430,
	    43,    573,    729,    789,    433,    161,   -327,   -440,
	  -643,   -356,   -290,    193,    180,    540,    202,    402,
	  -192,     99,   -557,     86,   -628,    451,   -589,    947,
	  -802,   1368,  -1363,   1615,  -1640,    910,   -441,   -298
};

static int check_step(const char *step, int ret)
{
	if (ret < 0) {
		fprintf(stderr, "%s failed: %d\n", step, ret);
		return -1;
	}
	return 0;
}

static int configure_gpio_outputs(void)
{
	struct no_os_gpio_desc *en_agc = NULL;
	struct no_os_gpio_desc *ctl[4] = {0};
	struct no_os_gpio_init_param en_agc_param = {
		.number = E200_GPIO_EN_AGC,
		.platform_ops = &linux_gpio_ops,
		.extra = NULL,
	};
	int ret = 0;
	int i;

	ret = no_os_gpio_get(&en_agc, &en_agc_param);
	if (ret < 0)
		goto out;
	ret = no_os_gpio_direction_output(en_agc, NO_OS_GPIO_HIGH);
	if (ret < 0)
		goto out;

	for (i = 0; i < 4; i++) {
		struct no_os_gpio_init_param param = {
			.number = E200_GPIO_CTL_BASE + i,
			.platform_ops = &linux_gpio_ops,
			.extra = NULL,
		};

		ret = no_os_gpio_get(&ctl[i], &param);
		if (ret < 0)
			goto out;
		ret = no_os_gpio_direction_output(ctl[i], NO_OS_GPIO_LOW);
		if (ret < 0)
			goto out;
	}

out:
	for (i = 0; i < 4; i++)
		no_os_gpio_remove(ctl[i]);
	no_os_gpio_remove(en_agc);
	return ret;
}

static uint32_t tx_atten_to_mdb(uint32_t atten_db)
{
	if (atten_db > 89u)
		atten_db = 89u;
	return atten_db * 1000u;
}

static void copy_padded_string(char *dst, size_t dst_size, const char *src)
{
	if (dst_size == 0)
		return;
	memset(dst, 0, dst_size);
	strncpy(dst, src, dst_size - 1);
}

static int init_discovery_socket(void)
{
	struct sockaddr_in addr;
	int sock;
	int yes = 1;

	sock = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
	if (sock < 0) {
		perror("discovery socket");
		return -1;
	}

	if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
		perror("discovery SO_REUSEADDR");
	if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes)) < 0)
		perror("discovery SO_BROADCAST");

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(DISCOVERY_PORT);

	if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind discovery socket");
		close(sock);
		return -1;
	}

	return sock;
}

static void fill_discovery_response(discovery_packet_t *response,
				    const server_state_t *state)
{
	memset(response, 0, sizeof(*response));
	copy_padded_string(response->check, sizeof(response->check), DISCOVERY_CHECK);
	copy_padded_string(response->name, sizeof(response->name), DISCOVERY_RESPONSE_NAME);
	if (state != NULL) {
		memcpy(response->serial_number, state->auth_serial,
		       sizeof(response->serial_number));
		memcpy(response->board_version, state->auth_version,
		       sizeof(response->board_version));
	}
}

static int e200_rf_set_agc_mode(e200_rf_t *rf, short mode)
{
	enum rf_gain_ctrl_mode gain_mode = RF_GAIN_MGC;
	int ret;

	if (mode == 1)
		gain_mode = RF_GAIN_SLOWATTACK_AGC;
	else if (mode == 2)
		gain_mode = RF_GAIN_FASTATTACK_AGC;

	ret = ad9361_set_rx_gain_control_mode(rf->phy, RX1, gain_mode);
	ret |= ad9361_set_rx_gain_control_mode(rf->phy, RX2, gain_mode);
	if (ret == 0)
		rf->agc_mode = mode;

	return ret;
}

static int e200_rf_set_rx_gain(e200_rf_t *rf, uint32_t gain_db)
{
	int ret;

	if (gain_db > E200_RX_GAIN_MAX_DB)
		gain_db = E200_RX_GAIN_MAX_DB;

	ret = e200_rf_set_agc_mode(rf, 0);
	ret |= ad9361_set_rx_rf_gain(rf->phy, RX1, (int32_t)gain_db);
	ret |= ad9361_set_rx_rf_gain(rf->phy, RX2, (int32_t)gain_db);
	if (ret == 0)
		rf->rx_gain = gain_db;

	return ret;
}

static int e200_rf_set_tx_atten(e200_rf_t *rf, uint32_t atten_db)
{
	int ret;
	uint32_t atten_mdb;

	if (atten_db > 89u)
		atten_db = 89u;
	atten_mdb = tx_atten_to_mdb(atten_db);

	ret = ad9361_set_tx_attenuation(rf->phy, TX1, atten_mdb);
	ret |= ad9361_set_tx_attenuation(rf->phy, TX2, atten_mdb);
	if (ret == 0)
		rf->tx_atten = atten_db;

	return ret;
}

static int e200_rf_set_rx_lo(e200_rf_t *rf, uint64_t freq_hz)
{
	int ret = ad9361_set_rx_lo_freq(rf->phy, freq_hz);

	if (ret == 0)
		rf->rx_lo_freq = freq_hz;
	return ret;
}

static int e200_rf_set_tx_lo(e200_rf_t *rf, uint64_t freq_hz)
{
	int ret = ad9361_set_tx_lo_freq(rf->phy, freq_hz);

	if (ret == 0)
		rf->tx_lo_freq = freq_hz;
	return ret;
}

static uint32_t bandwidth_for_sample_rate(uint32_t sample_rate)
{
	uint64_t bw = sample_rate;

	if (bw < 2000000ULL)
		bw = 2000000ULL;
	if (bw > 56000000ULL)
		bw = 56000000ULL;

	return (uint32_t)bw;
}

static int e200_rf_apply_sample_rate(e200_rf_t *rf, uint32_t sample_rate)
{
	int ret;
	uint32_t bandwidth = bandwidth_for_sample_rate(sample_rate);

	ret = ad9361_set_rx_sampling_freq(rf->phy, sample_rate);
	ret |= ad9361_set_tx_sampling_freq(rf->phy, sample_rate);
	ret |= ad9361_set_rx_rf_bandwidth(rf->phy, bandwidth);
	ret |= ad9361_set_tx_rf_bandwidth(rf->phy, bandwidth);
	if (ret == 0) {
		rf->sample_rate = sample_rate;
		rf->bandwidth = bandwidth;
	}

	return ret;
}

static uint32_t e200_fir_intdec_for_sample_rate(uint32_t sample_rate)
{
	const uint32_t min_no_fir = div_round_up_u32(
		MIN_ADC_CLK, E200_RF_CLK_MAX_LOW_RATE_DIV);
	const uint32_t min_fir4 = div_round_up_u32(
		MIN_ADC_CLK, E200_RF_CLK_MAX_LOW_RATE_DIV * 4u);

	/* Keep the AD9361 ADC/DAC clocks and oversampling high for LTE's low-rate
	 * modes.  Bypassing the FIR at 3.84/5.76/7.68 MSps is legal according to
	 * the bare clock limits, but the resulting low-OSR chain produces strong
	 * spectral ripple and poor OFDM/PSS correlation on E200. */
	if (sample_rate >= min_fir4 &&
	    sample_rate <= E200_FIR4_MAX_SAMPLE_RATE_HZ)
		return 4u;
	if (sample_rate >= min_no_fir)
		return 1u;

	return 0u;
}

static int e200_rf_enable_fir_intdec(e200_rf_t *rf, uint32_t intdec,
				     uint32_t sample_rate)
{
	AD9361_RXFIRConfig rx_fir = e200_rx_fir_config;
	AD9361_TXFIRConfig tx_fir = e200_tx_fir_config;
	const uint32_t min_no_fir = div_round_up_u32(
		MIN_ADC_CLK, E200_RF_CLK_MAX_LOW_RATE_DIV);
	const bool enable_tx_fir = sample_rate < min_no_fir;
	int ret;

	if (intdec != 2u && intdec != 4u)
		return -EINVAL;
	if (rf->fir_intdec == intdec && !rf->phy->bypass_rx_fir &&
	    rf->phy->bypass_tx_fir == !enable_tx_fir)
		return 0;

	rx_fir.rx_dec = intdec;
	rx_fir.rx_gain = -12;
	rx_fir.rx_coef_size = E200_RUNTIME_FIR_TAPS;
	rx_fir.rx_bandwidth = bandwidth_for_sample_rate(sample_rate);
	memcpy(rx_fir.rx_coef,
	       &e200_lpf_2msps_rx_coef[E200_RUNTIME_FIR_COEF_OFFSET],
	       E200_RUNTIME_FIR_TAPS * sizeof(rx_fir.rx_coef[0]));

	if (enable_tx_fir) {
		/* RX x4 / TX x1 has no legal AD9361 divider combination at 1.92
		 * MSps, so retain the proven symmetric low-rate configuration for
		 * LTE cell search. */
		tx_fir.tx_int = intdec;
		tx_fir.tx_gain = 0;
		tx_fir.tx_coef_size = E200_RUNTIME_FIR_TAPS;
		tx_fir.tx_bandwidth = bandwidth_for_sample_rate(sample_rate);
		memcpy(tx_fir.tx_coef,
		       &e200_lpf_2msps_tx_coef[E200_RUNTIME_FIR_COEF_OFFSET],
		       E200_RUNTIME_FIR_TAPS * sizeof(tx_fir.tx_coef[0]));
		ret = ad9361_trx_load_enable_fir(rf->phy, rx_fir, tx_fir);
	} else {
		/* RX needs the higher-OSR FIR chain for clean OFDM at 5.76 MSps.
		 * Keep TX bypassed there: the existing TX FIR coefficients attenuate
		 * E200 output by roughly 15 dB and remove the LTE PSS. */
		ret = ad9361_set_rx_fir_config(rf->phy, rx_fir);
		if (ret == 0)
			ret = ad9361_set_tx_fir_en_dis(rf->phy, 0);
		if (ret == 0)
			ret = ad9361_set_rx_fir_en_dis(rf->phy, 1);
	}
	if (ret == 0) {
		rf->fir_intdec = intdec;
		printf("AD9361 RX FIR enabled: decimation=%u; TX FIR %s\n",
		       intdec, enable_tx_fir ? "enabled" : "bypassed");
	}

	return ret;
}

static int e200_rf_disable_fir(e200_rf_t *rf)
{
	int ret;

	if (rf->fir_intdec == 1u && rf->phy->bypass_rx_fir &&
	    rf->phy->bypass_tx_fir)
		return 0;

	ret = ad9361_set_trx_fir_en_dis(rf->phy, 0);
	if (ret == 0) {
		rf->fir_intdec = 1u;
		printf("AD9361 FIR bypassed\n");
	}

	return ret;
}

static int e200_rf_set_sample_rate(e200_rf_t *rf, uint32_t sample_rate)
{
	int ret;
	uint32_t fir_intdec = e200_fir_intdec_for_sample_rate(sample_rate);
	const uint32_t min_no_fir = div_round_up_u32(
		MIN_ADC_CLK, E200_RF_CLK_MAX_LOW_RATE_DIV);
	const bool target_rx_only_fir =
		fir_intdec > 1u && sample_rate >= min_no_fir;

	if (fir_intdec == 0u) {
		fprintf(stderr,
			"sample rate %u is below AD9361 clock-chain limit\n",
			sample_rate);
		return -EINVAL;
	}

	if (fir_intdec > 1u) {
		if (rf->fir_intdec == 1u &&
		    rf->sample_rate > E200_FIR_SWITCH_BRIDGE_SAMPLE_RATE_HZ) {
			ret = e200_rf_apply_sample_rate(
				rf, E200_FIR_SWITCH_BRIDGE_SAMPLE_RATE_HZ);
			if (ret != 0)
				return ret;
		}

		/* A 1.92 -> 5.76 transition starts with symmetric FIR x4.  First
		 * move the valid symmetric clock chain to 5.76, then bypass TX FIR;
		 * trying RX x4 / TX x1 while still at 1.92 is not representable by
		 * the AD9361 divider table. */
		if (target_rx_only_fir && !rf->phy->bypass_tx_fir &&
		    rf->sample_rate != sample_rate) {
			ret = e200_rf_apply_sample_rate(rf, sample_rate);
			if (ret != 0)
				return ret;
		}

		ret = e200_rf_enable_fir_intdec(rf, fir_intdec, sample_rate);
		if (ret != 0)
			return ret;
	} else if (rf->fir_intdec > 1u) {
		ret = e200_rf_apply_sample_rate(
			rf, E200_FIR_SWITCH_BRIDGE_SAMPLE_RATE_HZ);
		if (ret != 0)
			return ret;

		ret = e200_rf_disable_fir(rf);
		if (ret != 0)
			return ret;
	}

	return e200_rf_apply_sample_rate(rf, sample_rate);
}

static int e200_rf_get_rssi(e200_rf_t *rf, uint32_t *rssi_out)
{
	struct rf_rssi rssi = {0};
	int ret = ad9361_get_rx_rssi(rf->phy, RX1, &rssi);

	if (ret == 0)
		*rssi_out = (uint32_t)rssi.symbol;
	return ret;
}

static int e200_rf_init(e200_rf_t *rf)
{
	memset(rf, 0, sizeof(*rf));

	e200_ad9361_config_init();
	e200_default_init_param.spi_param.device_id = E200_SPI_DEVICE_ID;
	e200_default_init_param.spi_param.chip_select = E200_SPI_CS;
	e200_default_init_param.gpio_resetb.number = E200_GPIO_RESETB;
	e200_default_init_param.gpio_sync.number = E200_GPIO_SYNC;
	e200_default_init_param.rx_synthesizer_frequency_hz = DEFAULT_RX_LO_HZ;
	e200_default_init_param.tx_synthesizer_frequency_hz = DEFAULT_TX_LO_HZ;
	e200_default_init_param.rf_rx_bandwidth_hz = DEFAULT_BANDWIDTH_HZ;
	e200_default_init_param.rf_tx_bandwidth_hz = DEFAULT_BANDWIDTH_HZ;
	e200_default_init_param.rx_adc_init = &e200_rx_adc_init;
	e200_default_init_param.tx_dac_init = &e200_tx_dac_init;

	if (check_step("E200 GPIO setup", configure_gpio_outputs()))
		return -1;
	if (check_step("AD9361 init", ad9361_init(&rf->phy, &e200_default_init_param)) || !rf->phy)
		return -1;
	if (check_step("E200 AXI DAC init", axi_dac_init(&rf->tx_dac, &e200_tx_dac_init)))
		return -1;

	rf->phy->tx_dac = rf->tx_dac;

	if (check_step("AD9361 RX sample rate",
		       ad9361_set_rx_sampling_freq(rf->phy, DEFAULT_SAMPLE_RATE_HZ)))
		return -1;
	if (check_step("AD9361 TX sample rate",
		       ad9361_set_tx_sampling_freq(rf->phy, DEFAULT_SAMPLE_RATE_HZ)))
		return -1;
	if (check_step("AD9361 RX bandwidth",
		       ad9361_set_rx_rf_bandwidth(rf->phy, DEFAULT_BANDWIDTH_HZ)))
		return -1;
	if (check_step("AD9361 TX bandwidth",
		       ad9361_set_tx_rf_bandwidth(rf->phy, DEFAULT_BANDWIDTH_HZ)))
		return -1;
	if (check_step("AD9361 RX gain", e200_rf_set_rx_gain(rf, DEFAULT_RX_GAIN_DB)))
		return -1;
	if (check_step("AD9361 TX attenuation", e200_rf_set_tx_atten(rf, DEFAULT_TX_ATTEN_DB)))
		return -1;
	if (check_step("AD9361 RX LO", e200_rf_set_rx_lo(rf, DEFAULT_RX_LO_HZ)))
		return -1;
	if (check_step("AD9361 TX LO", e200_rf_set_tx_lo(rf, DEFAULT_TX_LO_HZ)))
		return -1;
	if (check_step("E200 AXI DAC data select",
		       axi_dac_set_datasel(rf->tx_dac, -1, AXI_DAC_DATA_SEL_DMA)))
		return -1;

	rf->sample_rate = DEFAULT_SAMPLE_RATE_HZ;
	rf->bandwidth = DEFAULT_BANDWIDTH_HZ;
	rf->fir_intdec = 1u;
	return 0;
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
	return dma_mode == 1u ? E200_DMA_MAX_SAMPLE_BYTES_PER_PACKET :
				E200_UDP_MAX_SAMPLE_BYTES_PER_PACKET;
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

static bool e200_record_config_valid(const server_state_t *state)
{
	if (state->record_length_bytes == 0u || state->record_dma_block_size == 0u)
		return false;
	if ((state->record_length_bytes & 0x3u) != 0u ||
	    (state->record_dma_block_size & 0x3u) != 0u)
		return false;
	if (state->record_dma_block_size > E200_DMA_BLOCK_SIZE_MAX)
		return false;
	return true;
}

static uint32_t e200_record_refresh_status(server_state_t *state)
{
	uint32_t ready = axi_sdr_ctrl_get_dma_is_ready(state->sdr_ctrl);

	/*
	 * record_dma_offset is advanced only after a successful S2MM transfer,
	 * so it is the authoritative per-record host readback progress.  The PL
	 * counter may still contain the previous record's value until the new
	 * capture start crosses into the DMA clock domain.
	 */
	state->record_transfered_len = state->record_dma_offset;

	if (ready != 0u) {
		state->record_status |= E200_RECORD_STATUS_DONE;
		state->record_status &= ~E200_RECORD_STATUS_ACTIVE;
	} else if ((state->record_status & E200_RECORD_STATUS_ACTIVE) != 0u) {
		state->record_status &= ~E200_RECORD_STATUS_DONE;
	}

	return state->record_status;
}

static int e200_record_start(server_state_t *state)
{
	if (!e200_record_config_valid(state)) {
		state->record_status = E200_RECORD_STATUS_ERROR;
		return -1;
	}

	state->record_status = E200_RECORD_STATUS_ACTIVE;
	state->record_transfered_len = 0u;
	state->record_dma_offset = 0u;
	state->record_dma_last_bytes = 0u;
	return axi_sdr_ctrl_set_capture_start(state->sdr_ctrl,
					      state->record_length_bytes,
					      state->record_dma_block_size);
}

static int e200_record_dma_read_next(server_state_t *state, uint32_t *chunk_bytes)
{
	uint32_t remaining;
	uint32_t chunk;
	int ret;

	if (!state->record_dma || state->record_dma->fd < 0)
		return -1;

	if ((e200_record_refresh_status(state) & E200_RECORD_STATUS_DONE) == 0u)
		return -1;

	if (state->record_dma_offset >= state->record_length_bytes) {
		state->record_dma_last_bytes = 0u;
		*chunk_bytes = 0u;
		return 0;
	}

	remaining = state->record_length_bytes - state->record_dma_offset;
	chunk = remaining > state->record_dma_block_size ?
		state->record_dma_block_size : remaining;
	if (chunk > E200_DMA_BLOCK_SIZE_MAX)
		chunk = E200_DMA_BLOCK_SIZE_MAX;

	ret = axi_dma_control_s2mm_transfer(state->record_dma, chunk);
	if (ret != 0) {
		(void)axi_dma_control_reset(state->record_dma);
		state->record_status |= E200_RECORD_STATUS_ERROR;
		return ret;
	}

	state->record_dma_offset += chunk;
	state->record_dma_last_bytes = chunk;
	state->record_transfered_len = state->record_dma_offset;
	*chunk_bytes = chunk;
	return 0;
}

static bool e200_replay_config_valid(const server_state_t *state)
{
	if (state->replay_length_bytes == 0u)
		return false;
	if ((state->replay_length_bytes & 0x3u) != 0u)
		return false;
	return true;
}

static int e200_replay_start(server_state_t *state)
{
	int ret;

	if (!e200_replay_config_valid(state))
		return -1;

	ret = axi_sdr_ctrl_set_replay_stop(state->sdr_ctrl);
	if (ret != 0)
		return ret;

	state->replay_dma_offset = 0u;
	state->replay_dma_last_bytes = 0u;
	return axi_sdr_ctrl_set_replay_start(state->sdr_ctrl,
					     state->replay_length_bytes);
}

static int e200_replay_dma_write_next(server_state_t *state, uint32_t chunk_bytes)
{
	uint64_t seqno = 0;
	int ret;

	if (!state->record_dma || state->record_dma->fd < 0 ||
	    !state->record_dma->mm2s_buffers)
		return -1;
	if (!e200_replay_config_valid(state))
		return -1;
	if (chunk_bytes == 0u || (chunk_bytes & 0x3u) != 0u ||
	    chunk_bytes > E200_DMA_BLOCK_SIZE_MAX)
		return -1;
	if (state->replay_dma_offset + chunk_bytes > state->replay_length_bytes)
		return -1;

	ret = e100_udp_data_recv_iq(state->e100_dev,
				    (void *)state->record_dma->mm2s_buffers,
				    chunk_bytes, &seqno);
	if (ret != 0) {
		fprintf(stderr, "replay IQ UDP recv failed: %d\n", ret);
		return ret;
	}

	ret = axi_dma_control_mm2s_transfer(state->record_dma, chunk_bytes);
	if (ret != 0) {
		fprintf(stderr, "replay MM2S DMA transfer failed: %d\n", ret);
		(void)axi_dma_control_reset(state->record_dma);
		return ret;
	}

	state->replay_dma_offset += chunk_bytes;
	state->replay_dma_last_bytes = chunk_bytes;
	return 0;
}

static void mark_server_ready(void)
{
	int fd = open(E200_READY_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (fd < 0) {
		perror("open ready file");
		return;
	}
	if (write(fd, "ready\n", 6) < 0)
		perror("write ready file");
	close(fd);
}

static void set_status_led(const char *mode)
{
	pid_t pid;

	if (mode == NULL || access(E200_STATUS_LED_TOOL, X_OK) != 0)
		return;

	pid = fork();
	if (pid < 0)
		return;
	if (pid == 0) {
		execl(E200_STATUS_LED_TOOL, E200_STATUS_LED_TOOL, mode, (char *)NULL);
		_exit(127);
	}
	while (waitpid(pid, NULL, 0) < 0) {
		if (errno != EINTR)
			break;
	}
}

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
	axi_sdr_ctrl_set_max_sample_bytes_per_packet(sdr_ctrl, DEFAULT_MAX_SAMPLE_BYTES_PER_PACKET);
	axi_sdr_ctrl_set_fc_window(sdr_ctrl, 32u);
	axi_sdr_ctrl_set_rx_mode_exit(sdr_ctrl, 1u);
	axi_sdr_ctrl_poke(sdr_ctrl, SET_RX_MODE_STROBE, 1u);
	axi_sdr_ctrl_set_vcxo_dac_user_value(sdr_ctrl, E200_DEFAULT_VCXO_DAC_VALUE);
	axi_sdr_ctrl_set_vcxo_dac_ref_sel(sdr_ctrl, VCXO_DAC_REF_PPS);
	axi_sdr_ctrl_set_vcxo_dac_mode(sdr_ctrl, VCXO_DAC_MODE_EXTERNAL_REF);

	printf("FPGA DNA = 0x%016llX\n", (unsigned long long)dna);
}

static int set_vcxo_reference_source(axi_sdr_ctrl *sdr_ctrl, uint32_t source)
{
	switch (source) {
	case VCXO_DAC_SOURCE_PPS:
		axi_sdr_ctrl_set_vcxo_dac_ref_sel(sdr_ctrl, VCXO_DAC_REF_PPS);
		axi_sdr_ctrl_set_vcxo_dac_mode(sdr_ctrl, VCXO_DAC_MODE_EXTERNAL_REF);
		return 0;
	case VCXO_DAC_SOURCE_10MHZ:
		axi_sdr_ctrl_set_vcxo_dac_ref_sel(sdr_ctrl, VCXO_DAC_REF_10MHZ);
		axi_sdr_ctrl_set_vcxo_dac_mode(sdr_ctrl, VCXO_DAC_MODE_EXTERNAL_REF);
		return 0;
	case VCXO_DAC_SOURCE_MANUAL:
		axi_sdr_ctrl_set_vcxo_dac_mode(sdr_ctrl, VCXO_DAC_MODE_MANUAL);
		return 0;
	default:
		return -EINVAL;
	}
}

static int set_vcxo_manual_dac(axi_sdr_ctrl *sdr_ctrl, uint32_t value)
{
	if (value > 0xFFFFu)
		return -ERANGE;

	return axi_sdr_ctrl_set_vcxo_dac_user_value(sdr_ctrl, value);
}

static void server_state_init(server_state_t *state, e100_manager *e100_dev,
			      axi_sdr_ctrl *sdr_ctrl, axi_dma_control *record_dma,
			      e200_rf_t *rf)
{
	memset(state, 0, sizeof(*state));
	state->e100_dev = e100_dev;
	state->sdr_ctrl = sdr_ctrl;
	state->record_dma = record_dma;
	state->rf = rf;
	state->discovery_sock = -1;
	state->sample_rate = rf->sample_rate;
	state->enabled_channel = 1u;
	state->dma_mode = 0u;
	state->tx_atten = rf->tx_atten;
	state->rx_gain = rf->rx_gain;
	state->max_sample_bytes_per_packet = DEFAULT_MAX_SAMPLE_BYTES_PER_PACKET;
	state->record_dma_block_size = DEFAULT_RECORD_DMA_BLOCK_SIZE;
	state->ch1_cfg_agc_mode = rf->agc_mode;
	state_sync_rx_lo(state, rf->rx_lo_freq);
	state_sync_tx_lo(state, rf->tx_lo_freq);
}

static int set_rx_freq(server_state_t *state, uint64_t flo_hz)
{
	int ret = e200_rf_set_rx_lo(state->rf, flo_hz);

	if (ret == 0) {
		state_sync_rx_lo(state, flo_hz);
		/* The LO has now been changed successfully.  Discard samples captured
		 * at the previous frequency from the FPGA RX DDR deepfifo. */
		axi_sdr_ctrl_clear_rx_deepfifo(state->sdr_ctrl);
	}
	return ret;
}

static int set_rx_gain(server_state_t *state, uint32_t gain_db)
{
	int ret = e200_rf_set_rx_gain(state->rf, gain_db);

	if (ret == 0) {
		state->rx_gain = state->rf->rx_gain;
		state->ch1_cfg_agc_mode = 0;
		/* Discard samples captured with the previous gain from the FPGA RX
		 * DDR deepfifo before acknowledging the runtime gain change. */
		axi_sdr_ctrl_clear_rx_deepfifo(state->sdr_ctrl);
	}
	return ret;
}

static int set_tx_freq(server_state_t *state, uint64_t flo_hz)
{
	int ret = e200_rf_set_tx_lo(state->rf, flo_hz);

	if (ret == 0)
		state_sync_tx_lo(state, flo_hz);
	return ret;
}

static int set_sample_rate(server_state_t *state, uint32_t sample_rate_hz)
{
	int ret = e200_rf_set_sample_rate(state->rf, sample_rate_hz);

	if (ret == 0) {
		state->sample_rate = sample_rate_hz;
		axi_sdr_ctrl_set_sample_rate_hb_enable(state->sdr_ctrl, 0u);
		printf("sample rate configured: %u\n", sample_rate_hz);
	}
	return ret;
}

static uint64_t command_status_to_response(int status_code)
{
	if (status_code == 0)
		return 0u;
	return (uint64_t)(uint32_t)(int32_t)status_code;
}

static int handle_rx_lo_high_write(server_state_t *state, uint32_t high_word)
{
	uint32_t target_low = state->set_rx_lo_low_flag ? state->pending_rx_lo_low : state->rx_lo_low;
	uint64_t target_freq = (((uint64_t)high_word) << 32) | target_low;
	int ret = set_rx_freq(state, target_freq);

	state->set_rx_lo_low_flag = false;
	return ret;
}

static int handle_tx_lo_high_write(server_state_t *state, uint32_t high_word)
{
	uint32_t target_low = state->set_tx_lo_low_flag ? state->pending_tx_lo_low : state->tx_lo_low;
	uint64_t target_freq = (((uint64_t)high_word) << 32) | target_low;
	int ret = set_tx_freq(state, target_freq);

	state->set_tx_lo_low_flag = false;
	return ret;
}

int main(void)
{
	struct epoll_event epoll_event;
	server_state_t state;
	e200_rf_t rf;
	axi_sdr_ctrl sdr_ctrl;
	axi_dma_control record_dma;
	e100_manager e100_dev;
	uoe_net_config_t boot_uoe_net_config;
	uint8_t auth_serial[LEGACY_AUTH_SERIAL_LEN];
	uint8_t auth_version[LEGACY_AUTH_VERSION_LEN];
	int epoll_fd;
	int ret;
	bool record_dma_ready = false;

	signal(SIGINT, signal_handler);
	signal(SIGTERM, signal_handler);

	ret = e200_rf_init(&rf);
	if (ret != 0) {
		fprintf(stderr, "e200_rf_init failed: %d\n", ret);
		return 1;
	}

	if (axi_sdr_ctrl_init(&sdr_ctrl, AXI_SDR_CTRL_BASE_ADDR, AXI_SDR_CTRL_RANGE) < 0) {
		fprintf(stderr, "axi_sdr_ctrl_init failed\n");
		return 1;
	}

	if (!legacy_auth_check(&sdr_ctrl, auth_serial, auth_version)) {
		fprintf(stderr, "E200 legacy authentication failed\n");
		axi_sdr_ctrl_exit(&sdr_ctrl);
		return 1;
	}

	if (uoe_net_config_load_or_init_with_eeprom(&boot_uoe_net_config,
						   DEFAULT_IP_ADDRESS,
						   DEFAULT_MAC_ADDRESS,
						   &sdr_ctrl) == 0) {
		(void)uoe_net_config_apply_linux(&boot_uoe_net_config);
	} else {
		memset(&boot_uoe_net_config, 0, sizeof(boot_uoe_net_config));
		boot_uoe_net_config.ip = DEFAULT_IP_ADDRESS;
		boot_uoe_net_config.mac = DEFAULT_MAC_ADDRESS;
		boot_uoe_net_config.prefix_len = UOE_NETCFG_DEFAULT_PREFIX_LEN;
		boot_uoe_net_config.valid = true;
		(void)uoe_net_config_apply_linux(&boot_uoe_net_config);
	}

	if (e100_manager_init(&e100_dev, CMD_PORT, DATA_PORT) < 0) {
		fprintf(stderr, "e100_manager_init failed\n");
		axi_sdr_ctrl_exit(&sdr_ctrl);
		return 1;
	}

	if (axi_dma_control_init(&record_dma, E200_RECORD_DMA_NODE) == 0) {
		record_dma_ready = true;
		printf("E200 record DMA ready on %s\n", E200_RECORD_DMA_NODE);
	} else {
		memset(&record_dma, 0, sizeof(record_dma));
		record_dma.fd = -1;
		printf("E200 record DMA node unavailable; record DMA read commands disabled\n");
	}

	int discovery_sock = init_discovery_socket();
	if (discovery_sock < 0) {
		fprintf(stderr, "E200 discovery socket disabled\n");
	}

	apply_fpga_static_defaults(&sdr_ctrl);
	uoe_net_config_apply_pl(&boot_uoe_net_config, &sdr_ctrl);
	server_state_init(&state, &e100_dev, &sdr_ctrl, &record_dma, &rf);
	state.uoe_net_config = boot_uoe_net_config;
	memcpy(state.auth_serial, auth_serial, sizeof(state.auth_serial));
	memcpy(state.auth_version, auth_version, sizeof(state.auth_version));
	state.discovery_sock = discovery_sock;

	epoll_fd = epoll_create1(0);
	if (epoll_fd < 0) {
		perror("epoll_create1");
		if (record_dma_ready)
			axi_dma_control_exit(&record_dma);
		e100_exit(&e100_dev);
		axi_sdr_ctrl_exit(&sdr_ctrl);
		return 1;
	}

	epoll_event.events = EPOLLIN;
	epoll_event.data.ptr = handle_control;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, e100_dev.sockfd_cmd, &epoll_event) < 0) {
		perror("epoll_ctl");
		close(epoll_fd);
		if (record_dma_ready)
			axi_dma_control_exit(&record_dma);
		e100_exit(&e100_dev);
		axi_sdr_ctrl_exit(&sdr_ctrl);
		return 1;
	}

	if (state.discovery_sock >= 0) {
		epoll_event.events = EPOLLIN;
		epoll_event.data.ptr = handle_discovery;
		if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, state.discovery_sock, &epoll_event) < 0) {
			perror("epoll_ctl discovery");
			close(epoll_fd);
			close(state.discovery_sock);
			if (record_dma_ready)
				axi_dma_control_exit(&record_dma);
			e100_exit(&e100_dev);
			axi_sdr_ctrl_exit(&sdr_ctrl);
			return 1;
		}
	}

	mark_server_ready();
	set_status_led("heartbeat");
	printf("e200_v25_server ready on UDP ctrl port %u, IQ data port %u, discovery port %u\n",
	       CMD_PORT, DATA_PORT, DISCOVERY_PORT);

	while (keep_running) {
		if (EPOLL_LOOP_Run(epoll_fd, 30000, &state) < 0)
			break;
	}

	close(epoll_fd);
	if (state.discovery_sock >= 0)
		close(state.discovery_sock);
	if (record_dma_ready)
		axi_dma_control_exit(&record_dma);
	e100_exit(&e100_dev);
	axi_sdr_ctrl_exit(&sdr_ctrl);
	unlink(E200_READY_FILE);
	set_status_led("stop");
	return 0;
}

static int handle_discovery(void *args)
{
	server_state_t *state = (server_state_t *)args;
	discovery_packet_t request;
	discovery_packet_t response;
	struct sockaddr_in peer;
	socklen_t peer_len = sizeof(peer);
	ssize_t len;

	if (state->discovery_sock < 0)
		return 0;

	for (;;) {
		memset(&peer, 0, sizeof(peer));
		peer_len = sizeof(peer);
		len = recvfrom(state->discovery_sock, &request, sizeof(request), 0,
			       (struct sockaddr *)&peer, &peer_len);
		if (len < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				return 0;
			perror("recvfrom discovery");
			return 0;
		}
		if (len != (ssize_t)sizeof(request))
			continue;
		if (strncmp(request.check, DISCOVERY_CHECK, sizeof(request.check)) != 0)
			continue;
		if (strncmp(request.name, DISCOVERY_REQUEST_NAME, sizeof(request.name)) != 0)
			continue;

		fill_discovery_response(&response, state);
		if (sendto(state->discovery_sock, &response, sizeof(response), 0,
			   (struct sockaddr *)&peer, peer_len) < 0) {
			perror("sendto discovery");
		}
	}
}

static int handle_control(void *args)
{
	server_state_t *state = (server_state_t *)args;
	commad_config_t command;
	int ret;

	ret = e100_cmd_wait_for_command(state->e100_dev, &command);
	if (ret < 0)
		return 0;

	switch (command.addr) {
	case CUSTOM_SET_CMD_PORT:
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_RB_ADDR:
		switch (command.data) {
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
			(void)e200_rf_get_rssi(state->rf, &state->rx1_rssi);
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
			e100_cmd_send_response(state->e100_dev, e200_record_refresh_status(state));
			break;
		case CUSTOM_RB_GET_RECORD_LENGTH_BYTES:
			e100_cmd_send_response(state->e100_dev, state->record_length_bytes);
			break;
		case CUSTOM_RB_GET_RECORD_DMA_BLOCK_SIZE:
			e100_cmd_send_response(state->e100_dev, state->record_dma_block_size);
			break;
		case CUSTOM_RB_GET_RECORD_TRANSFERED_LEN:
			e100_cmd_send_response(state->e100_dev,
					       state->record_transfered_len);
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
		case CUSTOM_RB_GET_VCXO_STATUS:
			e100_cmd_send_response(
				state->e100_dev,
				axi_sdr_ctrl_get_vcxo_dac_status(state->sdr_ctrl));
			break;
		default:
			printf("Warning: unsupported readback addr 0x%08x\n", command.data);
			e100_cmd_send_response(state->e100_dev, 0u);
			break;
		}
		break;

	case CUSTOM_SET_RX_CH1_GAIN_ADDR:
		ret = set_rx_gain(state, command.data);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_TX_CH1_ATTEN_ADDR:
		ret = e200_rf_set_tx_atten(state->rf, command.data);
		if (ret == 0)
			state->tx_atten = state->rf->tx_atten;
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_RX_CH1_AGC_MODE_ADDR:
		ret = e200_rf_set_agc_mode(state->rf, (short)command.data);
		if (ret == 0)
			state->ch1_cfg_agc_mode = (short)command.data;
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR:
	case CUSTOM_SET_SAMPLE_RATE_DY:
		state->sample_rate_dy = command.data;
		ret = set_sample_rate(state, command.data);
		e100_cmd_send_response(state->e100_dev, ret == 0 ? state->sample_rate : command_status_to_response(ret));
		break;

	case CUSTOM_SET_ACTIVE_CHANNEL_ADDR:
	case CUSTOM_SET_CHANNEL_ENABLE_ADDR:
		state->enabled_channel = command.data & 0x3u;
		if (state->enabled_channel == 0u)
			state->enabled_channel = 1u;
		axi_sdr_ctrl_set_channel_enable(state->sdr_ctrl, state->enabled_channel);
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_TIMING_MODE_ADDR:
		state->time_mode = command.data;
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_VCXO_REF_SOURCE:
		ret = set_vcxo_reference_source(state->sdr_ctrl, command.data);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_VCXO_DAC_VALUE:
		ret = set_vcxo_manual_dac(state->sdr_ctrl, command.data);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_RX_CH1_LO_FREQ_LOW_ADDR:
		state->set_rx_lo_low_flag = true;
		state->pending_rx_lo_low = command.data;
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_RX_CH1_LO_FREQ_HIGH_ADDR:
		ret = handle_rx_lo_high_write(state, command.data);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_RX_CH1_LO_FREQ_ADDR:
		ret = set_rx_freq(state, command.data64);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_TX_CH1_LO_FREQ_LOW_ADDR:
		state->set_tx_lo_low_flag = true;
		state->pending_tx_lo_low = command.data;
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_TX_CH1_LO_FREQ_HIGH_ADDR:
		ret = handle_tx_lo_high_write(state, command.data);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_TX_CH1_LO_FREQ_ADDR:
		ret = set_tx_freq(state, command.data64);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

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

	case CUSTOM_SET_SYNC_RX_TIMESTAMPS_HI:
		state->hw_rx_timestamp = ((uint64_t)command.data << 32) | (state->hw_rx_timestamp & 0xFFFFFFFFu);
		axi_sdr_ctrl_set_sync_rx_timestamps(state->sdr_ctrl, state->hw_rx_timestamp);
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_SYNC_RX_TIMESTAMPS_LO:
		state->hw_rx_timestamp = (state->hw_rx_timestamp & 0xFFFFFFFF00000000ULL) | command.data;
		axi_sdr_ctrl_set_sync_rx_timestamps(state->sdr_ctrl, state->hw_rx_timestamp);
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

	case CUSTOM_SET_SWAP_IQ:
		axi_sdr_ctrl_set_swap_iq(state->sdr_ctrl, command.data & 0x1u, (command.data >> 1) & 0x1u);
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_DMA_MODE:
		state->dma_mode = command.data;
		axi_sdr_ctrl_set_dma_mode(state->sdr_ctrl, command.data);
		apply_rx_packet_sample_bytes(state);
		e100_cmd_send_response(state->e100_dev, 0u);
		break;

	case CUSTOM_SET_RECORD_DMA_BLOCK_SIZE:
		state->record_dma_block_size = command.data;
		e100_cmd_send_response(state->e100_dev,
				       e200_record_config_valid(state) ||
				       state->record_length_bytes == 0u ? 0u : 1u);
		break;

	case CUSTOM_SET_RECORD_LENGTH_BYTES:
		state->record_length_bytes = command.data;
		e100_cmd_send_response(state->e100_dev,
				       e200_record_config_valid(state) ? 0u : 1u);
		break;

	case CUSTOM_SET_RECORD_START:
		if (command.data != 0u)
			state->record_length_bytes = command.data;
		ret = e200_record_start(state);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_RECORD_DMA_READ_NEXT: {
		uint32_t chunk_bytes = 0u;
		uint64_t chunk_offset = state->record_dma_offset;

		ret = e200_record_dma_read_next(state, &chunk_bytes);
		e100_cmd_send_response(state->e100_dev,
				       ret == 0 ? chunk_bytes : command_status_to_response(ret));
		if (ret == 0 && chunk_bytes != 0u) {
			(void)e100_udp_data_drain_iq_hello(state->e100_dev);
			ret = e100_udp_data_send_iq(state->e100_dev,
						    (const void *)state->record_dma->s2mm_buffers,
						    chunk_bytes, chunk_offset);
			if (ret != 0)
				fprintf(stderr, "record IQ UDP send failed\n");
		}
		break;
	}

	case CUSTOM_SET_REPLAY_LENGTH_BYTES:
		state->replay_length_bytes = command.data;
		state->replay_dma_offset = 0u;
		state->replay_dma_last_bytes = 0u;
		e100_cmd_send_response(state->e100_dev,
				       e200_replay_config_valid(state) ? 0u : 1u);
		break;

	case CUSTOM_SET_REPLAY_START:
		if (command.data != 0u)
			state->replay_length_bytes = command.data;
		ret = e200_replay_start(state);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_REPLAY_STOP:
		ret = axi_sdr_ctrl_set_replay_stop(state->sdr_ctrl);
		e100_cmd_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_REPLAY_DMA_WRITE_NEXT:
		ret = e200_replay_dma_write_next(state, command.data);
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
		return 0;

	switch (command.addr) {
	case CUSTOM_SET_RECORD_DMA_READ_NEXT: {
		uint32_t chunk_bytes = 0u;
		uint64_t chunk_offset = state->record_dma_offset;

		ret = e200_record_dma_read_next(state, &chunk_bytes);
		e100_data_send_response(state->e100_dev,
					ret == 0 ? chunk_bytes : command_status_to_response(ret));
		if (ret == 0 && chunk_bytes != 0u) {
			ret = e100_udp_data_send_iq(state->e100_dev,
						    (const void *)state->record_dma->s2mm_buffers,
						    chunk_bytes, chunk_offset);
			if (ret != 0)
				fprintf(stderr, "record IQ UDP send failed\n");
		}
		break;
	}

	case CUSTOM_SET_REPLAY_LENGTH_BYTES:
		state->replay_length_bytes = command.data;
		state->replay_dma_offset = 0u;
		state->replay_dma_last_bytes = 0u;
		e100_data_send_response(state->e100_dev,
					e200_replay_config_valid(state) ? 0u : 1u);
		break;

	case CUSTOM_SET_REPLAY_START:
		if (command.data != 0u)
			state->replay_length_bytes = command.data;
		ret = e200_replay_start(state);
		e100_data_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_REPLAY_STOP:
		ret = axi_sdr_ctrl_set_replay_stop(state->sdr_ctrl);
		e100_data_send_response(state->e100_dev, command_status_to_response(ret));
		break;

	case CUSTOM_SET_REPLAY_DMA_WRITE_NEXT:
		ret = e200_replay_dma_write_next(state, command.data);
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
