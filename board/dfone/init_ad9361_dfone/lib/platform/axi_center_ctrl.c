#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include "axi_center_ctrl.h"


int  axi_center_ctrl_init( axi_center_ctrl * device, uint32_t base_addr, uint32_t reg_len){
    int32_t fd_axi = open("/dev/mem",O_RDWR | O_SYNC);
    volatile uint32_t * map_base;
    if(fd_axi < 0)
    {
        perror("open /dev/mem failed");
        return -1;
    }
    map_base = (volatile uint32_t*)mmap(NULL, reg_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd_axi, base_addr);
    if (map_base == MAP_FAILED) {
        perror("mmap failed");
        close(fd_axi);
        return -1;
    }
    device->fd_axi = fd_axi;
    device->mem_len = reg_len;
    device->mem_start = base_addr;
    device->map_base = map_base;
    printf("axi center control init \r\n");
    return 0;
}

void  axi_center_ctrl_exit( axi_center_ctrl * device){
    if (munmap((void *)device->map_base, device->mem_len) == -1) {
        perror("munmap 失败failed");
    }
    close(device->fd_axi);
}


uint32_t  axi_center_ctrl_peek( axi_center_ctrl * device, uint32_t reg){
    uint32_t value = *(device->map_base + reg / 4);
    return value;
}


int32_t  axi_center_ctrl_poke( axi_center_ctrl * device, uint32_t reg, uint32_t val){
    *(device->map_base + reg / 4) = val;

    uint32_t values =  axi_center_ctrl_peek(device, reg);
    return 0;
}

int axi_center_ctrl_set_baseband_adc_sync( axi_center_ctrl * device){
    axi_center_ctrl_poke(device,SET_BASEBAND_ADC_SYNC , 1);
    usleep(10);
    axi_center_ctrl_poke(device,SET_BASEBAND_ADC_SYNC , 0);
    return 0;
}
int axi_center_ctrl_get_phase_cal_status( axi_center_ctrl * device){
    return axi_center_ctrl_peek(device, GET_PHASE_CAL_STATUS);

}

int axi_center_ctrl_set_multi_chan_sync_en( axi_center_ctrl * device){
    axi_center_ctrl_poke(device,SET_MULTI_CHAN_SYNC_EN , 1);
    usleep(2);
    axi_center_ctrl_poke(device,SET_MULTI_CHAN_SYNC_EN , 0);
    return 0;
}

int axi_center_ctrl_set_tx_cal_send_en( axi_center_ctrl * device, uint32_t val){
    axi_center_ctrl_poke(device,SET_TX_CAL_SEND_EN , val);
    return 0;
}

int axi_center_ctrl_set_tx_pa_en( axi_center_ctrl * device, uint32_t val){
    axi_center_ctrl_poke(device, SET_TX_PA_EN , val);
    return 0;
}
int axi_center_ctrl_set_user_gpio(axi_center_ctrl * device, uint16_t  user_gpio){

    axi_center_ctrl_poke(device, SET_USER_GPIO , user_gpio);
    return 0;
}

int axi_center_ctrl_set_tx_cal_src_sel( axi_center_ctrl * device, uint32_t val){
    axi_center_ctrl_poke(device,SET_TX_CAL_SRC_SEL , val);
    return 0;
}

int axi_center_ctrl_set_ref_clk_sel( axi_center_ctrl * device, uint32_t val){
    axi_center_ctrl_poke(device,SET_REF_CLK_SEL , val & 0x3U);
    return 0;
}

int axi_center_ctrl_set_sample_caprure_en( axi_center_ctrl * device){
    axi_center_ctrl_poke(device,SET_SAMPLE_CAPTURE_EN , 1);
    usleep(100);
    axi_center_ctrl_poke(device,SET_SAMPLE_CAPTURE_EN , 0);
    return 0;
}

int axi_center_ctrl_set_sample_caprure_len( axi_center_ctrl * device, uint32_t len){
    axi_center_ctrl_poke(device,SEY_CAPTURE_LEN , len);
    return 0;
}

int axi_center_ctrl_get_sample_buffer_status( axi_center_ctrl * device){
   return axi_center_ctrl_peek(device, GET_SAMPLE_BUFFER_STATUS);
}


int axi_center_ctrl_set_switch_phase(axi_center_ctrl * device, int16_t *chn_phase){

    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG7_OFFSET , chn_phase[0]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG8_OFFSET , chn_phase[1]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG9_OFFSET , chn_phase[2]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG10_OFFSET , chn_phase[3]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG11_OFFSET , chn_phase[4]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG12_OFFSET , chn_phase[5]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG13_OFFSET , chn_phase[6]);
    return 0;
}

// int axi_center_ctrl_set_user_phase(axi_center_ctrl * device, int16_t *chn_phase){

//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG21_OFFSET , chn_phase[0]);
//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG22_OFFSET , chn_phase[1]);
//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG23_OFFSET , chn_phase[2]);
//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG24_OFFSET , chn_phase[3]);
//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG25_OFFSET , chn_phase[4]);
//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG26_OFFSET , chn_phase[5]);
//     axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG27_OFFSET , chn_phase[6]);
//     return 0;
// }


int axi_center_ctrl_set_cal_phase(axi_center_ctrl * device, int16_t * chn_phase){
    
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG14_OFFSET, chn_phase[0]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG15_OFFSET, chn_phase[1]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG16_OFFSET, chn_phase[2]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG17_OFFSET, chn_phase[3]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG18_OFFSET, chn_phase[4]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG19_OFFSET, chn_phase[5]);
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG20_OFFSET, chn_phase[6]);    
    return 0;                         
}

int axi_center_ctrl_set_rf_switch(axi_center_ctrl * device, uint8_t  rf_switch_sel){
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG28_OFFSET , rf_switch_sel);
    usleep(1000);
    return 0;
}

int axi_center_ctrl_set_dma_src(axi_center_ctrl * device, uint8_t  dma_src){
    axi_center_ctrl_poke(device, AXI_CENTER_CTRL_S00_AXI_SLV_REG29_OFFSET , dma_src);
    return 0;
}

int axi_center_ctrl_set_record_enable_chan(axi_center_ctrl * device, uint8_t  enable_chan){
    axi_center_ctrl_poke(device, SET_RECORD_ENABLE_CHAN , enable_chan);
    return 0;
}
int axi_center_ctrl_set_record_start(axi_center_ctrl * device, uint64_t  record_bytes){
    uint32_t bytes_low = record_bytes & 0xFFFFFFFF;
    uint32_t bytes_high = record_bytes >> 32;
    
    axi_center_ctrl_poke(device, SET_RECORD_BYTE_LEN_LOW , bytes_low);
    axi_center_ctrl_poke(device, SET_RECORD_BYTE_LEN_HIGH , bytes_high);
    axi_center_ctrl_poke(device, SET_RECORD_START , 0x0);
    axi_center_ctrl_poke(device, SET_RECORD_START , 0x1);
    usleep(100);
    axi_center_ctrl_poke(device, SET_RECORD_START , 0x0);

    return 0;
}
uint32_t axi_center_ctrl_get_record_status(axi_center_ctrl * device){
    return axi_center_ctrl_peek(device, GET_RECORD_DONE_STATUS);
}

uint32_t axi_center_ctrl_get_ssd_exist_status(axi_center_ctrl * device){
    return axi_center_ctrl_peek(device, GET_SSD_EXIST_STATUS);
}

int axi_center_ctrl_set_record_dma_block_size(axi_center_ctrl * device, uint32_t dma_blcok_size){
    axi_center_ctrl_poke(device, SET_RECORD_DMA_BLOCK_SIZE , dma_blcok_size);
    return 0;
}
