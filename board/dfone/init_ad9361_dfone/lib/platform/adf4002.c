#include "adf4002.h"

#include <stddef.h>

#include "parameters.h"

#define ADF4002_SPI_SPEED_HZ 4000000U
#define SPI_OPS NULL
#define SPI_PARAM NULL

int adf4002_configure(struct no_os_spi_desc *spi_desc)
{
	static const uint8_t init_seq[][3] = {
		{0x1F, 0x81, 0x93},
		{0x1F, 0x81, 0x92},
		{0x00, 0x00, 0x28},
		{0x00, 0x28, 0x01},
		{0x1F, 0x80, 0x93},
		{0x1F, 0x80, 0x92},
		{0x00, 0x00, 0x28},
		{0x00, 0x28, 0x01},
	};
	int ret;

	if (!spi_desc)
		return -1;

	for (size_t i = 0; i < sizeof(init_seq) / sizeof(init_seq[0]); i++) {
		uint8_t buf[3] = {
			init_seq[i][0],
			init_seq[i][1],
			init_seq[i][2],
		};

		ret = no_os_spi_write_and_read(spi_desc, buf, sizeof(buf));
		if (ret < 0)
			return ret;
	}

	return 0;
}

int adf4002_init(struct no_os_spi_desc **spi_desc)
{
	struct no_os_spi_init_param init_param = {
		.device_id = SPI_DEVICE_ID,
		.max_speed_hz = ADF4002_SPI_SPEED_HZ,
		.chip_select = SPI_CS_ADF4002,
		.mode = NO_OS_SPI_MODE_0,
		.bit_order = NO_OS_SPI_BIT_ORDER_MSB_FIRST,
		.platform_ops = SPI_OPS,
		.extra = SPI_PARAM,
	};
	int ret;

	if (!spi_desc)
		return -1;

	ret = no_os_spi_init(spi_desc, &init_param);
	if (ret < 0)
		return ret;

	ret = adf4002_configure(*spi_desc);
	if (ret < 0) {
		no_os_spi_remove(*spi_desc);
		*spi_desc = NULL;
		return ret;
	}

	return 0;
}
