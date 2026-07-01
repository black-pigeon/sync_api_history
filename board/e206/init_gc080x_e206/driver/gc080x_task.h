/***************************************************************************//**
 *   @file   gc080x_task.h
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

#ifndef GC080X_TASK_H_
#define GC080X_TASK_H_
#include "./gc080x_hal.h"       

#ifdef __cplusplus
extern "C" {
#endif

int8_t api_auxadc_cal(gc080x_phy_t * dev_handle);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void gc080x_chip_reset        (gc080x_handle_t dev_handle, unsigned int wait_ms   );
int8_t gc080x_chip_por        (gc080x_handle_t dev_handle, uint16_t     max_try_times);
void gc080x_chip_manual_ena   (gc080x_handle_t dev_handle, ena_e        ena       );
void gc080x_chip_refclk_init  (gc080x_handle_t dev_handle, chip_ver_e   chip_ver , xo_type_e xo_type , xo_mul_e     xo_mul_num ,uint32_t dev_freq);
void gc080x_chip_afe_setup    (gc080x_handle_t dev_handle, chip_mode_e  chip_mode, dig_if_e  dig_if  , sx_fc_mode_e sx_fc_mode);
void gc080x_chip_dfe_setup    (gc080x_handle_t dev_handle, chip_mode_e  chip_mode, dig_if_e  dig_if);

#ifdef __cplusplus
}
#endif

typedef struct CHIP_ID_INFO {
    uint64_t    low_freq;
    uint64_t    high_freq;
    uint32_t    low_bandwidth;
    uint32_t    high_bandwidth;
    uint8_t     tx_num;
    uint8_t     rx_num;
    chip_ver_e  chip_ver;
} chip_info_t;

#ifdef __cplusplus
extern "C" {
#endif

#define EFUSE_KEY1        (0x9)  
#define EFUSE_KEY2         (0x7)  

#define VERIFY_ADDR            (0xED5)
#define VERIFY_OBF_OFFSET    (0x0D)

typedef enum EFUSE_VERIFY_BIT_TYPE{
     EFUSE_VERIFY_TRX_FREQ_TYPE = 7,
     EFUSE_VERIFY_TRX_BW_TYPE = 6,
     EFUSE_VERIFY_TRX_NUM_TYPE = 5,
} efuse_verify_bit_type_t;
int8_t gc080x_efuse_verify_info_get(gc080x_handle_t dev_handle, efuse_verify_bit_type_t verify_bit);
uint8_t deobfuscate_advanced(uint8_t obf_id);
uint8_t obfuscate_advanced(uint8_t chip_id);

int8_t gc080x_chip_cfg_chk   (gc080x_phy_t * phy                       );

void   gc080x_chip_lut_file_dump  (
    void          *   dev_handle   ,
    char          *   file_name    ,
    chip_mode_e       chip_mode    ,
    lo_hybrid_mode_e  lo_hybrid_mode,
    ena_e             sw_fcal      ,
    rx_port_e         rx_port[2]   ,
    uint8_t        bw_index     ,
    band_type_e       band_type    ,
    uint8_t           pa_index_num ,
    uint8_t           bb_index_num
);

#ifdef __cplusplus
}
#endif

typedef struct _INN_R_CAL_T{
    cfg_r_cal_t  cfg;
}inn_r_cal_t;

typedef struct _OUT_R_CAL_T{
    rpt_r_cal_t  rpt;
}out_r_cal_t;

#if R_CAL_DEBUG==1
#define R_CAL_DEBUG_PRINT_0() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_R_CAL)&0x1)==0x1)\
        {\
            gc080x_print("RCAL start \n");\
        }\
    }\
    while(0)

#define R_CAL_DEBUG_PRINT_1() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_R_CAL)&0x1)==0x1)\
        {\
            gc080x_print("A= %4d B=%4d | set_val=%4d cmp_out %d\n" ,A,B,tmp,cnt_one);\
        }\
    }\
    while(0)

#define R_CAL_DEBUG_PRINT_2() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_R_CAL)&0x1)==0x1)\
        {\
            gc080x_print("final set 0x%02x-%d\n",out->rpt.reg_val,out->rpt.reg_val);\
        }\
    }\
    while(0)

#else
#define R_CAL_DEBUG_PRINT_0() {}
#define R_CAL_DEBUG_PRINT_1() {}
#define R_CAL_DEBUG_PRINT_2() {}
#endif

#if EN_DUMP_REG_FILE_R_CAL_PREPARE==1
    #define DUMP_REG_FILE_R_CAL_PREPARE() \
    do \
    { \
        gc080x_chip_reg_to_file_dump(dev_handle,"v25_reg_r_cal_prepare.txt"); \
    }while(0)
#else
    #define DUMP_REG_FILE_R_CAL_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_R_CAL_DONE==1
    #define DUMP_REG_FILE_R_CAL_DONE() \
    do \
    { \
        gc080x_chip_reg_to_file_dump(dev_handle,"v25_reg_r_cal_done.txt"); \
    }while(0)
#else
    #define DUMP_REG_FILE_R_CAL_DONE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_PRT_R_CAL() \
    do \
    { \
        if(fp_calib!=NULL)\
        {\
            fprintf(fp_calib,"[rcal]\n"); \
            fprintf(fp_calib,"    %d\n\n",out->rpt.reg_val);\
        }\
    } \
    while(0)
#else
    #define DUMP_PRT_R_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_cm_r_cal(gc080x_handle_t dev_handle, inn_r_cal_t * cfg_r_cal , out_r_cal_t * out_r_cal);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_ensm_state_cfg(gc080x_handle_t dev_handle, sx_fsm_mode_e sx_fsm_mode);

#ifdef __cplusplus
}
#endif

typedef struct INN_LDO_CAL_T{
    uint16_t    target_sxlf   ;
    uint16_t    target_syspll ;
    uint16_t    target_txabb  ;
    uint16_t    target_txdac  ;
    uint16_t    target_txfe   ;
    uint16_t    target_txsx   ;
    uint16_t    target_rxfe   ;
    uint16_t    target_rxsx   ;
    uint16_t    target_mdig   ;
}inn_ldo_cal_t;

typedef struct OUT_LDO_CAL_T{
    rpt_ldo_cal_t rpt;
}out_ldo_cal_t;

#if LDO_CAL_DEBUG==1
    #define LDO_CAL_PRINT_0() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_LDO_CAL)&0x1)==0x1)\
            {\
                gc080x_print("ldo cal module %d , target %d\n",module,target);\
            }\
        }\
    while(0)
    #define LDO_CAL_PRINT_1() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_LDO_CAL)&0x1)==0x1)\
            {\
                gc080x_print("set_val %4d |auxadc_val : %d\n",\
                    tune_mid ,\
                    auxadc_val);\
            }\
        }\
        while(0)
    #define LDO_CAL_PRINT_2() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_LDO_CAL)&0x1)==0x1)\
            {\
                gc080x_print("final set %d \n", reg_val);\
            }\
        }\
        while(0)
#else
    #define LDO_CAL_PRINT_0() {}
    #define LDO_CAL_PRINT_1() {}
    #define LDO_CAL_PRINT_2() {}

#endif

#if EN_DUMP_REG_FILE_LDO_CAL_PREPARE==1
    #define DUMP_REG_FILE_LDO_CAL_PREPARE(module) \
    do\
    {\
        char file_name[100];\
        sprintf(file_name,"./v25_reg_ldo_cal_prepare_");\
        char module_name[50];\
        enum2str_ldo_cal_module_e(module,module_name);\
        strcat(file_name,module_name);\
        strcat(file_name,".txt");\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
    }\
    while(0)
#else
    #define DUMP_REG_FILE_LDO_CAL_PREPARE(module) {}
#endif

#if EN_DUMP_REG_FILE_LDO_CAL_DONE==1
    #define DUMP_REG_FILE_LDO_CAL_DONE() \
    do \
    { \
        gc080x_chip_reg_to_file_dump(dev_handle,"./v25_reg_ldo_cal_done.txt");\
    } \
    while(0)
#else
    #define DUMP_REG_FILE_LDO_CAL_DONE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_LDO_CAL() \
    do \
    { \
        if(fp_calib!=NULL)\
        {\
            fprintf(fp_calib,"[ldo cal]\n"); \
            fprintf(fp_calib,"    tx_sx : %d\n",out->rpt.tx_sx_ldo_out    );\
            fprintf(fp_calib,"    rx_sx : %d\n",out->rpt.rx_sx_ldo_out    );\
            fprintf(fp_calib,"    tx_fe : %d\n",out->rpt.tx_fe_ldo_out    );\
            fprintf(fp_calib,"    rx_fe : %d\n",out->rpt.rx_fe_ldo_out    );\
            fprintf(fp_calib,"    tx_dac: %d\n",out->rpt.tx_dac_ldo_out   );\
            fprintf(fp_calib,"    rx_adc: %d\n",out->rpt.rx_adc_ldo_out   );\
            fprintf(fp_calib,"    tx_abb: %d\n",out->rpt.tx_abb_ldo_out   );\
            fprintf(fp_calib,"    syspll: %d\n",out->rpt.syspll_ldo_out   );\
            fprintf(fp_calib,"    sx_lf : %d\n",out->rpt.sx_lf_ldo_out    );\
            fprintf(fp_calib,"    sx_vco: %d\n",out->rpt.sx_vco_ldo_out   );\
            fprintf(fp_calib,"    mdig  : %d\n",out->rpt.mdig_ldo_out     );\
            fprintf(fp_calib,"\n");\
        }\
    }while(0)
#else
    #define DUMP_RPT_LDO_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_ldo_cal         (gc080x_handle_t dev_handle, inn_ldo_cal_t   * cfg   , out_ldo_cal_t * rpt);
int8_t gc080x_ldo_cal_module  (gc080x_handle_t dev_handle, ldo_cal_module_e module , uint16_t        target , uint8_t * result);

#ifdef __cplusplus
}
#endif

typedef struct _INN_RX_BW_CAL_T
{ 
    trx_chn_e       chn           ;
    chip_mode_e     chip_mode     ;
    chip_ver_e      chip_ver      ;
    rx_port_e       rx_port       ;
    uint32_t        bb_sample_rate;
    uint32_t        bandwidth_hz  ;
    uint32_t        ref_freq      ;
    uint32_t        dev_freq      ;
    uint64_t        rx_flo        ;
    uint64_t        rx_fvco_min   ;
    int8_t          temper        ;
    uint8_t         fvco_index_min;
    uint8_t         fvco_iptat_min;
}inn_rx_bw_cal_t;

typedef struct _OUT_RX_RX_CAL_T
{
    rpt_rx_bw_cal_t rpt;
}out_rx_bw_cal_t;

#if RX_BW_CAL_DEBUG==1
    #define RX_BW_CAL_PRINT_0()                                    \
    do{                                                            \
        if(((g_sw_debug_ena>>GC080X_DBG_RX_BW_CAL)&0x1)==0x1)      \
        {\
            gc080x_print("rx bw cal \n");                             \
        }\
    }while(0)

    #define RX_BW_CAL_PRINT_1()                                    \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_RX_BW_CAL)&0x1)==0x1)      \
        {\
            gc080x_print("[band 1/64 powr : dbfs] %s\n",outval);      \
        }\
    }while(0)

    #define RX_BW_CAL_PRINT_2()                                    \
    do                                                             \
    {                                                              \
        if(((g_sw_debug_ena>>GC080X_DBG_RX_BW_CAL)&0x1)==0x1)      \
        {\
            fn_trans_float2char(dbfs_f8b_1, 16, 4, outval);        \
            gc080x_print("set_val %4d |dft val : %s\n",               \
                       set_val  ,                                  \
                       outval                                      \
            );                                                     \
        }\
    }while(0)

#else
    #define RX_BW_CAL_PRINT_0() {}
    #define RX_BW_CAL_PRINT_1() {}
    #define RX_BW_CAL_PRINT_2() {}
#endif

#if EN_DUMP_REG_FILE_RX_BW_CAL_PREPARE==1
    #define DUMP_REG_RX_BW_CAL_PREPARE() do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_rx_bw_cal_prepare");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"_rx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"_rx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);  \
    }while(0)
#else
    #define DUMP_REG_RX_BW_CAL_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_RX_BW_CAL_DONE==1
    #define DUMP_REG_RX_BW_CAL_DONE() do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_rx_bw_cal_done");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"_rx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"_rx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);  \
    }while(0)
#else
    #define DUMP_REG_RX_BW_CAL_DONE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_RX_BW_CAL() \
    do\
    {\
        if(fp_calib!=NULL)\
        {\
            fprintf(fp_calib,"[rx_bw_cal] : ");\
            if(inn->chn==TRX_CHN1) \
            {\
                fprintf(fp_calib,"rx1\n");\
            }\
            else\
            {\
                fprintf(fp_calib,"rx2\n");\
            }\
            int i;\
            uint8_t regs_val[13];\
            fn_caculate_rx_bandwidth_regs_val(inn->bandwidth_hz,regs_val);\
            regs_val[11] = (uint8_t)((min_val>>8)&0xFF) ;\
            regs_val[12] = (uint8_t)((min_val   )&0xFF) ;\
            for(i=0;i<13;i++)\
            {\
                fprintf(fp_calib,"    %2d 0x%02x\n",i,regs_val[i]);\
            }\
            fprintf(fp_calib,"\n");\
        }\
    }\
    while(0)
#else
    #define DUMP_RPT_RX_BW_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_rx_bw_cal     (gc080x_handle_t dev_handle , inn_rx_bw_cal_t * inn , out_rx_bw_cal_t * out);
int8_t gc080x_rx_bw_cal_scan(gc080x_handle_t dev_handle , inn_rx_bw_cal_t * inn );

#ifdef __cplusplus
}
#endif

typedef struct INN_RX_DC_CAL_T{
    trx_chn_e       chn                  ;
    rx_port_e       rx_port              ;
    uint8_t         tia_cal_th_G0_0p1    ;
    uint8_t         tia_cal_th_G1_0p1    ;
    uint8_t         tia_cal_th_G2_0p1    ;
    uint8_t         bq_cal_th_0p1        ;
    uint32_t        bandwidth            ;
    uint64_t        rf_flo               ;
    uint8_t         seg_num              ;
    uint8_t         write_to_lut         ;
    uint8_t         tia_cal_use_lpf_index;
}inn_rx_dc_cal_t;

typedef struct OUT_RX_DC_CAL_T{
    rpt_rx_dc_cal_t  rpt;
}out_rx_dc_cal_t;

typedef struct INN_RX_DC_ADJ_T{
    trx_chn_e       chn                  ;
    rx_port_e       rx_port              ;
    uint8_t         tia_sel              ;
    uint8_t         write_to_lut         ;
    uint8_t         lmt_index            ;
    uint8_t         lpf_index            ;
    uint8_t         ofst_word_i_init     ;
    uint8_t         ofst_word_q_init     ;
    uint16_t        threshold            ;
    uint16_t        seg_n                ;
    uint16_t        hold_n               ;
    uint16_t        slope                ;
}inn_rx_dc_adj_t;

typedef struct OUT_RX_DC_ADJ_T{
    uint8_t         ofst_word_i          ;
    uint8_t         ofst_word_q          ;
}out_rx_dc_adj_t;

int8_t gc080x_rx_dcc_v4(gc080x_handle_t dev_handle,inn_rx_dc_adj_t * inn,out_rx_dc_adj_t * out);

#if RX_DC_CAL_DEBUG==1
#define RX_DC_CAL_PRINT_0() \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_RX_DC_CAL)&0x1)==0x1)      \
        {\
            gc080x_print("  rx dc cal rx%d\n",inn->chn+1);\
        }\
    }while(0)

#define RX_DC_CAL_TIA_PRINT_0() \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_RX_DC_CAL)&0x1)==0x1)      \
        {\
            gc080x_print("    tia calib <%d-%d>\n",lmt_index, inn->tia_cal_use_lpf_index);\
        }\
    }while(0)

#define RX_DC_CAL_BQ_PRINT_0() \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_RX_DC_CAL)&0x1)==0x1)                                     \
        {\
            gc080x_print("    bq  calib <%d-%d>\n",lmt_index, lpf_index);                            \
        }\
    }while(0)

#define RX_DC_CAL_PRINT_UPDATE() \
    do{                                                                                           \
        if(((g_sw_debug_ena>>GC080X_DBG_RX_DC_CAL)&0x1)==0x1)                                     \
        {                                                                                         \
            if(tia_sel==1)                                                                        \
                gc080x_print("       tia ");                                                         \
            else                                                                                  \
                gc080x_print("       bq  ");                                                         \
            gc080x_print("update | DCI %-6.2f DCQ %-6.2f | %-4d %-4d %-4d %-4d ",                    \
                ((float)dc_offset_i)/ ((float)seg_n),                                             \
                ((float)dc_offset_q)/((float)seg_n),                                              \
                offset_i_old,                                                                      \
                offset_q_old,                                                                      \
                offset_i_new,                                                                       \
                offset_q_new);                                                                      \
            if(iter_cnt!=0)                                                                       \
            {                                                                                     \
                gc080x_print("| %-6.2f %-6.2f ",                                                     \
                     (((int)buffer[1].dc_word_i - (int)buffer[0].dc_word_i)==0)? -255:    (float)((int)buffer[1].dc_ofst_i - (int)buffer[0].dc_ofst_i ) / (float)((int)buffer[1].dc_word_i - (int)buffer[0].dc_word_i),\
                        (((int)buffer[1].dc_word_q - (int)buffer[0].dc_word_q)==0)? -255:    (float)((int)buffer[1].dc_ofst_q - (int)buffer[0].dc_ofst_q ) / (float)((int)buffer[1].dc_word_q - (int)buffer[0].dc_word_q)\
                );                                                                                \
            }                                                                                     \
            gc080x_print("\n");                                                                      \
        }                                                                                         \
    }                                                                                             \
    while(0)

#define RX_DC_CAL_PRINT_HOLD() \
    do{                                                                                           \
        if(((g_sw_debug_ena>>GC080X_DBG_RX_DC_CAL)&0x1)==0x1)                                     \
        {                                                                                         \
            if(tia_sel==1)                                                                        \
                gc080x_print("       tia ");                                                         \
            else                                                                                  \
                gc080x_print("       bq  ");                                                         \
            gc080x_print("hold   | DCI %-6.2f DCQ %-6.2f | %-4d %-4d          ",                     \
                ((float)dc_offset_i)/ ((float)seg_n),                                             \
                ((float)dc_offset_q)/ ((float)seg_n),                                             \
                offset_i_new,                                                                     \
                offset_q_new                                                                      \
            );                                                                                    \
            if(iter_cnt!=0)                                                                       \
            {                                                                                     \
                gc080x_print("| %-6.2f %-6.2f ",                                                     \
                (((int)buffer[1].dc_word_i - (int)buffer[0].dc_word_i)==0)? -255:    (float)((int)buffer[1].dc_ofst_i - (int)buffer[0].dc_ofst_i ) / (float)((int)buffer[1].dc_word_i - (int)buffer[0].dc_word_i),\
                (((int)buffer[1].dc_word_q - (int)buffer[0].dc_word_q)==0)? -255:    (float)((int)buffer[1].dc_ofst_q - (int)buffer[0].dc_ofst_q ) / (float)((int)buffer[1].dc_word_q - (int)buffer[0].dc_word_q)\
                );                                                                                \
            }                                                                                     \
            gc080x_print("\n");                                                                      \
            if(iter_cnt!=0)\
            {\
                gc080x_print("     |-- word_i new %6d old %6d | word_q new %6d old %6d \n",\
                          buffer[0].dc_word_i , buffer[0].dc_word_q,\
                          buffer[1].dc_word_i , buffer[1].dc_word_q);\
                gc080x_print("     |-- ofst_i new %6d old %6d | ofst_q new %6d old %6d \n",\
                          buffer[0].dc_ofst_i , buffer[0].dc_ofst_q,\
                          buffer[1].dc_ofst_i , buffer[1].dc_ofst_q);\
            }\
        }\
    }while(0)
        
#else
    #define RX_DC_CAL_PRINT_0()      {}
    #define RX_DC_CAL_TIA_PRINT_0()  {}
    #define RX_DC_CAL_PRINT_UPDATE() {}
    #define RX_DC_CAL_PRINT_HOLD()   {}
    #define RX_DC_CAL_BQ_PRINT_0()   {}
#endif

#if EN_DUMP_REG_FILE_RX_DC_CAL_PREPARE==1
    #define DUMP_REG_RX_DC_CAL_PREPARE() \
        do\
        {\
            char file_name[50];\
            strcpy(file_name,"./v25_reg_rx_dc_cal_prepare");\
            if(inn->chn==TRX_CHN1)\
            {\
                strcat(file_name,"_rx1.txt");\
            }\
            else\
            {\
                strcat(file_name,"_rx2.txt");\
            }\
            gc080x_print("dump reg file %s\n",file_name); \
            gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
        }while(0)
#else
    #define DUMP_REG_RX_DC_CAL_PREPARE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_RX_DC_CAL() \
    do\
    {\
        if(fp_calib!=NULL)\
        {\
            char enum_str[50];\
            int lmt_index;\
            int lpf_index;\
            fprintf(fp_calib,"[rx_dc_cal] :");\
            if(inn->chn==TRX_CHN1)\
            {\
                fprintf(fp_calib,"rx1 ");\
            }\
            else\
            {\
                fprintf(fp_calib,"rx2 ");\
            }\
            enum2str_rx_port_e(inn->rx_port,enum_str);\
            fprintf(fp_calib,"\n");\
            fprintf(fp_calib,"    tia i\n");\
            for(lmt_index=0;lmt_index<6;lmt_index++)\
            {\
                fprintf(fp_calib,"    ");\
                fprintf(fp_calib,"%2d %4d\n",lmt_index,out->rpt.tia_i[lmt_index]);\
            }\
            fprintf(fp_calib,"    tia q\n");\
            for(lmt_index=0;lmt_index<6;lmt_index++)\
            {\
                fprintf(fp_calib,"    ");\
                fprintf(fp_calib,"%2d %4d\n",lmt_index,out->rpt.tia_q[lmt_index]);\
            }\
            fprintf(fp_calib,"    bbf i\n");\
            for(lmt_index=0;lmt_index<=5;lmt_index++)\
            {\
                fprintf(fp_calib,"    ");\
                for(lpf_index=0;lpf_index<=12;lpf_index++)\
                {\
                    fprintf(fp_calib,"%4d ",out->rpt.bq_i[lmt_index][lpf_index]);\
                }\
                fprintf(fp_calib,"\n");\
            }\
            fprintf(fp_calib,"    bbf q\n");\
            for(lmt_index=0;lmt_index<=5;lmt_index++)\
            {\
                fprintf(fp_calib,"    ");\
                for(lpf_index=0;lpf_index<=12;lpf_index++)\
                {\
                    fprintf(fp_calib,"%4d ",out->rpt.bq_q[lmt_index][lpf_index]);\
                }\
                fprintf(fp_calib,"\n");\
            }\
            fprintf(fp_calib,"\n");\
        }\
    }while(0)
#else
    #define DUMP_RPT_RX_DC_CAL() {}

#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_rx_dc_cal                (gc080x_handle_t dev_handle       , inn_rx_dc_cal_t * inn , out_rx_dc_cal_t * out);
int8_t gc080x_rx_dc_tia_cal_slope_calc (uint64_t rf_flo , uint8_t lmt_index, uint8_t lpf_index, uint16_t *tia_cal_slope ,uint16_t *tia_cal_th);
int8_t gc080x_rx_dc_bq_cal_slope_calc(uint32_t bandwidth , uint16_t *bq_cal_scope , uint16_t *bq_cal_th);

#ifdef __cplusplus
}
#endif

typedef struct STS_RX_DC_TRACK_T{
    uint8_t lmt_index_curr;
    uint8_t lpf_index_curr;
    int16_t dig_i[6][13];
    int16_t dig_q[6][13];
}sts_rx_dc_track_t;

typedef struct CFG_RX_DC_TRACK_T{
    trx_chn_e  chn               ;
    uint32_t   rx_ana_bw_hz      ;
    uint32_t   wait_state_max_num;
}cfg_rx_dc_track_t;

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_rx_dc_track_act (gc080x_handle_t dev_handle , cfg_rx_dc_track_t * cfg , sts_rx_dc_track_t * sts);
void   gc080x_rx_dc_track_init(sts_rx_dc_track_t * sts);

#ifdef __cplusplus
}
#endif

typedef struct _INN_RX_IQ_CAL_T{
    trx_chn_e        chn             ;
    chip_mode_e      chip_mode       ;
    lo_hybrid_mode_e lo_hybrid_mode  ;
    chip_ver_e       chip_ver        ;
    uint32_t         dev_freq        ;
    uint32_t         ref_freq        ;
    rx_port_e        rx_port         ;
    uint32_t         bb_sample_rate  ;
    uint32_t         bandwidth       ;
    uint64_t         rx_flo          ;
    uint64_t         tx_fvco_min     ;
    uint64_t         rx_fvco_min     ;
    int8_t           temper          ;
    uint8_t          fvco_index_min  ;
    uint8_t          fvco_iptat_min  ;
}inn_rx_iq_cal_t;

typedef struct _OUT_RX_IQ_CAL_T{
    rpt_rx_iq_cal_t rpt             ;
}out_rx_iq_cal_t;

int8_t gc080x_rx_iq_cal(gc080x_handle_t dev_handle , inn_rx_iq_cal_t * cfg, out_rx_iq_cal_t * rpt);
#if RX_IQ_CAL_DEBUG==1
    #define RX_IQ_CAL_PRINT_0() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_RX_IQ_CAL)&0x1)==0x1)              \
            {\
                gc080x_print("RX IQ CAL\n");     \
            }\
        }while(0)

    #define RX_IQ_CAL_PRINT_1() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_RX_IQ_CAL)&0x1)==0x1)             \
            {\
                char           print_str[50];                                 \
                gc080x_print("  freq %2d",0);                                    \
                fn_trans_float2char(dbfs_f24b[0], 16,4, print_str);           \
                gc080x_print(" %s ",print_str);                                  \
                fn_trans_float2char(mag_ratio[0], 24,4, print_str);           \
                gc080x_print(" %s ",print_str);                                  \
                fn_trans_float2char(phg_error[0]*360, 24,4, print_str);       \
                gc080x_print(" %s \n",print_str);                                \
            }\
        }while(0)

    #define RX_IQ_CAL_PRINT_2() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_RX_IQ_CAL)&0x1)==0x1)              \
            {\
                char           print_str[50];                                  \
                gc080x_print("  freq %2d :",freq_idx);                            \
                fn_trans_float2char(dbfs_f24b[freq_idx], 16,4, print_str);     \
                gc080x_print(" %s ",print_str);                                   \
                fn_trans_float2char(mag_ratio[freq_idx], 24,4, print_str);     \
                gc080x_print(" %s ",print_str);                                   \
                fn_trans_float2char(phg_error[freq_idx]*360, 24,4, print_str); \
                gc080x_print(" %s \n",print_str);                                 \
            }\
        }while(0)
#else
    #define RX_IQ_CAL_PRINT_0() {}
    #define RX_IQ_CAL_PRINT_1() {}
    #define RX_IQ_CAL_PRINT_2() {}
#endif

#if EN_DUMP_REG_FILE_RX_IQ_CAL_PREPARE==1
    #define DUMP_REG_RX_IQ_CAL_PREPARE() do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_rx_iq_cal_prepare");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"_rx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"_rx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);  \
    }while(0)
#else
    #define DUMP_REG_RX_IQ_CAL_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_RX_IQ_CAL_DONE==1
    #define DUMP_REG_RX_IQ_CAL_DONE() do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_rx_iq_cal_done");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"_rx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"_rx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);  \
    }while(0)
#else
    #define DUMP_REG_RX_IQ_CAL_DONE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_RX_IQ_CAL() \
    do\
    {\
        if(fp_calib!=NULL)\
        {\
            char print_str[24];\
            uint8_t freq_idx;\
            fprintf(fp_calib,"[rx_iq_cal] :");\
            if(inn->chn==TRX_CHN1)\
            {\
                fprintf(fp_calib,"rx1\n");\
            }\
            else\
            {\
                fprintf(fp_calib,"rx2\n");\
            }\
            fprintf(fp_calib,"    ");\
            for(freq_idx=0;freq_idx<freq_num;freq_idx++)\
            {\
                fn_trans_float2char(mag_ratio_orig[freq_idx], 24,4, print_str);   \
                fprintf(fp_calib,"%s ",print_str);\
            }\
            fprintf(fp_calib,"\n");\
            fprintf(fp_calib,"    ");\
            for(freq_idx=0;freq_idx<freq_num;freq_idx++)\
            {\
                fn_trans_float2char(phg_error_orig[freq_idx]*360, 24,4, print_str);   \
                fprintf(fp_calib,"%s ",print_str);\
            }\
            fprintf(fp_calib,"\n\n");\
        }\
    }while(0)
#else
    #define DUMP_RPT_RX_IQ_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void fn_rx_iq_cal_coe_calc       ( int32_t * mag_ratio, int32_t * phg_error , uint32_t freq_num,int16_t  mag_ratio_intp[16], int16_t phg_error_intp[16], rx_iq_cal_word_t * word);
void fn_rx_qec_fiiq_iqerr_to_word(int16_t mag_ratio_s16, int16_t phg_error_s16, uint16_t *fiiq_real, uint16_t *fiiq_imag);
void fn_rx_qec_fdiq_iqerr_to_word(
        int16_t   mag_ratio_s16[16],
        int16_t   phg_error_s16[16],
        int16_t   fdiq_imag[32]
);
int8_t fn_rx_qec_fdiq_iqerr_interpo(int32_t * mag_ratio, int32_t * phg_error, uint8_t compen_num, int32_t mag_ratio_calc[16], int32_t phg_ratio_calc[16]);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int32_t gc080x_rx_iq_track_act(gc080x_handle_t dev_handle, trx_chn_e chn, int32_t g_dbfs_th);

#ifdef __cplusplus
}
#endif

#if SX_LOCK_DEBUG==1
    #define SX_LOCK_PRINT_0() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                             \
            {                                                                                                   \
                char print_str[20];                                                                             \
                gc080x_print("trx_sel       %s\n"       ,enum2str_sx_sel_e(cfg->sx_sel,print_str)        );     \
                gc080x_print("chip_ver      %d\n"       ,cfg->chip_ver      );                                  \
                gc080x_print("ref_freq      %d\n"       ,cfg->ref_freq      );                                  \
                gc080x_print("lock_check    %d\n"       ,cfg->lock_check    );                                  \
                gc080x_print("dev_freq      %d\n"       ,cfg->dev_freq     );                                    \
                gc080x_print("target_flo    %"PRIu64"\n",cfg->target_flo    );                                  \
                gc080x_print("fvco_min      %"PRIu64"\n",cfg->fvco_min      );                                  \
                gc080x_print("fxo_twin      %d\n"       ,cfg->fxo_twin      );                                  \
                gc080x_print("fxo_tsu       %d\n"       ,cfg->fxo_tsu       );                                  \
                gc080x_print("fcal_type     %d\n"       ,cfg->fcal_type     );                                  \
            }                                                                                                   \
        }while(0)
    #define SX_LOCK_PRINT_1()                                                                                   \
        do{                                                                                                     \
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                             \
            {                                                                                                   \
                char err_char[100];                                                                             \
                gc080x_print("lo_div        %d\n",lo_div);                                                      \
                gc080x_print("fvco          %" PRIu64 "\n",fvco);                                               \
                gc080x_print("fvco_index    %d\n",fvco_index);                                                  \
                gc080x_print("iptat          0x%02x\n",sx_config_val[6]);                                       \
                gc080x_print("scap          %d\n",sts->scap);                                                   \
                sprintf( err_char ,"hw cal:%s\n",                                                               \
                         (lock_rpt.flg_lock==1)?"locked":"unlocked");                                           \
                gc080x_print(err_char);                                                                         \
            }                                                                                                   \
          }while(0)
    #define SX_LOCK_PRINT_2() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                          \
            {\
                gc080x_print("--------------------------------------set_trx_lo end---------------------------------------------------\n");\
            }\
        }while(0)
#else
    #define SX_LOCK_PRINT_0() {}
    #define SX_LOCK_PRINT_1() {}
    #define SX_LOCK_PRINT_2() {}
#endif

#if SX_LOCK_DEBUG==1
    #define SX_SW_CAL_PRINT_0() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                          \
            {\
                gc080x_print("sw scap search:\n");\
            }\
        }while(0)
    #define SX_SW_CAL_PRINT_1() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                          \
            {\
                gc080x_print("    1.scap=%4d voltage=%4d \n", scap,lock_det_rpt.voltage  );\
            }\
          }while(0)
    #define SX_SW_CAL_PRINT_2() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                          \
            {\
                gc080x_print("    2.scap=%4d voltage=%4d \n", scap , lock_det_rpt.voltage );\
            }\
        }while(0)
    #define SX_SW_CAL_PRINT_3() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                          \
            {\
                gc080x_print("    3.scap=%4d voltage=%4d \n", scap , lock_det_rpt.voltage );\
            }\
        }while(0)
    #define SX_SW_CAL_PRINT_4() \
        do{\
            if(((g_sw_debug_ena>>GC080X_DBG_SX_LOCK_CAL)&0x1)==0x1)                                          \
            {\
                gc080x_print("    4.final scap: %4d\n",final_val);\
            }\
        }while(0)
#else
    #define SX_SW_CAL_PRINT_0() {}
    #define SX_SW_CAL_PRINT_1() {}
    #define SX_SW_CAL_PRINT_2() {}
    #define SX_SW_CAL_PRINT_3() {}
    #define SX_SW_CAL_PRINT_4() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t  gc080x_sx_lock               (gc080x_handle_t dev_handle , sx_lock_man_cfg_t  * cfg     , sts_sx_t       * sx_status);
int8_t  gc080x_sx_lock_chk           (gc080x_handle_t dev_handle , sx_sel_e             sx_sel  , lock_det_cfg_t * cfg     , lock_det_rpt_t *rpt);
void    gc080x_sx_lock_ensm_cfg      (gc080x_handle_t dev_handle , sx_lock_fsm_cfg_t  * cfg     , sts_sx_t       * sx_status);
void    gc080x_sx_ivco_temper_update (gc080x_handle_t dev_handle , chip_ver_e chip_ver);
uint32_t fn_sx_fref_calc          (uint32_t dev_freq_hz, xo_mul_e           xo_mul_num);

#ifdef __cplusplus
}
#endif

typedef struct SX_RANGE_CAL_SAVE_REGS_T
{
    uint8_t sxtrx_ctrl_reg_22_bak    ;
    uint8_t sxtrx_ctrl_reg_12_bak    ;
    uint8_t sxtrx_ctrl_reg_1_bak     ;
    uint8_t sxtrx_fcal_ctrl_reg_0_bak;
    uint8_t sx_ctrl_reg_6_bak        ;
    uint8_t syspll_reg_0_bak         ;
    uint8_t syspll_reg_2_bak         ;
    uint8_t ldo_reg_26_bak           ;
    uint8_t cm_reg_1_bak             ;
    uint8_t sxtrx_ctrl_reg_14_bak    ;
}sx_range_cal_save_reg_t;

typedef struct _INN_SX_RANGE_CAL_
{
    chip_ver_e           chip_ver    ;
    uint32_t             dev_freq    ;
}inn_sx_range_cal_t;

typedef struct _OUT_SX_RANGE_CAL_
{
    uint64_t           vco_max[2];
    uint64_t           vco_min[2];
    uint64_t           vco_opt[2];
    uint8_t            vco_ibias_patat[2];
    uint8_t            fvco_index_min;
    uint8_t            fvco_iptat_min;
}out_sx_range_cal_t;

#if SX_RANGE_CAL_DEBUG == 1
    #define SX_RANGE_CAL_PRINT_0() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            char sx_sel_str[50];\
            gc080x_print("|-%s vco range cal\n",enum2str_sx_sel_e(sx_sel,sx_sel_str));\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_PRINT_1() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                  \
        {\
            uint64_t vco_max_t = out->vco_max[sx_sel] * 1024ull / out->vco_min[sx_sel];           \
            char scale_num[50];                                                                   \
            char sx_sel_str[50];                                                                  \
            enum2str_sx_sel_e(sx_sel,sx_sel_str);                                                 \
            fn_trans_float2char((uint32_t)vco_max_t,10,2,scale_num);                              \
            gc080x_print("  |-sx_range_cal result:\n");                                              \
            gc080x_print("    |-vco_max : %"PRIu64"\n",out->vco_max[sx_sel]);                        \
            gc080x_print("    |-vco_min : %"PRIu64"\n",out->vco_min[sx_sel]);                        \
            gc080x_print("    |-vco_max/vco_min = %s\n",scale_num);                                  \
            gc080x_print("    |-final set %s vco min = %"PRIu64"\n",sx_sel_str,out->vco_opt[sx_sel]);\
            gc080x_print("\n");\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_MAX_VCO_PRINT_0() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("  |-start find max vco and optimal vco iptat\n");\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_MAX_VCO_PRINT_1() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("  |-iptat %02x vco_max %" PRIu64 "\n",set_val,vco_max);\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_MAX_VCO_PRINT_2() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("  |-set fvco_index = %2d ivco_ptat 0x%02x\n",i,ivco_ptat);\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_MIN_VCO_PRINT_0() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("  |-start find min vco \n");\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_MIN_VCO_PRINT_1() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("  |-scap %4d vco_min %" PRIu64 "\n",set_val,vco_min);\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_MIN_VCO_PRINT_2() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("    |-vco_ldo_max %" PRIu64 " vco_ldo_min %" PRIu64 "\n",vco_ldo_max,vco_ldo_min);\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_IVCO_PRINT_0() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            gc080x_print("|-start cal ivco : max_fvco_sel %"PRIu64" fvco_index : %d\n",max_fvco_sel,fvco_index);\
            gc080x_print("  |-add ivco_ptat 0x%02x then +%d to 0x%02x\n",ivco_ptat_sel,step_ivco_ptat,max_ivco_ptat);\
        }\
    }\
    while(0)

    #define SX_RANGE_CAL_IVCO_PRINT_1() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_SX_RANGE_CAL)&0x1)==0x1)                                 \
        {\
            int temp_i;\
            for(temp_i=0;temp_i<71;temp_i++)\
            {\
                gc080x_print("  |-fvco_index %2d ivco_ptat 0x%02x\n",temp_i, out->vco_ibias_final[temp_i]);\
            }\
        }\
    }\
    while(0)

#else
    #define SX_RANGE_CAL_PRINT_0()         {}
    #define SX_RANGE_CAL_PRINT_1()         {}
    #define SX_RANGE_CAL_MAX_VCO_PRINT_0() {}
    #define SX_RANGE_CAL_MAX_VCO_PRINT_1() {}
    #define SX_RANGE_CAL_MAX_VCO_PRINT_2() {}
    #define SX_RANGE_CAL_MIN_VCO_PRINT_0() {}
    #define SX_RANGE_CAL_MIN_VCO_PRINT_1() {}
    #define SX_RANGE_CAL_MIN_VCO_PRINT_2() {}
    #define SX_RANGE_CAL_IVCO_PRINT_0()    {}
    #define SX_RANGE_CAL_IVCO_PRINT_1()    {}
#endif

#if EN_DUMP_REG_FILE_SX_RANGE_CAL == 1
    #define DUMP_REG_FILE_SX_RANGE_CAL_PREPARE()\
    do\
    {\
        char file_name[50];\
        sprintf(file_name,"./v25_reg_sx_range_cal_prepare_");\
        if(sx_sel==SX_TX)\
        {\
            strcat(file_name,"sxtx.txt");\
        }\
        else\
        {\
            strcat(file_name,"sxrx.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
    }\
    while(0)

    #define DUMP_REG_FILE_SX_RANGE_CAL_DONE()\
    do\
    {\
        char file_name[50];\
        sprintf(file_name,"./v25_reg_sx_range_cal_done_");\
        if(sx_sel==SX_TX)\
        {\
            strcat(file_name,"sxtx.txt");\
        }\
        else\
        {\
            strcat(file_name,"sxrx.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
    }\
    while(0)
#else
    #define DUMP_REG_FILE_SX_RANGE_CAL_PREPARE() {}
    #define DUMP_REG_FILE_SX_RANGE_CAL_DONE()    {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT ==1
    #define DUMP_RPT_SX_RANGE_CAL() \
    do\
    {\
        if(fp_calib!=NULL)\
        {\
            uint64_t vco_max_t = out->vco_max[sx_sel] * 1024ull / out->vco_min[sx_sel];             \
            char scale_num[50];                                                     \
            char sx_sel_str[50];                                                    \
            enum2str_sx_sel_e(sx_sel,sx_sel_str);                              \
            fn_trans_float2char((uint32_t)vco_max_t,10,2,scale_num);        \
            fprintf(fp_calib,"[sx_range_cal] : %s\n",sx_sel_str);                   \
            fprintf(fp_calib,"    vco_max : %"PRIu64"\n",out->vco_max[sx_sel]);             \
            fprintf(fp_calib,"    vco_min : %"PRIu64"\n",out->vco_min[sx_sel]);             \
            fprintf(fp_calib,"    vco_max/vco_min = %s\n",scale_num);               \
            fprintf(fp_calib,"    vco opt = %"PRIu64"\n\n",out->vco_opt[sx_sel]);             \
        }\
    }while(0)
#else
    #define DUMP_RPT_SX_RANGE_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_sx_range_cal(gc080x_handle_t dev_handle, inn_sx_range_cal_t * inn, out_sx_range_cal_t * out);

#ifdef __cplusplus
}
#endif

#if EN_DUMP_REG_FILE_SYSPLL_LOCK_PREPARE==1
    #define DUMP_REG_FILE_SYSPLL_LOCK_PREPARE() \
    do\
    {\
        gc080x_chip_reg_to_file_dump(dev_handle,"./v25_reg_syspll_lock_prepare.txt");\
    }while(0)
#else
    #define DUMP_REG_FILE_SYSPLL_LOCK_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_SYSPLL_LOCK_DONE==1
    #define DUMP_REG_FILE_SYSPLL_LOCK_DONE() \
    do\
    {\
        gc080x_chip_reg_to_file_dump(dev_handle,"./v25_reg_syspll_lock_done.txt");\
    }while(0)
#else
    #define DUMP_REG_FILE_SYSPLL_LOCK_DONE() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_syspll_lock       (gc080x_handle_t dev_handle, uint32_t dev_freq , uint64_t vco_target);
int8_t gc080x_syspll_lock_chk  (gc080x_handle_t dev_handle, lock_det_cfg_t *cfg , lock_det_rpt_t *rpt );
#ifdef __cplusplus
}
#endif

typedef enum RXBBF_AC_TEST_E {
    BBFI_TIA=0,
    BBFQ_TIA,
    BBFI_IF,
    BBFQ_IF
} rxbbf_ac_test_e;

#ifdef __cplusplus
extern "C" {
#endif

int8_t task_auxadc_read(gc080x_handle_t dev_handle, uint8_t index,
                                     int32_t read_cnt, int32_t *value);
int32_t chip_temp_read(gc080x_handle_t dev_handle, uint8_t number);
int32_t syspll_dc_read(gc080x_handle_t dev_handle,
             sub_tested_obj_e test, uint8_t div2_en);
int32_t sx_mbias_dc_read(gc080x_handle_t dev_handle,
                  sub_tested_obj_e test, uint8_t div2_en);
int32_t sxrx_dc_read(gc080x_handle_t dev_handle,
                 sub_tested_obj_e test, uint8_t div2_en);
int32_t sxtx_dc_read(gc080x_handle_t dev_handle,
                sub_tested_obj_e test, uint8_t div2_en);
int32_t xo_dc_read(gc080x_handle_t dev_handle, uint8_t div2_en);
int32_t ldo_erramp_dc_read(gc080x_handle_t dev_handle,
                           internal_tested_node_e node,
                        sub_tested_obj_e test, uint8_t div2_en);
int32_t rxfe_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                        sub_tested_obj_e test, uint8_t div2_en);
int32_t rxbbf_ac_read(gc080x_handle_t dev_handle,
                      trx_chn_e chn, rxbbf_ac_test_e ac,
                        connected_wire_e test, uint8_t div2_en);
int32_t tx_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                     sub_tested_obj_e test, uint8_t div2_en);
int32_t rxadc_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                           sub_tested_obj_e test, uint8_t div2_en);
int32_t txdac_dc_read(
        gc080x_phy_t *  dev_handle,
        trx_chn_e        chn,
        sub_tested_obj_e test,
        uint8_t          div2_en
);

int8_t         gc080x_testmux_temp_get  (gc080x_handle_t dev_handle , chip_ver_e chip_ver , uint8_t opt_coe);
tmux_status_e gc080x_testmux_status_get (gc080x_handle_t dev_handle , auxadc_sel_e aux_sel);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_tx_full_atten_set  (gc080x_handle_t dev_handle, const tx_full_atten_table_t * table  , uint8_t index );
void   gc080x_tx_ifbuf_ena       (gc080x_handle_t dev_handle, trx_chn_e chn                        , ena_e   ena   );

#ifdef __cplusplus
}
#endif

typedef struct _INN_TX_BW_CAL_T_
{
    trx_chn_e        chn           ;
    chip_mode_e      chip_mode     ;
    chip_ver_e       chip_ver      ;
    uint64_t         tx_flo        ;
    rx_port_e        rx_port       ;
    uint32_t         bb_sample_rate;
    uint32_t         bandwidth_hz  ;
    uint32_t         ref_freq      ;
    uint32_t         dev_freq      ;
    uint64_t         rx_fvco_min   ;
    int8_t           temper        ;
    uint8_t          fvco_index_min;
    uint8_t          fvco_iptat_min;
}inn_tx_bw_cal_t;

typedef struct _OUT_TX_BW_CAL_T_
{
    rpt_tx_bw_cal_t  rpt           ;
}out_tx_bw_cal_t;

#if TX_BW_CAL_DEBUG == 1
#define TX_BW_CAL_PRINT_0() \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_BW_CAL)&0x1)==0x1)\
        {\
            gc080x_print("tx bw cal\n");\
        }\
    }while(0)
        
#define TX_BW_CAL_PRINT_1() \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_BW_CAL)&0x1)==0x1)\
        {\
            fn_trans_float2char(dbfs_f16b_0  , 16,4, outval); \
            gc080x_print("[reference %d/64 powr : dbfs] %s\n",cfg_tone.tone_freq_0,outval);\
            fn_trans_float2char(target_power, 16,4, outval); \
            gc080x_print("[target    %d/64 powr : dbfs] %s\n",cfg_tone.tone_freq_0,outval);\
        }\
    }while(0)

#define TX_BW_CAL_PRINT_2() \
    do{\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_BW_CAL)&0x1)==0x1)\
        {\
            gc080x_print("set_val %4d |dft val : %s\n",\
                set_val  ,\
                outval\
         );\
        }\
    }while(0)
#else
    #define TX_BW_CAL_PRINT_0() {}
    #define TX_BW_CAL_PRINT_1() {}
    #define TX_BW_CAL_PRINT_2() {}
#endif

#if EN_DUMP_REG_FILE_TX_BW_CAL_PREPARE==1
    #define DUMP_REG_TX_BW_CAL_PREPARE() do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_tx_bw_cal_prepare");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"_tx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"_tx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);  \
    }while(0)
#else
    #define DUMP_REG_TX_BW_CAL_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_TX_BW_CAL_DONE==1
    #define DUMP_REG_TX_BW_CAL_DONE() do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_tx_bw_cal_done");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"_tx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"_tx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);  \
    }while(0)
#else
    #define DUMP_REG_TX_BW_CAL_DONE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
#define DUMP_RPT_TX_BW_CAL() \
    do{\
        if(fp_calib!=NULL)\
        {\
            fprintf(fp_calib,"[tx_bw_cal] :");\
            if(inn->chn==TRX_CHN1) \
            {\
                fprintf(fp_calib,"tx1\n");\
            }\
            else\
            {\
                fprintf(fp_calib,"tx2\n");\
            }\
            int i;\
            fprintf(fp_calib,"%2d 0x%02x\n"  ,0,out->rpt.cbq);\
            fprintf(fp_calib,"%2d 0x%02x\n"  ,1,out->rpt.cc1 );\
            fprintf(fp_calib,"%2d 0x%02x\n"  ,2,out->rpt.cc2 );\
            for(i=3;i<15;i++)\
            {\
                fprintf(fp_calib,"%2d 0x%02x\n",i,regs_val[i]);\
            }\
            fprintf(fp_calib,"\n");\
        }\
    }\
    while(0)
#else
#define DUMP_RPT_TX_BW_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_tx_bw_cal     (gc080x_handle_t dev_handle , inn_tx_bw_cal_t * inn ,out_tx_bw_cal_t * out);
int8_t gc080x_tx_bw_cal_scan(gc080x_handle_t dev_handle , inn_tx_bw_cal_t * inn);

#ifdef __cplusplus
}
#endif

#if EN_DUMP_REG_FILE_DAC_CAL_PREPARE==1
    #define DUMP_REG_FILE_DAC_CAL_PREPARE(chn,iq_sel) \
        do \
        {\
            char file_name[50]; \
            strcpy(file_name,"./v25_reg_dac_cal_prepare_"); \
            if(chn==TRX_CHN1)\
            {\
                strcat(file_name,"tx1");\
            }\
            else\
            {\
                strcat(file_name,"tx2") ;\
            }\
            if(iq_sel==SEL_I)\
            {\
                strcat(file_name,"_i");\
            }\
            else\
            {\
                strcat(file_name,"_q");\
            }\
            strcat(file_name,".txt"); \
            gc080x_chip_reg_to_file_dump(dev_handle,file_name); \
        }while(0)
#else
    #define DUMP_REG_FILE_DAC_CAL_PREPARE(chn,iq_sel) {}
#endif

#if EN_DUMP_REG_FILE_DAC_CAL_DONE==1
    #define DUMP_REG_FILE_DAC_CAL_DONE(chn) \
        do \
        {\
            char file_name[50]; \
            strcpy(file_name,"./v25_reg_dac_cal_done_"); \
            if(chn==TRX_CHN1)\
            {\
                strcat(file_name,"tx1");\
            }\
            else\
            {\
                strcat(file_name,"tx2") ;\
            }\
            if(iq_sel==SEL_I)\
            {\
                strcat(file_name,"_i");\
            }\
            else\
            {\
                strcat(file_name,"_q");\
            }\
            strcat(file_name,".txt"); \
            gc080x_chip_reg_to_file_dump(dev_handle,file_name); \
        }while(0)
#else
    #define DUMP_REG_FILE_DAC_CAL_DONE(chn) {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_dac_cal(gc080x_handle_t dev_handle, trx_chn_e chn );

#ifdef __cplusplus
}
#endif

typedef struct INN_TX_DC_CAL_T{
    trx_chn_e       chn;
}inn_tx_dc_cal_t;

typedef struct OUT_TX_DC_CAL_T{
    rpt_tx_dc_cal_t rpt;
}out_tx_dc_cal_t;

#if TX_DC_CAL_DEBUG==1
    #define TX_DC_CAL_PRINT_0() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_DC_CAL)&0x1)==0x1)\
        {\
            gc080x_print("start api tx dcc\n");\
        }\
    }while(0)

    #define TX_DC_CAL_PRINT_1() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_DC_CAL)&0x1)==0x1)\
        {\
            if(module==TX_TIA)\
            {\
                gc080x_print("  cal TIA");\
            }\
            else \
            {\
                gc080x_print("  cal BQ ");\
            }\
            if(iq_sel==SEL_I)\
            {\
                gc080x_print("I\n");\
            }\
            else\
            {\
                gc080x_print("Q\n");\
            }\
        }\
    }while(0)

    #define TX_DC_CAL_PRINT_2() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_DC_CAL)&0x1)==0x1)\
        {\
             gc080x_print("    set %4d,get %4d\n",set_reg,read_val);\
        }\
    }while(0)

    #define TX_DC_CAL_PRINT_3() \
    do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_DC_CAL)&0x1)==0x1)\
        {\
            char print_val[100];                         \
            sprintf(print_val,"    final set %s %s %d\n",\
                (iq_sel == SEL_I)?"BrI":"BrQ",           \
                (module ==TX_TIA)?"TIA":"BQ" ,           \
                min_reg);                                \
            gc080x_print("%s",print_val);                   \
        }\
    }while(0)

#else
    #define TX_DC_CAL_PRINT_0() {}
    #define TX_DC_CAL_PRINT_1() {}
    #define TX_DC_CAL_PRINT_2() {}
    #define TX_DC_CAL_PRINT_3() {}
#endif

#if EN_DUMP_REG_FILE_TX_DC_CAL_PREPARE==1
    #define DUMP_REG_FILE_TX_DC_CAL_PREPARE() \
    do\
    {\
        if(set_step==16)\
        {\
            char file_name[50];\
            strcpy(file_name,"v25_reg_tx_dc_cal_prepare_");\
            if(chn==TRX_CHN1)\
            {\
                strcat(file_name,"tx1_");\
            }\
            else\
            {\
                strcat(file_name,"tx2_");\
            }\
            if(module==TX_TIA)\
            {\
                strcat(file_name,"tia_");\
            }\
            else\
            {\
                strcat(file_name,"bq_");\
            }\
            if(iq_sel==SEL_I)\
            {\
                strcat(file_name,"i.txt");\
            }\
            else\
            {\
                strcat(file_name,"q.txt");\
            }\
            gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
        }\
    }while(0)
#else
    #define DUMP_REG_FILE_TX_DC_CAL_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_TX_DC_CAL_DONE==1
    #define DUMP_REG_FILE_TX_DC_CAL_DONE() \
    do\
    {\
        char file_name[50];\
        strcpy(file_name,"v25_reg_tx_dc_cal_done_");\
        if(inn->chn==TRX_CHN1)\
        {\
            strcat(file_name,"tx1.txt");\
        }\
        else\
        {\
            strcat(file_name,"tx2.txt");\
        }\
        gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
    }while(0)
#else
    #define DUMP_REG_FILE_TX_DC_CAL_DONE(chn) {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_TX_DC_CAL()\
    do\
    {\
        if(fp_calib!=NULL)\
        {\
        fprintf(fp_calib,"[tx_dc_cal] : ");\
        if(inn->chn==TRX_CHN1)\
        {\
            fprintf(fp_calib,"tx1\n");\
        }\
        else\
        {\
            fprintf(fp_calib,"tx2\n");\
        }\
        fprintf(fp_calib,"    tia i: %d\n",out->rpt.tia_i);\
        fprintf(fp_calib,"    tia q: %d\n",out->rpt.tia_q);\
        fprintf(fp_calib,"    bbf i: %d\n",out->rpt.bbf_i);\
        fprintf(fp_calib,"    bbf q: %d\n",out->rpt.bbf_q);\
        fprintf(fp_calib,"\n");\
        }\
    }while(0)
#else
    #define DUMP_RPT_TX_DC_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_tx_dcc_scan (gc080x_handle_t dev_handle , trx_chn_e chn);
int8_t gc080x_tx_dc_cal   (gc080x_handle_t dev_handle , inn_tx_dc_cal_t * inn ,out_tx_dc_cal_t * out);

#ifdef __cplusplus
}
#endif

typedef struct INN_TX_IQ_CAL_T{
    trx_chn_e       chn             ;
    chip_mode_e     chip_mode       ;
    chip_ver_e      chip_ver        ;
    uint32_t        dev_freq        ;
    uint32_t        ref_freq        ;
    rx_port_e       rx_port         ;
    uint8_t         bb_index_vec    [MAX_TX_BB_INDEX_USED_NUM];
    uint8_t         bb_index_num    ;
    uint32_t        bb_sample_rate  ;
    uint64_t        tx_flo          ;
    uint64_t        rx_fvco_min     ;
    int8_t          temper          ;
    uint8_t         fvco_index_min  ;
    uint8_t         fvco_iptat_min  ;
}inn_tx_iq_cal_t;

typedef struct INN_TX_IQ_CAL_TDD_T{
    trx_chn_e       chn             ;
    chip_mode_e     chip_mode       ;
    chip_ver_e      chip_ver        ;
    uint32_t        dev_freq        ;
    uint32_t        ref_freq        ;
    rx_port_e       rx_port         ;
    uint8_t         freq_num        ;
    uint32_t        bb_sample_rate  ;
    uint64_t        target_flo      ;
    uint64_t        rx_fvco_min     ;
    int8_t          temper          ;
    uint8_t         fvco_index_min  ;
    uint8_t         fvco_iptat_min  ;
}inn_tx_iq_cal_tdd_t;

typedef struct OUT_TX_IQ_CAL_T{
    rpt_tx_iq_cal_t rpt;
}out_tx_iq_cal_t;

typedef struct OUT_TX_IQ_CAL_TDD_T{
    int32_t                   mag_ratio   [32];
    int32_t                   phg_error   [32];
    uint8_t                   freq_num        ;
}out_tx_iq_cal_tdd_t;

#if TX_IQ_CAL_DEBUG==1
    #define TX_IQ_CAL_PRINT_ITER_0() do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_IQ_CAL)&0x1)==0x1)\
        {\
            gc080x_print("------- iter %d ----- \n",iter_cnt);\
        }\
    }while(0)

    #define TX_IQ_CAL_PRINT_ITER_1() do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_IQ_CAL)&0x1)==0x1)\
        {\
            char       print_str[50]   ;\
            fn_trans_float2char(dbfs_rsb[rsb_cnt], 16,4, print_str);\
            gc080x_print("%s |",print_str); \
        }\
    }while(0)

    #define TX_IQ_CAL_PRINT_ITER_2() do\
    {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_IQ_CAL)&0x1)==0x1)\
        {\
            char       print_str[50]   ;\
            fn_trans_float2char(dbfs_rsb[5], 16,4, print_str);               \
            gc080x_print("|%s select %d",print_str,min_rsb_index);              \
            fn_trans_float2char(mag_ratio_curr,24,4,print_str);              \
            gc080x_print("%s ",print_str);                                      \
            fn_trans_float2char(phg_error_curr*360,24,4,print_str);          \
            gc080x_print("%s\n",print_str);                                     \
        }\
    }while(0)
#else
    #define TX_IQ_CAL_PRINT_ITER_0() {}
    #define TX_IQ_CAL_PRINT_ITER_1() {}
    #define TX_IQ_CAL_PRINT_ITER_2() {}
#endif

#if EN_DUMP_REG_FILE_TX_IQ_CAL_PREPARE==1
    #define DUMP_REG_TX_IQ_CAL_PREPARE() \
        do\
        {\
            char file_name[50];\
            strcpy(file_name,"./v25_reg_tx_iq_cal_prepare");\
            if(inn->chn==TRX_CHN1)\
            {\
                strcat(file_name,"_tx1_");\
            }\
            else\
            {\
                strcat(file_name,"_tx2_");\
            }\
            char bb_idx_str[20];\
            sprintf(bb_idx_str,"idx%d.txt",scan_index);\
            strcat(file_name,bb_idx_str);\
            gc080x_print("dump reg file %s\n",file_name); \
            gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
        }while(0)
#else
    #define DUMP_REG_TX_IQ_CAL_PREPARE() {}
#endif

#if EN_DUMP_REG_FILE_TX_IQ_CAL_DONE==1
    #define DUMP_REG_TX_IQ_CAL_DONE() \
        do\
        {\
            char file_name[50];\
            strcpy(file_name,"./v25_reg_tx_iq_cal_done");\
            if(inn->chn==TRX_CHN1)\
            {\
                strcat(file_name,"_tx1.txt");\
            }\
            else\
            {\
                strcat(file_name,"_tx2.txt");\
            }\
            gc080x_print("dump reg file %s\n",file_name); \
            gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
        }while(0)
#else
    #define DUMP_REG_TX_IQ_CAL_DONE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_TX_IQ_CAL() \
        do \
        {\
            if(fp_calib!=NULL)\
            {\
            char print_str[24];\
            fprintf(fp_calib,"[tx_iq_cal] : ");\
            if(inn->chn==TRX_CHN1)\
            {\
                fprintf(fp_calib,"tx1\n");\
            }\
            else\
            {\
                fprintf(fp_calib,"tx2\n");\
            }\
            uint8_t scan_index;\
            for(scan_index=0;scan_index<inn->bb_index_num;scan_index++)\
            {\
                fprintf(fp_calib,"    %2d ",scan_index);\
                fn_trans_float2char(out->rpt.mag_ratio[scan_index], 24,4, print_str);   \
                fprintf(fp_calib,"%s ",print_str); \
                fn_trans_float2char(out->rpt.phg_error[scan_index]*360, 24,4, print_str);   \
                fprintf(fp_calib,"%s \n",print_str); \
            }\
            fprintf(fp_calib,"\n"); \
            }\
        }while(0)
#else
    #define DUMP_RPT_TX_IQ_CAL() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_tx_iq_cal_tdd  (gc080x_handle_t dev_handle , inn_tx_iq_cal_tdd_t * inn , out_tx_iq_cal_tdd_t *out);
int8_t gc080x_tx_iq_cal      (gc080x_handle_t dev_handle , inn_tx_iq_cal_t     * inn , out_tx_iq_cal_t     *out);
int8_t gc080x_tx_iq_cal_5tone(gc080x_handle_t dev_handle , trx_chn_e             chn , int32_t              target  , int32_t * mag_ratio , int32_t * phg_error);

#ifdef __cplusplus
}
#endif

typedef struct INN_TX_LOL_CAL_T{
    trx_chn_e        chn             ;
    chip_mode_e      chip_mode       ;
    chip_ver_e       chip_ver        ;
    uint32_t         dev_freq        ;
    uint32_t         ref_freq        ;
    rx_port_e        rx_port         ;
    uint8_t          bb_index_vec    [MAX_TX_BB_INDEX_USED_NUM];
    uint8_t          bb_index_num    ;
    uint32_t         bb_sample_rate  ;
    uint64_t         tx_flo          ;
    uint64_t         rx_fvco_min     ;
    int8_t           temper          ;
    uint8_t          fvco_index_min  ;
    uint8_t          fvco_iptat_min  ;
}inn_tx_lol_cal_t;

typedef struct  _OUT_TX_LOL_CAL_T{
    rpt_tx_lol_cal_t rpt;
}out_tx_lol_cal_t;

#if EN_DUMP_REG_FILE_TX_LOL_CAL_PREPARE==1
    #define DUMP_REG_TX_LOL_CAL_PREPARE() \
        do\
        {\
            char file_name[50];\
            strcpy(file_name,"./v25_reg_tx_lol_cal_prepare");\
            if(inn->chn==TRX_CHN1)\
            {\
                strcat(file_name,"_tx1_");\
            }\
            else\
            {\
                strcat(file_name,"_tx2_");\
            }\
            char bb_idx_str[20];\
            sprintf(bb_idx_str,"idx%d.txt",scan_index);\
            strcat(file_name,bb_idx_str);\
            gc080x_print("dump reg file %s\n",file_name); \
            gc080x_chip_reg_to_file_dump(dev_handle,file_name);\
        }while(0)
#else
    #define DUMP_REG_TX_LOL_CAL_PREPARE() {}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    #define DUMP_RPT_TX_LOL_CAL() \
        do \
        {\
            if(fp_calib!=NULL)\
            {\
                fprintf(fp_calib,"[tx_lol_cal] : ");\
                if(inn->chn==TRX_CHN1)\
                {\
                    fprintf(fp_calib,"tx1\n");\
                }\
                else\
                {\
                    fprintf(fp_calib,"tx2\n");\
                }\
                uint8_t scan_index;\
                for(scan_index=0;scan_index<inn->bb_index_num;scan_index++)\
                {\
                    fprintf(fp_calib,"    %2d "  ,scan_index);\
                    fprintf(fp_calib,"%4d "  ,out->rpt.dc_i[scan_index]);\
                    fprintf(fp_calib,"%4d \n",out->rpt.dc_q[scan_index]); \
                }\
                fprintf(fp_calib,"\n");\
            }\
        }while(0)
#else
    #define DUMP_RPT_TX_LOL_CAL() {}
#endif

#if TX_LOL_CAL_DEBUG==1
#define TX_LOL_CAL_PRINT_ITER_0() do {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_LOL_CAL)&0x1)==0x1)\
        {\
            gc080x_print("------- iter %d ----- \n",iter_cnt);\
        }\
    }while(0)

#define TX_LOL_CAL_PRINT_ITER_1() do {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_LOL_CAL)&0x1)==0x1)\
        {\
            char       print_str[50]   ;\
            fn_trans_float2char(dbfs_rsb[rsb_cnt], 16,4, print_str);\
            gc080x_print("%s |",print_str);\
        }\
    }while(0)

#define TX_LOL_CAL_PRINT_ITER_2() do {\
        if(((g_sw_debug_ena>>GC080X_DBG_TX_LOL_CAL)&0x1)==0x1)\
        {\
            char       print_str[50]   ;\
            fn_trans_float2char(dbfs_rsb[5], 16,4, print_str);\
            gc080x_print("|%s select %d\n",print_str,min_rsb_index);\
            gc080x_print("diff : %d %d | final %d %d\n",lol_i_diff,lol_q_diff,lol_i_curr,lol_q_curr);\
        }\
    }while(0)

#else

#define TX_LOL_CAL_PRINT_ITER_0() {}
#define TX_LOL_CAL_PRINT_ITER_1() {}
#define TX_LOL_CAL_PRINT_ITER_2() {}

#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t gc080x_tx_lol_cal      (gc080x_handle_t dev_handle , inn_tx_lol_cal_t * inn , out_tx_lol_cal_t *out);
int8_t gc080x_tx_lol_cal_5tone(gc080x_handle_t dev_handle , trx_chn_e          chn , int16_t * lol_i , int16_t * lol_q);

#ifdef __cplusplus
}
#endif


#endif /* GC080X_TASK_H_ */
