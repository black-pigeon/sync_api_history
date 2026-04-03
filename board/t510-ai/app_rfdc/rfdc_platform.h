#ifndef APP_RFDC_PLATFORM_H_
#define APP_RFDC_PLATFORM_H_

#include <stdbool.h>
#include <stddef.h>

#include <metal/io.h>
#include <xrfdc.h>

#define APP_RFDC_DEFAULT_DT_ROOT "/sys/firmware/devicetree/base"
#define APP_RFDC_DEFAULT_NODE_RELATIVE "amba_pl@0/usp_rf_data_converter@a0040000"

struct app_rfdc_device {
	XRFdc rfdc;
	XRFdc_Config config;
	struct metal_io_region io;
	metal_phys_addr_t physmap[1];
	void *map_base;
	size_t map_size;
	int mem_fd;
	bool metal_ready;
};

int app_rfdc_lookup_config(XRFdc_Config *config, u16 device_id, const char *dt_root);
int app_rfdc_initialize(struct app_rfdc_device *dev, const XRFdc_Config *config);
void app_rfdc_close(struct app_rfdc_device *dev);

#endif
