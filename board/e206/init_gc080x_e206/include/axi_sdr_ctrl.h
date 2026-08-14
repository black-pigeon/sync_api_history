#ifndef _AXI_SDR_CTRL_H_
#define _AXI_SDR_CTRL_H_
#include "unistd.h"
#include "stdint.h"

#define AXI_SDR_CTRL_BASE_ADDR (0x43C20000)
#define AXI_SDR_CTRL_RANGE 0x10000
#define GET_DNA_BASE_ADDR (0x43C10000)
#define GET_DNA_RANGE 0x1000
#define AXI_SDR_CTRL_S00_AXI_SLV_REG0_OFFSET 0
#define AXI_SDR_CTRL_S00_AXI_SLV_REG1_OFFSET 4
#define AXI_SDR_CTRL_S00_AXI_SLV_REG2_OFFSET 8
#define AXI_SDR_CTRL_S00_AXI_SLV_REG3_OFFSET 12
#define AXI_SDR_CTRL_S00_AXI_SLV_REG4_OFFSET 16
#define AXI_SDR_CTRL_S00_AXI_SLV_REG5_OFFSET 20
#define AXI_SDR_CTRL_S00_AXI_SLV_REG6_OFFSET 24
#define AXI_SDR_CTRL_S00_AXI_SLV_REG7_OFFSET 28
#define AXI_SDR_CTRL_S00_AXI_SLV_REG8_OFFSET 32
#define AXI_SDR_CTRL_S00_AXI_SLV_REG9_OFFSET 36
#define AXI_SDR_CTRL_S00_AXI_SLV_REG10_OFFSET 40
#define AXI_SDR_CTRL_S00_AXI_SLV_REG11_OFFSET 44
#define AXI_SDR_CTRL_S00_AXI_SLV_REG12_OFFSET 48
#define AXI_SDR_CTRL_S00_AXI_SLV_REG13_OFFSET 52
#define AXI_SDR_CTRL_S00_AXI_SLV_REG14_OFFSET 56
#define AXI_SDR_CTRL_S00_AXI_SLV_REG15_OFFSET 60
#define AXI_SDR_CTRL_S00_AXI_SLV_REG16_OFFSET 64
#define AXI_SDR_CTRL_S00_AXI_SLV_REG17_OFFSET 68
#define AXI_SDR_CTRL_S00_AXI_SLV_REG18_OFFSET 72
#define AXI_SDR_CTRL_S00_AXI_SLV_REG19_OFFSET 76
#define AXI_SDR_CTRL_S00_AXI_SLV_REG20_OFFSET 80
#define AXI_SDR_CTRL_S00_AXI_SLV_REG21_OFFSET 84
#define AXI_SDR_CTRL_S00_AXI_SLV_REG22_OFFSET 88
#define AXI_SDR_CTRL_S00_AXI_SLV_REG23_OFFSET 92
#define AXI_SDR_CTRL_S00_AXI_SLV_REG24_OFFSET 96
#define AXI_SDR_CTRL_S00_AXI_SLV_REG25_OFFSET 100
#define AXI_SDR_CTRL_S00_AXI_SLV_REG26_OFFSET 104
#define AXI_SDR_CTRL_S00_AXI_SLV_REG27_OFFSET 108
#define AXI_SDR_CTRL_S00_AXI_SLV_REG28_OFFSET 112
#define AXI_SDR_CTRL_S00_AXI_SLV_REG29_OFFSET 116
#define AXI_SDR_CTRL_S00_AXI_SLV_REG30_OFFSET 120
#define AXI_SDR_CTRL_S00_AXI_SLV_REG31_OFFSET 124
#define AXI_SDR_CTRL_S00_AXI_SLV_REG32_OFFSET 128
#define AXI_SDR_CTRL_S00_AXI_SLV_REG33_OFFSET 132
#define AXI_SDR_CTRL_S00_AXI_SLV_REG34_OFFSET 136
#define AXI_SDR_CTRL_S00_AXI_SLV_REG35_OFFSET 140
#define AXI_SDR_CTRL_S00_AXI_SLV_REG36_OFFSET 144
#define AXI_SDR_CTRL_S00_AXI_SLV_REG37_OFFSET 148
#define AXI_SDR_CTRL_S00_AXI_SLV_REG38_OFFSET 152
#define AXI_SDR_CTRL_S00_AXI_SLV_REG39_OFFSET 156
#define AXI_SDR_CTRL_S00_AXI_SLV_REG40_OFFSET 160
#define AXI_SDR_CTRL_S00_AXI_SLV_REG41_OFFSET 164
#define AXI_SDR_CTRL_S00_AXI_SLV_REG42_OFFSET 168
#define AXI_SDR_CTRL_S00_AXI_SLV_REG43_OFFSET 172
#define AXI_SDR_CTRL_S00_AXI_SLV_REG44_OFFSET 176
#define AXI_SDR_CTRL_S00_AXI_SLV_REG45_OFFSET 180
#define AXI_SDR_CTRL_S00_AXI_SLV_REG46_OFFSET 184
#define AXI_SDR_CTRL_S00_AXI_SLV_REG47_OFFSET 188
#define AXI_SDR_CTRL_S00_AXI_SLV_REG48_OFFSET 192
#define AXI_SDR_CTRL_S00_AXI_SLV_REG49_OFFSET 196
#define AXI_SDR_CTRL_S00_AXI_SLV_REG50_OFFSET 200
#define AXI_SDR_CTRL_S00_AXI_SLV_REG51_OFFSET 204
#define AXI_SDR_CTRL_S00_AXI_SLV_REG52_OFFSET 208
#define AXI_SDR_CTRL_S00_AXI_SLV_REG53_OFFSET 212
#define AXI_SDR_CTRL_S00_AXI_SLV_REG54_OFFSET 216
#define AXI_SDR_CTRL_S00_AXI_SLV_REG55_OFFSET 220
#define AXI_SDR_CTRL_S00_AXI_SLV_REG56_OFFSET 224
#define AXI_SDR_CTRL_S00_AXI_SLV_REG57_OFFSET 228
#define AXI_SDR_CTRL_S00_AXI_SLV_REG58_OFFSET 232
#define AXI_SDR_CTRL_S00_AXI_SLV_REG59_OFFSET 236
#define AXI_SDR_CTRL_S00_AXI_SLV_REG60_OFFSET 240
#define AXI_SDR_CTRL_S00_AXI_SLV_REG61_OFFSET 244
#define AXI_SDR_CTRL_S00_AXI_SLV_REG62_OFFSET 248
#define AXI_SDR_CTRL_S00_AXI_SLV_REG63_OFFSET 252
#define AXI_SDR_CTRL_S00_AXI_SLV_REG64_OFFSET 256
#define AXI_SDR_CTRL_S00_AXI_SLV_REG65_OFFSET 260
#define AXI_SDR_CTRL_S00_AXI_SLV_REG66_OFFSET 264
#define AXI_SDR_CTRL_S00_AXI_SLV_REG67_OFFSET 268
#define AXI_SDR_CTRL_S00_AXI_SLV_REG68_OFFSET 272
#define AXI_SDR_CTRL_S00_AXI_SLV_REG69_OFFSET 276
#define AXI_SDR_CTRL_S00_AXI_SLV_REG70_OFFSET 280
#define AXI_SDR_CTRL_S00_AXI_SLV_REG71_OFFSET 284
#define AXI_SDR_CTRL_S00_AXI_SLV_REG72_OFFSET 288
#define AXI_SDR_CTRL_S00_AXI_SLV_REG73_OFFSET 292

#define GET_VITA_TIME_STROBE AXI_SDR_CTRL_S00_AXI_SLV_REG0_OFFSET
#define GET_VITA_TIME_LAST_PPS_STROBE AXI_SDR_CTRL_S00_AXI_SLV_REG2_OFFSET
#define GET_VITA_TIME_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG0_OFFSET
#define GET_VITA_TIME_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG1_OFFSET
#define GET_VITA_TIME_LAST_PPS_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG2_OFFSET
#define GET_VITA_TIME_LAST_PPS_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG3_OFFSET
#define GET_DNA_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG23_OFFSET
#define GET_DNA_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG24_OFFSET

#define SET_VITA_TIME_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG4_OFFSET
#define SET_VITA_TIME_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG5_OFFSET
#define SET_TIME_MODE AXI_SDR_CTRL_S00_AXI_SLV_REG6_OFFSET
#define SET_TIME_MODE_STROBE AXI_SDR_CTRL_S00_AXI_SLV_REG7_OFFSET
#define SET_TX_TIMESTAMPS_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG8_OFFSET
#define SET_TX_TIMESTAMPS_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG9_OFFSET
#define SET_RX_SAMPL_NUMS AXI_SDR_CTRL_S00_AXI_SLV_REG10_OFFSET
#define SET_CAPTURE_ONE_BLOCK AXI_SDR_CTRL_S00_AXI_SLV_REG11_OFFSET
#define SET_RX_SYNC_TIMESTAMPS_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG12_OFFSET
#define SET_RX_SYNC_TIMESTAMPS_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG13_OFFSET
#define SET_RX_MODE AXI_SDR_CTRL_S00_AXI_SLV_REG14_OFFSET
#define SET_RX_MODE_STROBE AXI_SDR_CTRL_S00_AXI_SLV_REG15_OFFSET
#define SET_RX_MODE_EIXT AXI_SDR_CTRL_S00_AXI_SLV_REG16_OFFSET
#define SET_RX_STREAM_START AXI_SDR_CTRL_S00_AXI_SLV_REG17_OFFSET
#define SET_CHANNEL_ENABLE AXI_SDR_CTRL_S00_AXI_SLV_REG18_OFFSET
#define SET_DMA_S2MM_PKT_PER_BURST AXI_SDR_CTRL_S00_AXI_SLV_REG19_OFFSET
#define SET_TX_SAMPLES_PER_PACKET AXI_SDR_CTRL_S00_AXI_SLV_REG20_OFFSET
#define SET_TX_SOURCE_SEL AXI_SDR_CTRL_S00_AXI_SLV_REG21_OFFSET
#define SET_TX_IGNORE_TIMESTAMPS AXI_SDR_CTRL_S00_AXI_SLV_REG22_OFFSET
#define SET_TX_NOISE_IDX_START AXI_SDR_CTRL_S00_AXI_SLV_REG23_OFFSET
#define SET_TX_NOISE_IDX_STOP AXI_SDR_CTRL_S00_AXI_SLV_REG24_OFFSET
#define SET_TX_NOISE_CFG_UPDATE AXI_SDR_CTRL_S00_AXI_SLV_REG25_OFFSET
#define SET_TX_DDS_FREQ_CTRL_WORD AXI_SDR_CTRL_S00_AXI_SLV_REG26_OFFSET

#define SET_MAX_SAMPLE_BYTES_PER_PACKET AXI_SDR_CTRL_S00_AXI_SLV_REG27_OFFSET
#define SET_FC_WINDOW AXI_SDR_CTRL_S00_AXI_SLV_REG28_OFFSET
#define SET_TIME_SYNC AXI_SDR_CTRL_S00_AXI_SLV_REG29_OFFSET
#define SET_HB_CHAIN_SEL AXI_SDR_CTRL_S00_AXI_SLV_REG36_OFFSET
#define SET_RF_FRONT_LNA AXI_SDR_CTRL_S00_AXI_SLV_REG37_OFFSET
#define SET_RF_FRONT_PA AXI_SDR_CTRL_S00_AXI_SLV_REG38_OFFSET
#define SET_RF_FRONT_RBAND AXI_SDR_CTRL_S00_AXI_SLV_REG39_OFFSET
#define SET_RF_FRONT_TBAND AXI_SDR_CTRL_S00_AXI_SLV_REG40_OFFSET
#define SET_RF_FRONT_DSA_ATT AXI_SDR_CTRL_S00_AXI_SLV_REG41_OFFSET
#define SET_SWAP_IQ AXI_SDR_CTRL_S00_AXI_SLV_REG42_OFFSET
#define SET_IP_ADDRESS AXI_SDR_CTRL_S00_AXI_SLV_REG43_OFFSET
#define SET_MAC_ADDRESS_LOW AXI_SDR_CTRL_S00_AXI_SLV_REG44_OFFSET
#define SET_MAC_ADDRESS_HIGH AXI_SDR_CTRL_S00_AXI_SLV_REG45_OFFSET
#define SET_LMX2594_DYNAMIC_EN AXI_SDR_CTRL_S00_AXI_SLV_REG46_OFFSET
#define SET_LMX2594_DYNAMIC_NUM AXI_SDR_CTRL_S00_AXI_SLV_REG47_OFFSET
#define SET_LMX2594_DYNAMIC_N AXI_SDR_CTRL_S00_AXI_SLV_REG48_OFFSET
#define SET_LMX2594_PORT_A_EN AXI_SDR_CTRL_S00_AXI_SLV_REG49_OFFSET
#define SET_LMX2594_PORT_B_EN AXI_SDR_CTRL_S00_AXI_SLV_REG50_OFFSET
#define SET_LMX2594_VCO_ENA AXI_SDR_CTRL_S00_AXI_SLV_REG51_OFFSET
#define SET_LMX2594_VCO_ENB AXI_SDR_CTRL_S00_AXI_SLV_REG52_OFFSET
#define SET_VCXO_DAC_MODE AXI_SDR_CTRL_S00_AXI_SLV_REG53_OFFSET
#define SET_VCXO_DAC_USER_SET_VALUE AXI_SDR_CTRL_S00_AXI_SLV_REG54_OFFSET
#define SET_VCXO_DAC_REF_SEL AXI_SDR_CTRL_S00_AXI_SLV_REG55_OFFSET
#define SET_CLKIN_10MHZ_EN AXI_SDR_CTRL_S00_AXI_SLV_REG56_OFFSET
#define GET_VCXO_DAC_STATUS AXI_SDR_CTRL_S00_AXI_SLV_REG57_OFFSET
/* Registers 58-59 are unused on E200/E206. EEPROM is handled by Linux. */

#define VCXO_DAC_MODE_EXTERNAL_REF 0u
#define VCXO_DAC_MODE_MANUAL       1u
#define VCXO_DAC_REF_PPS           0u
#define VCXO_DAC_REF_10MHZ         1u
#define VCXO_DAC_SOURCE_PPS        0u
#define VCXO_DAC_SOURCE_10MHZ      1u
#define VCXO_DAC_SOURCE_MANUAL     2u
#define VCXO_DAC_STATUS_LOCKED      (1u << 0)
#define VCXO_DAC_STATUS_REF_VALID   (1u << 1)
#define VCXO_DAC_STATUS_REF_10MHZ   (1u << 2)
#define VCXO_DAC_STATUS_REF_PPS     (1u << 3)
#define VCXO_DAC_STATUS_SOURCE_SHIFT 4u
#define VCXO_DAC_STATUS_SOURCE_MASK  (0x3u << VCXO_DAC_STATUS_SOURCE_SHIFT)
#define VCXO_DAC_STATUS_VALUE_SHIFT 16u
#define VCXO_DAC_STATUS_VALUE_MASK  (0xFFFFu << VCXO_DAC_STATUS_VALUE_SHIFT)
#define SET_DMA_MODE AXI_SDR_CTRL_S00_AXI_SLV_REG60_OFFSET
#define SET_DMA_RESET AXI_SDR_CTRL_S00_AXI_SLV_REG61_OFFSET
#define SET_DMA_RX_BYTES_LEN AXI_SDR_CTRL_S00_AXI_SLV_REG62_OFFSET
#define SET_DMA_RX_START AXI_SDR_CTRL_S00_AXI_SLV_REG63_OFFSET
#define SET_REPLAY_LEN AXI_SDR_CTRL_S00_AXI_SLV_REG64_OFFSET
#define SET_REPLAY_START AXI_SDR_CTRL_S00_AXI_SLV_REG65_OFFSET
#define SET_REPLAY_STOP AXI_SDR_CTRL_S00_AXI_SLV_REG66_OFFSET
#define GET_TRANSFERED_LEN_RPLY AXI_SDR_CTRL_S00_AXI_SLV_REG67_OFFSET
#define SET_CAPTURE_LEN AXI_SDR_CTRL_S00_AXI_SLV_REG68_OFFSET
#define SET_DMA_BLOCK_SIZE AXI_SDR_CTRL_S00_AXI_SLV_REG69_OFFSET
#define SET_CAPTURE_START AXI_SDR_CTRL_S00_AXI_SLV_REG70_OFFSET
#define GET_DMA_IS_READY AXI_SDR_CTRL_S00_AXI_SLV_REG71_OFFSET
#define GET_TRANSFERED_LEN_SAMP AXI_SDR_CTRL_S00_AXI_SLV_REG72_OFFSET
/* Write-only pulse: discard samples retained by the RX DDR deepfifo. */
#define SET_RX_DEEPFIFO_CLEAR AXI_SDR_CTRL_S00_AXI_SLV_REG73_OFFSET

#define SET_SAMP_RATE_CHOISE SET_HB_CHAIN_SEL
#define SET_TEST_LOOPBACK_OR_NORMAL SET_DMA_MODE
#define SET_TEST_BYTES_LEN SET_DMA_RX_BYTES_LEN
#define SET_TEST_RX_START SET_DMA_RX_START

#define STREAM_MODE 0x1
#define PACKET_MODE 0x2
#define SYNC_MODE 0x3

#define TX_SOURCE_IQ 0x1
#define TX_SOURCE_DDS 0x2
#define TX_SOURCE_NOISE 0x3

#define LMX2594_FPD_MHZ 200u
#define LMX2594_DEN 1000u

typedef struct axi_sdr_ctrl
{
    uint32_t mem_start;
    int32_t fd_axi;
    uint32_t mem_len;
    volatile uint32_t *map_base;
} axi_sdr_ctrl;

int axi_sdr_ctrl_init(axi_sdr_ctrl *device, uint32_t base_addr, uint32_t reg_len);
void axi_sdr_ctrl_exit(axi_sdr_ctrl *device);
uint32_t axi_sdr_ctrl_peek(axi_sdr_ctrl *device, uint32_t reg);
int32_t axi_sdr_ctrl_poke(axi_sdr_ctrl *device, uint32_t reg, uint32_t val);

uint64_t axi_sdr_ctrl_get_vita_time(axi_sdr_ctrl *device);
uint64_t axi_sdr_ctrl_get_vita_time_last_pps(axi_sdr_ctrl *device);
uint64_t axi_sdr_ctrl_get_dna(axi_sdr_ctrl *device);

int axi_sdr_ctrl_set_vita_timestamp(axi_sdr_ctrl *device, uint64_t val);
int axi_sdr_ctrl_set_time_mode(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_time_sync(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_tx_timestamp(axi_sdr_ctrl *device, uint64_t val);
int axi_sdr_ctrl_set_rx_sample_bytes(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_packet_capture_start(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_sync_rx_timestamps(axi_sdr_ctrl *device, uint64_t val);
int axi_sdr_ctrl_set_rx_mode(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_rx_mode_exit(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_clear_rx_deepfifo(axi_sdr_ctrl *device);
int axi_sdr_ctrl_set_rx_stream_start(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_channel_enable(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_dma_s2mm_pkt_per_burst(axi_sdr_ctrl *device, uint32_t val);

int axi_sdr_ctrl_reset_pl(axi_sdr_ctrl *device);

int axi_sdr_ctrl_set_tx_samples_per_packet(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_tx_source_sel(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_tx_ignore_timestamps(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_tx_noise_cfg(axi_sdr_ctrl *device, uint32_t idx_start, uint32_t idx_stop);
int axi_sdr_ctrl_set_tx_dds_ctrl_word(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_swap_iq(axi_sdr_ctrl *device, uint8_t rx_swap, uint8_t tx_swap);
int axi_sdr_ctrl_set_max_sample_bytes_per_packet(axi_sdr_ctrl *device, uint32_t packet_bytes);
int axi_sdr_ctrl_set_fc_window(axi_sdr_ctrl *device, uint32_t window);
int axi_sdr_ctrl_set_sync_config(axi_sdr_ctrl *device, uint8_t sync_in, uint8_t pps_select);
int axi_sdr_ctrl_set_sample_rate_hb_enable(axi_sdr_ctrl *device, uint32_t hb_enable);
int axi_sdr_ctrl_set_hb_chain_sel(axi_sdr_ctrl *device, uint32_t hb_chain_sel);
int axi_sdr_ctrl_set_rffront_lna(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_rffront_pa(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_rffront_rband(axi_sdr_ctrl *device, uint32_t rband);
int axi_sdr_ctrl_set_rffront_tband(axi_sdr_ctrl *device, uint32_t tband);
int axi_sdr_ctrl_set_rffront_rdsa_att(axi_sdr_ctrl *device, uint32_t das_att);
int axi_sdr_ctrl_set_mac_address(axi_sdr_ctrl *device, uint64_t mac);
int axi_sdr_ctrl_set_ip_address(axi_sdr_ctrl *device, uint32_t ip);
int axi_sdr_ctrl_set_dma_mode(axi_sdr_ctrl *device, uint32_t dma_mode);
int axi_sdr_ctrl_set_lmx2594_dynamic_en(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_lmx2594_dynamic_num(axi_sdr_ctrl *device, uint32_t num);
int axi_sdr_ctrl_set_lmx2594_dynamic_n(axi_sdr_ctrl *device, uint32_t n);
int axi_sdr_ctrl_set_lmx2594_port_a_en(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_lmx2594_port_b_en(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_lmx2594_vco_ena(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_lmx2594_vco_enb(axi_sdr_ctrl *device, uint32_t en);
int axi_sdr_ctrl_set_vcxo_dac_mode(axi_sdr_ctrl *device, uint32_t mode);
int axi_sdr_ctrl_set_vcxo_dac_user_value(axi_sdr_ctrl *device, uint32_t val);
int axi_sdr_ctrl_set_vcxo_dac_ref_sel(axi_sdr_ctrl *device, uint32_t ref_sel);
int axi_sdr_ctrl_set_clkin_10mhz_en(axi_sdr_ctrl *device, uint32_t en);
uint32_t axi_sdr_ctrl_get_vcxo_dac_status(axi_sdr_ctrl *device);
int axi_sdr_ctrl_eeprom_write(axi_sdr_ctrl *device,
                              uint16_t addr,
                              uint8_t w_num,
                              const uint8_t *w_data);
int axi_sdr_ctrl_eeprom_read(axi_sdr_ctrl *device,
                             uint16_t addr,
                             uint8_t r_num,
                             uint8_t *r_data);
int axi_sdr_ctrl_set_dma_rx_bytes_len(axi_sdr_ctrl *device, uint32_t bytes_len);
int axi_sdr_ctrl_set_dma_rx_start(axi_sdr_ctrl *device);
int axi_sdr_ctrl_set_replay_start(axi_sdr_ctrl *device, uint32_t len);
int axi_sdr_ctrl_set_replay_stop(axi_sdr_ctrl *device);
uint32_t axi_sdr_ctrl_get_transfered_len_rply(axi_sdr_ctrl *device);
int axi_sdr_ctrl_set_capture_start(axi_sdr_ctrl *device, uint32_t len, uint32_t size);
uint32_t axi_sdr_ctrl_get_dma_is_ready(axi_sdr_ctrl *device);
uint32_t axi_sdr_ctrl_get_transfered_len_samp(axi_sdr_ctrl *device);
int axi_sdr_ctrl_configure_lmx2594_lo(axi_sdr_ctrl *device,
                                      uint32_t target_lo_mhz,
                                      uint32_t port_a_en,
                                      uint32_t port_b_en,
                                      uint32_t dynamic_en);

#endif
