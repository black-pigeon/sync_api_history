#ifndef DFONE_AD9361_CONFIG_H
#define DFONE_AD9361_CONFIG_H

#include "ad9361_api.h"
#include "axi_adc_core.h"
#include "axi_dac_core.h"

extern struct axi_adc_init rx_adc_init;
extern struct axi_dac_init tx_dac_init;
extern AD9361_InitParam default_init_param;
extern AD9361_RXFIRConfig rx_fir_config;
extern AD9361_TXFIRConfig tx_fir_config;

#endif
