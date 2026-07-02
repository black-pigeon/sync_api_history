#ifndef _AXI_DMA_CONTROL_H_
#define _AXI_DMA_CONTROL_H_

#include <stdint.h>
#include <unistd.h>

#include "my-axi-dma-driver.h"

#define E200_RECORD_DMA_NODE "/dev/my-axi-dma-driver_00"
#define E200_INTERNAL_IQTAXI_DMA_NODE "/dev/my-axi-dma-driver_10"
#define E200_DMA_BLOCK_SIZE_MAX DRIVER_DMA_SIZE_OF_ONE_BUFFER

typedef struct axi_dma_control {
	int32_t fd;
	volatile unsigned int *s2mm_buffers;
	volatile unsigned char *mm2s_buffers;
	uint32_t s2mm_len;
	uint32_t mm2s_len;
	int dma_s2mm_status;
	int dma_mm2s_status;
} axi_dma_control;

int axi_dma_control_init(axi_dma_control *device, const char *node_path);
void axi_dma_control_exit(axi_dma_control *device);
int axi_dma_control_reset(axi_dma_control *device);
int axi_dma_control_s2mm_transfer(axi_dma_control *device, uint32_t len);
int axi_dma_control_mm2s_transfer(axi_dma_control *device, uint32_t len);

#endif
