#ifndef _AXI_CENTER_CTRL_H_
#define _AXI_CENTER_CTRL_H_
#include "unistd.h"
#include "stdint.h"

#define AXI_CENTER_CTRL_BASE_ADDR 			(0x80050000)
#define AXI_CENTER_CTRL_RANGE              0x10000
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG0_OFFSET 0
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG1_OFFSET 4
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG2_OFFSET 8
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG3_OFFSET 12
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG4_OFFSET 16
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG5_OFFSET 20
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG6_OFFSET 24
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG7_OFFSET 28
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG8_OFFSET 32
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG9_OFFSET 36
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG10_OFFSET 40
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG11_OFFSET 44
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG12_OFFSET 48
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG13_OFFSET 52
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG14_OFFSET 56
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG15_OFFSET 60
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG16_OFFSET 64
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG17_OFFSET 68
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG18_OFFSET 72
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG19_OFFSET 76 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG20_OFFSET 80 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG21_OFFSET 84 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG22_OFFSET 88 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG23_OFFSET 92 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG24_OFFSET 96 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG25_OFFSET 100 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG26_OFFSET 104 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG27_OFFSET 108 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG28_OFFSET 112 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG29_OFFSET 116 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG30_OFFSET 120 
#define AXI_CENTER_CTRL_S00_AXI_SLV_REG31_OFFSET 124 


#define SET_BASEBAND_ADC_SYNC       AXI_CENTER_CTRL_S00_AXI_SLV_REG0_OFFSET
#define SET_MULTI_CHAN_SYNC_EN      AXI_CENTER_CTRL_S00_AXI_SLV_REG2_OFFSET
#define SET_TX_CAL_SEND_EN          AXI_CENTER_CTRL_S00_AXI_SLV_REG3_OFFSET
#define SET_TX_CAL_SRC_SEL          AXI_CENTER_CTRL_S00_AXI_SLV_REG4_OFFSET
#define SET_SAMPLE_CAPTURE_EN       AXI_CENTER_CTRL_S00_AXI_SLV_REG5_OFFSET
#define SEY_CAPTURE_LEN             AXI_CENTER_CTRL_S00_AXI_SLV_REG6_OFFSET
#define SET_REF_CLK_SEL             AXI_CENTER_CTRL_S00_AXI_SLV_REG21_OFFSET
#define SET_RECORD_ENABLE_CHAN      AXI_CENTER_CTRL_S00_AXI_SLV_REG22_OFFSET
#define SET_RECORD_BYTE_LEN_LOW     AXI_CENTER_CTRL_S00_AXI_SLV_REG23_OFFSET
#define SET_RECORD_BYTE_LEN_HIGH    AXI_CENTER_CTRL_S00_AXI_SLV_REG24_OFFSET
#define SET_RECORD_START            AXI_CENTER_CTRL_S00_AXI_SLV_REG25_OFFSET
#define SET_RECORD_DMA_BLOCK_SIZE   AXI_CENTER_CTRL_S00_AXI_SLV_REG26_OFFSET
#define SET_RF_SWITCH_SEL           AXI_CENTER_CTRL_S00_AXI_SLV_REG28_OFFSET
#define SET_DMA_SRC_SEL             AXI_CENTER_CTRL_S00_AXI_SLV_REG29_OFFSET
#define SET_TX_PA_EN                AXI_CENTER_CTRL_S00_AXI_SLV_REG30_OFFSET
#define SET_USER_GPIO               AXI_CENTER_CTRL_S00_AXI_SLV_REG31_OFFSET

#define GET_PHASE_CAL_STATUS        AXI_CENTER_CTRL_S00_AXI_SLV_REG1_OFFSET
#define GET_SAMPLE_BUFFER_STATUS    AXI_CENTER_CTRL_S00_AXI_SLV_REG6_OFFSET
#define GET_RECORD_DONE_STATUS      AXI_CENTER_CTRL_S00_AXI_SLV_REG25_OFFSET
#define GET_SSD_EXIST_STATUS        AXI_CENTER_CTRL_S00_AXI_SLV_REG24_OFFSET

typedef struct axi_center_ctrl
{
    uint32_t mem_start;
    int32_t fd_axi;
    uint32_t mem_len;
    volatile uint32_t *map_base;
} axi_center_ctrl;


int axi_center_ctrl_init( axi_center_ctrl * device, uint32_t base_addr, uint32_t reg_len);
void axi_center_ctrl_exit( axi_center_ctrl * device);
uint32_t axi_center_ctrl_peek( axi_center_ctrl * device, uint32_t reg);
int32_t axi_center_ctrl_poke( axi_center_ctrl * device, uint32_t reg, uint32_t val);

int axi_center_ctrl_set_baseband_adc_sync( axi_center_ctrl * device);

int axi_center_ctrl_set_multi_chan_sync_en( axi_center_ctrl * device);
int axi_center_ctrl_set_tx_cal_send_en( axi_center_ctrl * device, uint32_t val);
int axi_center_ctrl_set_tx_pa_en( axi_center_ctrl * device, uint32_t val);
int axi_center_ctrl_set_tx_cal_src_sel( axi_center_ctrl * device, uint32_t val);
int axi_center_ctrl_set_ref_clk_sel( axi_center_ctrl * device, uint32_t val);
int axi_center_ctrl_set_sample_caprure_en( axi_center_ctrl * device);
int axi_center_ctrl_set_sample_caprure_len( axi_center_ctrl * device, uint32_t len);
int axi_center_ctrl_get_phase_cal_status( axi_center_ctrl * device);
int axi_center_ctrl_get_sample_buffer_status( axi_center_ctrl * device);

int axi_center_ctrl_set_switch_phase(axi_center_ctrl * device, int16_t *chn_phase);
// int axi_center_ctrl_set_user_phase(axi_center_ctrl * device, int16_t *chn_phase);
int axi_center_ctrl_set_cal_phase(axi_center_ctrl * device, int16_t * chn_phase);
int axi_center_ctrl_set_rf_switch(axi_center_ctrl * device, uint8_t  rf_switch_sel);
int axi_center_ctrl_set_dma_src(axi_center_ctrl * device, uint8_t  dma_src);
int axi_center_ctrl_set_user_gpio(axi_center_ctrl * device, uint16_t  user_gpio);

uint32_t axi_center_ctrl_get_ssd_exist_status(axi_center_ctrl * device);
int axi_center_ctrl_set_record_enable_chan(axi_center_ctrl * device, uint8_t  enable_chan);
int axi_center_ctrl_set_record_start(axi_center_ctrl * device, uint64_t  record_bytes);
uint32_t axi_center_ctrl_get_record_status(axi_center_ctrl * device);

int axi_center_ctrl_set_record_dma_block_size(axi_center_ctrl * device, uint32_t dma_blcok_size);


#endif
