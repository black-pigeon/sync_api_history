/***************************************************************************//**
 *   @file   gc080x_hal.h
 *   @brief  Source file for GC080x Driver.
********************************************************************************
 * Copyright 2025-2026(c) GeoChip, Inc.
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *  - Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  - Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *  - Neither the name of GeoChip, Inc. nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *  - The use of this software may or may not infringe the patent rights
 *    of one or more patent holders.  This license does not release you
 *    from the requirement that you obtain separate licenses from these
 *    patent holders to use this software.
 *  - Use of the software either in source or binary form, must be run
 *    on or directly connected to an GeoChip Inc. component.
 *
 * THIS SOFTWARE IS PROVIDED BY GEOCHIP "AS IS" AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, NON-INFRINGEMENT,
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL GEOCHIP BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, INTELLECTUAL PROPERTY RIGHTS, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*******************************************************************************/

#ifndef GC080X_HAL_H_
#define GC080X_HAL_H_
#include "./gc080x_util.h"      

#ifdef __cplusplus
extern "C" {
#endif
void    gc080x_adc_init           (gc080x_handle_t dev_handle , ena_e  chn_ena[2]);
void    gc080x_adc_clk_div_reg_set(gc080x_handle_t dev_handle , uint16_t div_num);
void    gc080x_adc_clk_div_lut_set(gc080x_handle_t dev_handle , uint8_t bw_index,  uint16_t div_num);
uint8_t gc080x_adc_clk_div_lut_get(gc080x_handle_t dev_handle , uint8_t bw_index);
void    gc080x_adc_data_get       (gc080x_handle_t dev_handle , trx_chn_e chn, uint8_t pos_sel, uint16_t num, int16_t * adc_i, int16_t * adc_q);

#ifdef __cplusplus
}
#endif

typedef enum AUXADC_SEL_E{
    AUXADC1 = 0,
    AUXADC2
}auxadc_sel_e;

typedef enum AUXADC_MODE_E{
    AUXADC_MODE_DC        ,
    AUXADC_MODE_DC_SWAP   ,
    AUXADC_MODE_AC        ,
    AUXADC_MODE_AC_SWAP
}auxadc_mode_e;

#ifdef __cplusplus
extern "C" {
#endif

int8_t   gc080x_auxadc_init            (gc080x_handle_t dev_handle);
int8_t   gc080x_auxadc_rst             (gc080x_handle_t dev_handle, auxadc_sel_e index);
void     gc080x_auxadc_input_div2_ena  (gc080x_handle_t dev_handle, auxadc_sel_e index, ena_e ena);
void     gc080x_auxadc_mode_set        (gc080x_handle_t dev_handle, auxadc_sel_e index, auxadc_mode_e mode);
int8_t   gc080x_auxadc_ac_read         (gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t read_cnt , int32_t *value);
int8_t   gc080x_auxadc_dc_read         (gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t read_cnt , int32_t *value);
int16_t  gc080x_auxadc_val_get         (gc080x_handle_t dev_handle, auxadc_sel_e index);
void     gc080x_auxadc_mode_clr        (gc080x_handle_t dev_handle, auxadc_sel_e index);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t  gc080x_cm_init                  (gc080x_handle_t dev_handle);
void    gc080x_cm_adj                   (gc080x_handle_t dev_handle);
void    gc080x_cm_ibg_set               (gc080x_handle_t dev_handle, uint8_t rcal_reg);
void    gc080x_cm_iptat_set             (gc080x_handle_t dev_handle, uint8_t rcal_reg);
void    gc080x_cm_cal_set               (gc080x_handle_t dev_handle, uint8_t rcal_reg);
void    gc080x_cm_cal_ena               (gc080x_handle_t dev_handle, ena_e   ena);
void    gc080x_cm_vio_rsel_set          (gc080x_handle_t dev_handle, uint8_t rsel );
void    gc080x_cm_vio_bypass_set        (gc080x_handle_t dev_handle, ena_e bypass_en );
void    gc080x_cm_fc_ena                (gc080x_handle_t dev_handle, ena_e   ena);
uint8_t gc080x_cm_comp_get              (gc080x_handle_t dev_handle);
void    gc080x_cm_vio_ldo_ld_en         (gc080x_handle_t dev_handle, ena_e ena );
void    gc080x_cm_mdig_ld_en            (gc080x_handle_t dev_handle, ena_e ena );

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
void     gc080x_dac_init           (gc080x_handle_t dev_handle);
void     gc080x_dac_clk_div_reg_set(gc080x_handle_t dev_handle, uint16_t div_num);
void     gc080x_dac_clk_div_lut_set(gc080x_handle_t dev_handle, uint8_t bw_index,  uint16_t div_num);
uint16_t gc080x_dac_clk_div_reg_get(gc080x_handle_t dev_handle );
void     gc080x_dac_cal_en_set     (gc080x_handle_t dev_handle, trx_chn_e chn , iq_sel_e iq_sel, ena_e ena);
uint8_t  gc080x_dac_cal_done_get   (gc080x_handle_t dev_handle, trx_chn_e chn , iq_sel_e iq_sel);

int8_t   gc080x_dac_cal            (gc080x_handle_t dev_handle, trx_chn_e chn );
void     gc080x_dac_dc_force_en    (gc080x_handle_t dev_handle, trx_chn_e chn, iq_sel_e iq_sel, ena_e en , int16_t val);

uint8_t  gc080x_dac_clk_div_lut_get(gc080x_handle_t dev_handle, uint8_t bw_index);

void     gc080x_dac_ena            (gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena);
void     gc080x_dac_manual_ena     (gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

typedef struct DFLT_RPT_T{
    uint8_t osr          ;
    uint8_t fir_ena      ;
    uint8_t fir_coeff_sel;
    uint8_t fir_tap_num  ;
    int16_t fir_coeff[64];
    uint8_t hbf_ena[5]   ;
    uint8_t hbf_ena_sel  ;
    int8_t  filter_gain  ;
}dflt_rpt_t;

#ifdef __cplusplus
extern "C" {
#endif

uint8_t fn_cal_hbf_num (uint8_t osr, ena_e fir_en);

void   gc080x_dflt_init              (gc080x_handle_t dev_handle, ena_e chn_en[2] ,uint8_t   rx_osr, uint8_t tx_osr);
void   gc080x_dflt_fir_ena_set       (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir ,uint8_t ena);
int8_t gc080x_dflt_fir_tap_num_set   (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir,uint8_t tap_num);
void   gc080x_dflt_fir_coeff_sel_set (gc080x_handle_t dev_handle, uint8_t   manual_on);
int8_t gc080x_dflt_fir_coeff_reg_set (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir, const int16_t * tap_val, uint8_t tap_num);
int8_t gc080x_dflt_fir_coeff_lut_set (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir, uint8_t bw_index, const int16_t * tap_val, uint8_t tap_num);
int8_t gc080x_dflt_rx_hbf_ena_set    (gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t num_hbf_enable);
int8_t gc080x_dflt_tx_hbf_ena_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t num_hbf_enable);
int8_t gc080x_dflt_tx_hbf_ena_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t bw_index , uint8_t num_hbf_enable);
int8_t gc080x_dflt_tx_hbf_ena_sel_set(gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t manual_on);
int8_t gc080x_dflt_fir_cfg(
    void              * dev_handle   ,
    trx_chn_e           chn          ,
    trx_sel_e           dir          ,
    uint8_t             bw_index     ,
    uint8_t             manual_on    ,
    uint8_t             update_lut   ,
    uint8_t             fir_tap_n    ,
    int16_t           * fir_tap_coeff
);

ena_e   gc080x_dflt_fir_ena_get       (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir);
uint8_t gc080x_dflt_fir_tap_num_get   (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir);
uint8_t gc080x_dflt_fir_coeff_sel_get (gc080x_handle_t dev_handle);
void    gc080x_dflt_fir_coeff_lut_get (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir, uint8_t bw_index, int16_t * tap_val, uint8_t tap_num);
uint8_t gc080x_dflt_rx_hbf_ena_get    (gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t ena[5] );
uint8_t gc080x_dflt_tx_hbf_ena_sel_get(gc080x_handle_t dev_handle, trx_chn_e chn   );
uint8_t gc080x_dflt_tx_hbf_ena_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t ena[5] );
uint8_t gc080x_dflt_tx_hbf_ena_lut_get(gc080x_handle_t dev_handle, trx_chn_e chn   , uint8_t bw_index, uint8_t ena[5]);

void    gc080x_dflt_rpt_get           (gc080x_handle_t dev_handle, trx_chn_e chn   , trx_sel_e dir , uint8_t bw_index ,dflt_rpt_t * rpt);
void    gc080x_dflt_ovf_clr           (void     * dev_handle ,trx_chn_e chn);

void    gc080x_dflt_tx_hbf_reset      (gc080x_handle_t dev_handle, trx_chn_e chn);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_dft_cfg           (   gc080x_handle_t dev_handle ,  trx_chn_e  chn        , dft_cfg_t * cfg);
void get_freq_div64_cos_sin   (   int32_t         freq_div_64,  uint32_t  *cos_val    , uint32_t  * sin_val);
void gc080x_dft_iq_mag_get    (   gc080x_handle_t dev_handle ,  trx_chn_e  chn        , dft_num_e dft_num, dft_coh_e coh_num,int8_t freq_div_64, int32_t *dbfs_f16b);
void gc080x_dft_iq_err_get    (   gc080x_handle_t dev_handle ,  trx_chn_e  chn        , dft_num_e dft_num, dft_coh_e coh_num,int8_t freq_div_64,int32_t *mag_ratio, int32_t *phg_error);
void gc080x_dft_iq_info_get   (   gc080x_handle_t dev_handle ,  trx_chn_e  chn        , dft_num_e dft_num, dft_coh_e coh_num,int8_t freq_div_64, int32_t *dbfs_f16b , int32_t *mag_ratio, int32_t *phg_error);

int8_t gc080x_dft_get         (   gc080x_handle_t dev_handle ,  trx_chn_e  chn        , dft_rpt_t * rpt);
int8_t gc080x_dft_rpt_to_dbfs (   dft_num_e       dft_len    ,  dft_coh_e  coh_num    , dft_rpt_t * dft_val, int32_t *dbfs_f16b);
int8_t gc080x_dft_rpt_to_iqerr(   dft_rpt_t     * dft_val    ,  int32_t   *mag_ratio  , int32_t   * ph_deg);

#ifdef __cplusplus
}
#endif

typedef enum PAD_E {
    TX_FRAME,
    RX_FRAME,
    P0_D0 ,
    P0_D1 ,
    P0_D2 ,
    P0_D3,
    P0_D4 ,
    P0_D5 ,
    P0_D6 ,
    P0_D7 ,
    P0_D8 ,
    P0_D9 ,
    P0_D10,
    P0_D11,
    P1_D0 ,
    P1_D1 ,
    P1_D2 ,
    P1_D3 ,
    P1_D4 ,
    P1_D5 ,
    P1_D6 ,
    P1_D7 ,
    P1_D8 ,
    P1_D9 ,
    P1_D10,
    P1_D11
} pad_e;

int8_t gc080x_dif_init(
    gc080x_handle_t dev_handle  ,
    dig_if_e        dif  ,
    chip_mode_e     mode
);

#ifdef __cplusplus
extern "C" {
#endif
int8_t gc080x_dif_clock_set           (gc080x_handle_t dev_handle, int8_t rx_osr, dig_if_e dif);
int8_t gc080x_dif_dataclk_delay_set   (gc080x_handle_t dev_handle, uint8_t delay);
int8_t gc080x_dif_fbclk_delay_set     (gc080x_handle_t dev_handle, uint8_t delay);
int8_t gc080x_dif_pad_delay_set       (gc080x_handle_t dev_handle, pad_e pad, uint8_t delay);
int8_t gc080x_dif_rst                 (gc080x_handle_t dev_handle);

uint8_t get_2r2t_from_dif_cfg     (dig_if_e dig_if);
uint8_t get_full_dplx_from_dif_cfg(dig_if_e dig_if);
uint8_t get_ddr_from_dif_cfg      (dig_if_e dig_if);
uint8_t get_dp_from_dif_cfg       (dig_if_e dig_if);
uint8_t get_lvds_from_dif_cfg     (dig_if_e dig_if);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

typedef struct CHIP_ALL_INFO_T  {
    uint8_t   id             ;
    uint8_t   year           ;
    uint8_t   week           ;
    uint8_t   lotId[4]       ;
    uint8_t   waferId        ;
    uint8_t   dieX           ;
    uint8_t   dieY           ;
    uint16_t  temperature1t1r;
    uint16_t  temperature2t2r;
    uint8_t   reserved1;
    uint8_t   reserved2;
    uint8_t   temper_coe;
} efuse_info_t;

typedef enum XTAL_EN_INDEX {
    XTAL_EN_INDEX_M30_EN = 0,
    XTAL_EN_INDEX_M38_EN,
    XTAL_EN_INDEX_M40_EN,
}xtal_en_index_e ;

typedef enum EFUSE_INFO_SECTION_OPT {
    EFUSE_INFO_SECTION_OPT_CHIP_ID = 0,
    EFUSE_INFO_SECTION_OPT_YEAR,
    EFUSE_INFO_SECTION_OPT_WEEK,
    EFUSE_INFO_SECTION_OPT_LOT1_ID,
    EFUSE_INFO_SECTION_OPT_LOT2_ID,
    EFUSE_INFO_SECTION_OPT_LOT3_ID,
    EFUSE_INFO_SECTION_OPT_LOT4_ID,
    EFUSE_INFO_SECTION_OPT_WAFER_ID,
    EFUSE_INFO_SECTION_OPT_DIE_X,
    EFUSE_INFO_SECTION_OPT_DIE_Y,
    EFUSE_INFO_SECTION_OPT_1T1R_TEMP_H,
    EFUSE_INFO_SECTION_OPT_1T1R_TEMP_L,
    EFUSE_INFO_SECTION_OPT_2T2R_TEMP_H,
    EFUSE_INFO_SECTION_OPT_2T2R_TEMP_L,
    EFUSE_INFO_SECTION_OPT_AUXADC_H,
    EFUSE_INFO_SECTION_OPT_AUXADC_L,

    EFUSE_INFO_SECTION_OPT_END,
}efuse_info_section_opt_e;

#define FREQ_30M         (30000000ULL)
#define FREQ_200M        (200000000ULL)
#define FREQ_3G_800M    (3800000000ULL)
#define FREQ_5G            (5000000000ULL)
#define FREQ_6G            (6000000000ULL)
#define FREQ_6_125G        (6125000000ULL)

#define BANDWIDTH_12K    (12000)
#define BANDWIDTH_60M    (60000000)
#define BANDWIDTH_100M    (100000000)

#ifdef __cplusplus
extern "C" {
#endif
void    gc080x_efuse_all_info_get         (gc080x_handle_t dev_handle, efuse_info_t * efuse_info);
void    gc080x_efuse_chip_temper_coef_read(gc080x_handle_t dev_handle, uint8_t *data);

#ifdef GC080X_CODE_LEVEL_FULL
void gc080x_efuse_chip_all_info_write(gc080x_handle_t dev_handle, efuse_info_t efuse_info);
#endif // GC080X_CODE_LEVEL_FULL

#ifdef __cplusplus
}
#endif

typedef enum ENSM_MANUAL_STATE_E {
    MANUAL_IDLE = 0,
    MANUAL_RX   = 1,
    MANUAL_TX   = 2,
    MANUAL_FDD ,
} ensm_manual_state_e;

#ifdef __cplusplus
extern "C" {
#endif
int8_t      gc080x_ensm_init                 (gc080x_handle_t dev_handle, chip_mode_e      mode          );
void        gc080x_ensm_ctrl_mode_set        (gc080x_handle_t dev_handle, ensm_ctrl_mode_e ensm_ctrl_mode);
int8_t      gc080x_ensm_chn_ena              (gc080x_handle_t dev_handle, trx_sel_e        trx_sel       , trx_chn_e        chn            , ena_e ena);
int8_t      gc080x_ensm_trx_clk_ena          (gc080x_handle_t dev_handle, trx_sel_e        trx_sel       , ena_e            ena);
int8_t      gc080x_ensm_man_ena              (gc080x_handle_t dev_handle, ena_e            man_ena       , ensm_manual_state_e state);
int8_t      gc080x_ensm_state_interval_set   (gc080x_handle_t dev_handle, ensm_sub_state_e sub_state     , uint8_t          interval);
int8_t      gc080x_ensm_s0s15_bypass         (gc080x_handle_t dev_handle, ensm_sub_state_e start_state   , ensm_sub_state_e end_state, ena_e bypass_ena);
int8_t      gc080x_ensm_flush_bypass         (gc080x_handle_t dev_handle, ena_e            bypass_ena    );

void        gc080x_ensm_bw_index_set         (gc080x_handle_t dev_handle, uint8_t          bw_index      );
uint8_t  gc080x_ensm_bw_index_get         (gc080x_handle_t dev_handle);
void        gc080x_ensm_filter_auto_reset    (gc080x_handle_t dev_handle, ena_e            ena           );
int8_t      gc080x_ensm_wait_para_act        (gc080x_handle_t dev_handle);

void        gc080x_ensm_wait2alert_spi_act   (gc080x_handle_t dev_handle);
void        gc080x_ensm_alert2fdd_spi_act    (gc080x_handle_t dev_handle);
void        gc080x_ensm_alert2tddrx_spi_act  (gc080x_handle_t dev_handle);
void        gc080x_ensm_alert2tddtx_spi_act  (gc080x_handle_t dev_handle);
void        gc080x_ensm_fdd2wait_spi_act     (gc080x_handle_t dev_handle);
void        gc080x_ensm_fdd2alert_spi_act    (gc080x_handle_t dev_handle);
void        gc080x_ensm_tddrx2wait_spi_act   (gc080x_handle_t dev_handle);
void        gc080x_ensm_tddrx2alert_spi_act  (gc080x_handle_t dev_handle);
void        gc080x_ensm_tddtx2wait_spi_act   (gc080x_handle_t dev_handle);
void        gc080x_ensm_tddtx2alert_spi_act  (gc080x_handle_t dev_handle);
int8_t      gc080x_ensm_state_spi_set        (gc080x_handle_t dev_handle , ensm_state_e target_state);

int8_t      gc080x_ensm_tddrx2alert_pin_act       (gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode);
int8_t      gc080x_ensm_tddtx2alert_pin_act       (gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode);
int8_t      gc080x_ensm_fdd2alert_pin_act         (gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode);
int8_t      gc080x_ensm_alert2fdd_pin_act         (gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode);
int8_t      gc080x_ensm_alert2tddrx_pin_act       (gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode);
int8_t      gc080x_ensm_alert2tddtx_pin_act       (gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode);
void        gc080x_ensm_wait2alert_pulse_pin_act  (gc080x_handle_t dev_handle);

void        gc080x_ensm_tdd_mode_set              (gc080x_handle_t dev_handle, ena_e tdd_mode);
int8_t      gc080x_ensm_state_pin_set             (gc080x_handle_t dev_handle, ensm_ctrl_mode_e mode ,ensm_state_e target_state);

ensm_state_e gc080x_ensm_state_get                (gc080x_handle_t dev_handle);
uint8_t      gc080x_ensm_sub_state_get            (gc080x_handle_t dev_handle);

#ifdef __cplusplus
}
#endif

#if LDO_GC080X_CODE_LEVEL == 1

typedef enum LDO_ENABLE_MODULE_E {
    SYSPLL_LDO_Erramp,
    SYSPLL_PCM_LDO_Pass_Mos,
    SYSPLL_VCO_LDO_Pass_MOS,
    XO_DOUB_SXRXPCM_SXTXPCM_LDO_ErrAmp,
    XO_LDO_Pass_MOS,
    DOUB_LDO_Pass_MOS,
    SXRX_PCM_LDO_Pass_MOS,
    SXTX_PCM_LDO_Pass_MOS,
    SXTX_SXRX_MBIAS_LDO_ErrAmp_Pass_MOS,
    RX_LO_LDO_ErrAmp,
    RX_FE_LDO_ErrAmp,
    RX_ADC_LDO_ErrAmp,
    RX1_ADC_LDO_PASS_MOS,
    RX1_LO_LDO_PASS_MOS,
    RX1_FE_LDO_Pass_MOS,
    RX2_ADC_LDO_PASS_MOS,
    RX2_LO_LDO_PASS_MOS,
    RX2_FE_LDO_Pass_MOS,
    TX_LO_LDO_ErrAmp,
    TX_PA_LDO_ErrAmp,
    TX_DAC_LDO_ErrAmp,
    TX_ABB_LDO_ErrAmp,
    TX1_PA_LDO_PASS_MOS,
    TX1_IQM_LDO_PASS_MOS,
    TX1_DAC_LDO_Pass_MOS,
    TX1_ABB_LDO_PASS_MOS,
    TX2_PA_LDO_PASS_MOS,
    TX2_IQM_LDO_PASS_MOS,
    TX2_DAC_LDO_Pass_MOS,
    TX2_ABB_LDO_PASS_MOS
} ldo_enable_module_e;

typedef enum LDO_BYPASS_MODULE_E {
    SYSPLL_VCO_LDO,
    SYSPLL_PCM_LDO,
    SXTX_SXRX_MBIAS_LDO,
    XO_LDO,
    DOUB_LDO,
    SXTX_PCM_LDO,
    SXRX_PCM_LDO,
    RX1_LO_LDO,
    RX1_FE_LDO,
    RX1_ADC_LDO,
    RX2_LO_LDO,
    RX2_FE_LDO,
    RX2_ADC_LDO,
    TX1_PA_LDO,
    TX1_IQM_LDO,
    TX1_DAC_LDO,
    TX1_ABB_LDO,
    TX2_PA_LDO,
    TX2_IQM_LDO,
    TX2_DAC_LDO,
    TX2_ABB_LDO
} ldo_bypass_module_e;

typedef enum LDO_VOLTAGE_MODULE_E {
    TXLO_MODULE,
    TXFE_MODULE,
    TXDAC_MODULE,
    TXABB_MODULE,
    SYSPLL_MODULE,
    RXLO_MODULE,
    XO_DOUB_SXRXPCM_SXTXPCM_MODULE,
    SXTX_SXRX_MBIAS_MODULE,
    RXFE_MODULE,
    RXADC_MODULE
} ldo_voltage_module_e;

#ifdef __cplusplus
extern "C" {
#endif

void    gc080x_ldo_ena          (gc080x_handle_t dev_handle, ldo_enable_module_e  module, ena_e   on        );
void    gc080x_ldo_bypass_set   (gc080x_handle_t dev_handle, ldo_bypass_module_e  module, ena_e   bypass_ena);
void    gc080x_ldo_voltage_set  (gc080x_handle_t dev_handle, ldo_voltage_module_e module, uint8_t selection );
uint8_t gc080x_ldo_voltage_get  (gc080x_handle_t dev_handle, ldo_voltage_module_e module);

#ifdef __cplusplus
}
#endif

#endif

#ifdef __cplusplus
extern "C" {
#endif

void    gc080x_ldo_init         (gc080x_handle_t dev_handle , chip_mode_e chip_mode);
void    gc080x_ldo_man_ena_set  (gc080x_handle_t dev_handle , ena_e            on                       );
void    gc080x_ldo_adc_ena      (gc080x_handle_t dev_handle , trx_chn_e        chan  , ena_e     on     );
void    gc080x_ldo_out_set      (gc080x_handle_t dev_handle , ldo_cal_module_e module, uint8_t   reg_val);
void    gc080x_ldo_out_get      (gc080x_handle_t dev_handle , ldo_cal_module_e module, uint8_t * reg_val);
void    gc080x_ldo_cal_set      (gc080x_handle_t dev_handle , rpt_ldo_cal_t * rpt);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_lpbk_rf_open    (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, ena_e lg_ena);
void gc080x_lpbk_rf_close   (gc080x_handle_t dev_handle);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

int8_t gc080x_lut_word_get (gc080x_handle_t dev_handle,lut_index_e lut, uint16_t lut_addr, uint8_t vals[4]);
int8_t gc080x_lut_word_set (gc080x_handle_t dev_handle,lut_index_e lut, uint16_t lut_addr, uint8_t vals[4]);
int8_t gc080x_lut_byte_set (gc080x_handle_t dev_handle,lut_index_e lut, uint16_t lut_addr, uint8_t offset,uint8_t val);
int8_t gc080x_lut_byte_get (gc080x_handle_t dev_handle,lut_index_e lut, uint16_t lut_addr, uint8_t offset,uint8_t * pval);

typedef struct CFG_MAINLUT_T
{
    chip_mode_e       chip_mode     ;
    lo_hybrid_mode_e  lo_hybrid_mode;
    ena_e             sx_fc_on      ;
    ena_e             sx_sw_fcal    ;
    tx_port_e         tx_port  [2]  ;
}cfg_mainlut_t;

extern const uint16_t g_ensm_addr_list         [40];
extern const uint16_t g_lut_rx1_bw_addr_list   [13];
extern const uint16_t g_lut_rx2_bw_addr_list   [13];
extern const uint16_t g_lut_rx1_band_addr_list [ 2];
extern const uint16_t g_lut_rx2_band_addr_list [ 2];
extern const uint16_t g_lut_tx1_bw_addr_list   [15];
extern const uint16_t g_lut_tx2_bw_addr_list   [15];
extern const uint16_t g_lut_tx1_band_addr_list [24];
extern const uint16_t g_lut_tx2_band_addr_list [24];
extern const uint16_t g_lut_tx1_pa_addr_list   [10];
extern const uint16_t g_lut_tx2_pa_addr_list   [10];
extern const uint16_t g_lut_tx1_bb_addr_list   [ 4];
extern const uint16_t g_lut_tx2_bb_addr_list   [ 4];
extern const uint16_t g_lut_tx1_dc_addr_list   [ 4];
extern const uint16_t g_lut_tx2_dc_addr_list   [ 4];
extern const uint16_t g_lut_trx_band_addr_list [54];
extern const uint16_t g_lut_trxbw_tx_addr_list [35];
extern const uint16_t g_lut_trxbw_rx_addr_list [27];
extern const uint16_t g_lut_tx_pa_addr_list    [20];
extern const uint16_t g_lut_tx_bb_addr_list    [16];
extern const uint16_t g_lut_sx_tx_cfg_addr_list[10];
extern const uint16_t g_lut_sx_rx_cfg_addr_list[10];

#ifdef __cplusplus
extern "C" {
#endif
int8_t gc080x_lut_mainlut_reg_get        (gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t      state_index, uint8_t *da_val);
int8_t gc080x_lut_mainlut_reg_set        (gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t      state_index, uint8_t  da_val);
int8_t gc080x_lut_trx_band_reg_get       (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel     , uint8_t *da_val);
int8_t gc080x_lut_trx_band_reg_set       (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel     , uint8_t  da_val);
int8_t gc080x_lut_trx_bw_reg_get         (gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t   bw_index   , uint8_t *da_val);
int8_t gc080x_lut_trx_bw_reg_set         (gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t   bw_index   , uint8_t  da_val);
int8_t gc080x_lut_tx_pa_reg_get          (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel     , uint8_t  pa_index  , uint8_t *da_val);
int8_t gc080x_lut_tx_pa_reg_set          (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel     , uint8_t  pa_index  , uint8_t  da_val);
int8_t gc080x_lut_tx_bb_reg_get          (gc080x_handle_t dev_handle, uint16_t da_addr, bw_type_e    bw_sel     , uint8_t  bb_index  , uint8_t *da_val);
int8_t gc080x_lut_tx_bb_reg_set          (gc080x_handle_t dev_handle, uint16_t da_addr, bw_type_e    bw_sel     , uint8_t  bb_index  , uint8_t  da_val);
int8_t gc080x_lut_tx_da_lut_check        (gc080x_handle_t dev_handle, trx_chn_e    chn, band_type_e  bd_sel, uint8_t bw_index, uint8_t pa_index, uint8_t bb_index, uint8_t state_index);
int8_t gc080x_lut_ldo_da_lut_check       (gc080x_handle_t dev_handle, uint8_t state_index);
int8_t gc080x_lut_txdac_da_lut_check     (gc080x_handle_t dev_handle, uint8_t state_index);
int8_t gc080x_lut_rx_da_lut_check        (gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e  bd_sel, uint8_t bw_index,  uint8_t state_index);
int8_t gc080x_lut_quick_load             (gc080x_handle_t dev_handle, int lut_idx);
void   gc080x_lut_mainlut_quick_set      (gc080x_handle_t dev_handle, cfg_mainlut_t * cfg);
void   gc080x_lut_mainlut_file_dump      (gc080x_handle_t dev_handle, FILE * fp );
void   gc080x_lut_mainlut_print          (gc080x_handle_t dev_handle );
void   gc080x_lut_rx_bw_file_dump        (gc080x_handle_t dev_handle ,FILE * fp ,trx_chn_e chn , uint8_t bw_index);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
int8_t gc080x_pad_init(gc080x_handle_t dev_handle, dig_if_e dig_if);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

typedef enum enum_rssi_triger_mode
{
    FAST_AGC_TO_LOCK = 0,
    AGC_ENA             ,
    TO_RX               ,
    GAIN_CHANGE         ,
    SPI_MANUAL          ,
    AGC_ENA_AND_GAIN_CHG
}rssi_triger_mode_e;

typedef struct tag_rssi_1seg_cfg{
    rssi_triger_mode_e  triger_mode   ;
    uint8_t             delay_time    ;
    uint8_t             meas_duration ; 
}rssi_1seg_cfg_t;

typedef struct tag_rssi_4seg_cfg{
    rssi_triger_mode_e triger_mode          ;
    uint8_t            delay_time           ;
    uint8_t            wait_time            ;
    uint8_t            meas_duration    [4] ;
    uint8_t            meas_weight      [4] ;
}rssi_4seg_cfg_t;

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_rssi_1seg_cfg        (gc080x_handle_t dev_handle, trx_chn_e chn, rssi_1seg_cfg_t * cfg              );
void gc080x_rssi_4seg_cfg        (gc080x_handle_t dev_handle, trx_chn_e chn, rssi_4seg_cfg_t * cfg              );
void gc080x_rssi_ena             (gc080x_handle_t dev_handle, trx_chn_e chn, ena_e             ena              );
void gc080x_rssi_symbol_get      (gc080x_handle_t dev_handle, trx_chn_e chn, int16_t         * symbol_p125dB    );
void gc080x_rssi_preamble_get    (gc080x_handle_t dev_handle, trx_chn_e chn, int16_t         * preamble_p125dB  );
void gc080x_rssi_spi_get         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t meas_num , uint8_t us_delay, int16_t * rssi_p125dB      );
extern int8_t gc080x_rx_gctrl_rpt_act(gc080x_handle_t dev_handle, trx_chn_e chn);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>
typedef struct RX_TIA_OFST_CAL_RPT_T{
    uint8_t   i_val[6];
    uint8_t   q_val[6];
}rx_tia_ofst_cal_rpt_t;

typedef struct RX_BQ_OFST_CAL_RPT_T{
    uint8_t   i_val[13];
    uint8_t   q_val[13];
}rx_bq_ofst_cal_rpt_t;

#ifdef __cplusplus
extern "C" {
#endif
void   gc080x_rx_init               (gc080x_handle_t dev_handle, trx_chn_e chn                   );
void   gc080x_rx_manual_ena         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t     ena  );
void   gc080x_rx_band_reg_set       (gc080x_handle_t dev_handle, trx_chn_e chn);
void   gc080x_rx_band_lut_set       (gc080x_handle_t dev_handle, trx_chn_e chn ,band_type_e band_type);
void   gc080x_rx_band_lut_get       (gc080x_handle_t dev_handle, trx_chn_e chn ,band_type_e band_type ,uint8_t val[2]);
void   gc080x_rx_ifbuf_ena_reg_set  (gc080x_handle_t dev_handle, trx_chn_e chn ,ena_e       ena);
void   gc080x_rx_ifbuf_ena_lut_set  (gc080x_handle_t dev_handle, trx_chn_e chn ,ena_e       ena);
void   gc080x_rx_bbf_ctune_reg_set  (gc080x_handle_t dev_handle, trx_chn_e chn, uint16_t    regVal);
void   gc080x_rx_bbf_gain_reg_set   (gc080x_handle_t dev_handle, trx_chn_e chn, bbf_gain_e  gn );
void   gc080x_rx_fe_gain_port_set   (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e   port      , rxfe_gain_e Gn );
void   gc080x_rx_fe_port_fsm_set    (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e   port      , uint8_t     ena);
void   gc080x_rx_pdet_ena           (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t     auxadc_sel, uint8_t     ena);
void   gc080x_rx_tia_ofst_i_reg_set (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t     regVal);
void   gc080x_rx_tia_ofst_q_reg_set (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t     regVal);
void   gc080x_rx_bq_ofst_i_reg_set  (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t     regVal);
void   gc080x_rx_bq_ofst_q_reg_set  (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t     regVal);
void   gc080x_rx_bbf_ctune_reg_get  (gc080x_handle_t dev_handle, trx_chn_e chn, uint16_t   *regVal);
void   gc080x_rx_bbf_ctune_reg_set  (gc080x_handle_t dev_handle, trx_chn_e chn, uint16_t    regVal);

int8_t fn_caculate_rx_bandwidth_regs_val( uint32_t bw_hz ,uint8_t val[13]);
int8_t gc080x_rx_bw_reg_set         (gc080x_handle_t dev_handle, trx_chn_e chn, uint32_t    bw_hz);
int8_t gc080x_rx_bw_lut_set         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t  bw_index , uint32_t bw_hz, rpt_rx_bw_cal_t *rpt);

void gc080x_rx_tia_ofst_lut_set   (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port     , uint8_t lmt_Gn    ,uint8_t i_val   , uint8_t q_val);
void gc080x_rx_bq_ofst_lut_set    (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t   lmt_Gn   , uint8_t lpf_gn    ,uint8_t i_val   , uint8_t q_val);
void gc080x_rx_dc_cal_lut_set     (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port     , rpt_rx_dc_cal_t       *rpt);
void gc080x_rx_dc_cal_rpt_init    ( rpt_rx_dc_cal_t * rpt );
void gc080x_rx_bq_ofst_lut_get    (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t lmt_Gn, uint8_t lpf_gn, uint8_t *i_val, uint8_t *q_val);
void gc080x_rx_tia_ofst_lut_get   (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, uint8_t lmt_Gn, uint8_t *i_val, uint8_t *q_val);

void gc080x_rx_imb_set            (gc080x_handle_t dev_handle, trx_chn_e chn , rpt_rx_imb_cal_t * rpt);
void gc080x_rx_ip2_lut_set        (gc080x_handle_t dev_handle );

#ifdef __cplusplus
}
#endif

#define EN_CHECK_RX_DC_CONSISTENCY ( 0 )

#if EN_CHECK_RX_DC_CONSISTENCY==1
extern int flag_always_show_dc;
#define CHECK_RX_DC_CONSISTENCY() do\
    {\
        uint8_t flag_detect_error = 0;                                                     \
        if (flag_always_show_dc==1)                                                        \
        {                                                                                  \
            int16_t dc_one_i_0;                                                            \
            int16_t dc_one_q_0;                                                            \
            for(i=0;i<(1<<15);i++)                                                         \
            {                                                                              \
                ret = gc080x_rx_dc_get ( dev_handle, chn, tdd_sel , &dc_one_i, &dc_one_q);           \
                if(i>=1)                                                                   \
                {                                                                          \
                    if(abs(dc_one_i_0 - dc_one_i)>20 || abs(dc_one_q_0 - dc_one_q)>20)     \
                    {                                                                      \
                        flag_detect_error = 1;                                             \
                    }                                                                      \
                }                                                                          \
                dc_one_i_0 = dc_one_i;                                                     \
                dc_one_q_0 = dc_one_q;                                                     \
                CHECK_RETURN(ret," ");                                                     \
            }                                                                              \
            if(flag_detect_error==1)                                                       \
            {                                                                              \
                hold_debug(dev_handle,"error!\n");                                                \
            }                                                                              \
        }\
    }\
    while(0)
#else
#define CHECK_RX_DC_CONSISTENCY() {}
#endif
     
#ifdef __cplusplus
extern "C" {
#endif
void gc080x_rx_dc_dig_set   ( gc080x_handle_t dev_handle, trx_chn_e chn, int16_t dig_dc_i, int16_t dig_dc_q);
void gc080x_rx_dc_acq_act   ( gc080x_handle_t dev_handle );
void gc080x_rx_dc_dig_init  ( gc080x_handle_t dev_handle);

int8_t gc080x_rx_dc_get       ( gc080x_handle_t dev_handle, trx_chn_e chn, ena_e tdd_sel , int16_t *dc_i,int16_t *dc_q);
int8_t gc080x_rx_dc_multi_get ( gc080x_handle_t dev_handle, trx_chn_e chn, ena_e tdd_sel , uint16_t num ,int32_t *dc_i,int32_t *dc_q);

#ifdef __cplusplus
}   
#endif

typedef enum GCTRL_PARA {
    CFG_INIT_SETTING_DELAY,
    CFG_PDT_SETTING_DELAY,
    CFG_HBF_SETTING_DELAY,
    CFG_SPLIT_EXT_LNA_FORCE_ENA,
    CFG_SPLIT_EXT_LNA_FORCE_INDEX,
    CFG_SPLIT_EXT_LNA_ENA,
    CFG_SPLIT_EXT_LNA_DB,
    CFG_SPLIT_EXT_LNA_POLARITY,
    CFG_SPLIT_EXT_LNA_INC_TH,
    CFG_SPLIT_EXT_LNA_DEC_TH,
    CFG_SPLIT_LNA_INDEX_LIMIT,
    CFG_SPLIT_LMT_INDEX_LIMIT,
    CFG_SPLIT_INIT_LNA_INDEX,
    CFG_SPLIT_INIT_LMT_INDEX,
    CFG_SPLIT_INIT_LPF_INDEX,
    CFG_FULL_MAX_INDEX,
    CFG_FULL_INIT_INDEX,
    CFG_DIGITAL_GAIN_ENA,
    CFG_DIGITAL_MAX_INDEX,
    CFG_DIGITAL_INIT_INDEX,
    CFG_HBF_LOW_PWR_ENA,
    CFG_HBF_LOW_PWR_TH,
    CFG_HBF_LOW_PWR_MEAS_NUM,
    CFG_HBF_AVP_ENA,
    CFG_HBF_AVP_MEAS_NUM,
    CFG_HBF_OVF_ENA,
    CFG_HBF_OVF_EXCEED_THRESHOLD,
    CFG_LMT_SETTING_COUNTER,
    CFG_LMT_OVERLOAD_ENA,
    CFG_LMT_PREVENT_INC_ENA,
    CFG_LMT_UNDERLOAD_ENA,
    CFG_LMT_OVERLOAD_THRESHOLD,
    CFG_LMT_OVERLOAD_EXCEED_COUNTER,
    CFG_LMT_OVERLOAD_POWER_COEFF,
    CFG_LMT_PREVENT_INC_THRESHOLD,
    CFG_LMT_PREVENT_EXCEED_COUNTER,
    CFG_LMT_UNDERLOAD_THRESHOLD,
    CFG_LMT_UNDERLOAD_EXCEED_COUNTER,
    CFG_LMT_UNDERLOAD_POWER_COEFF,
    CFG_ADC_OVERLOAD_LG_ENA,
    CFG_ADC_OVERLOAD_SM_ENA,
    CFG_ADC_PREVENT_INC_ENA,
    CFG_ADC_UNDERLOAD_ENA,
    CFG_ADC_OVERLOAD_LG_THRESHOLD,
    CFG_ADC_OVERLOAD_LG_EXCEED_COUNTER,
    CFG_ADC_OVERLOAD_SM_THRESHOLD,
    CFG_ADC_OVERLOAD_SM_EXCEED_COUNTER,
    CFG_ADC_OVERLOAD_POWER_COEFF,
    CFG_ADC_PREVENT_INC_THRESHOLD,
    CFG_ADC_PREVENT_INC_EXCEED_COUNTER,
    CFG_ADC_UNDERLOAD_THRESHOLD,
    CFG_ADC_UNDERLOAD_EXCEED_COUNTER,
    CFG_ADC_UNDERLOAD_POWER_COEFF,
    CFG_GAIN_TABLE_MODE,
    CFG_AGC_MODE,
    CFG_PIN_PLS_GAIN_CHANGE_SEL,
    CFG_SLOW_HBF_OVERFLOW_QUICK_RESP,
    CFG_SLOW_LMT_OVERLOAD_QUICK_RESP,
    CFG_SLOW_LMT_UNDERLOAD_QUICK_RESP,
    CFG_SLOW_ADC_OVERLOAD_LG_QUICK_RESP,
    CFG_SLOW_ADC_OVERLOAD_SM_QUICK_RESP,
    CFG_SLOW_ADC_UNDERLOAD_QUICK_RESP,
    CFG_SLOW_PDT_CLEAR_MODE,    
    CFG_SLOW_AGC_GAIN_UPDATE_MODE_ENA,
    CFG_SLOW_FULL_LMT_OVERLOAD_STEP,
    CFG_SLOW_FULL_LMT_UNDERLOAD_STEP,
    CFG_SLOW_FULL_ADC_OVERLOAD_STEP,
    CFG_SLOW_FULL_ADC_UNDERLOAD_STEP,
    CFG_SLOW_SPLIT_LMT_DEC_STEP,
    CFG_SLOW_SPLIT_LMT_INC_STEP,
    CFG_SLOW_SPLIT_LPF_DEC_STEP,
    CFG_SLOW_SPLIT_LPF_INC_STEP,
    CFG_SLOW_SPLIT_DIG_DEC_STEP,
    CFG_SLOW_CALC_TIME,
    CFG_SLOW_FULL_HBF_OVERFLOW_STEP,
    CFG_SLOW_PIN_SYNC_ENA,
    CFG_SLOW_AGC_OUTTER_HIGH_STEP,
    CFG_SLOW_AGC_INNER_HIGH_STEP,
    CFG_SLOW_AGC_INNER_LOW_STEP,
    CFG_SLOW_AGC_OUTTER_LOW_STEP,
    CFG_SLOW_AGC_OUTTER_HIGH_TH,
    CFG_SLOW_AGC_INNER_HIGH_TH,
    CFG_SLOW_AGC_INNER_LOW_TH,
    CFG_SLOW_AGC_OUTTER_LOW_TH,
    CFG_FAST_CALC_TIME,
    CFG_FAST_S1_EXIT_COUNTER,
    CFG_FAST_S1_FULL_LARGE_DEC_STEP,
    CFG_FAST_S1_FULL_MEDIUM_DEC_STEP,
    CFG_FAST_S1_FULL_SMALL_DEC_STEP,
    CFG_FAST_S1_SPLIT_LMT_DEC_STEP,
    CFG_FAST_S1_SPLIT_LPF_DEC_STEP,
    CFG_FAST_S1_SPLIT_DIG_DEC_STEP,
    CFG_FAST_S2_ADJUSTMENT_METHOD,
    CFG_FAST_S2_LOCK_POWER_TARGET,
    CFG_FAST_S2_MAX_INC_STEP,
    CFG_FAST_S2_LIMIT_MAX_ADJ_STEP_ENA,
    CFG_FAST_S2_TO_S2A_MASK,
    CFG_FAST_S2_TO_S2B_MASK,
    CFG_FAST_S2A_INC_STEP,
    CFG_FAST_S2A_EXIT_COUNTER,
    CFG_FAST_S2B_EXIT_COUNTER,
    CFG_FAST_S2B_TO_S2A_MASK,
    CFG_FAST_S3_OVERRANGE_COUNTER,
    CFG_FAST_S3_CONFIRM_COUNTER,
    CFG_FAST_S3_DEC_STEP,
    CFG_FAST_S3_TO_S2A_MASK,
    CFG_FAST_S4_AVP_MEAS_NUM,
    CFG_FAST_UNLOCK_MODE_ENERGY_LOST,
    CFG_FAST_UNLOCK_MODE_EXIST_RX,
    CFG_FAST_UNLOCK_MODE_PIN_ENA,
    CFG_FAST_UNLOCK_MODE_SPI,
    CFG_FAST_SET_GAIN_BURST_START_SEL,
    CFG_FAST_OPT_GAIN_OFFSET,
    CFG_FAST_DONT_UNLOCK_LMT_PDT_OVERLOAD,
    CFG_FAST_DONT_UNLOCK_ADC_PDT_OVERLOAD_LG,
    CFG_FAST_DONT_UNLOCK_LMT_PDT_UNDERLOAD,
    CFG_FAST_DONT_UNLOCK_ADC_PDT_UNDERLOAD,
    CFG_FAST_DONT_UNLOCK_ENERGY_LOST,
    CFG_FAST_DONT_UNLOCK_ENERGY_BOOST,
    CFG_FAST_DONT_UNLOCK_PIN_AGC_ENA,
    CFG_FAST_ENERGY_LOST_THRESHOLD_DB,
    CFG_FAST_ENERGY_BOOST_THRESHOLD_DB,
    CFG_FAST_ENERGY_CHANGE_EXIT_COUNTER,
    CFG_FAST_GAIN_LOCK_HOLD_TIME,
    CFG_MGC_MODE,
    CFG_MGC_ADJ_GAIN_POS_AUTO,
    CFG_MGC_ADJ_GAIN_POS_LMT,
    CFG_MGC_INC_STEP,
    CFG_MGC_DEC_STEP,        
    
} gctrl_para_enum;

typedef struct gctrl_ana_gain_index_struct {
    uint8_t split_lmt_index;
    uint8_t split_lpf_index;
    uint8_t full_index;
} gctrl_ana_gain_index_t;

typedef enum RX_MGC_GAIN {
    LMT_G,
    LPF_G,
    DIG_G,
} mgc_gain_e;

#ifdef __cplusplus
extern "C" {
#endif
void gc080x_rx_gctrl_default_cfg_set          (  rx_gctrl_mode_e gctrl_mode, rx_gctrl_table_e table_mode , rx_gctrl_cfg_t * gctrl_cfg );

int8_t gc080x_rx_gctrl_para_set                  (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_para_enum  para, uint8_t set_val);
int8_t gc080x_rx_gctrl_para_get                  (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_para_enum  para, uint8_t *para_val);
int8_t gc080x_rx_gctrl_tsu_cfg                   (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_setup_delay_cfg_t  * cfg);
int8_t gc080x_rx_gctrl_ext_lna_cfg               (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_ext_lna_cfg_t      * cfg);
int8_t gc080x_rx_gctrl_full_table_content_set    (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t addr, uint8_t data);
int8_t gc080x_rx_gctrl_full_table_max_index_cfg  (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t max_full_index         );
int8_t gc080x_rx_gctrl_full_table_init_index_cfg (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t init_full_index        );
int8_t gc080x_rx_gctrl_full_table_content_rpt    (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t addr,    uint8_t * data);
int8_t gc080x_rx_gctrl_full_table_cfg            (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_full_table_cfg_t   * cfg);
int8_t gc080x_rx_gctrl_split_table_cfg           (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_table_cfg_t  * cfg);
int8_t gc080x_rx_gctrl_lmt_pdt_cfg               (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_lmt_peak_det_cfg_t * cfg);
int8_t gc080x_rx_gctrl_ana_peak_detect_ena       (gc080x_handle_t dev_handle, trx_chn_e chn);
int8_t gc080x_rx_gctrl_adc_pdt_cfg               (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_adc_peak_det_cfg_t * cfg);
int8_t gc080x_rx_gctrl_basic_cfg                 (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_basic_cfg_t        * cfg);
int8_t gc080x_rx_gctrl_dig_gain_cfg              (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e gctrl_mode, gctrl_dagc_cfg_t * cfg);
int8_t gc080x_rx_gctrl_hbf_pwr_meas_cfg          (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_hbf_pwr_meas_cfg_t * cfg);
int8_t gc080x_rx_gctrl_hbf_lpwr_det_cfg          (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_hbf_low_pwr_cfg_t  * cfg);
int8_t gc080x_rx_gctrl_hbf_ovf_det_cfg           (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_hbf_ovf_det_cfg_t  * cfg);
int8_t gc080x_rx_gctrl_slow_agc_cfg              (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_slow_agc_cfg_t     * cfg);
int8_t gc080x_rx_gctrl_fast_agc_cfg              (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_fast_agc_cfg_t     * cfg);
int8_t gc080x_rx_gctrl_mgc_cfg                   (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_mgc_cfg_t          * cfg);

uint8_t _fn_dbfs_to_lmt_thr(int8_t dBFS_value );

int8_t gc080x_rx_gctrl_rpt_act                   (gc080x_handle_t dev_handle, trx_chn_e chn);
int8_t gc080x_rx_gctrl_pdt_set                   (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t pdt_mask               );
int8_t gc080x_rx_gctrl_mgc_full_gain_set         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t full_table_index       );
int8_t gc080x_rx_gctrl_mgc_split_gain_set        (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * split_gain);
int8_t gc080x_rx_gctrl_dig_gain_ena              (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena                    );
int8_t gc080x_rx_gctrl_hbf_avp_ena               (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena                    );
int8_t gc080x_rx_gctrl_mgc_dig_gain_set          (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val                    );
int8_t gc080x_rx_gctrl_agc_full_gain_set         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t full_tab_inx           );
int8_t gc080x_rx_gctrl_agc_split_gain_set        (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t       * cfg );
int8_t gc080x_rx_gctrl_agc_dig_gain_set          (gc080x_handle_t dev_handle, trx_chn_e chn, uint32_t val);
int8_t gc080x_rx_gctrl_debug_buff_ena            (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t buf_ena , uint8_t buf_clr);
int8_t gc080x_rx_gctrl_debug_buff_rpt            (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t cfg_gctrl_mode, uint8_t cfg_gain_table_mode );
int8_t gc080x_rx_gctrl_agc_init_gain_set         (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_cfg_t * gctrl_cfg       );
int8_t gc080x_rx_gctrl_cfg_set                   (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_cfg_t           * cfg );

// these api need to be call by cmd:

int8_t gc080x_rx_gctrl_split_gain_set            (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e      mode            , gctrl_split_gain_t *  cfg);
int8_t gc080x_rx_gctrl_full_gain_set             (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e      mode            , uint8_t               full_index);
int8_t gc080x_rx_gctrl_split_gain_get            (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * split_gain);
int8_t gc080x_rx_gctrl_full_gain_get             (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t            * full_index);
int8_t gc080x_rx_gctrl_rpt                       (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_get_rpt_t    * rpt);

void   gc080x_rx_gctrl_pdt_pause                 (gc080x_handle_t dev_handle, trx_chn_e chn);
void   gc080x_rx_gctrl_pdt_conti                 (gc080x_handle_t dev_handle, trx_chn_e chn);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void   gc080x_rx_qec_rpt_init          ( rpt_rx_iq_cal_t * p);
void   gc080x_rx_qec_reg_vld_set       ( gc080x_handle_t dev_handle, trx_chn_e chn );
void   gc080x_rx_qec_fiiq_reg_set      ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint16_t fiiq_real, uint16_t fiiq_imag);
void   gc080x_rx_qec_fdiq_reg_set      ( gc080x_handle_t dev_handle, trx_chn_e chn ,int16_t fdiq_coeff[32]);
void   gc080x_rx_qec_fdiq_lut_set      ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t bw_index ,int16_t fdiq_coeff[32]);
void   gc080x_rx_qec_fiiq_ena_set      ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t ena);
void   gc080x_rx_qec_fdiq_ena_set      ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t ena);
void   gc080x_rx_qec_init              ( gc080x_handle_t dev_handle, trx_chn_e chn );
void   gc080x_rx_qec_fdiq_lut_get      ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t bw_index ,int16_t fdiq_coeff[32]);
void   gc080x_rx_qec_fiiq_reg_get      ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint16_t * fiiq_real, uint16_t * fiiq_imag);

#ifdef __cplusplus
}
#endif

typedef struct INN_SX_HW_FCAL_T{
    sx_sel_e       sx_sel        ;
    ena_e          frac_mmd      ;
    sx_fxo_twin_e  fxo_twin      ;
    sx_fxo_tsu_e   fxo_tsu       ;
}inn_sx_hw_fcal_t;

#ifdef __cplusplus
extern "C" {
#endif

uint8_t  fn_calc_lo_div    (uint64_t fvco_min, uint64_t flo);
ena_e    fn_sx_fc_on_calc  (uint64_t flo , uint64_t vco_min);

void     gc080x_sx_init                (gc080x_handle_t dev_handle);
void     gc080x_xo_init                (gc080x_handle_t dev_handle , xo_type_e   xo_sel    , chip_ver_e chip_ver  );
void     gc080x_x4_init                (gc080x_handle_t dev_handle                                                );
void     gc080x_refclk_init            (gc080x_handle_t dev_handle,  xo_mul_e xo_mul_num ,uint32_t dev_freq);

void     gc080x_sx_lo_init             (gc080x_handle_t dev_handle,  uint8_t    lo_num     );
void     gc080x_sx_tx_init             (gc080x_handle_t dev_handle                         );
void     gc080x_sx_rx_init             (gc080x_handle_t dev_handle , uint8_t    lo_num     );

void     gc080x_sx_band_reg_set        (gc080x_handle_t dev_handle , sx_sel_e    sx_sel    , uint8_t val[10] );
void     gc080x_sx_band_reg_get        (gc080x_handle_t dev_handle , sx_sel_e    sx_sel    , uint8_t val[10] );
void     gc080x_sx_band_lut_set        (gc080x_handle_t dev_handle , uint8_t     index     , uint8_t val[10]);
void     gc080x_sx_tx_lut_set          (gc080x_handle_t dev_handle , band_type_e band_type , uint8_t lo_div  );
void     gc080x_sx_rx_lut_set          (gc080x_handle_t dev_handle , band_type_e band_type , uint8_t lo_div);

void     gc080x_sx_rx_lo_div_reg_set   (gc080x_handle_t dev_handle,  uint8_t lo_div);
void     gc080x_sx_tx_lo_div_reg_set   (gc080x_handle_t dev_handle,  uint8_t lo_div  );
void     gc080x_sx_rx_lo_div_lut_set   (gc080x_handle_t dev_handle,  band_type_e band_type , uint8_t lo_div);
void     gc080x_sx_tx_lo_div_lut_set   (gc080x_handle_t dev_handle,  band_type_e band_type , uint8_t lo_div);
void     gc080x_sx_tx_lut_get          (gc080x_handle_t dev_handle,  band_type_e band_type , uint8_t val[2]);
void     gc080x_sx_vco_bias_fc_reg_ena (gc080x_handle_t dev_handle,  ena_e ena);
void     gc080x_sx_vco_bias_fc_lut_ena (gc080x_handle_t dev_handle,  ena_e ena);
uint8_t  gc080x_sx_ivco_ptat_lut_get   (gc080x_handle_t dev_handle,  sx_cfg_lut_e lut_type , uint8_t index);
void     gc080x_sx_ivco_ptat_lut_set   (gc080x_handle_t dev_handle,  sx_cfg_lut_e lut_type , uint8_t index , uint8_t val);
void     gc080x_sx_vco_vb_0p8V_set     (gc080x_handle_t dev_handle,  uint8_t set_val);
uint8_t  gc080x_sx_rx_lo_div_lut_get   (gc080x_handle_t dev_handle,  band_type_e band_type );

uint8_t  fvco_index_calc_gc080x     (uint64_t fvco);

void     gc080x_sx_config_lut_sel      (gc080x_handle_t dev_handle, uint8_t  lut_type);
void     gc080x_sx_config_index_set    (gc080x_handle_t dev_handle, sx_sel_e sx_sel    , uint8_t    index     );
uint16_t gc080x_sx_scap_get            (gc080x_handle_t dev_handle, sx_sel_e sx_sel                           );
void     gc080x_sx_scap_lut_index_set  (gc080x_handle_t dev_handle, sx_sel_e sx_sel, uint16_t index           );
void     gc080x_sx_scap_lut_set        (gc080x_handle_t dev_handle, uint16_t index , uint16_t scap            );

void     gc080x_sx_ivco_fc_reg_en      (gc080x_handle_t dev_handle, sx_sel_e sx_sel , ena_e ena);
void     gc080x_sx_ivco_fc_lut_en      (gc080x_handle_t dev_handle , sx_sel_e sx_sel, ena_e ena);

int8_t   gc080x_sx_hw_fcal_act         (gc080x_handle_t dev_handle, inn_sx_hw_fcal_t * inn);

void     gc080x_sx_mmd_set             (gc080x_handle_t dev_handle, sx_sel_e sx_sel, uint8_t val[5]);
void     gc080x_sx_fcal_tcnt_set       (gc080x_handle_t dev_handle, sx_sel_e sx_sel, uint8_t val[2]);
void     gc080x_sx_fcal_tsu_win_set    (gc080x_handle_t dev_handle, sx_sel_e sx_sel, sx_fxo_tsu_e tsu        , sx_fxo_twin_e twin);
void     gc080x_sx_scap_sel            (gc080x_handle_t dev_handle, sx_sel_e sx_sel, scap_sel_e   scap_sel   );
void     gc080x_sx_fcal_rst            (gc080x_handle_t dev_handle, sx_sel_e sx_sel, ena_e        frac_mmd   );
void     gc080x_sx_manual_ena          (gc080x_handle_t dev_handle, sx_sel_e sx_sel, ena_e        ena);

void     gc080x_sx_fast_lock_regs_set  (gc080x_handle_t dev_handle,sx_sel_e sx_sel, sts_sx_t *sts_new , sts_sx_t *sts_old);

void     fn_sx_band_reg_calc           (uint32_t ref_freq , uint8_t fvco_index, uint8_t val[10]);
ena_e       fn_sx_mmd_calc                (uint32_t ref_freq , uint64_t fvco ,uint8_t *val );
void     fn_sx_fcal_tcnt_calc          (uint64_t flo, uint32_t dev_freq , fcal_div_e fcal_div , sx_fxo_twin_e fxo_twin ,  uint8_t lo_div ,uint8_t val[2]);
uint8_t  fn_sx_band_index_calc         (uint64_t fvco);
uint32_t fn_sx_fref_calc               (uint32_t dev_freq_hz, xo_mul_e        xo_mul_num);
uint8_t  fn_fvco_iptat_default_calc    (uint8_t  fvco_index_target, uint8_t fvco_index_min,uint8_t fvco_iptat_min);
uint8_t  fn_fvco_iptat_tepmer_calc     (uint8_t  fvco_index_target ,int8_t temper);
uint8_t  fn_fvco_iptat_calc            (uint8_t  fvco_index_target, uint8_t fvco_index_min,uint8_t fvco_iptat_min,int8_t temper);

#ifdef SX_DEBUG_CODE
void ut_fvco_index_calc();
#endif

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_syspll_init (gc080x_handle_t dev_handle);

#ifdef __cplusplus
}
#endif

typedef enum INTERNAL_TESTED_NODE_E {
    TX1_VP_OFFCAL,
    TX1_VN_OFFCAL,
    TX2_VP_OFFCAL,
    TX2_VN_OFFCAL,
    SX_VCO_DC_TEST_OUT,
    SXTX_DC_TEST_OUT,
    X4_DC_TEST_OUT,
    AUXADC2_DC_ATST1,
    TX1_TEST_DC,
    RX1_DC_T1P,
    SXRX_DC_TEST_OUT,
    SX_XO_DC_TEST_OUT,
    AUXADC1_DC_ATST1,
    RX2_DC_T2P,
    TX2_TEST_DC,
    TX1_TEST_TX1DAC_TESTP_DC,
    TX1_TEST_TX1DAC_TESTN_DC,
    SYSPLL_TSIG1,
    SYSPLL_TSIG2,
    TX2_TEST_TX2DAC_TESTP_DC,
    TX2_TEST_TX2DAC_TESTN_DC,
    CM_DC_TP,
    TX1_AMPDET_DCP,
    TX1_AMPDET_DCN,
    TXMON1_2XLO_AMPDET_DCP,
    TXMON1_2XLO_AMPDET_DCN,
    TX2_AMPDET_DCP,
    TX2_AMPDET_DCN,
    TXMON2_2XLO_AMPDET_DCP,
    TXMON2_2XLO_AMPDET_DCN,
    TX1_TEST_IF_IP,
    TX1_TEST_IF_IN,
    TX1_TEST_IF_QP,
    TX1_TEST_IF_QN,
    TX2_TEST_IF_IP,
    TX2_TEST_IF_IN,
    TX2_TEST_IF_QP,
    TX2_TEST_IF_QN,
    AUXADC1_SIG_IP_ATST,
    AUXADC1_SIG_IN_ATST,
    AUXADC2_SIG_IP_ATST,
    AUXADC2_SIG_IN_ATST,
    RX2ADC_SIG_I_IP_ATST,
    RX2ADC_SIG_I_IN_ATST,
    RX2ADC_SIG_Q_IP_ATST,
    RX2ADC_SIG_Q_IN_ATST,
    RX1ADC_SIG_I_IP_ATST,
    RX1ADC_SIG_I_IN_ATST,
    RX1ADC_SIG_Q_IP_ATST,
    RX1ADC_SIG_Q_IN_ATST,
    RX1_TIA_IP_T1P,
    RX1_TIA_QP_T1P,
    RX1_IF_IP_T1P,
    RX1_IF_QP_T1P,
    RX1_TIA_IN_T1N,
    RX1_TIA_QN_T1N,
    RX1_IF_IN_T1N,
    RX1_IF_QN_T1N,
    RX2_TIA_IP_T2P,
    RX2_TIA_QP_T2P,
    RX2_IF_IP_T2P,
    RX2_IF_QP_T2P,
    RX2_TIA_IN_T2N,
    RX2_TIA_QN_T2N,
    RX2_IF_IN_T2N,
    RX2_IF_QN_T2N,
    SX_XO_CLK_TEST_OUT,
    SXTX_MMD_FOUT_TEST,
    SXRX_MMD_FOUT_TEST,
    TX1_TEST_SX_LO_DLL_CLK,
    TX2_TEST_SX_LO_DLL_CLK,
    SYSPLL_CLK_TEST_OUT,
    CAL160M_TEST,
    CLK_X2_TEST,
    CLK_X4_TEST,
    GT_X2_TEST,
    RX1_VPDET_OUT,
    RX2_VPDET_OUT,
    TX1SQP,
    TX1SQN,
    TX2SQP,
    TX2SQN,
    SYSPLL_TO_TXDAC_CLK,
    SYSPLL_TO_RXADC_CLK,
    SYSPLL_TO_DIG_CLK,
    SYSPLL_TO_AUXADC_CLK,
    SYSPLL_MMD_FREQ_OUT,
    SX_VCO_LDO_DC_TEST,
    SXLF_LDO_DC_TEST,
    SYSPLL_LDO_DC_TEST,
    TXABB_LDO_DC_TEST,
    TXDAC_LDO_DC_TEST,
    TXFE_LDO_DC_TEST,
    SXTX_LDO_DC_TEST,
    RXADC_LDO_DC_TEST,
    RXFE_LDO_DC_TEST,
    SXRX_LDO_DC_TEST,
    RX1FE_DC_TEST,
    RX2FE_DC_TEST,
    RX1SX_LO_DC_TEST,
    RX2SX_LO_DC_TEST,
    TX1ABB_OP_DC_TEST,
    TX2ABB_OP_DC_TEST,
    TX1ABB_PGEN_DC_TEST,
    TX2ABB_PGEN_DC_TEST,
    TX1IQM_DC_TEST,
    TX2IQM_DC_TEST,
    TX1PA_DC_TEST,
    TX2PA_DC_TEST,
    SYSPLL_VCO_TEST,
    SYSPLL_CP_TEST,
    SYSPLL_TEST,
    AVSS
} internal_tested_node_e;

typedef enum CONNECTED_WIRE_E {
    MT1P,
    MT1N,
    MT2P,
    MT2N,
    PAD_T1P,
    PAD_T1N,
    PAD_T2P,
    PAD_T2N,
    AUXADC1_SIG_IP,
    AUXADC1_SIG_IN,
    AUXADC2_SIG_IP,
    AUXADC2_SIG_IN,
    NONE_WIRE
} connected_wire_e;

typedef enum SUB_TESTED_OBJ_E {
    /* SX_MBIAS_DC sub */
    SX_MBIAS__AVDD18_SXVCO,
    SX_MBIAS__SX_VCO_VCTRL_BIAS,
    SX_MBIAS__SX_VCO_VAR_BIAS,
    SX_MBIAS__SX_VCO_VB_0p8V,
    SX_MBIAS__SX_VCO_SW_0p3V,
    SX_MBIAS__VCAS_PP,
    SX_MBIAS__VB_PP,
    SX_MBIAS__IPP10uA_SXVCO,

    /* SXRX_DC sub */
    SXRX__VDD_VCO,
    SXRX__LDO_SX_PCM_VBNCAS,
    SXRX__LDO_SX_PCM_VBPCAS,
    SXRX__SX_VCO_VCTRL_TEST_OUT,
    SXRX__SX_CP_VBP_TEST,
    SXRX__SX_CP_VBN_TEST,
    SXRX__VSUP_VCO_BUF,
    SXRX__VSUP_LDO,

    /* SXTX_DC sub */
    SXTX__VDD_VCO,
    SXTX__LDO_SX_PCM_VBNCAS,
    SXTX__LDO_SX_PCM_VBPCAS,
    SXTX__SX_VCO_VCTRL_TEST_OUT,
    SXTX__SX_CP_VBP_TEST,
    SXTX__SX_CP_VBN_TEST,
    SXTX__VSUP_VCO_BUF,
    SXTX__VSUP_LDO,

    /* RXFE DC sub */
    RXFE__TP_MIXCN_VBLO_IP_HG,
    RXFE__TP_MIXCP_VBLO_IP_HG,
    RXFE__TP_MIXBN_VBLO_IP_HG,
    RXFE__TP_MIXBP_VBLO_IP_HG,
    RXFE__TP_MIXAN_VBLO_IP_HG,
    RXFE__TP_MIXAP_VBLO_IP_HG,
    RXFE__AVDD12_RX,

    /* TX DC sub */
    TX1ABB__AVSS,
    TX1ABB__AVDD12,
    TX1ABB__VOCM,
    TX1ABB__VICM,
    TX1ABB__VBN,
    TX1ABB__VBNCAS,
    TX1ABB__VBPCAS,
    TX1ABB__VBP,
    TX1ABB__BB0,
    TX1ABB__BB4,
    TX1IQM__FRAC_DCVC,
    TX1IQM__FRAC_DCP,
    TX1IQM__FRAC_DCM,
    TX1IQM__DLL_VCTRL,
    TX1IQM__DLL_CP_VBP,
    TX1IQM__DLL_CP_VBN,
    TX1IQM__VBLO,
    TX1IQM__AVDD12,
    TX1PA__VBNMOS_DA,
    TX1PA__VBPMOS_DA,
    TX1PA__VCM_DA,
    TX1PA__VBNMOS_PA,
    TX1PA__VBPMOS_PA,
    TX1PA__VCM_PA,
    TX1PA__AVDD12_1,
    TX1PA__AVDD12_2,
    TX2ABB__AVSS,
    TX2ABB__AVDD12,
    TX2ABB__VOCM,
    TX2ABB__VICM,
    TX2ABB__VBN,
    TX2ABB__VBNCAS,
    TX2ABB__VBPCAS,
    TX2ABB__VBP,
    TX2ABB__BB0,
    TX2ABB__BB4,
    TX2IQM__FRAC_DCVC,
    TX2IQM__FRAC_DCP,
    TX2IQM__FRAC_DCM,
    TX2IQM__DLL_VCTRL,
    TX2IQM__DLL_CP_VBP,
    TX2IQM__DLL_CP_VBN,
    TX2IQM__VBLO,
    TX2IQM__AVDD12,
    TX2PA__VBNMOS_DA,
    TX2PA__VBPMOS_DA,
    TX2PA__VCM_DA,
    TX2PA__VBNMOS_PA,
    TX2PA__VBPMOS_PA,
    TX2PA__VCM_PA,
    TX2PA__AVDD12_1,
    TX2PA__AVDD12_2,

    /* RXADC */
    RXADC__I,
    RXADC__Q,
    RXADC__SUB1ADC_I_REF,
    RXADC__SUB2ADC_I_REF,
    RXADC__REFADC_I_REF,
    RXADC__VB1V_GEN_I,
    RXADC__SUB1ADC_Q_REF,
    RXADC__SUB2ADC_Q_REF,
    RXADC__REFADC_Q_REF,
    RXADC__VB1V_GEN_Q,

    /* TXDAC */
    TX1DAC__AVSS_TXDACI,
    TX1DAC__TXDACI_I4CAL,
    TX1DAC__TXDACI_IMSBSEG,
    TX1DAC__TXDACI_CALDAC_VGP1,
    TX1DAC__TXDACI_LSB_VGP2,
    TX1DAC__TXDACI_LSB_VGP1,
    TX1DAC__TXDACI_MSB_VGP2,
    TX1DAC__TXDACI_MSB_VGP1,
    TX1DAC__AVSS_TXDACQ,
    TX1DAC__TXDACQ_I4CAL,
    TX1DAC__TXDACQ_IMSBSEG,
    TX1DAC__TXDACQ_CALDAC_VGP1,
    TX1DAC__TXDACQ_LSB_VGP2,
    TX1DAC__TXDACQ_LSB_VGP1,
    TX1DAC__TXDACQ_MSB_VGP2,
    TX1DAC__TXDACQ_MSB_VGP1,
    TX2DAC__AVSS_TXDACI,
    TX2DAC__TXDACI_I4CAL,
    TX2DAC__TXDACI_IMSBSEG,
    TX2DAC__TXDACI_CALDAC_VGP1,
    TX2DAC__TXDACI_LSB_VGP2,
    TX2DAC__TXDACI_LSB_VGP1,
    TX2DAC__TXDACI_MSB_VGP2,
    TX2DAC__TXDACI_MSB_VGP1,
    TX2DAC__AVSS_TXDACQ,
    TX2DAC__TXDACQ_I4CAL,
    TX2DAC__TXDACQ_IMSBSEG,
    TX2DAC__TXDACQ_CALDAC_VGP1,
    TX2DAC__TXDACQ_LSB_VGP2,
    TX2DAC__TXDACQ_LSB_VGP1,
    TX2DAC__TXDACQ_MSB_VGP2,
    TX2DAC__TXDACQ_MSB_VGP1,

    /* LDO DC sub */
    VFB_DC,
    STB2_DC,
    VREF_DC,
    LDO_VERR_AMP_DC,

    /* SYSPLL DC sub */
    SYSPLL__CP_VBP_TEST,
    SYSPLL__CP_VBN_TEST,
    SYSPLL__VC_TEST,
    SYSPLL__VBP_VCO_TEST,
    SYSPLL__VPP2_TEST,
    SYSPLL__VPP1_TEST,
    SYSPLL__AVDD12_SYSPLL_CLK,
    SYSPLL__AVDD12_VCO_SYSPLL_VCO,

    /* MDIG DC */
    MDIG__DC
} sub_tested_obj_e;

typedef enum TX_DCC_MODULE_E{
    TX_TIA = 0,
    TX_BBF    ,
}tx_dcc_module_e;

#ifdef __cplusplus
extern "C" {
#endif

void    gc080x_testmux_clr          (gc080x_handle_t dev_handle);
int8_t  gc080x_testmux_node_cfg     (gc080x_handle_t dev_handle, internal_tested_node_e tested      , uint8_t          ena       );
int8_t  gc080x_testmux_sub_sel      (gc080x_handle_t dev_handle, sub_tested_obj_e       sub_obj     , ena_e            ena       );
int8_t  gc080x_testmux_mt_cfg       (gc080x_handle_t dev_handle, connected_wire_e       intermediate, connected_wire_e test, uint8_t enable);
int8_t  gc080x_testmux_gnd_cfg      (gc080x_handle_t dev_handle, connected_wire_e       intermediate, uint8_t enable);
void    gc080x_testmux_ldo_meas_en  (gc080x_handle_t dev_handle , ldo_cal_module_e module, ena_e en);

void    gc080x_testmux_tx_dc_meas_en(gc080x_handle_t dev_handle , trx_chn_e chn, iq_sel_e iq_sel, tx_dcc_module_e module, ena_e en);

#ifdef __cplusplus
}
#endif

#include <stdlib.h>

typedef struct tag_tone_cfg{
    ena_e   ena        ;
    ena_e   two_tone   ;
    int8_t  tone_freq_0;
    int8_t  tone_freq_1;
}tone_cfg_t;

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_tone_ena    (gc080x_handle_t dev_handle, trx_chn_e chn, tone_cfg_t * cfg);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t  fn_calc_tx_band_regs               (uint64_t flo    , uint64_t fvco_min, uint8_t val[22]);
int8_t  fn_caculate_tx_bandwidth_regs_val  (chip_mode_e mode, uint32_t bandwidth, uint8_t  regs_val[15]);
uint8_t gc080x_trx_band_range_get          (uint64_t flo    , uint64_t fvco_min);
int8_t  gc080x_tx_dc_cal_rpt_init   (rpt_tx_dc_cal_t *rpt);

int8_t  gc080x_tx_init              (gc080x_handle_t dev_handle, chip_mode_e chip_mode);
int8_t  gc080x_tx_manual_ena        (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
int8_t  gc080x_tx_bb_index_set      (gc080x_handle_t dev_handle, uint8_t     index );
int8_t  gc080x_tx_pa_index_set      (gc080x_handle_t dev_handle, uint8_t     index );
int8_t  gc080x_tx_dig_index_set     (gc080x_handle_t dev_handle, trx_chn_e   chn , uint16_t dig_index);
int8_t  gc080x_tx_pa_fc_ena         (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
int8_t  gc080x_tx_abb_fc_ena        (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
int8_t  gc080x_tx_pa_igb_reg_set    (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t val);
int8_t  gc080x_tx_pa_iptax_reg_set  (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t val);
int8_t  gc080x_tx_pa_ampm_reg_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t val);
int8_t  gc080x_tx_pa_ena            (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
int8_t  gc080x_tx_iqm_ena           (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
int8_t  gc080x_tx_abb_ena           (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
int8_t  gc080x_tx_hmr_mode_ena      (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t enable);
void    gc080x_tx_bw_reg_set        (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t vals[15]);
int8_t  gc080x_tx_bw_lut_set        (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t bw_index , uint8_t regs_val[15]);
void    gc080x_tx_bw_cal_reg_set    (gc080x_handle_t dev_handle, trx_chn_e   chn , rpt_tx_bw_cal_t * rpt);
int8_t  gc080x_tx_bb_gain_reg_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t bb_index);
int8_t  gc080x_tx_bb_gain_lut_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , bw_type_e bw_type , uint8_t bb_index_num ,  uint8_t * bb_index_vec );

int8_t  gc080x_tx_pa_gain_reg_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t pa_index);
void    gc080x_tx_pa_gain_lut_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , band_type_e band_type    , uint8_t pa_index_num ,  uint8_t * pa_index_vec);

int8_t  gc080x_tx_dc_ofst_reg_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , iq_sel_e iq_sel, tx_dcc_module_e module , int8_t val);
int8_t  gc080x_tx_dc_ofst_lut_set   (gc080x_handle_t dev_handle, trx_chn_e   chn , bw_type_e bw_type , rpt_tx_dc_cal_t * tx_dc_cal_rpt);

int8_t  gc080x_tx_band_reg_set      (gc080x_handle_t dev_handle, trx_chn_e   chn , uint64_t flo ,uint64_t fvco_min);
int8_t  gc080x_tx_band_lut_set      (gc080x_handle_t dev_handle, trx_chn_e   chn , band_type_e band_type  , uint64_t flo ,uint64_t fvco_min);

int8_t  gc080x_tx_port_reg_set      (gc080x_handle_t dev_handle, trx_chn_e   chn , tx_port_e port       , ena_e enable);
int8_t  gc080x_tx_port_lut_set      (gc080x_handle_t dev_handle, trx_chn_e   chn , tx_port_e port       , ena_e enable);
void    gc080x_tx_bw_cal_lut_set    (gc080x_handle_t dev_handle, trx_chn_e   chn , uint8_t bw_index  , uint8_t val);

#if GC080X_CODE_LEVEL == GC080X_CODE_LEVEL_NO_LIMIT
void    gc080x_tx_dc_ofst_lut_get   (gc080x_handle_t dev_handle, trx_chn_e   chn , bw_type_e bw_type , rpt_tx_dc_cal_t * tx_dc_cal_rpt);
void    gc080x_tx_bw_cal_reg_get    (gc080x_handle_t dev_handle, trx_chn_e   chn , rpt_tx_bw_cal_t * rpt);
uint8_t gc080x_tx_dc_ofst_reg_get   (gc080x_handle_t dev_handle, trx_chn_e   chn , iq_sel_e  iq_sel  , tx_dcc_module_e module );
uint8_t gc080x_tx_pa_ampm_reg_get   (gc080x_handle_t dev_handle, trx_chn_e   chn );
uint8_t gc080x_tx_pa_iptax_reg_get  (gc080x_handle_t dev_handle, trx_chn_e   chn );
uint8_t gc080x_tx_pa_igb_reg_get    (gc080x_handle_t dev_handle, trx_chn_e   chn );
#endif

void    gc080x_tx_abb_ext_en        (gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_tx_lol_rpt_init ( rpt_tx_lol_cal_t * p );
void gc080x_tx_lol_reg_set  ( gc080x_handle_t dev_handle, trx_chn_e chn, int16_t dc_i, int16_t dc_q);
void gc080x_tx_lol_lut_set  ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, int16_t  dc_i, int16_t  dc_q );
void gc080x_tx_lol_lut_get  ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, int16_t *dc_i, int16_t *dc_q );
void gc080x_tx_lol_init     ( gc080x_handle_t dev_handle, trx_chn_e chn );

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
void gc080x_tx_lol_reg_get  ( gc080x_handle_t dev_handle, trx_chn_e chn, int16_t * dc_i, int16_t *dc_q);
#endif

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_tx_qec_fiiq_iqerr_to_word(int32_t mag_ratio, int32_t phg_error, uint16_t * fiiq_real, uint16_t *fiiq_imag);
void gc080x_tx_qec_rpt_init          ( rpt_tx_iq_cal_t * p);
void gc080x_tx_qec_reg_vld_set       ( gc080x_handle_t dev_handle, trx_chn_e chn );
void gc080x_tx_qec_fiiq_reg_set      ( gc080x_handle_t dev_handle, trx_chn_e chn , uint16_t   fiiq_real, uint16_t fiiq_imag);
void gc080x_tx_qec_fiiq_lut_set      ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel , bw_type_e bw_sel, uint8_t bb_index, uint16_t fiiq_real, uint16_t fiiq_imag);
void gc080x_tx_qec_fdiq_reg_set      ( gc080x_handle_t dev_handle, trx_chn_e chn , int16_t    fdiq_real, int16_t  fdiq_imag [32]);
void gc080x_tx_qec_fdiq_lut_set      ( gc080x_handle_t dev_handle, trx_chn_e chn , uint8_t bw_index , int16_t  fdiq_coeff[32]);
void gc080x_tx_qec_fiiq_lol_ena_set  ( gc080x_handle_t dev_handle, trx_chn_e chn , uint8_t    ena);
void gc080x_tx_qec_fdiq_ena_set      ( gc080x_handle_t dev_handle, trx_chn_e chn , uint8_t    ena);
void gc080x_tx_qec_gain_reg_set      ( gc080x_handle_t dev_handle, trx_chn_e chn,  uint16_t   gain_dbfs_f12b);
void gc080x_tx_qec_gain_lut_set      ( gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t bw_index,  uint16_t gain_dbfs_f8b);
void gc080x_tx_qec_init              ( gc080x_handle_t dev_handle, trx_chn_e chn );
void gc080x_tx_qec_fiiq_lut_get      ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, uint16_t *fiiq_real, uint16_t *fiiq_imag);
void gc080x_tx_qec_fdiq_lut_get      ( gc080x_handle_t dev_handle, trx_chn_e chn , uint8_t bw_index , int16_t  fdiq_coeff[32]);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_xo_fc_ena(gc080x_handle_t dev_handle , uint8_t ena);

#ifdef __cplusplus
}
#endif


#endif /* GC080X_HAL_H_ */
