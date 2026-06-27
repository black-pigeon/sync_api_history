/***************************************************************************//**
 *   @file   gc080x_def.h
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

#ifndef GC080X_DEF_H_
#define GC080X_DEF_H_

#define SW_VERSION                             ( "V25R0-260410"   )
#define USE_MAIN_LUT_VER                       ( 20250704         )
#define MAX_BAND_NUM                           ( 1                )
#define MIN_RX_ANA_BANDWIDTH                   ( 1000000          )
#define MAX_RX_ANA_BANDWIDTH                   ( 120000000        )
#define MIN_TX_ANA_BANDWIDTH                   ( 1000000          )
#define MAX_TX_ANA_BANDWIDTH                   ( 120000000        )
#define MAX_DEV_CLK                            ( 128000000        )
#define MIN_DEV_CLK                            (   5000000        )
#define MAX_BB_CLK                             ( 128000000        )
#define MIN_BB_CLK                             (   1000000        )
#define MAX_DAC_CLK                            ( 500000000        )
#define MAX_ADC_CLK                            ( 250000000        )
#define FXO_TWIN_SET                           ( 3                )
#define FXO_TSU_SET                            ( 2                )
#define SX_SW_FCAL_SCAP_MIN                    ( 0                )
#define SX_SW_FCAL_SCAP_MAX                    ( 2047             )
#define SX_SW_FCAL_SCAP_CNT                    ( 11               )
#define SX_DET_LIMIT_MIN                       ( 250              )
#define SX_DET_LIMIT_MAX                       ( 850              )

// WILL AFFECT INITIALIZATION TIME

// -------------- V23 ---------------------- //
#define CHIP_CFG_USE_V23                       ( 0                )

// -------------- R CAL -------------------- //

//------------- LDO CAL -------------------- //

//------------- VCO RANGE CAL -------------- //

//------------- SX LOCK -------------------- //

//------------- TX GAIN ---------------- //
#define EN_TX_FULL_GAIN_WITH_DIG              ( 1        )

//------------- TX BW CAL -------------- //
#define TX_BW_USE_LUT_V23                     ( 0        )
#define TX_BW_CAL_USE_V23_RX_BW               ( 0        )

//------------- TX QEC ----------------- //
#define MAX_TX_BB_INDEX_USED_NUM              ( 3        )
#define TX_QEC_MAX_ITER_NUM                   ( 5        )
#define TX_QEC_MAG_ERROR_INIT_STEP            ( 194271   )
#define TX_QEC_PHG_ERROR_INIT_STEP            ( 93456    )

//------------- TX DC CAL -------------- //

//------------- TX LOL ----------------- //
#define TX_LOL_MAX_ITER_NUM                   ( 5        )
#define TX_LOL_INIT_STEP                      ( 200      )

//------------- RX BW CAL -------------- //
#define RX_BW_USE_LUT_V23                     ( 1        )
#define RX_BW_CAL_USE_V23_TX_BW               ( 0        )

// ------------ RX DC CAL -------------- //
#define RX_DC_CAL_MAX_ITER_NUM                ( 500      )
#define RX_DC_CAL_TIA_CAL_NUM                 (  4       )

// ------------ RX IQ CAL -------------- //
#define RX_IQ_CAL_MAX_SAMPLE_NUM              ( 12       )

//# ------------- LUT --------------------
#define EN_ERROR_HANDLE_USE_JMP               (  0       )

//------------- DEBUG OPTION --------------- //
#define EN_DUMP_REG_FILE_POR                  (  0       )
#define EN_DUMP_REG_FILE_R_CAL_PREPARE        (  0       )
#define EN_DUMP_REG_FILE_R_CAL_DONE           (  0       )
#define EN_DUMP_REG_FILE_LDO_CAL_PREPARE      (  0       )
#define EN_DUMP_REG_FILE_LDO_CAL_DONE         (  0       )
#define EN_DUMP_REG_FILE_SYSPLL_LOCK_PREPARE  (  0       )
#define EN_DUMP_REG_FILE_SYSPLL_LOCK_DONE     (  0       )
#define EN_DUMP_REG_FILE_SX_RANGE_CAL         (  0       )
#define EN_DUMP_REG_FILE_DAC_CAL_PREPARE      (  0       )
#define EN_DUMP_REG_FILE_DAC_CAL_DONE         (  0       )
#define EN_DUMP_REG_FILE_TX_BW_CAL_PREPARE    (  0       )
#define EN_DUMP_REG_FILE_TX_BW_CAL_DONE       (  0       )
#define EN_DUMP_REG_FILE_TX_DC_CAL_PREPARE    (  0       )
#define EN_DUMP_REG_FILE_TX_DC_CAL_DONE       (  0       )
#define EN_DUMP_REG_FILE_TX_IQ_CAL_PREPARE    (  0       )
#define EN_DUMP_REG_FILE_TX_IQ_CAL_DONE       (  0       )
#define EN_DUMP_REG_FILE_TX_LOL_CAL_PREPARE   (  0       )
#define EN_DUMP_REG_FILE_TX_LOL_CAL_DONE      (  0       )
#define EN_DUMP_REG_FILE_RX_BW_CAL_PREPARE    (  0       )
#define EN_DUMP_REG_FILE_RX_BW_CAL_DONE       (  0       )
#define EN_DUMP_REG_FILE_RX_DC_CAL_PREPARE    (  0       )
#define EN_DUMP_REG_FILE_RX_DC_CAL_DONE       (  0       )
#define EN_DUMP_REG_FILE_RX_IQ_CAL_PREPARE    (  0       )
#define EN_DUMP_REG_FILE_RX_IQ_CAL_DONE       (  0       )
#define EN_DUMP_REG_FILE_ENSM_PREPARE         (  0       )
#define EN_DUMP_LUT_FILE_ENSM_PREPARE         (  0       )
#define EN_DUMP_LUT_FILE_ENSM_CURRENT         (  0       )
#define EN_DUMP_ALL_CALIBRATION_RESULT        (  0       )
#define EN_DUMP_LOG_FILE_ALL                  (  0       )

#include <stdint.h>

#ifdef HC32F460
#elif GC080X_USE_HW_PLATFORM == 1
#else
#endif

typedef enum ENA_E{
    ENA_OFF = 0,
    ENA_ON  = 1
}ena_e;

typedef enum XO_MUL_E
{
    XO_MUL_AUTO = 0,
    XO_MUL_1 = 1,
    XO_MUL_2 = 2,
    XO_MUL_4 = 4,
}xo_mul_e;

typedef enum FCAL_DIV_E
{
    FCAL_DIV_1 = 0,
    FCAL_DIV_2    ,
    FCAL_DIV_4
}fcal_div_e;

typedef enum CHIP_VERSION {
    CHIP_VERSION_D1      = 0,
    CHIP_VERSION_D2      = 1,
    CHIP_VERSION_E1      = 2,
    CHIP_VERSION_GSREDA1 = 3, // GC080X GSREDA1
    CHIP_VERSION_GSREDB1 = 4, // GC080X GSREDB1
    CHIP_VERSION_F1      = 5,
    CHIP_VERSION_F2      = 6
}chip_ver_e;

typedef enum DIG_IF_ENUM{
    CMOS_2R2T_SP_FDD_SDR=0, //0
    CMOS_2R2T_SP_FDD_DDR,   //1
    CMOS_2R2T_SP_TDD_SDR,   //2
    CMOS_2R2T_SP_TDD_DDR,
    CMOS_2R2T_DP_FDD_SDR,
    CMOS_2R2T_DP_FDD_DDR,
    CMOS_2R2T_DP_TDD_SDR,
    CMOS_2R2T_DP_TDD_DDR,
    LVDS_2R2T_DP_FDD_DDR,   //8
    LVDS_2R2T_DP_TDD_DDR,   //9
    CMOS_1R1T_SP_FDD_SDR,
    CMOS_1R1T_SP_FDD_DDR,
    CMOS_1R1T_SP_TDD_SDR,
    CMOS_1R1T_SP_TDD_DDR,
    CMOS_1R1T_DP_FDD_SDR,
    CMOS_1R1T_DP_FDD_DDR,
    CMOS_1R1T_DP_TDD_SDR,
    CMOS_1R1T_DP_TDD_DDR,
    LVDS_1R1T_DP_FDD_DDR,   //18
    LVDS_1R1T_DP_TDD_DDR    //19
}dig_if_e;

typedef enum RFFE_GAIN_E {
    RFFE_G0 = 0,
    RFFE_G1,
    RFFE_G2,
    RFFE_G3,
    RFFE_G4,
    RFFE_G5,
    RX_PORT_GAIN_MAX,           //total: 6 categorys (RX_PORT_G0~RX_PORT_G5)
} rxfe_gain_e;

typedef enum BBF_GAIN_E {
    BBF_G0 = 0,
    BBF_G1,
    BBF_G2,
    BBF_G3,
    BBF_G4,
    BBF_G5,
    BBF_G6,
    BBF_G7,
    BBF_G8,
    BBF_G9,
    BBF_G10,
    BBF_G11,
    BBF_G12,
} bbf_gain_e;

typedef enum RX_PORT_E {
    MIXAP_SE = 0,
    MIXAN_SE,
    MIXA_DIFF,

    MIXBP_SE,
    MIXBN_SE,
    MIXB_DIFF,

    MIXCP_SE,
    MIXCN_SE,
    MIXC_DIFF,
    TXMON,
    MIX_CNT,
} rx_port_e;

typedef enum TX_PORT_E {
    TX_PORT_A =0 ,
    TX_PORT_B
} tx_port_e;

typedef enum TRX_CHN_E {
    TRX_CHN1 = 0,
    TRX_CHN2    ,
    TRX_CH_CNT
} trx_chn_e;

typedef enum SX_SEL_E{
    SX_RX = 0,
    SX_TX
}sx_sel_e;

typedef enum SX_CFG_LUT_E{
    SX_CFG_LUT_FREF_SMALL = 0,
    SX_CFG_LUT_FREF_LARGE
}sx_cfg_lut_e;

typedef enum TRX_SEL_E {
    RX_DIR = 0,
    TX_DIR,
} trx_sel_e;

typedef enum BW_TYPE_E {
    BW_TYPE_0 = 0,
    BW_TYPE_1 = 1
} bw_type_e;

typedef enum BAND_TYPE_E {
    BAND_TYPE_0 = 0,
    BAND_TYPE_1,
} band_type_e;

typedef enum SX_FC_MODE_E {
    SX_FC_MODE_AUTO = 0,
    SX_FC_MODE_FORCE_OFF = 1,
    SX_FC_MODE_FORCE_ON  = 2
}sx_fc_mode_e;

typedef enum LUT_INDEX_E {
    MAIN_ENSM_LUT = 0,
    RX1_AGC_LUT      ,
    RX2_AGC_LUT      ,
    TXRX_IQ_LUT      ,
    SX_CONFIG_LUT    ,
    TX_GAIN_LUT      ,
    SX_CAL_LUT       ,
    TXLO_CAL_LUT     ,
    TRX_BW_LUT       ,
    RXIP2_CAL_LUT    ,
    TRX_BAND_LUT     ,
} lut_index_e;

typedef enum CHIP_MODE_E{
    CH1_FDD = 0      ,
    RX1_TX2_FDD      ,
    RX2_TX1_FDD      ,
    CH2_FDD          ,
    CH1_CH2_FDD      ,
    CH1_TDD          ,
    CH2_TDD          ,
    CH1_CH2_TDD      ,
} chip_mode_e;

typedef enum REG_BIT_E {
    BIT0 = 0         ,
    BIT1             ,
    BIT2             ,
    BIT3             ,
    BIT4             ,
    BIT5             ,
    BIT6             ,
    BIT7             ,
} reg_bit_e;

typedef enum IQ_SEL_E{
    SEL_I = 0,
    SEL_Q
}iq_sel_e;

typedef enum FCAL_TYPE_E{
    FCAL_HW = 0      ,
    FCAL_SW          ,
    FCAL_HW_SW       ,
}fcal_type_e;

typedef enum SX_FSM_MODE_E{
    NORMAL_LOCK = 0  ,
    FAST_LOCK        ,
}sx_fsm_mode_e;

typedef enum XO_TYPE_E {
    TCXO = 0,
    XTAL
}xo_type_e;

typedef enum ENSM_SUB_STATE_E {
    RXTX_FLUSH       ,
    STATE21          ,
    STATE20          ,
    STATE19          ,
    STATE18          ,
    STATE17          ,
    STATE16          ,
    STATE15_3        ,
    STATE15_2        ,
    STATE15_1        ,
    STATE14_3        ,
    STATE14_2        ,
    STATE14_1        ,
    STATE13          ,
    STATE12          ,
    STATE11          ,
    STATE10          ,
    STATE9           ,
    STATE8           ,
    STATE7           ,
    STATE6           ,
    STATE5           ,
    STATE4           ,
    STATE3           ,
    STATE2           ,
    STATE1           ,
    STATE0
} ensm_sub_state_e;

typedef enum LO_SELECT_MODE_E{
    LO_AUTO_SEL   = 0,
    LO_FORCE_DIFF,
    LO_FORCE_SAME
}lo_hybrid_mode_e;

typedef enum ENSM_STATE_E {
    WAIT  = 0,
    ALERT = 1,
    FDD   = 2,
    TDD_RX= 3,
    TDD_TX= 4,
    FLUSH
} ensm_state_e;

typedef enum ENSM_CTRL_MODE_E {
    ENSM_SWITCH_VIA_SPI        = 0,
    ENSM_SWITCH_VIA_WIRE_LEVEL = 1,
    ENSM_SWITCH_VIA_WIRE_PULSE = 2
} ensm_ctrl_mode_e;

typedef enum DFT_NUM_E {
    GC_DFT_LEN_256 =0,
    GC_DFT_LEN_512   ,
    GC_DFT_LEN_1024  ,
    GC_DFT_LEN_2048
}dft_num_e;

typedef enum DFT_COH_E {
    GC_DFT_NUM_1 =0  ,
    GC_DFT_NUM_2     ,
    GC_DFT_NUM_4     ,
    GC_DFT_NUM_8     ,
    GC_DFT_NUM_16    ,
    GC_DFT_NUM_32    ,
    GC_DFT_NUM_64    ,
    GC_DFT_NUM_128
}dft_coh_e;

typedef enum LDO_CAL_MODULE_E{
    LDO_SXLF  = 0,
    LDO_SYSPLL,
    LDO_TXABB ,
    LDO_TXDAC ,
    LDO_TXFE  ,
    LDO_TXSX  ,
    LDO_RXFE  ,
    LDO_RXSX  ,
    LDO_MDIG
}ldo_cal_module_e;

typedef enum DEBUG_MODULE_E{
    GC080X_DBG_R_CAL         =  0,
    GC080X_DBG_LDO_CAL       =  1,
    GC080X_DBG_SX_RANGE_CAL  =  2,
    GC080X_DBG_SX_LOCK_CAL   =  3,
    GC080X_DBG_TX_DAC_CAL    =  4,
    GC080X_DBG_TX_BW_CAL     =  5,
    GC080X_DBG_TX_DC_CAL     =  6,
    GC080X_DBG_TX_IQ_CAL     =  7,
    GC080X_DBG_TX_LOL_CAL    =  8,
    GC080X_DBG_RX_BW_CAL     =  9,
    GC080X_DBG_RX_DC_CAL     = 10,
    GC080X_DBG_RX_IQ_CAL     = 11,
}debug_module_e;

// struct
typedef struct tag_dft_cfg
{
    iq_sel_e  dft_iq_sel[2] ;
    uint32_t  cos_value[2]  ;
    uint32_t  sin_value[2]  ;
    dft_num_e dft_num       ;
    dft_coh_e coh_num       ;
}dft_cfg_t;

typedef struct tag_dft_rpt
{
    int32_t dft_0_i      ;
    int32_t dft_0_q      ;
    int32_t dft_1_i      ;
    int32_t dft_1_q      ;
    int32_t dft_shift    ;
}dft_rpt_t;

typedef struct FCAL_SW_CFG_T
{
    uint16_t scap_min     ;
    uint16_t scap_max     ;
    uint16_t scap_cnt     ;
}fcal_sw_cfg_t;

typedef struct FCAL_SW_RPT_T
{
    uint16_t scap         ;
    uint8_t  flag_fcal_ok ;
}fcal_sw_rpt_t;

typedef enum SX_FXO_TWIN_E
{
    FXO_TWIN_32 = 0,
    FXO_TWIN_64   ,
    FXO_TWIN_128  ,
    FXO_TWIN_256  ,
}sx_fxo_twin_e;

typedef enum SCAP_SEL_E
{
    FROM_HW_FCAL = 0 ,
    FROM_SPI         ,
    FROM_SCAP_LUT
}scap_sel_e;

typedef enum SX_FXO_TSU_E
{
    FXO_TSU_64 = 0,
    FXO_TSU_128   ,
    FXO_TSU_256   ,
    FXO_TSU_512   ,
}sx_fxo_tsu_e;

typedef struct LOCK_DET_CFG_T
{
    uint16_t vol_low_limit  ;
    uint16_t vol_high_limit ;
}lock_det_cfg_t;

typedef struct LOCK_DET_RPT_T
{
    uint8_t  flg_lock;
    uint16_t voltage ;
}lock_det_rpt_t;

typedef struct sx_lock_man_cfg_t
{
    sx_sel_e        sx_sel            ;
    chip_ver_e      chip_ver          ;
    uint32_t        dev_freq          ;
    uint32_t        ref_freq          ;
    ena_e           lock_check        ;
    uint64_t        target_flo        ;
    uint64_t        fvco_min          ;
    sx_fxo_twin_e   fxo_twin          ;
    sx_fxo_tsu_e    fxo_tsu           ;
    fcal_type_e     fcal_type         ;
    fcal_sw_cfg_t   fcal_sw_cfg       ;
    lock_det_cfg_t  lock_det_cfg      ;
    uint8_t         fvco_index_min    ;
    uint8_t         fvco_iptat_min    ;
    int8_t          temper            ;
}sx_lock_man_cfg_t;

typedef struct STS_SX_T{
    ena_e           manual_ena       ;
    trx_sel_e       trx_sel          ;
    uint64_t        vco_freq         ;
    uint64_t        lo_freq          ;
    uint8_t         lo_div           ;

    uint16_t        scap             ;
    sx_fxo_twin_e   twin             ;
    sx_fxo_tsu_e    tsu              ;
    ena_e           frac_mmd         ;
    uint8_t         flag_use_sw_cal  ;
    scap_sel_e      scap_sel         ;
    ena_e           fc_ena           ;

    uint8_t         mmd_set   [5 ]   ;
    uint8_t         fcal_tcnt [2 ]   ;
    uint8_t         sx_config [10]   ;
    uint8_t         fvco_index       ;
}sts_sx_t;

typedef struct sx_lock_fsm_cfg_t
{
    sx_sel_e        sx_sel           ;
    chip_ver_e      chip_ver         ;
    uint32_t        dev_freq         ;
    uint32_t        ref_freq         ;
    uint64_t        target_flo       ;
    uint64_t        fvco_min         ;
    sx_fxo_twin_e   fxo_twin         ;
    sx_fxo_tsu_e    fxo_tsu          ;
    sx_fsm_mode_e   sx_fsm_mode      ;
    uint16_t        scap_known       ;
    int8_t          temper           ;
    uint8_t         fvco_index_min   ;
    uint8_t         fvco_iptat_min   ;
}sx_lock_fsm_cfg_t;

#if EN_TX_FULL_GAIN_WITH_DIG==1
typedef struct tx_full_atten_table_t{
    uint8_t  pa_index ;
    uint8_t  bb_index ;
    uint16_t dig_f8b_0;
    uint16_t dig_f8b_1;
}tx_full_atten_table_t;
#else
typedef struct tx_full_atten_table_t{
    uint8_t pa_index;
    uint8_t bb_index;
}tx_full_atten_table_t;
#endif

typedef struct TX_GCTRL_CFG_T{
    uint8_t  init_pa_index   ;
    uint8_t  init_bb_index   ;
    uint16_t init_dig_index_0;
    uint16_t init_dig_index_1;
}tx_gctrl_cfg_t;

typedef struct GCTRL_SETUP_DELAY_CFG_T {
    // GCTRL_SETUP_DELAY_CFG
    uint8_t cfg_init_setting_delay;
    uint8_t cfg_pdt_setting_delay;
    uint8_t cfg_hbf_setting_delay;
} gctrl_setup_delay_cfg_t;

typedef struct GCTRL_EXT_LNA_CFG_T {
    // GCTRL_EXT_LNA_CFG
    uint8_t cfg_split_ext_lna_force_ena  ;
    uint8_t cfg_split_ext_lna_force_index;
    uint8_t cfg_split_ext_lna_polarity   ;
    uint8_t cfg_split_ext_lna_inc_th     ;
    uint8_t cfg_split_ext_lna_dec_th     ;
    uint8_t cfg_split_ext_lna_ena        ;
    uint8_t cfg_split_ext_lna_db         ;
} gctrl_ext_lna_cfg_t;

typedef struct GCTRL_FULL_TABLE_T {
    uint8_t   init_index                 ;
    uint8_t   max_index                  ;
    const     uint8_t * content                    ;
} gctrl_full_table_cfg_t;

typedef struct GCTRL_SPLIT_TABLE_CFG_T {
    //GCTRL_SPLIT_TABLE_CFG
    uint8_t cfg_split_lna_index_limit    ;
    uint8_t cfg_split_lmt_index_limit    ;
    uint8_t cfg_split_init_lna_index     ;
    uint8_t cfg_split_init_lmt_index     ;
    uint8_t cfg_split_init_lpf_index     ;
} gctrl_split_table_cfg_t;

typedef struct GCTRL_DAGC_CFG_T {
    // GCTRL_DIG_AGC_ENA
    uint8_t cfg_digital_gain_ena         ;
    uint8_t cfg_digital_max_index        ;
    uint8_t cfg_digital_init_index       ;
} gctrl_dagc_cfg_t;

typedef struct GCTRL_HBF_LOW_PWR_CFG_T {
    uint8_t cfg_hbf_low_pwr_ena;
    uint8_t cfg_hbf_low_pwr_th;   // unit 0.5dB
    uint8_t cfg_hbf_low_pwr_meas_num;
} gctrl_hbf_low_pwr_cfg_t;

typedef struct GCTRL_HBF_PWR_MEAS_CFG_T {
    // GCTRL_HBF_PWR_MEAS_CFG
    uint8_t cfg_hbf_avp_ena;
    uint8_t cfg_hbf_avp_meas_num;
} gctrl_hbf_pwr_meas_cfg_t;

typedef struct GCTRL_HBF_OVF_DET_CFG_T {
    // GCTRL_HBF_OVF_DET_CFG
    uint8_t cfg_hbf_ovf_ena                         ;      // digital overflow detection
    uint8_t cfg_hbf_ovf_exceed_threshold;
} gctrl_hbf_ovf_det_cfg_t;

typedef struct GCTRL_LMT_PEAK_DET_CFG_T {
    // GCTRL_ANA_PEAK_DET_CFG
    uint8_t cfg_lmt_setting_counter                 ;
    uint8_t cfg_lmt_overload_ena                    ;
    uint8_t cfg_lmt_prevent_inc_ena                 ;
    uint8_t cfg_lmt_underload_ena                   ;
    uint8_t cfg_lmt_overload_threshold              ;
    uint8_t cfg_lmt_prevent_inc_threshold           ;
    uint8_t cfg_lmt_underload_threshold             ;
    uint8_t cfg_lmt_overload_exceed_counter         ;
    uint8_t cfg_lmt_prevent_exceed_counter          ;
    uint8_t cfg_lmt_underload_exceed_counter        ;
    uint8_t cfg_lmt_overload_power_coeff            ;
    uint8_t cfg_lmt_underload_power_coeff           ;
} gctrl_lmt_peak_det_cfg_t;

typedef struct GCTRL_ADC_PEAK_DET_CFG_T {
    // GCTRL_ADC_PEAK_DET_CFG
    uint8_t cfg_adc_overload_lg_ena                 ;
    uint8_t cfg_adc_overload_sm_ena                 ;
    uint8_t cfg_adc_prevent_inc_ena                 ;
    uint8_t cfg_adc_underload_ena                   ;
    uint8_t cfg_adc_overload_lg_threshold           ;
    uint8_t cfg_adc_overload_sm_threshold           ;
    uint8_t cfg_adc_prevent_inc_threshold           ;
    uint8_t cfg_adc_underload_threshold             ;
    uint8_t cfg_adc_overload_lg_exceed_counter      ;
    uint8_t cfg_adc_overload_sm_exceed_counter      ;
    uint8_t cfg_adc_prevent_inc_exceed_counter      ;
    uint8_t cfg_adc_underload_exceed_counter        ;
    uint8_t cfg_adc_overload_power_coeff            ;
    uint8_t cfg_adc_underload_power_coeff           ;
} gctrl_adc_peak_det_cfg_t;

typedef enum _RX_GCTRL_TABLE_E
{
    RX_GCTRL_FULL_TABLE  = 0,
    RX_GCTRL_SPLIT_TABLE
}rx_gctrl_table_e;

typedef enum GCTRL_MODE {
    MANUAL_CTRL,
    SLOW_ATTACK,
    FAST_ATTACK,
    ANALOG_CTRL
} rx_gctrl_mode_e;

typedef struct GCTRL_BASIC_CFG_T {
    // GCTRL_BASIC_CFG
    rx_gctrl_table_e cfg_gain_table_mode                     ;  // 0 fulltable | 1 split table
    rx_gctrl_mode_e  cfg_agc_mode                            ;  // 0 mgc | 1 slow | 2 fast
} gctrl_basic_cfg_t;

typedef struct GCTRL_SLOW_AGC_CFG_T {
    // GCTRL_SLOW_AGC_CFG
    uint8_t  cfg_slow_hbf_overflow_quick_resp        ;
    uint8_t  cfg_slow_lmt_overload_quick_resp        ;
    uint8_t  cfg_slow_lmt_underload_quick_resp       ;
    uint8_t  cfg_slow_adc_overload_lg_quick_resp     ;
    uint8_t  cfg_slow_adc_overload_sm_quick_resp     ;
    uint8_t  cfg_slow_adc_underload_quick_resp       ;
    uint8_t  cfg_slow_pdt_clear_mode                 ;
    uint8_t  cfg_slow_gain_update_mode_ena           ;
    uint32_t cfg_slow_gain_update_counter            ;
    uint8_t  cfg_slow_full_lmt_overload_step         ;
    uint8_t  cfg_slow_full_lmt_underload_step        ;
    uint8_t  cfg_slow_full_adc_overload_step         ;
    uint8_t  cfg_slow_full_adc_underload_step        ;
    uint8_t  cfg_slow_calc_time                      ;
    uint8_t  cfg_slow_full_hbf_overflow_step         ;
    uint8_t  cfg_slow_pin_sync_ena                   ;
    uint8_t  cfg_slow_outter_high_step               ;
    uint8_t  cfg_slow_inner_high_step                ;
    uint8_t  cfg_slow_outter_low_step                ;
    uint8_t  cfg_slow_inner_low_step                 ;
    uint8_t  cfg_slow_split_lmt_dec_step             ;
    uint8_t  cfg_slow_split_lpf_dec_step             ;
    uint8_t  cfg_slow_split_dig_dec_step             ;
    uint8_t  cfg_slow_split_lmt_inc_step             ;
    uint8_t  cfg_slow_split_lpf_inc_step             ;
    uint8_t  cfg_slow_outter_high_th                 ;
    uint8_t  cfg_slow_outter_low_th                  ;
    uint8_t  cfg_slow_inner_high_th                  ;
    uint8_t  cfg_slow_inner_low_th                   ;
} gctrl_slow_agc_cfg_t;

typedef struct GCTRL_FAST_AGC_CFG_T {
    // GCTRL_FAST_AGC_CFG
    uint8_t cfg_fast_calc_time                      ;
    uint8_t cfg_fast_s1_exit_counter                ;
    uint8_t cfg_fast_s1_full_large_dec_step         ;
    uint8_t cfg_fast_s1_full_medium_dec_step        ;
    uint8_t cfg_fast_s1_full_small_dec_step         ;
    uint8_t cfg_fast_s1_split_lmt_dec_step          ;
    uint8_t cfg_fast_s1_split_lpf_dec_step          ;
    uint8_t cfg_fast_s1_split_dig_dec_step          ;
    uint8_t cfg_fast_s2_adjustment_method           ;
    uint8_t cfg_fast_s2_lock_power_target           ;
    uint8_t cfg_fast_s2_max_inc_step                ;
    uint8_t cfg_fast_s2_limit_max_adj_step_ena      ;
    uint8_t cfg_fast_s2_to_s2a_mask                 ;
    uint8_t cfg_fast_s2_to_s2b_mask                 ;
    uint8_t cfg_fast_s2a_inc_step                   ;
    uint8_t cfg_fast_s2a_exit_counter               ;
    uint8_t cfg_fast_s2b_exit_counter               ;
    uint8_t cfg_fast_s2b_to_s2a_mask                ;
    uint8_t cfg_fast_s3_overrange_counter           ;
    uint8_t cfg_fast_s3_confirm_counter             ;
    uint8_t cfg_fast_s3_dec_step                    ;
    uint8_t cfg_fast_s3_to_s2a_mask                 ;
    uint8_t cfg_fast_s4_avp_meas_num                ;
    uint8_t cfg_fast_unlock_mode_energy_lost        ;
    uint8_t cfg_fast_unlock_mode_exist_rx           ;
    uint8_t cfg_fast_unlock_mode_pin_ena            ;
    uint8_t cfg_fast_unlock_mode_spi                ;
    uint8_t cfg_fast_set_gain_burst_start_sel       ;
    uint8_t cfg_fast_opt_gain_offset                ;
    uint8_t cfg_fast_dont_unlock_lmt_pdt_overload   ;
    uint8_t cfg_fast_dont_unlock_adc_pdt_overload_lg;
    uint8_t cfg_fast_dont_unlock_lmt_pdt_underload  ;
    uint8_t cfg_fast_dont_unlock_adc_pdt_underload  ;
    uint8_t cfg_fast_dont_unlock_energy_lost        ;
    uint8_t cfg_fast_dont_unlock_energy_boost       ;
    uint8_t cfg_fast_dont_unlock_pin_agcena         ;
    uint8_t cfg_fast_energy_lost_threshold_db       ;
    uint8_t cfg_fast_energy_boost_threshold_db      ;
    uint8_t cfg_fast_energy_change_exit_counter     ;
    uint8_t cfg_fast_gain_lock_hold_time            ;
} gctrl_fast_agc_cfg_t;

typedef struct GCTRL_MGC_CFGG_T {
    // MGC default SPI mode
    uint8_t cfg_mgc_mode;
    uint8_t cfg_mgc_adj_gain_pos_auto;
    uint8_t cfg_mgc_adj_gain_pos_lmt;
    uint8_t cfg_mgc_inc_step;
    uint8_t cfg_mgc_dec_step;
} gctrl_mgc_cfg_t;

typedef struct GCTRL_SPLIT_GAIN_T {
    uint8_t lna_index;
    uint8_t lmt_index;
    uint8_t lpf_index;
} gctrl_split_gain_t;

typedef struct GCTRL_GET_RPT_T {
    // GCTRL_FORCE_GAIN
    //uint8_t spi_read_pulse;// 0->1->0
    uint8_t                    adc_flg_overload_lg;
    uint8_t                    adc_flg_overload_sm;
    uint8_t                    lmt_flg_overload   ;
    uint8_t                    hbf_flg_overflow   ;
    uint8_t                    hbf_flg_low_power  ;
    uint8_t                    adc_flg_prevent_inc;
    uint8_t                    lmt_flg_prevent_inc;
    uint8_t                    lmt_flg_underload  ;
    uint8_t                    adc_flg_underload  ;
    uint16_t                   lmt_pdt_value      ;
    int8_t                     hbf_avp_0p5        ;
    gctrl_split_gain_t         split_gain         ;
    uint8_t                    dig_index          ;
    uint8_t                    full_gain          ;
} gctrl_get_rpt_t;

typedef struct GCTRL_CFG_T {
    gctrl_basic_cfg_t          basic           ;
    gctrl_setup_delay_cfg_t    delay           ;
    gctrl_ext_lna_cfg_t        ext_lna         ;
    gctrl_full_table_cfg_t     gain_full       ;
    gctrl_split_table_cfg_t    gain_split      ;
    gctrl_dagc_cfg_t           gain_digital    ;
    gctrl_lmt_peak_det_cfg_t   lmt_pdt         ;
    gctrl_adc_peak_det_cfg_t   adc_pdt         ;
    gctrl_hbf_pwr_meas_cfg_t   hbf_pwr         ;
    gctrl_hbf_ovf_det_cfg_t    hbf_ovf         ;
    gctrl_hbf_low_pwr_cfg_t    hbf_lpwr        ;
    gctrl_slow_agc_cfg_t       agc_slow        ;
    gctrl_fast_agc_cfg_t       agc_fast        ;
    gctrl_mgc_cfg_t            mgc             ;
} rx_gctrl_cfg_t;

typedef struct RF_CHIP_BW_CFG_T{
    uint32_t                   rx_ana_bw_hz    ;
    uint32_t                   tx_ana_bw_hz    ;
    uint32_t                   bb_sample_rate  ;
    const int16_t             *rx_fir_coeff[2] ;
    uint8_t                    rx_fir_tap_n    ;
    const int16_t             *tx_fir_coeff[2] ;
    uint8_t                    tx_fir_tap_n    ;
}cfg_bw_t;

typedef struct RF_CHIP_BW_STS_T{
    uint8_t                    rx_osr          ;
    uint8_t                    tx_osr          ;
    uint8_t                    adc_div_ratio   ;
    uint8_t                    dac_div_ratio   ;
}sts_bw_t;

typedef enum VDD_IF_E{
    VDD_INTERFACE_1P8V = 0,
    VDD_INTERFACE_2P5V = 1,
    VDD_INTERFACE_3P3V
}vdd_if_e;

typedef struct RF_CHIP_BASIC_CFG_T{
    chip_mode_e                mode                    ;
    vdd_if_e                   vdd_if                  ;
    dig_if_e                   dig_if                  ;
    uint32_t                   dev_freq                ;
    ensm_ctrl_mode_e           ensm_ctrl_mode          ;
    uint8_t                    init_bw_index           ;
    ensm_state_e               init_state              ;
    rx_port_e                  rx_port[2]              ;
    tx_port_e                  tx_port[2]              ;
    uint64_t                   rx_flo_hz               ;
    uint64_t                   tx_flo_hz               ;
    uint8_t                    bw_num                  ;
    cfg_bw_t                   bw_cfg [MAX_BW_NUM]     ;
    rx_gctrl_cfg_t             rx_gctrl_cfg            ;
    tx_gctrl_cfg_t             tx_gctrl_cfg            ;
}cfg_basic_t;

typedef struct RF_CHIP_ADVANCE_CFG_T{
    xo_mul_e                   xo_mul_num              ;
    lo_hybrid_mode_e           lo_hybrid_mode          ;
    fcal_type_e                sx_man_fcal_mode        ;
    sx_fsm_mode_e              sx_fsm_fcal_mode        ;
    ena_e                      force_rg_lut_algin      ;
    sx_fc_mode_e               sx_fc_mode              ;   // 0 auto | 1 calib use config 1 and final use config 1 | 1 calib use config 3 and final use config 2
}cfg_advance_t;

typedef struct RF_CHIP_CALIBR_RCAL_RPT_T{
    uint8_t                    flag                    ;
    uint8_t                    reg_val                 ;
}rpt_r_cal_t;

typedef struct RPT_LDO_CAL_T{
    uint8_t                    tx_sx_ldo_out           ;
    uint8_t                    rx_sx_ldo_out           ;
    uint8_t                    tx_fe_ldo_out           ;
    uint8_t                    rx_fe_ldo_out           ;
    uint8_t                    tx_dac_ldo_out          ;
    uint8_t                    rx_adc_ldo_out          ;
    uint8_t                    tx_abb_ldo_out          ;
    uint8_t                    syspll_ldo_out          ;
    uint8_t                    sx_lf_ldo_out           ;
    uint8_t                    sx_vco_ldo_out          ;
    uint8_t                    mdig_ldo_out            ;
}rpt_ldo_cal_t;

typedef struct RPT_SX_RANGE_CAL_T{
    uint64_t                   vco_min[2]              ;
    uint8_t                    fvco_index_min          ;
    uint8_t                    fvco_iptat_min          ;
}rpt_sx_range_cal_t;

typedef struct RPT_RX_IMB_CAL_T{
    uint8_t                    hg_imb          ;
    uint8_t                    lg_imb          ;
}rpt_rx_imb_cal_t;

typedef enum CALIB_ENA_E{
    CALIB_USE_DEFAULT_VAL = 0,
    CALIB_ENABLE          = 1,
    CALIB_USE_PRESET_VAL  = 2
}calib_ena_e;

typedef struct RF_CHIP_CALIBR_RCAL_CFG_T{
    calib_ena_e calib_ena                              ;
    uint8_t     average_num                            ;
}cfg_r_cal_t;

typedef struct CFG_LDO_CAL_T{
    calib_ena_e calib_ena     ;
    uint16_t    target_sxlf   ;
    uint16_t    target_syspll ;
    uint16_t    target_txabb  ;
    uint16_t    target_txdac  ;
    uint16_t    target_txfe   ;
    uint16_t    target_txsx   ;
    uint16_t    target_rxfe   ;
    uint16_t    target_rxsx   ;
    uint16_t    target_mdig   ;
}cfg_ldo_cal_t;

typedef struct CFG_SX_RANGE_CAL_T{
    calib_ena_e calib_ena;
}cfg_sx_range_cal_t;

typedef struct CFG_RX_DC_CAL_T{
    calib_ena_e calib_ena;
}cfg_rx_dc_cal_t;

typedef struct CFG_RX_IMB_CAL_T{
    calib_ena_e calib_ena;
}cfg_rx_imb_cal_t;

typedef struct CFG_RX_BW_CAL_T{
    calib_ena_e calib_ena;
}cfg_rx_bw_cal_t;

typedef struct CFG_RX_IQ_CAL_T{
    calib_ena_e calib_ena;
}cfg_rx_iq_cal_t;

typedef struct CFG_TX_DC_CAL_T{
    calib_ena_e calib_ena;
}cfg_tx_dc_cal_t;

typedef struct CFG_TX_DAC_CAL_T{
    calib_ena_e calib_ena;
}cfg_tx_dac_cal_t;

typedef struct CFG_TX_BW_CAL_T{
    calib_ena_e calib_ena;
}cfg_tx_bw_cal_t;

typedef struct CFG_TX_IQ_CAL_T{
    calib_ena_e calib_ena;
}cfg_tx_iq_cal_t;

typedef struct CFG_TX_LOL_CAL_T{
    calib_ena_e calib_ena;
}cfg_tx_lol_cal_t;

typedef struct RF_CHIP_CALIBR_CFG_T
{
    cfg_r_cal_t               cfg_r_cal       ;
    cfg_ldo_cal_t             cfg_ldo_cal     ;
    cfg_sx_range_cal_t        cfg_sx_range_cal;
    cfg_tx_bw_cal_t           cfg_tx_bw_cal   ;
    cfg_tx_dac_cal_t          cfg_tx_dac_cal  ;
    cfg_tx_dc_cal_t           cfg_tx_dc_cal   ;
    cfg_tx_iq_cal_t           cfg_tx_iq_cal   ;
    cfg_tx_lol_cal_t          cfg_tx_lol_cal  ;
    cfg_rx_dc_cal_t           cfg_rx_dc_cal   ;
    cfg_rx_bw_cal_t           cfg_rx_bw_cal   ;
    cfg_rx_imb_cal_t          cfg_rx_imb_cal  ;
    cfg_rx_iq_cal_t           cfg_rx_iq_cal   ;

}cfg_calibr_t;

typedef struct RF_CHIP_CFG_T{
    cfg_basic_t               cfg_basic       ;
    cfg_advance_t             cfg_advance     ;
    cfg_calibr_t              cfg_calib       ;
}chip_config_t;

typedef struct RPT_TX_BW_CAL{
    uint8_t                   cbq             ;
    uint8_t                   cc1             ;
    uint8_t                   cc2             ;

}rpt_tx_bw_cal_t;

typedef struct _RPT_TX_IQ_CAL_T{
    int32_t                   mag_ratio   [MAX_TX_BB_INDEX_USED_NUM];
    int32_t                   phg_error   [MAX_TX_BB_INDEX_USED_NUM];
}rpt_tx_iq_cal_t;

typedef struct RPT_TX_DC_CAL{
    int8_t                    tia_i       ;
    int8_t                    tia_q       ;
    int8_t                    bbf_i       ;
    int8_t                    bbf_q       ;
}rpt_tx_dc_cal_t;

typedef struct RPT_TX_LOL_CAL{
    int16_t                   dc_i        [MAX_TX_BB_INDEX_USED_NUM];
    int16_t                   dc_q        [MAX_TX_BB_INDEX_USED_NUM];
}rpt_tx_lol_cal_t;

typedef struct RPT_RX_DC_CAL_T{
    uint8_t                   tia_i       [6];
    uint8_t                   tia_q       [6];
    uint8_t                   bq_i        [6][13];
    uint8_t                   bq_q        [6][13];
}rpt_rx_dc_cal_t;

typedef struct RPT_RX_BW_CAL{
    uint16_t                  bbf_c_tune                      ;
}rpt_rx_bw_cal_t;

typedef struct RX_IQ_CAL_WORD_T
{
    uint16_t                  fiiq_real                       ;
    uint16_t                  fiiq_imag                       ;
    int16_t                   fdiq_coeff    [32]              ;
}rx_iq_cal_word_t;

typedef struct RPT_RX_IQ_CAL{
    int16_t                   mag_ratio     [16]              ;
    int16_t                   phg_error     [16]              ;
}rpt_rx_iq_cal_t;

typedef struct GC_CALIB_T
{
    rpt_r_cal_t               rpt_r_cal                       ;
    rpt_ldo_cal_t             rpt_ldo_cal                     ;
    rpt_sx_range_cal_t        rpt_sx_range_cal                ;
    rpt_tx_dc_cal_t           rpt_tx_dc_cal    [2]            ;
    rpt_tx_bw_cal_t           rpt_tx_bw_cal    [2][MAX_BW_NUM];
    rpt_tx_lol_cal_t          rpt_tx_lol_cal   [2][MAX_BW_NUM];
    rpt_tx_iq_cal_t           rpt_tx_iq_cal    [2][MAX_BW_NUM];
    rpt_rx_imb_cal_t          rpt_rx_imb_cal   [2]            ;
    rpt_rx_bw_cal_t           rpt_rx_bw_cal    [2][MAX_BW_NUM];
    rpt_rx_dc_cal_t           rpt_rx_dc_cal    [2][MAX_BW_NUM];
    rpt_rx_iq_cal_t           rpt_rx_iq_cal    [2][MAX_BW_NUM];
}chip_calib_t;

typedef enum TEST_MUX_STATUS_E{
    TMUX_IDLE     = 0,
    TMUX_RX_PDT      ,
    TMUX_TEMPER      ,
    TMUX_SX_LOCK
}tmux_status_e;

typedef struct GC_STATUS_T
{
    chip_ver_e                chip_ver                        ;
    uint8_t                   bw_index                        ;
    uint8_t                   band_index[2]                   ;
    uint8_t                   temper_coe                      ;
    uint64_t                  sys_vco                         ;
    sts_bw_t                  sts_bw[MAX_BW_NUM]              ;
    sts_sx_t                  sts_sx[2]                       ;
    uint32_t                  sts_sw                          ;
    int8_t                    temper                          ;
    tmux_status_e             sts_tmux                        ;
    uint32_t                  ref_freq                          ;    
}chip_status_t;

typedef struct RX_FAST_LOCK_CFG_REG
{
    uint8_t                   rx_band_reg[3];
}rx_fast_lock_cfg_regs;

typedef struct TX_FAST_LOCK_CFG_REG
{
    uint8_t                   tx_band_reg[24] ;
}tx_fast_lock_cfg_regs;

typedef struct SX_FAST_LOCK_CFG_REG
{
    uint8_t                   mmd_set   [5 ]  ;
    uint8_t                   fcal_tcnt [2 ]  ;
    uint8_t                   sx_config [10]  ;
}sx_fast_lock_cfg_regs;

#ifndef EXTDEF_PHY
typedef struct GC080X_PHY_T
{
    gc080x_handle_t           dev_handle                      ;
    chip_config_t             config                          ;
    chip_status_t             status                          ;
    chip_calib_t              calib                           ;
}gc080x_phy_t;

#endif

#define PHY_START                            ( 0x12345678 )
#define PHY_INIT_ING                         ( 0x23456789 )
#define PHY_INIT_OK                          ( 0x3456789A )

#define MHZ_TO_HZ                            (  1000000   )
#define XTAL_MAX_FREQ_100M_HZ                (100000000UL )
#define FREF_FREQ_90M_HZ                     ( 90000000UL )
                                             
#define XTAL_FREQ_10M_HZ                     ( 10000000UL )
#define XTAL_FREQ_45M_HZ                     ( 45000000UL )
#define NB_FREQ_1MHZ                         ( 1000000UL  )
#define CORDIC_BW_PHASE                      (    25      )
#define CORDIC_BW_SINE                       (    25      )
#define CORDIC_BW_KSCALE                     (    24      )
#define CORDIC_K_SCALE                       (  10188014  )

/************************************/
/* 1bit err 4bit module + 3bit submodule */
#define GC080X_OK                            (    0       )
// submodule
#define GC080X_ERR_PARA                      (   -127     )  // 0x81
#define GC080X_ERR_NUL_PTR                   (   -126     )  // 0x82
#define GC080X_ERR_SX_UNLOCK                 (   -125     )  // 0x83
#define GC080X_ERR_SPI                       (   -124     )  // 0x84
#define GC080X_ERR_RANGE_OUT                 (   -123     )  // 0x85
#define GC080X_ERR_TIME_OUT                  (   -122     )  // 0x86

// module
#define GC080X_ERR_UNDEFINED                 (   -128     )
#define GC080X_ERR_POR                       (   -120     )
#define GC080X_ERR_CONFIG                    (   -112     )
#define GC080X_ERR_R_CAL                     (   -104     )
#define GC080X_ERR_LDO_CAL                   (    -96     )
#define GC080X_ERR_SYSPLL_CAL                (    -88     )
#define GC080X_ERR_SX_RANGE_CAL              (    -80     )
#define GC080X_ERR_TX_BW_CAL                 (    -72     )
#define GC080X_ERR_TX_DC_CAL                 (    -64     )
#define GC080X_ERR_TX_IQ_CAL                 (    -56     )
#define GC080X_ERR_TX_LOL_CAL                (    -48     )
#define GC080X_ERR_RX_BW_CAL                 (    -40     )
#define GC080X_ERR_RX_DC_CAL                 (    -32     )
#define GC080X_ERR_RX_IQ_CAL                 (    -24     )

#define GC080X_CODE_LEVEL_SIZE_LIMIT          (   0       )
#define GC080X_CODE_LEVEL_NO_LIMIT            (   1       )

#ifndef M_PI
#define M_PI ( 3.14159265358979323846)
#endif


#endif /* GC080X_DEF_H_ */
