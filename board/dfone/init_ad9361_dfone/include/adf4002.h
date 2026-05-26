#ifndef ADF4002_H
#define ADF4002_H

#include "no_os_spi.h"

int adf4002_configure(struct no_os_spi_desc *spi_desc);
int adf4002_init(struct no_os_spi_desc **spi_desc);

#endif
