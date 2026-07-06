/***************************************************************************//**
 *   @file   gc080x_util.h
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

#ifndef GC080X_UTIL_H_
#define GC080X_UTIL_H_
#include "./gc080x_intf.h"      
#include "./gc080x_def.h"       

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <ctype.h>

#define ROUND_SHIFT(x,bit)    \
    ((((x)>0)? 1:-1) * ((abs((x))>>(bit)) + (((abs((x))>>((bit)-1))&0x1)?1:0)))

#define ROUND_SHIFT_LL(x,bit) \
    ((((x)>0)? 1ll:-1ll) * ((llabs((x))>>(bit)) + (((llabs((x))>>((bit)-1))&0x1)?1ll:0)))

#define SIGN(x)               \
    (((x)>0)? 1:-1)

#define LLABS(a)              \
    ((a)<0? (-1ll*(a)) : ((a)))

#define BITS_SET(setval , reg, hbp, lbp) \
    ( ((reg) & ~(((1 << ((hbp) - (lbp) + 1)) - 1) << (lbp))) | (((setval) << (lbp)) & (((1 << ((hbp) - (lbp) + 1)) - 1) << (lbp))))

#if 0
 #define BITS_GET(reg, hbp, lbp) \
    (((reg) >> (lbp)) & (((__typeof__(reg))1 << ((hbp) - (lbp) + 1)) - 1))
#else
#define BITS_GET(reg, hbp, lbp) \
    (((reg) >> (lbp)) & ((1 << ((hbp) - (lbp) + 1)) - 1))
#endif

#define CHECK_RETURN(ret,info)       \
do{                                  \
    if((ret)<0)                      \
    {                                \
        ERROR_HANDLE((info));        \
        FUNC_QUIT();                 \
        return (ret);                \
    }                                \
}while(0)

#if GC080X_USE_HW_PLATFORM != 1
#define FUNC_ENTER() {}
#define FUNC_PRINT() {}
#define FUNC_QUIT()  {}
#define ERROR_HANDLE(fmt,...) {}
#define START_TIME(str) {}
#define END_TIME(str) {}
#endif

#ifdef __cplusplus
extern "C" {
#endif
void     hal_spi_bits_set          (gc080x_handle_t dev_handle   , uint16_t addr     , uint8_t set_val, uint8_t hbp, uint8_t lbp);
uint8_t  hal_spi_bits_get          (gc080x_handle_t dev_handle   , uint16_t addr     , uint8_t hbp, uint8_t lbp);
void     dec2hex_addzero_u8        (uint8_t  val        , uint8_t num, char*str);
void     dec2hex_addzero_u16       (uint16_t val        , uint16_t num, char*str);
int32_t  hex2dec                   (char str_hex[]);

#define extract_value_from_diff_format(index, value, idx) \
    _extract_value_from_diff_format(index, value, idx, sizeof(idx) / sizeof(uint8_t))
uint8_t  _extract_value_from_diff_format(uint8_t index , const uint8_t *value , const uint8_t *idx, uint8_t num);
void     cal_atan_amp              (int32_t  CosIn      , int32_t    SinIn         , uint32_t * AmpOut, int32_t * PhaseOut);
void     cal_cos_sin               (int32_t  PhaseIn    , int32_t  * CosOut        , int32_t  * SinOut                    );
void     cal_10_pow_x              (int32_t  x_fix_int  , uint32_t   x_frac_bw     , int32_t  * intg_part        , int32_t * frac_part, uint32_t frac_part_bw);
char *   fn_trans_float2char       (int32_t  val        , int32_t    frac_bit_num  , int32_t    show_frac_bit_num, char outval[50]);
int32_t  cal_linear_dec_to_log     (uint32_t din        , uint32_t   input_frac_bw , uint32_t   output_frac_bw   , uint32_t mode);

uint64_t do_div                    (uint64_t *n         , uint64_t base);
int32_t  get_round_case            (uint64_t val        , uint64_t div );
uint32_t log2_floor                (uint32_t x);
void     simple_sort               (int16_t  n, int16_t a[]);
uint8_t  rsb_find_min              (int32_t  dbfs_rsb[7]);
int8_t   fn_cal_adc_dac_ratio      (uint16_t div_num,uint8_t * div_reg);
uint16_t fn_cal_adc_dac_div_n      (uint8_t  div_reg);
xo_mul_e fn_xo_mul_calc            (uint32_t dev_freq, xo_mul_e xo_mul_num);

int16_t  tx_qec_gain_calc          (uint16_t gain_dbfs_f8b);
short    is_hex                    (const char *str);
int8_t   fn_dft_inverse_32pt_calc  (int32_t din_i[32], int32_t din_q[32], int16_t dout[32]);
void     fn_cal_rsb_adj            (dft_rpt_t rpt_dft[5] , int32_t mag_ratio_step, int32_t phg_error_step, int32_t * mag_ratio_diff, int32_t *phg_error_diff);

void     fn_float_div              (int32_t A_val, int32_t A_exp, int32_t B_val,int32_t B_exp,int32_t * C_val, int32_t *C_exp);
void     fn_float_mul              (int32_t A_val, int32_t A_exp, int32_t B_val,int32_t B_exp,int32_t * C_val, int32_t *C_exp);
void     fn_float_add              (int32_t A_val, int32_t A_exp, int32_t B_val,int32_t B_exp,int32_t * C_val, int32_t *C_exp);
uint32_t fn_calc_true_calib_bw     (uint32_t ana_bw_hz, uint32_t bb_fs);

void     mode_to_rx_enable         ( chip_mode_e mode, ena_e rx_ena [2]);
void     mode_to_tx_enable         ( chip_mode_e mode, ena_e tx_ena [2]);
void     mode_to_chn_enable        ( chip_mode_e mode, ena_e chn_ena[2]);
ena_e    mode_to_tdd_sel           ( chip_mode_e mode);
void     mode_to_sxrx_enable       ( chip_mode_e mode, lo_hybrid_mode_e lo_hybrid_mode ,ena_e sxrx_ena[2]);
void     chan_status_calib_get     ( chip_mode_e mode, ena_e chan_ena[2]);
uint8_t  get_lo_number             ( chip_mode_e mode, uint8_t use_hybrid_mode );
int8_t   fn_get_lo_mux             (chip_mode_e chip_mode,lo_hybrid_mode_e lo_hybrid_mode,sx_sel_e sx_sel ,trx_sel_e * trx_sel);

char *   enum2str_trx_sel_e        ( trx_sel_e        trx_sel , char * str);
char *   enum2str_sx_sel_e         ( sx_sel_e         sx_sel  , char * str);
char *   enum2str_trx_chn_e        ( trx_chn_e        chn     , char * str);
char *   enum2str_chip_mode_e      ( chip_mode_e      mode    , char * str);
char *   enum2str_ldo_cal_module_e ( ldo_cal_module_e module  , char * str);
char *   enum2str_iq_sel_e         ( iq_sel_e         iq_sel  , char * str);
char *   enum2str_rx_port_e        ( rx_port_e        port    , char * str);

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
    extern FILE * fp_calib;
    #define DUMP_CALIB_FILE_OPEN() \
    do\
    {\
        fp_calib = fopen("./v25_calib.txt","wt");\
    }\
    while(0)

    #define DUMP_CALIB_FILE_CLOSE()\
    do\
    {\
        fclose(fp_calib);\
        fp_calib = NULL;\
    }\
    while(0)

#else
    #define DUMP_CALIB_FILE_OPEN()  {}
    #define DUMP_CALIB_FILE_CLOSE() {}
#endif

extern uint32_t g_sw_debug_ena;
extern uint8_t  g_bw_list[9];

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
void gc080x_chip_reg_to_file_dump  (gc080x_handle_t dev_handle  , char *file_name);
void gc080x_chip_lut_to_file_dump  (gc080x_handle_t dev_handle  , char *file_name);

#endif

extern void hold_debug             (gc080x_phy_t * phy, char * str);

#define FPRINTF_CC(file_pt,fmt,...) do{\
    if(file_pt==NULL)\
    {\
        gc080x_print(fmt,##__VA_ARGS__);\
    }\
    else\
    {\
        fprintf(file_pt,fmt,##__VA_ARGS__);\
    }\
}while(0)

#ifdef __cplusplus
}
#endif

#ifdef HC32F460
#elif GC080X_USE_HW_PLATFORM == 1
#else
#endif


#endif /* GC080X_UTIL_H_ */
