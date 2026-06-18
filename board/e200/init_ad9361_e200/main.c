#include <errno.h>
#include <getopt.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ad9361_api.h"
#include "axi_dac_core.h"
#include "e200_ad9361_config.h"
#include "linux_gpio.h"
#include "no_os_delay.h"
#include "no_os_gpio.h"

#define DEFAULT_RX_GAIN_DB      20
#define DEFAULT_TX_ATTEN_MDB    10000U

static struct ad9361_rf_phy *phy;

static int check_step(const char *step, int ret)
{
	if (ret < 0) {
		fprintf(stderr, "%s failed: %d\n", step, ret);
		return -1;
	}

	return 0;
}

static uint64_t parse_u64(const char *arg, const char *name)
{
	char *end = NULL;
	unsigned long long value;

	errno = 0;
	value = strtoull(arg, &end, 0);
	if (errno || !end || *end != '\0') {
		fprintf(stderr, "invalid %s: %s\n", name, arg);
		exit(2);
	}

	return (uint64_t)value;
}

static uint32_t parse_u32(const char *arg, const char *name)
{
	uint64_t value = parse_u64(arg, name);

	if (value > UINT32_MAX) {
		fprintf(stderr, "%s out of range: %" PRIu64 "\n", name, value);
		exit(2);
	}

	return (uint32_t)value;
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

static int print_status_gpios(void)
{
	struct no_os_gpio_desc *status[8] = {0};
	uint8_t value = 0;
	uint32_t status_word = 0;
	int ret = 0;
	int i;

	for (i = 0; i < 8; i++) {
		struct no_os_gpio_init_param param = {
			.number = E200_GPIO_STATUS_BASE + i,
			.platform_ops = &linux_gpio_ops,
			.extra = NULL,
		};

		ret = no_os_gpio_get(&status[i], &param);
		if (ret < 0)
			goto out;
		ret = no_os_gpio_direction_input(status[i]);
		if (ret < 0)
			goto out;
		ret = no_os_gpio_get_value(status[i], &value);
		if (ret < 0)
			goto out;
		status_word |= (value ? 1u : 0u) << i;
	}

	printf("AD9361 CTRL_OUT/status[7:0]=0x%02" PRIx32 "\n", status_word);

out:
	for (i = 0; i < 8; i++)
		no_os_gpio_remove(status[i]);
	return ret;
}

static int init_ad9361(uint64_t rx_lo, uint64_t tx_lo, uint32_t sample_rate,
		       uint32_t bandwidth, uint32_t rx_gain,
		       uint32_t tx_atten_mdb, bool enable_fir)
{
	e200_ad9361_config_init();

	e200_default_init_param.spi_param.device_id = E200_SPI_DEVICE_ID;
	e200_default_init_param.spi_param.chip_select = E200_SPI_CS;
	e200_default_init_param.gpio_resetb.number = E200_GPIO_RESETB;
	e200_default_init_param.gpio_sync.number = E200_GPIO_SYNC;
	e200_default_init_param.rx_synthesizer_frequency_hz = rx_lo;
	e200_default_init_param.tx_synthesizer_frequency_hz = tx_lo;
	e200_default_init_param.rf_rx_bandwidth_hz = bandwidth;
	e200_default_init_param.rf_tx_bandwidth_hz = bandwidth;
	e200_default_init_param.rx_adc_init = &e200_rx_adc_init;
	e200_default_init_param.tx_dac_init = &e200_tx_dac_init;

	if (check_step("E200 GPIO setup", configure_gpio_outputs()))
		return -1;
	if (check_step("AD9361 init",
		       ad9361_init(&phy, &e200_default_init_param)) || !phy)
		return -1;

	if (check_step("E200 AXI DAC init",
		       axi_dac_init(&phy->tx_dac, &e200_tx_dac_init)))
		return -1;

	if (enable_fir) {
		if (check_step("AD9361 TX FIR config",
			       ad9361_set_tx_fir_config(phy, e200_tx_fir_config)))
			return -1;
		if (check_step("AD9361 RX FIR config",
			       ad9361_set_rx_fir_config(phy, e200_rx_fir_config)))
			return -1;
		if (check_step("AD9361 FIR enable",
			       ad9361_set_trx_fir_en_dis(phy, 1)))
			return -1;
	}

	if (sample_rate) {
		if (check_step("AD9361 RX sample rate",
			       ad9361_set_rx_sampling_freq(phy, sample_rate)))
			return -1;
		if (check_step("AD9361 TX sample rate",
			       ad9361_set_tx_sampling_freq(phy, sample_rate)))
			return -1;
	}

	if (bandwidth) {
		if (check_step("AD9361 RX bandwidth",
			       ad9361_set_rx_rf_bandwidth(phy, bandwidth)))
			return -1;
		if (check_step("AD9361 TX bandwidth",
			       ad9361_set_tx_rf_bandwidth(phy, bandwidth)))
			return -1;
	}

	if (check_step("AD9361 RX1 gain mode",
		       ad9361_set_rx_gain_control_mode(phy, RX1, RF_GAIN_MGC)))
		return -1;
	if (check_step("AD9361 RX2 gain mode",
		       ad9361_set_rx_gain_control_mode(phy, RX2, RF_GAIN_MGC)))
		return -1;
	if (check_step("AD9361 RX1 gain",
		       ad9361_set_rx_rf_gain(phy, RX1, (int32_t)rx_gain)))
		return -1;
	if (check_step("AD9361 RX2 gain",
		       ad9361_set_rx_rf_gain(phy, RX2, (int32_t)rx_gain)))
		return -1;
	if (check_step("AD9361 TX1 attenuation",
		       ad9361_set_tx_attenuation(phy, TX1, tx_atten_mdb)))
		return -1;
	if (check_step("AD9361 TX2 attenuation",
		       ad9361_set_tx_attenuation(phy, TX2, tx_atten_mdb)))
		return -1;
	if (check_step("AD9361 RX LO", ad9361_set_rx_lo_freq(phy, rx_lo)))
		return -1;
	if (check_step("AD9361 TX LO", ad9361_set_tx_lo_freq(phy, tx_lo)))
		return -1;

	if (check_step("E200 AXI DAC data select",
		       axi_dac_set_datasel(phy->tx_dac, -1,
					   AXI_DAC_DATA_SEL_DMA)))
		return -1;

	return print_status_gpios();
}

static void usage(const char *prog)
{
	printf("Usage: %s [options]\n", prog);
	printf("  --rx-lo HZ          RX LO frequency (default 2400000000)\n");
	printf("  --tx-lo HZ          TX LO frequency (default follows RX LO)\n");
	printf("  --sample-rate HZ    RX/TX sample rate (default 30720000)\n");
	printf("  --bandwidth HZ      RX/TX RF bandwidth (default 18000000)\n");
	printf("  --rx-gain DB        Manual RX gain for RX1/RX2 (default %u)\n",
	       DEFAULT_RX_GAIN_DB);
	printf("  --tx-atten MDB      TX attenuation mdB for TX1/TX2 (default %u)\n",
	       DEFAULT_TX_ATTEN_MDB);
	printf("  --enable-fir        Load and enable the bundled FIR filters\n");
	printf("  --keep-running      Keep the process alive after init\n");
	printf("  --help              Show this help\n");
}

int main(int argc, char **argv)
{
	uint64_t rx_lo = 2400000000ULL;
	uint64_t tx_lo = 0;
	uint32_t sample_rate = 30720000U;
	uint32_t bandwidth = 18000000U;
	uint32_t rx_gain = DEFAULT_RX_GAIN_DB;
	uint32_t tx_atten_mdb = DEFAULT_TX_ATTEN_MDB;
	bool enable_fir = false;
	bool keep_running = false;
	int opt;

	static const struct option long_opts[] = {
		{"rx-lo", required_argument, NULL, 'r'},
		{"tx-lo", required_argument, NULL, 't'},
		{"sample-rate", required_argument, NULL, 's'},
		{"bandwidth", required_argument, NULL, 'b'},
		{"rx-gain", required_argument, NULL, 'g'},
		{"tx-atten", required_argument, NULL, 'a'},
		{"enable-fir", no_argument, NULL, 'f'},
		{"keep-running", no_argument, NULL, 'k'},
		{"help", no_argument, NULL, 'h'},
		{0, 0, 0, 0}
	};

	while ((opt = getopt_long(argc, argv, "r:t:s:b:g:a:fkh", long_opts, NULL)) != -1) {
		switch (opt) {
		case 'r':
			rx_lo = parse_u64(optarg, "rx-lo");
			break;
		case 't':
			tx_lo = parse_u64(optarg, "tx-lo");
			break;
		case 's':
			sample_rate = parse_u32(optarg, "sample-rate");
			break;
		case 'b':
			bandwidth = parse_u32(optarg, "bandwidth");
			break;
		case 'g':
			rx_gain = parse_u32(optarg, "rx-gain");
			break;
		case 'a':
			tx_atten_mdb = parse_u32(optarg, "tx-atten");
			break;
		case 'f':
			enable_fir = true;
			break;
		case 'k':
			keep_running = true;
			break;
		case 'h':
			usage(argv[0]);
			return 0;
		default:
			usage(argv[0]);
			return 2;
		}
	}

	if (!tx_lo)
		tx_lo = rx_lo;

	setenv("NO_OS_GPIOCHIP", "/dev/gpiochip0", 0);

	printf("E200 AD9361 init: rx_lo=%" PRIu64 " tx_lo=%" PRIu64
	       " sample_rate=%" PRIu32 " bandwidth=%" PRIu32
	       " rx_gain=%" PRIu32 " tx_atten=%" PRIu32 "\n",
	       rx_lo, tx_lo, sample_rate, bandwidth, rx_gain, tx_atten_mdb);

	if (init_ad9361(rx_lo, tx_lo, sample_rate, bandwidth, rx_gain,
			tx_atten_mdb, enable_fir) < 0) {
		if (phy)
			ad9361_remove(phy);
		return 1;
	}

	printf("E200 AD9361 init done\n");

	if (keep_running) {
		for (;;)
			no_os_mdelay(1000);
	}

	ad9361_remove(phy);
	return 0;
}
