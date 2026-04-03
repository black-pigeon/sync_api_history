#include <errno.h>
#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lmk04828.h"
#include "rfdc_platform.h"
#include "xrfdc.h"

#define RFDC_DEVICE_ID 0U
#define DEFAULT_TILE 0U
#define DEFAULT_BLOCK 0U

struct app_args {
	bool set_freq;
	bool skip_lmk_init;
	u32 type;
	u32 tile;
	u32 block;
	u32 lmk_chip_id;
	double freq_mhz;
	const char *dt_root;
	const char *lmk_spi_path;
};

static void usage(const char *prog)
{
	fprintf(stderr,
		"Usage:\n"
		"  %s\n"
		"  %s --type <adc|dac> --tile <id> --block <id> --freq <MHz>\n"
		"  %s --dt-root <path>\n"
		"  %s [--lmk-spi <path>] [--lmk-chip-id <id>] [--skip-lmk-init]\n",
		prog, prog, prog, prog);
}

static const char *tile_type_name(u32 type)
{
	return (type == XRFDC_ADC_TILE) ? "ADC" : "DAC";
}

static void print_rate(const char *label, double rate)
{
	if (rate < 20.0) {
		printf("  %-13s= %.6f GSPS (%.6f MHz)\n", label, rate, rate * 1000.0);
		return;
	}

	printf("  %-13s= %.6f MHz (%.6f GSPS)\n", label, rate, rate / 1000.0);
}

static int parse_type(const char *arg, u32 *type)
{
	if (strcmp(arg, "adc") == 0) {
		*type = XRFDC_ADC_TILE;
		return 0;
	}

	if (strcmp(arg, "dac") == 0) {
		*type = XRFDC_DAC_TILE;
		return 0;
	}

	return -EINVAL;
}

static int parse_u32_arg(const char *arg, u32 *value)
{
	char *end = NULL;
	unsigned long parsed;

	errno = 0;
	parsed = strtoul(arg, &end, 0);
	if (errno != 0 || end == arg || *end != '\0' || parsed > 0xffffffffUL)
		return -EINVAL;

	*value = (u32)parsed;
	return 0;
}

static int parse_double_arg(const char *arg, double *value)
{
	char *end = NULL;

	errno = 0;
	*value = strtod(arg, &end);
	if (errno != 0 || end == arg || *end != '\0')
		return -EINVAL;

	return 0;
}

static int parse_args(int argc, char **argv, struct app_args *args)
{
	static const struct option options[] = {
		{ "type",          required_argument, NULL, 't' },
		{ "tile",          required_argument, NULL, 'T' },
		{ "block",         required_argument, NULL, 'b' },
		{ "freq",          required_argument, NULL, 'f' },
		{ "dt-root",       required_argument, NULL, 'r' },
		{ "lmk-spi",       required_argument, NULL, 's' },
		{ "lmk-chip-id",   required_argument, NULL, 'c' },
		{ "skip-lmk-init", no_argument,       NULL, 'S' },
		{ "help",          no_argument,       NULL, 'h' },
		{ NULL,            0,                 NULL,  0  },
	};
	int opt;
	bool have_type = false;

	memset(args, 0, sizeof(*args));
	args->tile = DEFAULT_TILE;
	args->block = DEFAULT_BLOCK;
	args->lmk_chip_id = 6U;
	args->dt_root = APP_RFDC_DEFAULT_DT_ROOT;
	args->lmk_spi_path = LMK04828_SPI_NAME;

	while ((opt = getopt_long(argc, argv, "t:T:b:f:r:s:c:Sh", options, NULL)) != -1) {
		switch (opt) {
		case 't':
			if (parse_type(optarg, &args->type) != 0)
				return -EINVAL;
			have_type = true;
			break;
		case 'T':
			if (parse_u32_arg(optarg, &args->tile) != 0)
				return -EINVAL;
			break;
		case 'b':
			if (parse_u32_arg(optarg, &args->block) != 0)
				return -EINVAL;
			break;
		case 'f':
			if (parse_double_arg(optarg, &args->freq_mhz) != 0)
				return -EINVAL;
			args->set_freq = true;
			break;
		case 'r':
			args->dt_root = optarg;
			break;
		case 's':
			args->lmk_spi_path = optarg;
			break;
		case 'c':
			if (parse_u32_arg(optarg, &args->lmk_chip_id) != 0 || args->lmk_chip_id > 0xffU)
				return -EINVAL;
			break;
		case 'S':
			args->skip_lmk_init = true;
			break;
		case 'h':
			usage(argv[0]);
			exit(0);
		default:
			return -EINVAL;
		}
	}

	if (args->set_freq && !have_type)
		return -EINVAL;

	if (args->tile > XRFDC_TILE_ID_MAX || args->block > XRFDC_BLOCK_ID_MAX)
		return -EINVAL;

	return 0;
}

static int init_lmk04828(const struct app_args *args)
{
	struct lmk04828_dev lmk = {0};
	int ret;

	printf("Initializing LMK04828 via %s (chip id 0x%02x)\n",
	       args->lmk_spi_path, args->lmk_chip_id);

	ret = lmk04828_setup(&lmk, args->lmk_spi_path, (uint8_t)args->lmk_chip_id);
	if (ret != 0) {
		fprintf(stderr, "lmk04828_setup failed for %s\n", args->lmk_spi_path);
		return -1;
	}

	lmk04828_remove(&lmk);
	return 0;
}

static void dump_block(XRFdc *rfdc, u32 type, u32 tile, u32 block)
{
	XRFdc_BlockStatus block_status = {0};
	XRFdc_Mixer_Settings mixer = {0};
	XRFdc_PLL_Settings pll = {0};
	u32 nyquist = 0;
	u32 status;

	status = XRFdc_GetBlockStatus(rfdc, type, tile, block, &block_status);
	if (status != XRFDC_SUCCESS) {
		printf("%s tile %u block %u: GetBlockStatus failed\n",
		       tile_type_name(type), tile, block);
		return;
	}

	status = XRFdc_GetMixerSettings(rfdc, type, tile, block, &mixer);
	if (status != XRFDC_SUCCESS) {
		printf("%s tile %u block %u: GetMixerSettings failed\n",
		       tile_type_name(type), tile, block);
		return;
	}

	status = XRFdc_GetNyquistZone(rfdc, type, tile, block, &nyquist);
	if (status != XRFDC_SUCCESS) {
		printf("%s tile %u block %u: GetNyquistZone failed\n",
		       tile_type_name(type), tile, block);
		return;
	}

	status = XRFdc_GetPLLConfig(rfdc, type, tile, &pll);
	if (status != XRFDC_SUCCESS) {
		printf("%s tile %u: GetPLLConfig failed\n", tile_type_name(type), tile);
		return;
	}

	printf("%s tile %u block %u\n", tile_type_name(type), tile, block);
	print_rate("sampling_freq", block_status.SamplingFreq);
	printf("  nyquist_zone  = %u\n", nyquist);
	printf("  mixer_freq    = %.6f MHz\n", mixer.Freq);
	printf("  mixer_mode    = %u\n", mixer.MixerMode);
	printf("  mixer_type    = %u\n", mixer.MixerType);
	printf("  event_source  = %u\n", mixer.EventSource);
	printf("  fifo_enabled  = %u\n", block_status.IsFIFOFlagsEnabled);
	printf("  fifo_asserted = %u\n", block_status.IsFIFOFlagsAsserted);
	printf("  pll_enabled   = %u\n", pll.Enabled);
	print_rate("pll_refclk", pll.RefClkFreq);
	print_rate("pll_samplerate", pll.SampleRate);
}

static void dump_rfdc(XRFdc *rfdc)
{
	u32 tile;
	u32 block;

	printf("RFDC device id %u state dump\n", RFDC_DEVICE_ID);

	for (tile = 0; tile <= XRFDC_TILE_ID_MAX; ++tile) {
		if (XRFdc_CheckTileEnabled(rfdc, XRFDC_ADC_TILE, tile) == XRFDC_SUCCESS) {
			for (block = 0; block <= XRFDC_BLOCK_ID_MAX; ++block) {
				if (XRFdc_IsADCBlockEnabled(rfdc, tile, block))
					dump_block(rfdc, XRFDC_ADC_TILE, tile, block);
			}
		}

		if (XRFdc_CheckTileEnabled(rfdc, XRFDC_DAC_TILE, tile) == XRFDC_SUCCESS) {
			for (block = 0; block <= XRFDC_BLOCK_ID_MAX; ++block) {
				if (XRFdc_IsDACBlockEnabled(rfdc, tile, block))
					dump_block(rfdc, XRFDC_DAC_TILE, tile, block);
			}
		}
	}
}

static int block_is_enabled(XRFdc *rfdc, u32 type, u32 tile, u32 block)
{
	if (XRFdc_CheckTileEnabled(rfdc, type, tile) != XRFDC_SUCCESS)
		return 0;

	if (type == XRFDC_ADC_TILE)
		return XRFdc_IsADCBlockEnabled(rfdc, tile, block);

	return XRFdc_IsDACBlockEnabled(rfdc, tile, block);
}

static int set_nco_frequency(XRFdc *rfdc, u32 type, u32 tile, u32 block, double freq_mhz)
{
	XRFdc_Mixer_Settings mixer = {0};
	u32 status;

	if (!block_is_enabled(rfdc, type, tile, block)) {
		fprintf(stderr, "%s tile %u block %u is not enabled\n",
			tile_type_name(type), tile, block);
		return -1;
	}

	status = XRFdc_GetMixerSettings(rfdc, type, tile, block, &mixer);
	if (status != XRFDC_SUCCESS) {
		fprintf(stderr, "XRFdc_GetMixerSettings failed\n");
		return -1;
	}

	if (mixer.MixerType == XRFDC_MIXER_TYPE_DISABLED ||
	    mixer.MixerMode == XRFDC_MIXER_MODE_OFF) {
		fprintf(stderr,
			"%s tile %u block %u fine mixer is not enabled in current design\n",
			tile_type_name(type), tile, block);
		return -1;
	}

	printf("Updating %s tile %u block %u mixer frequency: %.6f -> %.6f MHz\n",
	       tile_type_name(type), tile, block, mixer.Freq, freq_mhz);

	mixer.Freq = freq_mhz;
	mixer.EventSource = XRFDC_EVNT_SRC_TILE;

	status = XRFdc_SetMixerSettings(rfdc, type, tile, block, &mixer);
	if (status != XRFDC_SUCCESS) {
		fprintf(stderr, "XRFdc_SetMixerSettings failed\n");
		return -1;
	}

	status = XRFdc_UpdateEvent(rfdc, type, tile, block, XRFDC_EVENT_MIXER);
	if (status != XRFDC_SUCCESS) {
		fprintf(stderr, "XRFdc_UpdateEvent failed\n");
		return -1;
	}

	status = XRFdc_ResetNCOPhase(rfdc, type, tile, block);
	if (status != XRFDC_SUCCESS) {
		fprintf(stderr, "XRFdc_ResetNCOPhase failed\n");
		return -1;
	}

	return 0;
}

int main(int argc, char **argv)
{
	struct app_args args;
	struct app_rfdc_device dev;
	XRFdc_Config config;

	if (parse_args(argc, argv, &args) != 0) {
		usage(argv[0]);
		return 1;
	}

	if (!args.skip_lmk_init) {
		if (init_lmk04828(&args) != 0)
			return 1;
	} else {
		printf("Skipping LMK04828 initialization\n");
	}

	if (app_rfdc_lookup_config(&config, RFDC_DEVICE_ID, args.dt_root) != 0)
		return 1;

	if (app_rfdc_initialize(&dev, &config) != 0)
		return 1;

	dump_rfdc(&dev.rfdc);

	if (args.set_freq) {
		if (set_nco_frequency(&dev.rfdc, args.type, args.tile, args.block, args.freq_mhz) != 0) {
			app_rfdc_close(&dev);
			return 1;
		}

		printf("\nUpdated state:\n");
		dump_block(&dev.rfdc, args.type, args.tile, args.block);
	}

	app_rfdc_close(&dev);
	return 0;
}
