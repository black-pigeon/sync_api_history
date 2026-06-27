/***************************************************************************//**
 *   @file   gc080x_util.c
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

#include "./gc080x_util.h"

uint32_t g_sw_debug_ena = 0x00000000;
uint8_t  g_bw_list[9]   = {0,1,2,3,4,5,6,7,8};

char * enum2str_iq_sel_e(iq_sel_e iq_sel,char * str)
{
    if(iq_sel==SEL_I)
    {
        strcpy(str,"I");
    }
    else
    {
        strcpy(str,"Q");
    }
    return str;
}

char * enum2str_trx_sel_e(trx_sel_e trx_sel,char * str)
{
    if(trx_sel==RX_DIR)
        strcpy(str,"RX");
    else
        strcpy(str,"TX");
    return str;
}

char * enum2str_sx_sel_e(sx_sel_e sx_sel,char * str)
{
    if(sx_sel==SX_RX)
        strcpy(str,"SX_RX");
    else
        strcpy(str,"SX_TX");
    return str;
}

char * enum2str_trx_chn_e(trx_chn_e chn,char * str)
{
    if(chn==TRX_CHN1)
        strcpy(str,"TRX_CHN1");
    else
        strcpy(str,"TRX_CHN2");
    return str;
}

char * enum2str_chip_mode_e(chip_mode_e mode,char * str)
{
    if (mode==CH1_FDD    )
    {
        strcpy(str,"CH1_FDD");
    }
    else if (mode==RX1_TX2_FDD)
    {
        strcpy(str,"RX1_TX2_FDD");
    }
    else if (mode==RX2_TX1_FDD)
    {
        strcpy(str,"RX2_TX1_FDD");
    }
    else if (mode==CH2_FDD    )
    {
        strcpy(str,"CH2_FDD");
    }
    else if (mode==CH1_CH2_FDD)
    {
        strcpy(str,"CH1_CH2_FDD");
    }
    else if (mode==CH1_TDD    )
    {
        strcpy(str,"CH1_TDD");
    }
    else if (mode==CH2_TDD    )
    {
        strcpy(str,"CH2_TDD");
    }
    else if (mode==CH1_CH2_TDD)
    {
        strcpy(str,"CH1_CH2_TDD");
    }
    return str;
}

char * enum2str_chip_ver_e(chip_ver_e mode,char * str)
{
    if (mode==CHIP_VERSION_D1    )
    {
        strcpy(str,"GX080X_D1");
    }
    else if(mode==CHIP_VERSION_D2)
    {
        strcpy(str,"GC080X_D2/F1/F2");
    }
    else if(mode==CHIP_VERSION_E1)
    {
        strcpy(str,"GC080X_E1");
    }
    else if(mode==CHIP_VERSION_GSREDA1)
    {
        strcpy(str,"GSRED_A1");
    }
    else if(mode==CHIP_VERSION_GSREDB1)
    {
        strcpy(str,"GSRED_B1");
    }
    return str;
}

char * enum2str_ldo_cal_module_e(ldo_cal_module_e module,char * str)
{
    if(module==LDO_SXLF)
        strcpy(str,"ldo_sxlf");
    else if(module==LDO_SYSPLL)
        strcpy(str,"ldo_syspll");
    else if(module==LDO_TXABB)
        strcpy(str,"ldo_txabb");
    else if(module==LDO_TXDAC )
        strcpy(str,"ldo_txdac");
    else if(module==LDO_TXFE  )
        strcpy(str,"ldo_txfe");
    else if(module==LDO_TXSX  )
        strcpy(str,"ldo_txsx");
    else if(module==LDO_RXFE  )
        strcpy(str,"ldo_rxfe");
    else if(module==LDO_RXSX  )
        strcpy(str,"ldo_rxsx");
    else if(module==LDO_MDIG  )
        strcpy(str,"ldo_mdig");
    return str;
}

char * enum2str_rx_port_e(rx_port_e port,char * str)
{
    if(port==MIXAP_SE )
        strcpy(str,"AP");
    else if(port==MIXAN_SE )
        strcpy(str,"AN");
    else if(port==MIXA_DIFF)
        strcpy(str,"ANAP");
    else if(port==MIXBP_SE )
        strcpy(str,"BP");
    else if(port==MIXBN_SE )
        strcpy(str,"BN");
    else if(port==MIXB_DIFF)
        strcpy(str,"BNBP");
    else if(port==MIXCP_SE )
        strcpy(str,"CP");
    else if(port==MIXCN_SE )
        strcpy(str,"CN");
    else if(port==MIXC_DIFF)
        strcpy(str,"CNCP");
    return str;
}

uint8_t extract_value_from_diff_format(uint8_t index , const uint8_t *value , const uint8_t *idx)
{
    uint8_t num = sizeof(idx) / sizeof(uint8_t);
    uint8_t i;
    uint8_t ret;
    ret = value[0];
    for(i=0;i<num;i++)
    {
        if(index<idx[i])
        {
            break;
        }
    }
    ret = value[i];
    return ret;
}

uint32_t log2_floor(uint32_t x)
{
    uint32_t result = 0;
    while (x >>= 1)
    {
        result++;
    }
    return result;
}

uint64_t do_div(uint64_t *n, uint64_t base)
{
    uint64_t  mod = 0;

    mod = *n % base;
    *n = *n / base;

    return mod;
}

int32_t get_round_case(uint64_t val, uint64_t div)
{
    unsigned long long mod;

    mod = do_div(&val, div);
    //mod = val % div;
    mod = mod << 1;

    if (mod >= div)
        return 1;
    else
        return 0;
}

void chan_status_calib_get(chip_mode_e mode, ena_e chan_ena[2])
{
    chan_ena[TRX_CHN1] = ENA_ON;
    chan_ena[TRX_CHN2] = ENA_ON;
    if(mode==CH1_FDD || mode ==CH1_TDD)
    {
        chan_ena[TRX_CHN2] = ENA_OFF;
        chan_ena[TRX_CHN2] = ENA_OFF;
    }
    else if(mode==CH2_FDD || mode ==CH2_TDD)
    {
        chan_ena[TRX_CHN1] = ENA_OFF;
        chan_ena[TRX_CHN1] = ENA_OFF;
    }
    else
    {
        chan_ena[TRX_CHN1] = ENA_ON;
        chan_ena[TRX_CHN2] = ENA_ON;
    }
    return;
}

ena_e mode_to_tdd_sel     (chip_mode_e mode)
{
    ena_e tdd_mode_sel;
    tdd_mode_sel = ENA_OFF;

    if(mode==CH1_TDD || mode==CH1_CH2_TDD || mode==CH2_TDD || mode==CH1_CH2_TDD)
    {
        tdd_mode_sel = ENA_ON;
    }

    return tdd_mode_sel;
}

void mode_to_rx_enable( chip_mode_e mode,ena_e rx_ena[2])
{
    rx_ena[0] = ENA_ON;
    rx_ena[1] = ENA_ON;
    if(mode==CH1_FDD || mode==RX1_TX2_FDD || mode== CH1_CH2_TDD || mode== CH1_TDD || mode == CH1_CH2_FDD )
    {
        rx_ena[0] = ENA_ON;
    }
    else
    {
        rx_ena[0] = ENA_OFF;
    }
    if(mode==CH2_FDD || mode==RX2_TX1_FDD || mode== CH1_CH2_TDD || mode== CH2_TDD || mode == CH1_CH2_FDD)
    {
        rx_ena[1] = ENA_ON;
    }
    else
    {
        rx_ena[1] = ENA_OFF;
    }
}

void mode_to_sxrx_enable     (chip_mode_e mode,  lo_hybrid_mode_e lo_hybrid_mode ,ena_e sxrx_ena[2])
{
    sxrx_ena[0] = ENA_OFF;
    sxrx_ena[1] = ENA_OFF;

    if(lo_hybrid_mode== LO_FORCE_SAME)
    {
        sxrx_ena[0] = ENA_OFF;
        sxrx_ena[1] = ENA_OFF;
    }
    else if(lo_hybrid_mode==LO_FORCE_DIFF)
    {
        mode_to_rx_enable(mode,sxrx_ena);
    }
    else if(lo_hybrid_mode== LO_AUTO_SEL)
    {
        if(mode==CH1_FDD || mode==CH1_CH2_FDD || mode==RX1_TX2_FDD)
        {
            sxrx_ena[0] = ENA_ON;
        }
        if(mode==CH2_FDD || mode==CH1_CH2_FDD || mode==RX2_TX1_FDD)
        {
            sxrx_ena[1] = ENA_ON;
        }
    }

}

void mode_to_tx_enable(chip_mode_e mode,ena_e tx_ena[2])
{
    tx_ena[0] = ENA_ON;
    tx_ena[1] = ENA_ON;
    if(mode==CH1_FDD || mode==RX2_TX1_FDD || mode== CH1_CH2_TDD || mode== CH1_TDD || mode == CH1_CH2_FDD)
    {
        tx_ena[0] = ENA_ON;
    }
    else
    {
        tx_ena[0] = ENA_OFF;
    }

    if(mode==CH2_FDD || mode==RX1_TX2_FDD || mode== CH1_CH2_TDD || mode== CH2_TDD || mode == CH1_CH2_FDD)
    {
        tx_ena[1] = ENA_ON;
    }
    else
    {
        tx_ena[1] = ENA_OFF;
    }
}

void mode_to_chn_enable(chip_mode_e mode,ena_e chn_ena[2])
{
    chn_ena[0] = ENA_ON;
    chn_ena[1] = ENA_ON;
    if(mode==CH2_FDD || mode==CH2_TDD )
    {
        chn_ena[0] = ENA_OFF;
    }
    else
    {
        chn_ena[0] = ENA_ON;
    }

    if(mode==CH1_FDD || mode==CH1_TDD )
    {
        chn_ena[1] = ENA_OFF;
    }
    else
    {
        chn_ena[1] = ENA_ON;
    }
}

int8_t fn_get_lo_mux(chip_mode_e chip_mode,lo_hybrid_mode_e lo_hybrid_mode,sx_sel_e sx_sel ,trx_sel_e * trx_sel)
{
    int8_t ret = 0;
    if(sx_sel == SX_RX)
    {
        if(lo_hybrid_mode==LO_FORCE_DIFF)
        {
            *trx_sel = RX_DIR;
        }
        else if(lo_hybrid_mode==LO_FORCE_SAME)
        {
            ret = -1;
        }
        else if(mode_to_tdd_sel(chip_mode)==ENA_OFF)
        {
            *trx_sel = RX_DIR;
        }
        else
        {
            ret = -1;
        }
    }
    else
    {
        *trx_sel = TX_DIR;
    }
    return ret;
}

uint8_t get_lo_number(chip_mode_e mode, uint8_t use_hybrid_mode )
{
    uint8_t lo_num;
    if(use_hybrid_mode==LO_FORCE_DIFF)
    {
        lo_num = 2;
    }
    else if(use_hybrid_mode==LO_FORCE_SAME)
    {
        lo_num = 1;
    }
    else
    {
        if(mode<=CH1_CH2_FDD)
        {
            lo_num = 2;
        }
        else
        {
            lo_num = 1;
        }
    }

    return lo_num;
}

xo_mul_e fn_xo_mul_calc(uint32_t       dev_freq, xo_mul_e xo_mul_num)
{
    if(XO_MUL_AUTO == xo_mul_num)
    {
        if(dev_freq < XTAL_FREQ_10M_HZ)
            return XO_MUL_4;
        else if(dev_freq < XTAL_FREQ_45M_HZ)
            return XO_MUL_2;
        else
            return XO_MUL_1;
    }

    return xo_mul_num;
}

uint32_t fn_calc_true_calib_bw(uint32_t ana_bw_hz, uint32_t bb_fs)
{
    uint32_t bw_0 = ( ana_bw_hz * 3     ) >> 1; // 1.5
    uint32_t bw_1 = ( bb_fs     * 26/32 );
    uint32_t bw_calib = (bw_0>bw_1)? bw_1 : bw_0;
    return bw_calib;
}

const uint16_t div_bit_n[] = {2,3,5,2,3,5,4,16};
uint16_t fn_cal_adc_dac_div_n(uint8_t div_reg)
{
    uint16_t div_n;
    uint16_t i;
    div_n = 1;

    for(i=0;i<8;i++)
    {
        div_n = div_n * (((div_reg>>i)&0x1)?div_bit_n[i] : 1);
    }
    return div_n;
}

/*
./GC080X_CMD REG_S 0x604 0x1F
7    DA_SYSPLL_DIV16_FORDAC_EN8 RW 0 Divided by 16 enable in the 8th stage of DAC clock post-divider
6    DA_SYSPLL_DIV4_FORDAC_EN7  RW 0 Divided by 4  enable in the 7th stage of DAC clock post-divider
5    DA_SYSPLL_DIV5_FORDAC_EN6  RW 0 Divided by 5  enable in the 6th stage of DAC clock post-divider
4    DA_SYSPLL_DIV3_FORDAC_EN5  RW 1 Divided by 3  enable in the 5th stage of DAC clock post-divider
3    DA_SYSPLL_DIV2_FORDAC_EN4  RW 1 Divided by 2  enable in the 4th stage of DAC clock post-divider
2    DA_SYSPLL_DIV5_FORDAC_EN3  RW 1 Divided by 5  enable in the 3rd stage of DAC clock post-divider
1    DA_SYSPLL_DIV3_FORDAC_EN2  RW 1 Divided by 3  enable in the 2nd stage of DAC clock post-divider
0    DA_SYSPLL_DIV2_FORDAC_EN1  RW 1 Divided by 2  enable in the 1st stage of DAC clock post-divider
*/
int8_t fn_cal_adc_dac_ratio (uint16_t div_num,uint8_t * div_reg)
{
    //printf("fn_cal_adc_dac_ratio %d\n",div_num);
    uint8_t div2_num = 0;
    uint8_t div5_num = 0;
    uint8_t div3_num = 0;

    if(div_num==0)
    {
        ;
    }
    
    for(div2_num=0;div2_num<9;div2_num++)
    {
        if(div_num%2==0 && div_num!=0)
        {
            div_num = div_num /2 ;
        }
        else
        {
            break;
        }
    }
    //printf("div2_num %d  div_num %d \n",div2_num,div_num);
    for(div5_num=0;div5_num<1;div5_num++)
    {
        if(div_num%5==0 && div_num!=0)
        {
            div_num = div_num /5 ;
        }
        else
        {
            break;
        }
    }
    //printf("div5_num %d  div_num %d \n",div5_num,div_num);
    for(div3_num=0;div3_num<2;div3_num++)
    {
        if(div_num%3==0 && div_num!=0)
        {
            div_num = div_num /3 ;
        }
        else
        {
            break;
        }
    }
    //printf("div3_num %d  div_num %d \n",div3_num,div_num);
    if(div_num!=1)
    {
        ;
    }
    
    // prior to use small divider
    /* bit7-div16 bit6-div4 bit3-div2 bit0-div2 */        
    // 0  0   0000_0000 0x00
    // 1  2   0000_0001 0x01
    // 2  4   0000_1001 0x09
    // 3  8   0100_0001 0x41
    // 4  16  0100_0011 0x43
    // 5  32  1000_0001 0x81
    // 6  64  1000_1001 0x49
    // 7  128 1100_0001 0xC1
    // 8  256 1100_0011 0xC3
    const uint8_t div2_4bit_list[] = {0x00,0x01,0x09,0x41,0x49,0x81,0x89,0xC1,0xC9};
    // prior to use small divider
    /* bit5 */
    // 0  0   0000_0000 0x00
    // 1  5   0010_0000 0x20
    const uint8_t div5_1bit_list[] = {0x00,0x20};
    // prior to use small divider
    /* bit4 bit2*/
    // 0  0   0000_0000 0x00
    // 1  3   0000_0010 0x02
    // 2  9   0001_0010 0x12
    const uint8_t div3_2bit_list[] = {0x00,0x02,0x12};
    
    * div_reg = div2_4bit_list[div2_num]| div5_1bit_list[div5_num] |  div3_2bit_list[div3_num] ;
    return 0;
}

void cal_10_pow_x(int32_t x_fix_int, uint32_t x_frac_bw, int32_t * intg_part, int32_t * frac_part, uint32_t frac_part_bw)
{
    int64_t coeff_log2_10_int;
    int64_t coeff_log2_10_mult_x_int;
    int64_t M_fix;
    int64_t N_fix;
    int64_t shift_bits_0;
    int64_t bit_index;
    int64_t abs_val;
    int64_t N_fix_scale;
    int64_t tiler_int;
    int64_t tiler_power;
    int64_t factorial_n;

    if (x_fix_int == 0)
    {
        *intg_part = 0;
        *frac_part = (1 << frac_part_bw);
        return;
    }

    coeff_log2_10_int = 3566893132ll;
    coeff_log2_10_mult_x_int = x_fix_int * coeff_log2_10_int;

    shift_bits_0 = (30ll + ((int64_t) x_frac_bw));
    M_fix = coeff_log2_10_mult_x_int >> shift_bits_0;

    if (coeff_log2_10_mult_x_int > 0) {
        N_fix = coeff_log2_10_mult_x_int - (M_fix * (1ll << shift_bits_0));
    } else {
        N_fix = coeff_log2_10_mult_x_int - (M_fix * (1ll << shift_bits_0));
    }

    abs_val = (N_fix > 0ll) ? N_fix : (-1ll * N_fix);

    if (N_fix > 0) {
        N_fix_scale = (abs_val >> (x_frac_bw - 1)) * 1ll;
    } else {
        N_fix_scale = (abs_val >> (x_frac_bw - 1)) * -1ll;
    }
    //printf("%4d   \n", (N_fix > 0) ? 1 : -1);
    coeff_log2_10_int = 1488522236ll;
    coeff_log2_10_mult_x_int = coeff_log2_10_int * N_fix_scale;

    tiler_power = coeff_log2_10_mult_x_int >> 2ll;
    factorial_n = 1ll;

    tiler_int = (1ll << 60ll);
    for (bit_index = 1ll; bit_index <= 10ll; bit_index++)
    {
        tiler_int = tiler_int + (tiler_power / factorial_n);
        tiler_power = (tiler_power >> 30ll) * (coeff_log2_10_mult_x_int >> 32ll);
        factorial_n = factorial_n * (bit_index + 1);
    }

    *intg_part = (int32_t) (M_fix);
    *frac_part = (int32_t) (tiler_int >> (60ll - (int64_t) frac_part_bw));

}

int32_t cal_linear_dec_to_log(uint32_t din, uint32_t input_frac_bw, uint32_t output_frac_bw, uint32_t mode)
{
    // the rest of comment is assumed input_frac_bw = 20, output_frac_bw = 8 , means 1/2^8 = 0.0039 < 0.01 resolution
    uint32_t bit_idx = 0;
    uint32_t bit_idx_hi = 0;
    int32_t scale_N = 0;
    uint32_t din_scale = 0;
    int32_t din_m1 = 0;
    int32_t y_fix = 0;
    int32_t sign = 1;
    int32_t din_m1_pow = 0;
    int32_t dout = 0;
    // --------- step 1 get highest bit index ------------- //
    for (bit_idx = 31; bit_idx > 0; bit_idx--) {
        if ((din >> bit_idx) & 0x1) {
            bit_idx_hi = bit_idx;
            break;
        }
    }

    // ---------- step 2 remain 11bit , u1.9 ------------- //
    if (bit_idx_hi >= 9) {
        din_scale = din >> (bit_idx_hi - 9);
    } else {
        din_scale = din << (9 - bit_idx_hi);
    }
    scale_N = ((int32_t) bit_idx_hi) - 9;

    // ----------- step3 if x>3/2,then shift bit + 1
    if (din_scale > 683) {
        scale_N = scale_N + 1;
        din_scale = din_scale >> 1;
    }
    // ------------ step4 get (x-1), 9bit fraction bit -------- //
    din_m1 = din_scale - (1 << 9);

    // -------------step5 tiler expands ------------------ //
    din_m1_pow = din_m1;
    for (bit_idx = 0; bit_idx < 3; bit_idx++) {
        y_fix =
            y_fix + sign * (din_m1_pow << (9 * (2 - (int32_t) bit_idx))) / ((int32_t) bit_idx + 1);
        sign = sign * -1;
        din_m1_pow = din_m1_pow * din_m1;
    }
    y_fix = ROUND_SHIFT(y_fix, 27 - output_frac_bw);

    switch (mode) {
    case 0:                    // log
        {
            int32_t aa = (9 + scale_N - (int32_t) input_frac_bw) * (1 << output_frac_bw);
            aa = ROUND_SHIFT(aa * 355, 9);
            dout = y_fix + aa;
            break;
        }
    case 1:                    // log2
        {
            int32_t tt = (ROUND_SHIFT(y_fix * 739, 9));
            int32_t aa = (9 + scale_N - (int32_t) input_frac_bw) * (1 << output_frac_bw);
            dout = tt + aa;
            break;
        }
    case 2:                    // log10
        {
            int32_t tt = (ROUND_SHIFT(y_fix * 222, 9));
            int32_t aa = (9 + scale_N - (int32_t) input_frac_bw) * (1 << output_frac_bw);
            int32_t bb = (ROUND_SHIFT(aa * 154, 9));
            dout = tt + bb;
            break;
        }
    }
    return dout;
}

static int32_t nco_step[22] = {
    2097152, 1238021, 654136, 332050, 166669, 83416, 41718, 20860,
    10430, 5215, 2608, 1304, 652, 326, 163, 81,
    41, 20, 10, 5, 3, 1
};
void cal_cos_sin(int32_t PhaseIn, int32_t * CosOut, int32_t * SinOut)
{
    int32_t sign_x = 1;
    int32_t sign_y = 1;
    uint32_t iter_cnt = 0;

    int32_t x_update = 0;
    int32_t y_update = 0;
    int32_t x;
    int32_t y;

    int32_t cos_out;
    int32_t sin_out;

    int32_t nco_acc = (int32_t) PhaseIn;
    if (((PhaseIn >> (CORDIC_BW_PHASE - 3)) & 0x3) == 0x1) {
        nco_acc = PhaseIn - (1 << (CORDIC_BW_PHASE - 2));
        sign_x = -1;
        sign_y = -1;
    } else if (((PhaseIn >> (CORDIC_BW_PHASE - 3)) & 0x3) == 0x2) {
        nco_acc = PhaseIn + (1 << (CORDIC_BW_PHASE - 2));
        sign_x = -1;
        sign_y = -1;
    }

    x = (1 << (CORDIC_BW_SINE - 1));
    y = 0;

    for (iter_cnt = 0; iter_cnt < 22; iter_cnt++) {
        if (nco_acc > 0) {
            x_update = x - (y >> iter_cnt);
            y_update = y + (x >> iter_cnt);
            nco_acc = nco_acc - nco_step[iter_cnt];
        } else {
            x_update = x + (y >> iter_cnt);
            y_update = y - (x >> iter_cnt);
            nco_acc = nco_acc + nco_step[iter_cnt];
        }
        x = x_update;
        y = y_update;

    }

    cos_out = (int32_t) (((int64_t) sign_x * ((int64_t) x) * CORDIC_K_SCALE) >> 24ll);
    sin_out = (int32_t) (((int64_t) sign_y * ((int64_t) y) * CORDIC_K_SCALE) >> 24ll);

    if (abs(cos_out) >= (1 << CORDIC_BW_SINE)) {
        cos_out = ((1 << CORDIC_BW_SINE) - 1) * SIGN(cos_out);
    }
    if (abs(sin_out) >= (1 << CORDIC_BW_SINE)) {
        sin_out = ((1 << CORDIC_BW_SINE) - 1) * SIGN(sin_out);
    }

    *CosOut = cos_out;
    *SinOut = sin_out;
}

void cal_atan_amp(int32_t CosIn, int32_t SinIn, uint32_t * AmpOut, int32_t * PhaseOut)
{
    uint32_t scale_num = 0;
    int32_t nco_acc = 0;
    uint32_t iter_cnt;

    int32_t x_update = 0;
    int32_t y_update = 0;
    int32_t x;
    int32_t y;
    uint32_t flag = 0;
    int32_t temp_v;

    // step 1. get quadrature
    x = CosIn;
    y = SinIn;
    if (x < 0) {
        x = -1 * x;
        flag = flag | 0x1;
    }
    if (y < 0) {
        y = -1 * y;
        flag = flag | 0x2;
    }
    if (y > x) {
        temp_v = y;
        y = x;
        x = temp_v;
        flag = flag | 0x4;
    } else {
        temp_v = x;
    }

    // step2. scale input.
    if (temp_v < 8388608)
    {
        for (iter_cnt = 0; iter_cnt <= 22; iter_cnt++)
        {
            if ((temp_v >> (23 - iter_cnt)) & 0x1)
            {
                scale_num = iter_cnt;
                x = x << scale_num;
                y = y << scale_num;
                break;
            }
        }
    }

    for (iter_cnt = 0; iter_cnt < 22; iter_cnt++) {
        if (y < 0) {
            x_update = x - (y >> iter_cnt);
            y_update = y + (x >> iter_cnt);
            nco_acc = nco_acc - nco_step[iter_cnt];
        } else {
            x_update = x + (y >> iter_cnt);
            y_update = y - (x >> iter_cnt);
            nco_acc = nco_acc + nco_step[iter_cnt];
        }
        x = x_update;
        y = y_update;

    }

    switch (flag) {
    case 0:
        {
            break;
        }
    case 1:
        {
            nco_acc = (1 << 23) - nco_acc;
            break;
        }
    case 2:
        {
            nco_acc = 0 - nco_acc;
            break;
        }
    case 3:
        {
            nco_acc = -1 * (1 << 23) + nco_acc;
            break;
        }
    case 4:
        {
            nco_acc = (1 << 22) - nco_acc;
            break;
        }
    case 5:
        {
            nco_acc = (1 << 22) + nco_acc;
            break;
        }
    case 6:
        {
            nco_acc = -1 * (1 << 22) + nco_acc;
            break;
        }
    case 7:
        {
            nco_acc = -1 * (1 << 22) - nco_acc;
            break;
        }
    }
    //printf("flag = %d\n",flag);

    *AmpOut = ROUND_SHIFT_LL((int64_t) x * (int64_t) CORDIC_K_SCALE, (int64_t) (24 + scale_num));
    *PhaseOut = nco_acc;

}

char * fn_trans_float2char(int32_t val, int32_t frac_bit_num, int32_t show_frac_bit_num,char outval[50])
{
    char a[20];
    int32_t c;
    int64_t d;
    int32_t b;
    int32_t i;
    outval[0] = (val < 0) ? '-' : ' ';
    outval[1] = '\0';

    val = abs(val);
    sprintf(a, "%d", val >> frac_bit_num);
    strcat(outval, a);
    strcat(outval, ".\0");

    c = val - (((val) >> frac_bit_num) << frac_bit_num);
    d = (int64_t) c;
    for (i = 0; i < show_frac_bit_num; i++) {
        d = d * 10ll;
    }
    d = ((d) >> (int64_t) frac_bit_num);
    c = (int32_t) d;
    b = sprintf(a, "%d", c);
    for (i = 0; i < (show_frac_bit_num - b); i++)
    {
        strcat(outval, "0\0");
    }
    strcat(outval, a);

    return outval;
}

uint8_t rsb_find_min( int32_t dbfs_rsb[7])
{
    uint8_t min_index;
    uint8_t rsb_cnt;
    int32_t min_power;
    min_index = 0;
    min_power = dbfs_rsb[0];

    for(rsb_cnt=1;rsb_cnt<7;rsb_cnt++)
    {
        if(dbfs_rsb[rsb_cnt]<min_power)
        {
            min_index = rsb_cnt;
            min_power = dbfs_rsb[rsb_cnt];
        }
    }
    return min_index;
}

int32_t hex2dec(char str_hex[])
{
    int32_t i;
    int32_t result=0;
    int32_t t;
    for (i = strlen(str_hex)-1; i>=0; i--)
    {
        if (str_hex[i] >= 'a' && str_hex[i] <= 'f')
        {
            t = (int32_t)(str_hex[i] - 'a') + 10;
            result = result + t * (1<< ((strlen(str_hex)-1-i)*4));
        }
        else if (str_hex[i] >= 'A' && str_hex[i] <= 'F')
        {
            t = (int32_t)(str_hex[i] - 'A') + 10;
            result = result + t * (1<< ((strlen(str_hex)-1-i)*4));
        }
        else if (str_hex[i] >= '0' && str_hex[i] <= '9')
        {
            t = (int32_t)(str_hex[i] - '0');
            result = result + t * (1<< ((strlen(str_hex)-1-i)*4));
        }
        else
        {
            return result;
        }
    }
    return result;
}

void dec2hex_addzero_u8(uint8_t val,uint8_t num, char*str)
{
    uint8_t res;
    uint8_t i;
    if(val>=(1<<(num*4)))
    {
        str[0] = '\0';
        return;
    }
    else
    {
        for(i=0;i<num;i++)
        {
            res = val % 16;
            if(res>=10)
            {
                str[num-i-1] = 'A'+ (char)(res-10);
            }
            else
            {
                str[num-i-1] = '0'+ (char)res;
            }
            val = (val - res)>>4;
        }
        str[num] = '\0';
    }
}

void dec2hex_addzero_u16(uint16_t val,uint16_t num, char*str)
{
    uint16_t res;
    uint16_t i;
    if(val>=(1<<(num*4)))
    {
        return;
    }
    else
    {
        for(i=0;i<num;i++)
        {
            res = val % 16;
            if(res>=10)
            {
                str[num-i-1] = 'A'+ (char)(res-10);
            }
            else
            {
                str[num-i-1] = '0' + (char)res;
            }
            val = (val - res)>>4;
        }
        str[num] = '\0';
    }
}

uint8_t hal_reg_get_bit(gc080x_handle_t dev_handle, uint16_t addr, reg_bit_e bit)
{
    uint8_t val;
    uint8_t ret;

    val = gc080x_spi_get(dev_handle,addr);
    ret = BITS_GET(val,bit,bit);

    return ret;
}

void hal_reg_set_bit(gc080x_handle_t dev_handle, uint16_t addr, reg_bit_e bit)
{
    uint8_t val;

    val = gc080x_spi_get(dev_handle,addr);
    val = BITS_SET(1,val,bit,bit);
    gc080x_spi_set(dev_handle,addr, val);
}

void hal_reg_clr_bit(gc080x_handle_t dev_handle, uint16_t addr, reg_bit_e bit)
{
    uint8_t val;

    val = gc080x_spi_get(dev_handle,addr);
    val = BITS_SET(0,val,bit,bit);
    gc080x_spi_set(dev_handle,addr, val);
}

void simple_sort(int16_t n, int16_t a[])
{
    int16_t i, j, t;

    for (i = 0; i < (n - 1); i++)
        for (j = i + 1; j <= (n - 1); j++)
            if (a[i] > a[j]) {
                t = a[i];
                a[i] = a[j];
                a[j] = t;
            }
}

void hal_spi_bits_set(gc080x_handle_t dev_handle , uint16_t addr , uint8_t set_val, uint8_t hbp, uint8_t lbp)
{
    uint8_t val;
    val = gc080x_spi_get(dev_handle,addr);
    val = BITS_SET(set_val,val,hbp,lbp);
    gc080x_spi_set(dev_handle,addr,val);
}

uint8_t hal_spi_bits_get(gc080x_handle_t dev_handle , uint16_t addr , uint8_t hbp, uint8_t lbp)
{
    uint8_t val;
    uint8_t ret;
    val = gc080x_spi_get(dev_handle,addr);
    ret = BITS_GET(val,hbp,lbp);
    return ret;
}

int8_t fn_dft_inverse_32pt_calc(int32_t din_i[32], int32_t din_q[32], int16_t dout[32])
{
    int16_t fq_idx, ph_idx;
    int16_t index;
    int64_t dout_tmp = 0;
    int32_t sin_val[32] = {
        0,        1636536,  3210181,  4660461,  5931642,  6974873,  7750063,  8227423,
        8388608,  8227423,  7750063,  6974873,  5931642,  4660461,  3210181,  1636536,
        0,       -1636536, -3210181, -4660461, -5931642, -6974873, -7750063, -8227423,
        -8388608,-8227423, -7750063, -6974873, -5931642, -4660461, -3210181, -1636536
    };
    int64_t cos_val_tmp;
    int64_t sin_val_tmp;

    for (fq_idx = 0; fq_idx < 32; fq_idx++)
    {
        dout_tmp = 0;
        for (ph_idx = 0; ph_idx < 32; ph_idx++)
        {
            index = (ph_idx * fq_idx + 8) % 32;
            cos_val_tmp = (int64_t) sin_val[index];
            index = (ph_idx * fq_idx) % 32;
            sin_val_tmp = (int64_t) sin_val[index];
            dout_tmp = dout_tmp + ((int64_t) din_i[ph_idx]) * cos_val_tmp - ((int64_t) din_q[ph_idx]) * sin_val_tmp;    // s26.24 * s25.23  = s50.47 s50.47 + s50.47  = s51.47 s51.47 *32 = s56.52
        }
        dout[fq_idx] = (int16_t) (ROUND_SHIFT_LL(dout_tmp, (38ll)));      // s56.52 >> 38 = s16.24
    }
    return 0;
}

void fn_float_add(int32_t A_val, int32_t A_exp, int32_t B_val, int32_t B_exp,int32_t * C_val, int32_t *C_exp)
{
    int64_t max_val;
    int64_t max_exp;
    int64_t min_val;
    int64_t min_exp;

    if(A_exp>B_exp)
    {
        max_exp = (int64_t)A_exp;
        max_val = (int64_t)A_val;
        min_exp = (int64_t)B_exp;
        min_val = (int64_t)B_val;
    }
    else
    {
        max_exp = (int64_t)B_exp;
        max_val = (int64_t)B_val;
        min_exp = (int64_t)A_exp;
        min_val = (int64_t)A_val;
    }

    max_val = max_val << (int64_t)(max_exp - min_exp);
    min_val = max_val + min_val;

    while( llabs(min_val) > (1ll<<31ll) )
    {
        min_val = min_val >> 1ll;
        min_exp ++;
    }
    *C_val = (int32_t)( min_val );
    *C_exp = (int32_t)( min_exp );
}

void fn_float_mul(int32_t A_val, int32_t A_exp, int32_t B_val,int32_t B_exp,int32_t * C_val, int32_t *C_exp)
{
    int64_t result_val = (int64_t)A_val * (int64_t)B_val;
    int64_t result_exp = (int64_t)(A_exp + B_exp);
    while( llabs(result_val) > (1ll<<31ll) )
    {
        result_val = result_val >> 1ll;
        result_exp++;
    }
    *C_val = (int32_t)( result_val );
    *C_exp = (int32_t)( result_exp );
}

void fn_float_div(int32_t A_val, int32_t A_exp, int32_t B_val,int32_t B_exp,int32_t * C_val, int32_t *C_exp)
{
    int64_t result_val = (((int64_t)A_val)<<32ll) / (int64_t)B_val;
    int64_t result_exp = A_exp - B_exp-32LL;
    while( llabs(result_val) > (1ll<<31ll) )
    {
        result_val = result_val >> 1ll;
        result_exp ++;
    }
    *C_val = (int32_t)( result_val );
    *C_exp = (int32_t)( result_exp );
}

void fn_cal_rsb_adj(dft_rpt_t rpt_dft[5] , int32_t mag_ratio_step, int32_t phg_error_step, int32_t * mag_ratio_diff, int32_t *phg_error_diff)
{
    int32_t rsb_cnt = 0;
    int32_t pow_val[5] = {0};
    int32_t pow_exp[5] = {0};
    int32_t A_val;
    int32_t A_exp;
    int32_t B_val;
    int32_t B_exp;
    int32_t C_val;
    int32_t C_exp;
    int32_t D_val;
    int32_t D_exp;
    int32_t E_val;
    int32_t E_exp;
    int32_t Q1_val,Q2_val,Q3_val,Q4_val,Q5_val,Q6_val;
    int32_t Q1_exp,Q2_exp,Q3_exp,Q4_exp,Q5_exp,Q6_exp;
    for(rsb_cnt =0 ; rsb_cnt <5; rsb_cnt ++)
    {
        A_val = rpt_dft[rsb_cnt].dft_0_i-rpt_dft[rsb_cnt].dft_1_q;
        A_exp = rpt_dft[rsb_cnt].dft_shift;
        B_val = rpt_dft[rsb_cnt].dft_0_q+rpt_dft[rsb_cnt].dft_1_i;
        B_exp = rpt_dft[rsb_cnt].dft_shift;

        fn_float_mul(A_val, A_exp, A_val, A_exp,&C_val, &C_exp);
        fn_float_mul(B_val, B_exp, B_val, B_exp,&D_val, &D_exp);
        fn_float_add(C_val, C_exp, D_val, D_exp,&E_val, &E_exp);

        pow_val[rsb_cnt] = E_val;
        pow_exp[rsb_cnt] = E_exp;

    }

    fn_float_add( pow_val[2],pow_exp[2], -1*pow_val[3]  ,pow_exp[3], &Q1_val,&Q1_exp);
    Q1_exp = Q1_exp - 1;
    fn_float_add( pow_val[4],pow_exp[4], -1*pow_val[0]  ,pow_exp[0], &Q2_val,&Q2_exp);
    Q2_exp = Q2_exp + 1;
    fn_float_add( pow_val[2],pow_exp[2],  -1*pow_val[3] ,pow_exp[3], &Q3_val,&Q3_exp);
    fn_float_add( Q2_val    ,Q2_exp    ,  -1*Q3_val     ,    Q3_exp, &Q4_val,&Q4_exp);
    fn_float_div( Q1_val    ,Q1_exp    ,     Q4_val     ,    Q4_exp, &Q5_val,&Q5_exp);
    fn_float_mul( Q5_val    ,Q5_exp    , mag_ratio_step ,         0, &Q6_val,&Q6_exp);

    //*mag_error_ratio_est = ((mag_goertzle_linear[2] - mag_goertzle_linear[3])/2.0) / (2.0*(mag_goertzle_linear[4] - mag_goertzle_linear[0]) - (mag_goertzle_linear[2] - mag_goertzle_linear[3])) *  (pow(10.0,mag_error_db_step / 20.0) - 1.0);
    //*ph_error_deg_est   =  ((mag_goertzle_linear[0] - mag_goertzle_linear[1])/2.0) / (2.0*(mag_goertzle_linear[4] - mag_goertzle_linear[2]) - (mag_goertzle_linear[0] - mag_goertzle_linear[1])) *  (ph_error_rad_step / 2.0 / M_PI * 360.0);

    if(Q6_exp<0)
    {
        *mag_ratio_diff = Q6_val >> (-1*Q6_exp);
    }
    else
    {
        *mag_ratio_diff = Q6_val << (   Q6_exp);
    }

    //double mag_goertzle_linear[5];
    //double mag_error_ratio_est;
    //double ph_error_deg_est;
    //for(rsb_cnt =0 ; rsb_cnt <5; rsb_cnt ++)
    //{
    //    mag_goertzle_linear[rsb_cnt] =
    //    (pow((double)(rpt_dft[rsb_cnt].dft_0_i-rpt_dft[rsb_cnt].dft_1_q),2.0) +
    //     pow((double)(rpt_dft[rsb_cnt].dft_0_q+rpt_dft[rsb_cnt].dft_1_i),2.0))
    //            * pow(4.0,(double)(rpt_dft[rsb_cnt].dft_shift));
    //    printf("rsb_cnt %d | dft_0_i %10d dft_0_q %10d dft_1_i %10d dft_1_q %10d dft_shift %d\n",
    //           rsb_cnt,
    //           rpt_dft[rsb_cnt].dft_0_i,rpt_dft[rsb_cnt].dft_0_q,
    //           rpt_dft[rsb_cnt].dft_1_i,rpt_dft[rsb_cnt].dft_1_i,
    //           rpt_dft[rsb_cnt].dft_shift);
    //}
    //double mag_ratio_step_flt = (double)mag_ratio_step / pow(2.0,24.0);
    //double phg_error_step_flt = (double)phg_error_step / pow(2.0,24.0)*360;
    //mag_error_ratio_est = ((mag_goertzle_linear[2] - mag_goertzle_linear[3])/2.0) / (2.0*(mag_goertzle_linear[4] - mag_goertzle_linear[0]) - (mag_goertzle_linear[2] - mag_goertzle_linear[3])) * mag_ratio_step_flt;
    //ph_error_deg_est   =  ((mag_goertzle_linear[0] - mag_goertzle_linear[1])/2.0) / (2.0*(mag_goertzle_linear[4] - mag_goertzle_linear[2]) - (mag_goertzle_linear[0] - mag_goertzle_linear[1])) * phg_error_step_flt;
    //gc080x_print("mag_error(float)adj : %.4f\n",mag_error_ratio_est);
    //gc080x_print("phg_error(float)adj : %.4f\n",ph_error_deg_est);

    fn_float_add( pow_val[0],pow_exp[0], -1*pow_val[1] ,pow_exp[1], &Q1_val,&Q1_exp);
    Q1_exp = Q1_exp - 1;
    fn_float_add( pow_val[4],pow_exp[4], -1*pow_val[2] ,pow_exp[2], &Q2_val,&Q2_exp);
    Q2_exp = Q2_exp + 1;
    fn_float_add( pow_val[0],pow_exp[0], -1*pow_val[1] ,pow_exp[1], &Q3_val,&Q3_exp);
    fn_float_add( Q2_val    ,Q2_exp    , -1*Q3_val     ,    Q3_exp, &Q4_val,&Q4_exp);
    fn_float_div( Q1_val    ,Q1_exp    ,    Q4_val     ,    Q4_exp, &Q5_val,&Q5_exp);
    fn_float_mul( Q5_val    ,Q5_exp    , phg_error_step ,        0, &Q6_val,&Q6_exp);

    if(Q6_exp<0)
    {
        *phg_error_diff = Q6_val >> (-1*Q6_exp);
    }
    else
    {
        *phg_error_diff = Q6_val << (   Q6_exp);
    }
}

int16_t tx_qec_gain_calc(uint16_t gain_dbfs_f8b)
{
    int16_t fiiq_coeff;
    int32_t backoff_dB = -1*(((int16_t)gain_dbfs_f8b) + 256) * (1<<10);
    backoff_dB = backoff_dB /20;
    int32_t intg_part, frac_part;
    cal_10_pow_x(backoff_dB, 18, &intg_part, &frac_part, 16);

    int32_t db_tmp = ROUND_SHIFT(((0x4000 >> abs(intg_part)) * frac_part),16);
    fiiq_coeff = (int16_t)db_tmp;

    return fiiq_coeff;
}

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
#define MAIN_ENSM_LUT_SIZE          (   0x118    )
#define TRX_BAND_LUT_SIZE           (   0x20     )
#define SX_CAL_LUT_SIZE             (   0x100    )
#define SX_CONFIG_LUT_SIZE          (   0x1B0    )
#define TXLO_CAL_LUT_SIZE           (   0x20     )
#define TRX_BW_LUT_SIZE             (   0x5A0    )
#define TX_GAIN_LUT_SIZE            (   0x128    )
#define IP2_CAL_LUT_SIZE            (   0x08     )
#define TRX_IQ_LUT_SIZE             (   0x3E8    )

#define LINE_NUM    4

void read_Main_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------Main Lut Start----------------\n");
    for( i = 0; i <= MAIN_ENSM_LUT_SIZE; i++)
    {
        addr_h=i/256;
        addr_l=i%256;
        FPRINTF_CC(file,"{");
        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);
        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x81);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x01, 0x00);

        FPRINTF_CC(file,"0x%02x,"   ,gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,"   ,gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,"   ,gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n",gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    FPRINTF_CC(file,"----------------------Main Lut End----------------\n");

}

void read_TrxBw_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------TrxBw Lut Start----------------\n");
    for( i = 0; i <= TRX_BW_LUT_SIZE; i++)
    {
        addr_h=i/256;
        addr_l=i%256;

        FPRINTF_CC(file,"{");
        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);

        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x20);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x00, 0x20);

        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n",gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    FPRINTF_CC(file,"----------------------TrxBw Lut End----------------\n");

}

void read_TrxBand_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------TrxBand Lut Start----------------\n");
    for( i = 0; i <= TRX_BAND_LUT_SIZE; i++ )
    {
        addr_h=i/256;
        addr_l=i%256;
        FPRINTF_CC(file,"{");
        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);
        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x80);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x00, 0x80);

        FPRINTF_CC(file,"0x%02x,"   ,gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,"   ,gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,"   ,gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n",gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    FPRINTF_CC(file,"----------------------TrxBand Lut End----------------\n");
}

void read_RxIP2_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------RxIP2 Lut Start----------------\n");
    for( i = 0; i <= IP2_CAL_LUT_SIZE; i++)
    {
        addr_h=i/256;
        addr_l=i%256;

        FPRINTF_CC(file,"{");
        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);
        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x40);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x00, 0x40);

        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n",gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);

    }
    FPRINTF_CC(file,"----------------------RxIP2 Lut End----------------\n");
}

void read_SxConfig_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------SxConfig Lut Start----------------\n");
    for( i = 0; i <= SX_CONFIG_LUT_SIZE; i++ )
    {
        addr_h=i/256;
        addr_l=i%256;
        FPRINTF_CC(file,"{");

        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);
        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x02);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x00, 0x02);

        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n",gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    FPRINTF_CC(file,"----------------------SxConfig Lut End----------------\n");

}

void read_SxCal_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------SxCal Lut Start----------------\n");
    for( i = 0; i <= SX_CAL_LUT_SIZE; i++ )
    {
        addr_h=i/256;
        addr_l=i%256;
        FPRINTF_CC(file,"{");

        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);
        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x08);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x00, 0x08);

        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,",gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n",gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    FPRINTF_CC(file,"----------------------SxCal Lut End----------------\n");
}

void read_Tx_Gain_Lut(gc080x_handle_t dev_handle ,FILE *file)
{
    int i=0;
    int addr_h, addr_l;

    FPRINTF_CC(file,"----------------------TxGain Lut Start----------------\n");
    for( i = 0; i <= TX_GAIN_LUT_SIZE; i++)
    {
        addr_h=i/256;
        addr_l=i%256;
        FPRINTF_CC(file,"{");

        gc080x_spi_set(dev_handle,0x0B6,(unsigned char)addr_h);
        gc080x_spi_set(dev_handle,0x0B7,(unsigned char)addr_l);
        FPRINTF_CC(file,"0x%02x,0x%02x,",addr_l, addr_h);

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x04);
        FPRINTF_CC(file,"0x%02x,0x%02x,", 0x00, 0x04);

        FPRINTF_CC(file,"0x%02x,"    ,gc080x_spi_get(dev_handle,0x0BF));
        FPRINTF_CC(file,"0x%02x,"    ,gc080x_spi_get(dev_handle,0x0BE));
        FPRINTF_CC(file,"0x%02x,"    ,gc080x_spi_get(dev_handle,0x0BD));
        FPRINTF_CC(file,"0x%02x},\n" ,gc080x_spi_get(dev_handle,0x0BC));

        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    FPRINTF_CC(file,"----------------------TxGain Lut End----------------\n");
}

void gc080x_chip_lut_to_file_dump(gc080x_handle_t dev_handle ,char * file_name)
{
    FILE *file;
    if(file_name!=NULL)
    {
        file = fopen(file_name, "w");
        if(file==NULL)
        {
            return;
        }
    }
    else
    {
        file = NULL;
    }

    read_Main_Lut      (dev_handle,file);
    read_TrxBw_Lut     (dev_handle,file);
    read_TrxBand_Lut   (dev_handle,file);
    read_RxIP2_Lut     (dev_handle,file);
    read_SxConfig_Lut  (dev_handle,file);
    read_SxCal_Lut     (dev_handle,file);
    read_Tx_Gain_Lut   (dev_handle,file);

    if(file!=NULL)
    {
        fflush(file);
        fclose(file);
    }

    return ;
}

#define    DIGTOP_START     (0x000)
#define    DIGTOP_END       (0x0F9)
#define    TXRXIQ_1_START   (0x200)
#define    TXRXIQ_1_END     (0x49B)
#define    TXRXIQ_2_START   (0xA00)
#define    TXRXIQ_2_END     (0xC9B)
#define    GCTRL_D_START    (0xE00)
#define    GCTRL_D_END      (0xEF5)
#define    GCTRL_A_START    (0x100)
#define    GCTRL_A_END      (0x14D)
#define    RG_RES_START     (0xD00)
#define    RG_RES_END       (0xD43)
#define    CM_START         (0x900)
#define    CM_END           (0x904)
#define    LDO_START        (0x800)
#define    LDO_END          (0x820)
#define    TEST_AUX_START   (0x828)
#define    TEST_AUX_END     (0x843)
#define    LOOPBACK_START   (0x846)
#define    LOOPBACK_END     (0x84B)
#define    AD_START         (0x850)
#define    AD_END           (0x85A)
#define    AUXADC1_START    (0x860)
#define    AUXADC1_END      (0x868)
#define    AUXADC2_START    (0x869)
#define    AUXADC2_END      (0x871)
#define    PAD_START        (0x880)
#define    PAD_END          (0x88D)
#define    SYSPLL_1_START   (0x600)
#define    SYSPLL_1_END     (0x613)
#define    SYSPLL_2_START   (0x6F0)
#define    SYSPLL_2_END     (0x6F1)
#define    SX_START         (0x614)
#define    SX_END           (0x61C)
#define    SX_RX_START      (0x61E)
#define    SX_RX_END        (0x635)
#define    SX_TX_START      (0x637)
#define    SX_TX_END        (0x64E)
#define    RX1_1_START      (0x650)
#define    RX1_1_END        (0x66D)
#define    RX1_2_START      (0x6D0)
#define    RX1_2_END        (0x6D9)
#define    RX2_1_START      (0x66E)
#define    RX2_1_END        (0x68B)
#define    RX2_2_START      (0x6E0)
#define    RX2_2_END        (0x6E9)
#define    RX1_ADC_START    (0x696)
#define    RX1_ADC_END      (0x6AB)
#define    RX2_ADC_START    (0x6B4)
#define    RX2_ADC_END      (0x6C9)
#define    TX1_1_START      (0x700)
#define    TX1_1_END        (0x747)
#define    TX1_2_START      (0x7E0)
#define    TX1_2_END        (0x7E0)
#define    TX2_1_START      (0x748)
#define    TX2_1_END        (0x78F)
#define    TX2_2_START      (0x7E1)
#define    TX2_2_END        (0x7E1)
#define    TX1DAC_1_START   (0x790)
#define    TX1DAC_1_END     (0x7A2)
#define    TX1DAC_2_START   (0x7C0)
#define    TX1DAC_2_END     (0x7C7)
#define    TX2DAC_1_START   (0x7A3)
#define    TX2DAC_1_END     (0x7B5)
#define    TX2DAC_2_START   (0x7D0)
#define    TX2DAC_2_END     (0x7D7)

typedef struct GC080X_CHIP_REG {
    char reg_module_name[16];
    int  reg_start1;
    int  reg_end1;
    int  reg_start2;
    int  reg_end2;
}GC080X_CHIP_REG_T;

GC080X_CHIP_REG_T g_chip_reg_info[] =
{
    {"DIGTOP"  , DIGTOP_START      , DIGTOP_END    ,              0,            0},
    {"TXRXIQ1" , TXRXIQ_1_START    , TXRXIQ_1_END  ,              0,            0},
    {"TXRXIQ2" , TXRXIQ_2_START    , TXRXIQ_2_END  ,              0,            0},
    {"GCTRL_D" , GCTRL_D_START     , GCTRL_D_END   ,              0,            0},
    {"GCTRL_A" , GCTRL_A_START     , GCTRL_A_END   ,              0,            0},
    {"RG_RES"  , RG_RES_START      , RG_RES_END    ,              0,            0},
    {"CM"      , CM_START          , CM_END        ,              0,            0},
    {"LDO"     , LDO_START         , LDO_END       ,              0,            0},
    {"TEST_AUX", TEST_AUX_START    , TEST_AUX_END  ,              0,            0},
    {"LOOPBACK", LOOPBACK_START    , LOOPBACK_END  ,              0,            0},
    {"AD"      , AD_START          , AD_END        ,              0,            0},
    {"AUXADC1" , AUXADC1_START     , AUXADC1_END   ,              0,            0},
    {"AUXADC2" , AUXADC2_START     , AUXADC2_END   ,              0,            0},
    {"PAD"     , PAD_START         , PAD_END       ,              0,            0},
    {"SYSPLL"  , SYSPLL_1_START    , SYSPLL_1_END  , SYSPLL_2_START, SYSPLL_2_END},
    {"SX"      , SX_START          , SX_END        ,              0,            0},
    {"SXRX"    , SX_RX_START       , SX_RX_END     ,              0,            0},
    {"SXTX"    , SX_TX_START       , SX_TX_END     ,              0,            0},
    {"RX1"     , RX1_1_START       , RX1_1_END     ,    RX1_2_START,    RX1_2_END},
    {"RX2"     , RX2_1_START       , RX2_1_END     ,    RX2_2_START,    RX2_2_END},
    {"RX1ADC"  , RX1_ADC_START     , RX1_ADC_END   ,              0,            0},
    {"RX2ADC"  , RX2_ADC_START     , RX2_ADC_END   ,              0,            0},
    {"TX1"     , TX1_1_START       , TX1_1_END     ,    TX1_2_START,    TX1_2_END},
    {"TX2"     , TX2_1_START       , TX2_1_END     ,    TX2_2_START,    TX2_2_END},
    {"TX1DAC"  , TX1DAC_1_START    , TX1DAC_1_END  , TX1DAC_2_START, TX1DAC_2_END},
    {"TX2DAC"  , TX2DAC_1_START    , TX2DAC_1_END  , TX2DAC_2_START, TX2DAC_2_END},
};

void gc080x_chip_reg_to_file_dump(gc080x_handle_t dev_handle, char *filename)
{
    int i, j, cnt = 0;
    FILE *file;

    if(filename!=NULL)
    {
        file = fopen(filename, "w");
        if(file==NULL)
        {
            return;
        }
    }
    else
    {
        file = NULL;
    }

    for(i = 0; i < (int)(sizeof(g_chip_reg_info)/sizeof(g_chip_reg_info[0])); i++)
    {
        FPRINTF_CC(file,"[%s]=[\n", g_chip_reg_info[i].reg_module_name);
        cnt = 0;
        if((g_chip_reg_info[i].reg_start1 != 0) || (g_chip_reg_info[i].reg_end1 != 0))
        {
            for(j = g_chip_reg_info[i].reg_start1; j <= g_chip_reg_info[i].reg_end1; j++)
            {
                if(((cnt % LINE_NUM) == 0) && (cnt != 0))
                    FPRINTF_CC(file,"\n");
                FPRINTF_CC(file,"0x%03x=0x%02x, ", j, gc080x_spi_get(dev_handle,j));
                cnt++;
            }
        }

        if((g_chip_reg_info[i].reg_start2 != 0) || (g_chip_reg_info[i].reg_end2 != 0))
        {
            for(j = g_chip_reg_info[i].reg_start2; j <= g_chip_reg_info[i].reg_end2; j++)
            {
                if(((cnt % LINE_NUM) == 0) && (cnt != 0))
                    FPRINTF_CC(file,"\n");
                FPRINTF_CC(file,"0x%03x=0x%02x, ", j, gc080x_spi_get(dev_handle,j));
                cnt++;
            }
        }
        FPRINTF_CC(file,"]\n\n");
    }

    if(file!=NULL)
    {
        fflush(file);
        fclose(file);
    }

    return;
}

#endif

