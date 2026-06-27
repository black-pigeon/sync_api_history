/***************************************************************************//**
 *   @file   gc080x_task.c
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

#include "./gc080x_task.h"

void gc080x_chip_reset(gc080x_handle_t dev_handle, unsigned int wait_ms)
{
    gc080x_io_set(dev_handle, GC080X_PIN_RESET, GC080X_PIN_LOW);
    gc080x_us_delay((wait_ms * 1000));
    gc080x_io_set(dev_handle, GC080X_PIN_RESET, GC080X_PIN_HIGH);
    gc080x_us_delay((wait_ms * 1000));
    gc080x_io_set(dev_handle, GC080X_PIN_RESET, GC080X_PIN_LOW);

    return;
}

int8_t gc080x_chip_por(gc080x_handle_t dev_handle, uint16_t max_try_times)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t   ret     = GC080X_OK;
    uint16_t try_cnt =0         ;

    max_try_times = (max_try_times==0)?1:max_try_times;

    while (try_cnt<max_try_times)
    {
        gc080x_chip_reset(dev_handle,100);
        gc080x_us_delay(5000);
        ret = gc080x_cm_init(dev_handle);
        if(ret == GC080X_OK)
        {
            break;
        }
        try_cnt ++;
    }

    if (try_cnt==max_try_times)
    {
        ERROR_HANDLE("Initial SPI connection attempt failed.\nPlease check power supply and SPI configuration.\n");
        FUNC_QUIT();
        return ret;
    }
    gc080x_us_delay(100000); // delay 100ms or increase unlock probability when occurs extreme temperature

    FUNC_QUIT();
    return ret;
}

void gc080x_chip_manual_ena(gc080x_handle_t dev_handle, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();

    if(ena==ENA_ON)
    {
        gc080x_spi_set(dev_handle, 0x816, 0x01);   // LDO
        gc080x_spi_set(dev_handle, 0x634, 0x04);   // SX_RX
        gc080x_spi_set(dev_handle, 0x64D, 0x04);   // SX_TX
        gc080x_spi_set(dev_handle, 0x650, 0x01);   // RX1
        gc080x_spi_set(dev_handle, 0x66E, 0x01);   // RX2
        gc080x_spi_set(dev_handle, 0x698, 0x80);   // RX1ADC
        gc080x_spi_set(dev_handle, 0x6B6, 0x80);   // RX2ADC
        gc080x_spi_set(dev_handle, 0x600, 0x03);   // SYSPLL
        gc080x_spi_set(dev_handle, 0x747, 0x01);   // TX1
        gc080x_spi_set(dev_handle, 0x78f, 0x01);   // TX2
        gc080x_spi_set(dev_handle, 0x790, 0x09);   // TX1DAC and TX1HBF
        gc080x_spi_set(dev_handle, 0x7A3, 0x09);   // TX2DAC and TX1HBF
        gc080x_spi_set(dev_handle, 0x00A, 0x80);   // FIR    //
        gc080x_ensm_man_ena(dev_handle,ENA_ON,MANUAL_FDD);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x816, 0x00);
        gc080x_spi_set(dev_handle, 0x600, 0x02);
        gc080x_spi_set(dev_handle, 0x634, 0x00);
        gc080x_spi_set(dev_handle, 0x64D, 0x00);
        gc080x_spi_set(dev_handle, 0x650, 0x00);
        gc080x_spi_set(dev_handle, 0x66E, 0x00);
        gc080x_spi_set(dev_handle, 0x698, 0x00);
        gc080x_spi_set(dev_handle, 0x6B6, 0x00);
        gc080x_spi_set(dev_handle, 0x747, 0x00);
        gc080x_spi_set(dev_handle, 0x78F, 0x00);
        gc080x_spi_set(dev_handle, 0x790, 0x00);
        gc080x_spi_set(dev_handle, 0x7A3, 0x00);
        gc080x_spi_set(dev_handle, 0xD05, 0x63);
        gc080x_spi_set(dev_handle, 0x00A, 0x00);
        gc080x_ensm_man_ena(dev_handle,ENA_OFF,MANUAL_FDD);
        gc080x_dflt_ovf_clr(dev_handle,TRX_CHN1);
        gc080x_dflt_ovf_clr(dev_handle,TRX_CHN2);
    }

    FUNC_QUIT();
    return ;
}

void gc080x_chip_refclk_init     (gc080x_handle_t dev_handle , chip_ver_e chip_ver, xo_type_e xo_type , xo_mul_e xo_mul_num,uint32_t dev_freq)
{
    FUNC_ENTER();
    FUNC_PRINT();
    
    gc080x_xo_init        (dev_handle ,xo_type  ,chip_ver);
    gc080x_x4_init        (dev_handle                    );
    gc080x_refclk_init    (dev_handle,xo_mul_num,dev_freq );
    gc080x_syspll_init    (dev_handle                    );
    gc080x_sx_init        (dev_handle                    );

    FUNC_QUIT();
    return ;
}

void gc080x_chip_afe_setup (gc080x_handle_t dev_handle , chip_mode_e chip_mode, dig_if_e dig_if,sx_fc_mode_e sx_fc_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();

    ena_e     chn_ena[2];
    trx_chn_e chn;

    mode_to_chn_enable    (chip_mode, chn_ena);

    gc080x_sx_lo_init     (dev_handle , 2    );
    gc080x_sx_tx_init     (dev_handle        );
    gc080x_sx_rx_init     (dev_handle , 2    );

    gc080x_adc_init       (dev_handle , chn_ena    );
    gc080x_dac_init       (dev_handle );
    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        if(chn_ena[chn]==ENA_ON)
        {
            gc080x_rx_init         (dev_handle , chn  );
            gc080x_rx_band_reg_set (dev_handle , chn  );
        }
    }
    gc080x_tx_init                (dev_handle , chip_mode);
    gc080x_cm_vio_rsel_set        (dev_handle , 3);
    gc080x_cm_fc_ena              (dev_handle , ENA_OFF);
    gc080x_xo_fc_ena              (dev_handle , 0);
    gc080x_cm_vio_ldo_ld_en       (dev_handle,  ENA_OFF);
    gc080x_cm_mdig_ld_en          (dev_handle,  ENA_OFF);
    gc080x_pad_init               (dev_handle , dig_if);

    // use config3 to improve sx lock sucess probability
    if(sx_fc_mode==SX_FC_MODE_AUTO || sx_fc_mode == SX_FC_MODE_FORCE_ON)
    {
        gc080x_cm_vio_bypass_set      (dev_handle, ENA_ON);
        gc080x_sx_vco_vb_0p8V_set     (dev_handle, 3);
        gc080x_sx_ivco_fc_reg_en      (dev_handle, SX_TX,ENA_ON);
        gc080x_sx_ivco_fc_reg_en      (dev_handle, SX_RX,ENA_ON);
        gc080x_sx_vco_bias_fc_reg_ena (dev_handle, ENA_ON);
    }
    FUNC_QUIT();
    return ;
}

void gc080x_chip_dfe_setup    (gc080x_handle_t dev_handle, chip_mode_e  chip_mode, dig_if_e dig_if)
{
    FUNC_ENTER();
    FUNC_PRINT();
    trx_chn_e chn;
    ena_e     chn_ena[2];
    mode_to_chn_enable    (chip_mode, chn_ena);

    gc080x_dflt_init         (dev_handle, chn_ena, 2, 4);
    gc080x_ensm_init         (dev_handle, chip_mode);

    if(gc080x_efuse_verify_info_get(dev_handle, EFUSE_VERIFY_TRX_NUM_TYPE) == 0)
        gc080x_ensm_init         (dev_handle, CH2_FDD);
        
    gc080x_dif_init          (dev_handle, dig_if,chip_mode);

    gc080x_rx_dc_dig_init (dev_handle);

    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        if(chn_ena[chn]==ENA_ON)
        {
            gc080x_rx_qec_init        (dev_handle, chn);
            gc080x_tx_qec_init        (dev_handle, chn);

        }
    }

    gc080x_dac_dc_force_en(dev_handle,TRX_CHN1,SEL_I,ENA_ON,0);
    gc080x_dac_dc_force_en(dev_handle,TRX_CHN1,SEL_Q,ENA_ON,0);
    gc080x_dac_dc_force_en(dev_handle,TRX_CHN2,SEL_I,ENA_ON,0);
    gc080x_dac_dc_force_en(dev_handle,TRX_CHN2,SEL_Q,ENA_ON,0);

    FUNC_QUIT();
    return;
}

static const uint8_t S_BOX[16] = {0xC,0x5,0x6,0xB,0x9,0x0,0xA,0xD,0x3,0xE,0xF,0x8,0x4,0x7,0x1,0x2};
uint8_t bit_rearrange(uint8_t val) { 
    uint8_t b3 = (val >> 3) & 0x1;
    uint8_t b2 = (val >> 2) & 0x1;
    uint8_t b1 = (val >> 1) & 0x1;
    uint8_t b0 = val & 0x1;
   
    return (b1 << 3) | (b3 << 2) | (b0 << 1) | b2;
}

uint8_t obfuscate_advanced(uint8_t chip_id) {
    uint8_t step1 = ((chip_id << 2) | (chip_id >> 2)) & 0xF;
    uint8_t step2 = step1 ^ EFUSE_KEY1;
    uint8_t step3 = S_BOX[step2];
    uint8_t step4 = bit_rearrange(step3);
    uint8_t obf_id = (step4 ^ EFUSE_KEY2) % 16;     
    return obf_id;
}

static const uint8_t INV_S_BOX[16] = {0x5,0xE,0xF,0x8,0xC,0x1,0x2,0xD,0xB,0x4,0x6,0x3,0x0,0x7,0x9,0xA};
static uint8_t bit_rearrange_inv(uint8_t val) {
  
    uint8_t r3 = (val >> 3) & 0x1; 
    uint8_t r2 = (val >> 2) & 0x1; 
    uint8_t r1 = (val >> 1) & 0x1;   
    uint8_t r0 = val & 0x1;          
    
    return (r2 << 3) | (r0 << 2) | (r3 << 1) | r1;
}

uint8_t deobfuscate_advanced(uint8_t obf_id) {
    uint8_t step1 = obf_id ^ EFUSE_KEY2;
    uint8_t step2 = bit_rearrange_inv(step1);
    uint8_t step3 = INV_S_BOX[step2];
    uint8_t step4 = step3 ^ EFUSE_KEY1;
    uint8_t deobf = ((step4 >> 2) | (step4 << 2)) & 0xF;
    return deobf;
}

static int32_t _fn_efuse_id_to_ver_convert ( uint8_t chip_id, chip_ver_e  * chip_ver  );
static int32_t _fn_efuse_id_to_info_convert( uint8_t chip_id, chip_info_t * chipIdInfo);

static int32_t  _fn_efuse_id_to_ver_convert(uint8_t chip_id, chip_ver_e * chip_ver  )
{
    chip_id = ((chip_id & 0xF0) >> 4);

    switch(chip_id)
    {
    case 0x0:
        *chip_ver = CHIP_VERSION_D1;
        break;
    case 0x2:
    case 0xA:
        *chip_ver = CHIP_VERSION_D2;
        break;
    case 0x3:
        *chip_ver = CHIP_VERSION_E1;
        break;
    case 0x4:
        *chip_ver = CHIP_VERSION_GSREDA1;
        break;
    case 0x5:
    case 0xD:
        *chip_ver = CHIP_VERSION_F1;
        break;
    case 0x6:
    case 0xE:
        *chip_ver = CHIP_VERSION_GSREDB1;
        break;
    case 0x7:
        *chip_ver = CHIP_VERSION_F2;
        break;
    default:
        *chip_ver = CHIP_VERSION_D1;
        break;
    }
    return 0;
}
static int32_t _fn_efuse_id_to_info_convert(uint8_t chip_id, chip_info_t* chipIdInfo)
{
    int32_t ret = GC080X_OK;
    _fn_efuse_id_to_ver_convert(chip_id, &(chipIdInfo->chip_ver));
    chip_id = (chip_id & 0x0F);
    switch(chip_id)
    {
    case 0x0: // GC0800
        chipIdInfo->low_freq       = FREQ_30M;
        chipIdInfo->high_freq      = FREQ_6_125G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_100M;
        chipIdInfo->tx_num         = 2;
        chipIdInfo->rx_num         = 2;
        ret = GC080X_OK;
        break;

    case 0x1: // GC0801
        chipIdInfo->low_freq       = FREQ_30M;
        chipIdInfo->high_freq      = FREQ_6G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_60M;
        chipIdInfo->tx_num         = 2;
        chipIdInfo->rx_num         = 2;
        ret = GC080X_OK;
        break;

    case 0x2: // GC0802
        chipIdInfo->low_freq       = FREQ_200M;
        chipIdInfo->high_freq      = FREQ_5G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_100M;
        chipIdInfo->tx_num         = 2;
        chipIdInfo->rx_num         = 2;
        ret = GC080X_OK;
        break;

    case 0x3: // GC0803
    case 0x8: // GC0808
        chipIdInfo->low_freq       = FREQ_200M;
        chipIdInfo->high_freq      = FREQ_3G_800M;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_60M;
        chipIdInfo->tx_num         = 2;
        chipIdInfo->rx_num         = 2;
        ret = GC080X_OK;
        break;

    case 0x4: // GC0804
        chipIdInfo->low_freq       = FREQ_30M;
        chipIdInfo->high_freq      = FREQ_6G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_60M;
        chipIdInfo->tx_num         = 1;
        chipIdInfo->rx_num         = 1;
        ret = 0;
        break;

    case 0x5: // GC0805
        chipIdInfo->low_freq       = FREQ_200M;
        chipIdInfo->high_freq      = FREQ_3G_800M;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_60M;
        chipIdInfo->tx_num         = 1;
        chipIdInfo->rx_num         = 1;
        ret = GC080X_OK;
        break;

    case 0x6: // GC0806
    case 0xC: // GC0802H
        chipIdInfo->low_freq       = FREQ_30M;
        chipIdInfo->high_freq      = FREQ_6_125G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_100M;
        chipIdInfo->tx_num         = 2;
        chipIdInfo->rx_num         = 2;
        ret = GC080X_OK;
        break;

    case 0x7: // GC0807
        chipIdInfo->low_freq       = FREQ_30M;
        chipIdInfo->high_freq      = FREQ_5G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_100M;
        chipIdInfo->tx_num         = 2;
        chipIdInfo->rx_num         = 2;
        ret = GC080X_OK;
        break;

    case 0xD: // GC0802L
    case 0x9: // GC0809
        chipIdInfo->low_freq       = FREQ_30M;
        chipIdInfo->high_freq      = FREQ_6G;
        chipIdInfo->low_bandwidth  = BANDWIDTH_12K;
        chipIdInfo->high_bandwidth = BANDWIDTH_100M;
        chipIdInfo->tx_num         = 1;
        chipIdInfo->rx_num         = 1;
        ret = GC080X_OK;
        break;

    default:
        chipIdInfo->low_freq       = 1;
        chipIdInfo->high_freq      = 1;
        chipIdInfo->low_bandwidth  = 1;
        chipIdInfo->high_bandwidth = 1;
        chipIdInfo->tx_num         = 0;
        chipIdInfo->rx_num         = 0;
        ret = GC080X_ERR_PARA;
        break;
    }

    return ret;
}

/*
int32_t gc080x_efuse_chip_id_info_verify(gc080x_handle_t dev_handle, uint32_t xtal_hz, uint64_t rxFlo_hz, uint64_t txFlo_hz, chip_mode_e mode, uint32_t bw_hz)
{
    FUNC_ENTER();
    FUNC_PRINT();
    chip_info_t info, *pInfo = &info;
    uint16_t efuse_reg = 0xD33;
    uint8_t efuse_reg_val;
    uint64_t maxFlo = (rxFlo_hz >= txFlo_hz)? rxFlo_hz:txFlo_hz;
    uint64_t minFlo = (rxFlo_hz <= txFlo_hz)? rxFlo_hz:txFlo_hz;

    efuse_reg_val = gc080x_spi_get(dev_handle, efuse_reg);
    gc080x_spi_set(dev_handle, efuse_reg, efuse_reg_val & 0x0F);

    if(! _gc080x_efuse_chip_id_get(dev_handle, xtal_hz, pInfo))
    {
        //printf("maxFlo:%lld, minFlo:%lld, high_freq:%lld, low_freq:%lld, bw_hz:%d, high_bandwidth:%d.\n",
        //                maxFlo, minFlo, pInfo->high_freq, pInfo->low_freq, bw_hz, pInfo->high_bandwidth);
        if(( maxFlo > pInfo->high_freq) || (minFlo < pInfo->low_freq))
        {
            printf("Chip info Err, Trx flo parameter Err.\n");
            FUNC_QUIT();
            return GC080X_ERR_PARA;
        }
        else
        {
            efuse_reg_val = efuse_reg_val | 0x40;
            gc080x_spi_set(dev_handle, efuse_reg,efuse_reg_val);
        }

        if(bw_hz > (pInfo->high_bandwidth+30000))
        {
            printf("Chip info Err, Trx Bandwith parameter Err.\n");
            FUNC_QUIT();
            return GC080X_ERR_PARA;
        }
        else
        {
            efuse_reg_val = efuse_reg_val | 0x20;
            gc080x_spi_set(dev_handle, efuse_reg,efuse_reg_val);
        }

        if((mode == CH1_CH2_FDD) || (mode == CH1_CH2_TDD))
        {
            if((pInfo->tx_num != 2) || (pInfo->rx_num != 2))
            {
                printf("Chip info Err, Trx mode parameter Err.\n");
                FUNC_QUIT();
                return GC080X_ERR_PARA;
            }
            else
            {
                efuse_reg_val = efuse_reg_val | 0x10;
                gc080x_spi_set(dev_handle, efuse_reg,  efuse_reg_val);
            }

        }
        else
        {
            efuse_reg_val = efuse_reg_val | 0x10;
            gc080x_spi_set(dev_handle, efuse_reg,  efuse_reg_val);
        }
    }
    else
    {    
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    FUNC_QUIT();
    return GC080X_OK;
}
*/

#if CHIP_CFG_USE_V23 ==1
int8_t gc080x_chip_cfg_auto_calc(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    phy->status.sys_vco     = 2949120000ULL;
    phy->calib.rpt_sx_range_cal.vco_min[SX_RX] = 6300000000ULL;
    phy->calib.rpt_sx_range_cal.vco_min[SX_TX] = 6300000000ULL;
    uint8_t bw_index;
    for(bw_index=0;bw_index<phy->config.cfg_basic.bw_num;bw_index++)
    {
        if(g_bw_list[bw_index]==0)
        {
            // LTE1.5p
            phy->status.sts_bw[bw_index].rx_osr = 16;
            phy->status.sts_bw[bw_index].tx_osr = 64;
            phy->status.sts_bw[bw_index].adc_div_ratio = 32;
            phy->status.sts_bw[bw_index].dac_div_ratio = 24;
        }
        else if(g_bw_list[bw_index]==1)
        {
            // LTE3
            phy->status.sts_bw[bw_index].rx_osr = 16;
            phy->status.sts_bw[bw_index].tx_osr = 32;
            phy->status.sts_bw[bw_index].adc_div_ratio = 16;
            phy->status.sts_bw[bw_index].dac_div_ratio = 24;
        }
        else if(g_bw_list[bw_index]==2)
        {
            // LTE5
            phy->status.sts_bw[bw_index].rx_osr = 16;
            phy->status.sts_bw[bw_index].tx_osr = 16;
            phy->status.sts_bw[bw_index].adc_div_ratio = 8;
            phy->status.sts_bw[bw_index].dac_div_ratio = 24;
        }
        else if(g_bw_list[bw_index]==3)
        {
            // LTE10
            phy->status.sts_bw[bw_index].rx_osr = 16;
            phy->status.sts_bw[bw_index].tx_osr = 16;
            phy->status.sts_bw[bw_index].adc_div_ratio = 4;
            phy->status.sts_bw[bw_index].dac_div_ratio = 12;
        }
        else if(g_bw_list[bw_index]==4)
        {
            // LTE20
            phy->status.sts_bw[bw_index].rx_osr = 8;
            phy->status.sts_bw[bw_index].tx_osr = 8;
            phy->status.sts_bw[bw_index].adc_div_ratio =  4;
            phy->status.sts_bw[bw_index].dac_div_ratio = 12;
        }
        else if(g_bw_list[bw_index]==5)
        {
            // LTE40
            phy->status.sts_bw[bw_index].rx_osr = 4;
            phy->status.sts_bw[bw_index].tx_osr = 8;
            phy->status.sts_bw[bw_index].adc_div_ratio = 4;
            phy->status.sts_bw[bw_index].dac_div_ratio = 6;
        }
        else if(g_bw_list[bw_index]==6)
        {
            // LTE60
            phy->status.sts_bw[bw_index].rx_osr = 4;
            phy->status.sts_bw[bw_index].tx_osr = 8;
            phy->status.sts_bw[bw_index].adc_div_ratio = 4;
            phy->status.sts_bw[bw_index].dac_div_ratio = 6;
        }
        else if(g_bw_list[bw_index]==7)
        {
            // LTE80
            phy->status.sts_bw[bw_index].rx_osr = 2;
            phy->status.sts_bw[bw_index].tx_osr = 4;
            phy->status.sts_bw[bw_index].adc_div_ratio =  4;
            phy->status.sts_bw[bw_index].dac_div_ratio =  6;
        }
        else if(g_bw_list[bw_index]==8)
        {
            // LTE100
            phy->status.sts_bw[bw_index].rx_osr = 2;
            phy->status.sts_bw[bw_index].tx_osr = 4;
            phy->status.sts_bw[bw_index].adc_div_ratio =  4;
            phy->status.sts_bw[bw_index].dac_div_ratio =  6;
        }
    }

    FUNC_QUIT();
        return 0;
}

#else

#define MAX_CANDIDATES 18
#define LO_DIV_COUNT   18

static const uint8_t lo_div_sel[LO_DIV_COUNT] =
{
    2,  3,  4,  5,  6,  8,  9, 10,
   12, 15, 16, 18, 20, 24, 25, 30,
   32, 36
};

typedef struct {
    uint64_t sys_nco_candidate[MAX_CANDIDATES];
    uint32_t score_list[MAX_CANDIDATES];
    uint8_t  valid_cnt;
} nco_candidates_t;

static int8_t validate_input_params(uint32_t dev_freq, uint32_t bb_fs)
{
    if(dev_freq > MAX_DEV_CLK || dev_freq < MIN_DEV_CLK)
    {
        gc080x_print("cal_best_sysnco : dev_freq %u must >5000000ull and <128000000ull\n", dev_freq);
        return GC080X_ERR_UNDEFINED;
    }

    if(bb_fs > MAX_BB_CLK || bb_fs < MIN_BB_CLK)
    {
        gc080x_print("cal_best_sysnco : bb_fs %u must >1000000ull and <128000000ull\n", bb_fs);
        return GC080X_ERR_UNDEFINED;
    }

    return 0;
}

static int8_t calculate_osr_values(uint32_t bb_fs, uint8_t *tx_osr, uint8_t *rx_osr, uint32_t *tx_dac, uint32_t *rx_adc)
{
    uint16_t tx_osr_tt;
    uint16_t rx_osr_tt;
    tx_osr_tt = ((uint8_t)1) << log2_floor(MAX_DAC_CLK / bb_fs);

    if(tx_osr_tt >= 64)
    {
        *tx_osr = 64;
    }
    else if(tx_osr_tt < 2)
    {
        gc080x_print("cal_best_sysnco : txosr %d must >=2\n", *tx_osr);
        return GC080X_ERR_UNDEFINED;
    }
    else
    {
        *tx_osr = (uint8_t)tx_osr_tt;
    }
    *tx_dac = ((uint32_t)*tx_osr) * bb_fs;

    rx_osr_tt = ((uint8_t)1) << log2_floor(MAX_ADC_CLK / bb_fs);
    if(rx_osr_tt >= 16)
    {
        *rx_osr = 16;
    }
    else if(rx_osr_tt < 2)
    {
        gc080x_print("cal_best_sysnco : rxosr %d must >=2\n", *rx_osr);
        return GC080X_ERR_UNDEFINED;
    }
    else
    {
        *rx_osr = (uint8_t)rx_osr_tt;
    }
    *rx_adc = ((uint32_t)*rx_osr) * bb_fs;

    return 0;
}

static int32_t is_valid_nco_candidate(uint64_t sys_nco_tmp, uint32_t dac_div_tmp, uint32_t rx_adc)
{
    uint8_t j;
    if(sys_nco_tmp < 3800000000ull && sys_nco_tmp > 1900000000ull && dac_div_tmp >= 16 && dac_div_tmp <= 255)
    {
        uint64_t adc_div_tmp = sys_nco_tmp;
        uint64_t module_result = do_div(&adc_div_tmp, 3ull * rx_adc);

        if(module_result == 0)
        {
            for( j = 0; j < LO_DIV_COUNT; j++)
            {
                if(adc_div_tmp == ((uint64_t)lo_div_sel[j]))
                {
                    return 1; // 有效
                }
            }
        }
    }
    return 0;
}

static int8_t find_nco_candidates(uint64_t dev_freq, uint64_t tx_dac, uint64_t rx_adc, nco_candidates_t *candidates)
{
    uint8_t i;
    candidates->valid_cnt = 0;

    for( i = 0; i < LO_DIV_COUNT; i++)
    {
        uint64_t sys_nco_tmp = tx_dac * lo_div_sel[i];
        uint64_t dac_div_tmp = sys_nco_tmp;
        do_div(&dac_div_tmp, dev_freq);
        if(is_valid_nco_candidate(sys_nco_tmp, dac_div_tmp, rx_adc))
        {
            if(candidates->valid_cnt < MAX_CANDIDATES)
            {
                candidates->sys_nco_candidate[candidates->valid_cnt] = sys_nco_tmp;
                candidates->valid_cnt++;
            }
        }
    }

    return (candidates->valid_cnt > 0) ? 0 : -1;
}

static void calculate_candidate_scores(uint64_t dev_freq, nco_candidates_t *candidates)
{
    uint8_t i;
    for( i = 0; i < candidates->valid_cnt; i++)
    {
        uint64_t div_result = candidates->sys_nco_candidate[i];
        uint64_t res_result = do_div(&div_result, dev_freq);

        if(res_result == 0)
        {
            candidates->score_list[i] = 10000;
        }
        else
        {
            candidates->score_list[i] = 0;
        }
        candidates->score_list[i] += 3000 - (uint32_t)abs(((int32_t)(candidates->sys_nco_candidate[i] / 1000000ull)) - 3000);
    }
}
#if 0
static void print_candidate_info(uint32_t bb_fs, uint8_t rx_osr, uint32_t rx_adc,
                                uint8_t tx_osr, uint32_t tx_dac, uint32_t dev_freq,
                                nco_candidates_t *candidates)
{
    uint8_t i;
    for( i = 0; i < candidates->valid_cnt; i++)
    {
        uint64_t div_result = candidates->sys_nco_candidate[i];
        uint64_t res_result = do_div(&div_result, dev_freq);

        gc080x_print("%d score :%d \n    nco : %12"PRIu64" | bb fs %d \n    rxosr %2u adc rate %12u adc_lo_div %2u \n    txosr %2u dac rate %12u dac_lo_div %2u \n    int div %u frac mmd %u\n",
                 i,
                 candidates->score_list[i],
                 candidates->sys_nco_candidate[i],
                 bb_fs,
                 rx_osr, rx_adc, (uint32_t)(candidates->sys_nco_candidate[i] / 3ull / rx_adc),
                 tx_osr, tx_dac, (uint32_t)(candidates->sys_nco_candidate[i] / tx_dac),
                 (uint32_t)div_result, (uint32_t)res_result);
    }
}
#endif

// 选择最佳候选值
static uint8_t select_best_candidate(nco_candidates_t *candidates)
{
    uint8_t i;
    uint8_t max_index = 0;
    uint32_t max_value = 0;

    for( i = 0; i < candidates->valid_cnt; i++)
    {
        if(max_value < candidates->score_list[i])
        {
            max_value = candidates->score_list[i];
            max_index = i;
        }
    }

    return max_index;
}
#if 0
static void print_selected_nco_info(
    uint64_t sys_nco,
    uint32_t bb_fs,
    uint8_t  rx_osr,
    uint32_t rx_adc,
    uint8_t  tx_osr,
    uint32_t tx_dac,
    uint32_t score)
{
    gc080x_print("select nco : \n");
    gc080x_print("nco : %12"PRIu64" | bb fs %12u | rxosr %2d adc rate %12u adc_lo_div %2d | txosr %2d dac rate %12u dac_lo_div %2d | frac mmd %d\n",
             sys_nco,
             bb_fs,
             rx_osr, rx_adc, (uint8_t)(sys_nco / 3ull / (uint64_t)rx_adc),
             tx_osr, tx_dac, (uint8_t)(sys_nco / (uint64_t)tx_dac),
             (score > 10000) ? 1 : 0);
}
#endif

int8_t cal_best_sysnco_fixed(uint32_t dev_freq, uint32_t bb_fs, uint64_t *sys_nco, uint8_t *p_tx_osr, uint8_t *p_rx_osr)
{
    uint8_t tx_osr  = 0;
    uint8_t rx_osr  = 0;
    uint32_t tx_dac = 0;
    uint32_t rx_adc = 0;
    nco_candidates_t candidates;

    if(validate_input_params(dev_freq, bb_fs) != 0)
    {
        return GC080X_ERR_UNDEFINED;
    }

    if(calculate_osr_values(bb_fs, &tx_osr, &rx_osr, &tx_dac, &rx_adc) != 0)
    {
        return GC080X_ERR_UNDEFINED;
    }

    if(find_nco_candidates(dev_freq, tx_dac, rx_adc, &candidates) != 0)
    {
        return GC080X_ERR_UNDEFINED;
    }

    calculate_candidate_scores(dev_freq, &candidates);

    //print_candidate_info(bb_fs, rx_osr, rx_adc, tx_osr, tx_dac, dev_freq, &candidates);

    uint8_t best_index = select_best_candidate(&candidates);
    *sys_nco = candidates.sys_nco_candidate[best_index];

    //print_selected_nco_info(*sys_nco, bb_fs, rx_osr, rx_adc, tx_osr, tx_dac, candidates.score_list[best_index]);

    *p_tx_osr = tx_osr;
    *p_rx_osr = rx_osr;

    return 0;
}

int8_t gc080x_efuse_verify_info_get(gc080x_handle_t dev_handle, efuse_verify_bit_type_t verify_bit)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = -1;
    uint8_t rd;

    rd = gc080x_spi_get(dev_handle, 0xED1);
    if( (rd >> verify_bit) & 0x01 )
    {
        ret = 0;
    }
    else
    {
        ret = -1;
    }
    ret = 0;
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_chip_cfg_auto_calc(gc080x_phy_t * phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  bw_index;
    int8_t   ret     = 0;
    uint64_t sys_nco[MAX_BW_NUM];
    for(bw_index=0;bw_index<phy->config.cfg_basic.bw_num;bw_index++)
    {
        ret = cal_best_sysnco_fixed(
            phy->config.cfg_basic.dev_freq,
            phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate,
            &sys_nco[bw_index],
            &phy->status.sts_bw[bw_index].tx_osr,
            &phy->status.sts_bw[bw_index].rx_osr);
        CHECK_RETURN(ret,"cannot detect valid sysvco");
        phy->status.sts_bw[bw_index].adc_div_ratio = (uint8_t) ( sys_nco[bw_index] / ((uint64_t)phy->status.sts_bw[bw_index].rx_osr) / ((uint64_t)phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate) / 3ull);
        phy->status.sts_bw[bw_index].dac_div_ratio = (uint8_t) ( sys_nco[bw_index] / ((uint64_t)phy->status.sts_bw[bw_index].tx_osr) / ((uint64_t)phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate)       );
        if(bw_index>=1)
        {
            if(sys_nco[bw_index]!=sys_nco[bw_index-1])
            {
                FUNC_QUIT();
                return (GC080X_ERR_PARA|ret);
            }
        }
        //gc080x_print("adc_div_ratio %d rx_osr %d\n",phy->status.sts_bw[bw_index].adc_div_ratio,phy->status.sts_bw[bw_index].rx_osr);
        //gc080x_print("dac_div_ratio %d tx_osr %d\n",phy->status.sts_bw[bw_index].dac_div_ratio,phy->status.sts_bw[bw_index].tx_osr);
    }
    phy->status.sys_vco = sys_nco[0];
    FUNC_QUIT();
    return ret;
}

#endif

int8_t gc080x_chip_cfg_chk(gc080x_phy_t * phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t       ret =0;
    int8_t       chip_type_freq_ok = 1;
    int8_t       chip_type_bw_ok   = 1;
    int8_t       chip_type_mode_ok = 1;
    uint8_t      bw_index;
    efuse_info_t efuse_info;
    chip_info_t  chip_info ;

    gc080x_efuse_all_info_get ( phy->dev_handle, &efuse_info);
    _fn_efuse_id_to_info_convert(efuse_info.id,&chip_info);

    phy->status.chip_ver        = chip_info.chip_ver;
    if(phy->config.cfg_basic.bw_num>MAX_BW_NUM)
    {
        ERROR_HANDLE("set band num is large than MAX_BAND_NUM");
        return GC080X_ERR_PARA;
    }

    if(((phy->config.cfg_basic.rx_flo_hz <= chip_info.high_freq && phy->config.cfg_basic.tx_flo_hz <= chip_info.high_freq) &&
        ((phy->config.cfg_basic.rx_flo_hz <= chip_info.high_freq && phy->config.cfg_basic.tx_flo_hz <= chip_info.high_freq)))==0)
    {
        ERROR_HANDLE("efuse freq error\n");
        chip_type_mode_ok = 0;
    }

    for(bw_index=0;bw_index<phy->config.cfg_basic.bw_num;bw_index++)
    {
        if((
              (phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz <= chip_info.high_bandwidth) &&
              (phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz <= chip_info.high_bandwidth) &&
              (phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz >= chip_info.low_bandwidth) &&
              (phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz >= chip_info.low_bandwidth))==0)
        {
            chip_type_bw_ok = 0;
            ERROR_HANDLE("efuse bw error\n");
            break;
        }
    }

    if((phy->config.cfg_basic.mode == RX1_TX2_FDD) || (phy->config.cfg_basic.mode == RX2_TX1_FDD) ||
        (phy->config.cfg_basic.mode == CH1_CH2_FDD) || (phy->config.cfg_basic.mode == CH1_CH2_TDD))
    {
        if((chip_info.rx_num < 2) || (chip_info.tx_num < 2))
        {
            chip_type_mode_ok = 0;
            ERROR_HANDLE("efuse mode error\n");
        }
    }

    gc080x_spi_set(phy->dev_handle, VERIFY_ADDR - deobfuscate_advanced(VERIFY_OBF_OFFSET),
                  (chip_type_freq_ok << EFUSE_VERIFY_TRX_FREQ_TYPE) |
                  (chip_type_bw_ok   << EFUSE_VERIFY_TRX_BW_TYPE  ) |
                  (chip_type_mode_ok << EFUSE_VERIFY_TRX_NUM_TYPE ) | 0x00);

    ret = gc080x_chip_cfg_auto_calc(phy);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_PARA);
    }
    gc080x_spi_set(phy->dev_handle,0x79C,(uint8_t)((phy->config.cfg_basic.dev_freq>>24)&0xFF));
    gc080x_spi_set(phy->dev_handle,0x7A0,(uint8_t)((phy->config.cfg_basic.dev_freq>>16)&0xFF));
    gc080x_spi_set(phy->dev_handle,0x7AF,(uint8_t)((phy->config.cfg_basic.dev_freq>>8 )&0xFF));
    gc080x_spi_set(phy->dev_handle,0x7B3,(uint8_t)((phy->config.cfg_basic.dev_freq    )&0xFF));

    phy->status.ref_freq = fn_sx_fref_calc(phy->config.cfg_basic.dev_freq, phy->config.cfg_advance.xo_mul_num);
    gc080x_sx_config_lut_sel(phy->dev_handle, SX_CFG_LUT_FREF_SMALL);

    phy->status.sts_sw = PHY_INIT_ING;
    FUNC_QUIT();
    return ret;
}

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
void _gc080x_chip_mainlut_file_dump(gc080x_handle_t dev_handle , FILE * fp )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_idx;
    uint8_t reg_num;
    uint16_t da_addr;
    uint8_t da_val;
    uint8_t state_index;

    // ------------- MAIN LUT ---------------- //
    reg_num = sizeof(g_ensm_addr_list)/sizeof(g_ensm_addr_list[0]);
    fprintf(fp,"[MAIN_LUT]\n");
    fprintf(fp,"        ");

    //printf("[MAIN_LUT]\n");
    //printf("    ");

    for(state_index=0;state_index<=26;state_index++)
    {
        fprintf(fp,"%2d ",state_index);
    }
    fprintf(fp,"\n");

    //for(state_index=0;state_index<=26;state_index++)
    //{
    //    printf("%2d ",state_index);
    //}
    //printf("\n");

    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        da_addr     = g_ensm_addr_list[reg_idx];
        //printf("0x%03x | ",da_addr);
        fprintf(fp,"0x%03x | ",da_addr);
        for(state_index=0;state_index<=26;state_index++)
        {
            if(gc080x_lut_mainlut_reg_get( dev_handle,da_addr,state_index,&da_val)<0)
            {
                ERROR_HANDLE("cannot find register %03x\n",da_addr);
            }
            fprintf(fp,"%02x ",da_val);
            //printf("%02x ",da_val);

        }
        fprintf(fp,"\n");
        //printf("\n");
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_mainlut_print(gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_idx;
    uint8_t reg_num;
    uint16_t da_addr;
    uint8_t da_val;
    uint8_t state_index;

    reg_num = sizeof(g_ensm_addr_list)/sizeof(g_ensm_addr_list[0]);
    printf("[MAIN_LUT]\n");
    printf("    ");
    for(state_index=0;state_index<=26;state_index++)
    {
        printf("%2d ",state_index);
    }
    printf("\n");
    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        da_addr     = g_ensm_addr_list[reg_idx];
        printf("0x%03x | ",da_addr);
        for(state_index=0;state_index<=26;state_index++)
        {
            if(gc080x_lut_mainlut_reg_get( dev_handle,da_addr,state_index,&da_val)<0)
            {
                ERROR_HANDLE("cannot find register %03x\n",da_addr);
            }
            printf("%02x ",da_val);

        }
        printf("\n");
    }
    FUNC_QUIT();
}

void _gc080x_chip_rx_bw_file_dump(gc080x_handle_t dev_handle , FILE * fp ,trx_chn_e chn , uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_idx;
    uint8_t reg_num;
    const uint16_t * reg_sel;
    reg_sel = (chn==TRX_CHN1)?g_lut_rx1_bw_addr_list:g_lut_rx2_bw_addr_list;

    reg_num = sizeof(g_lut_rx1_bw_addr_list)/sizeof(g_lut_rx1_bw_addr_list[0]);
    fprintf(fp,"[RX_BW]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[RX1]");
    }
    else
    {
        fprintf(fp,"[RX2]");
    }
    fprintf(fp,"[BWIDX%d]\n",bw_index);
    uint8_t da_val;
    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        gc080x_lut_trx_bw_reg_get(dev_handle,reg_sel[reg_idx],bw_index,&da_val);
        fprintf(fp,"0x%03x | 0x%02x\n",reg_sel[reg_idx],da_val);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_rx_dc_file_dump(gc080x_handle_t dev_handle , FILE * fp ,trx_chn_e chn , rx_port_e rx_port)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lmt_index;
    uint8_t lpf_index;
    uint8_t i_val;
    uint8_t q_val;
    fprintf(fp,"[RX_DC]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[RX1]");
    }
    else
    {
        fprintf(fp,"[RX2]");
    }

    fprintf(fp,"[TIA]\n");
    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        gc080x_rx_tia_ofst_lut_get(dev_handle,chn,rx_port,5-lmt_index,&i_val,&q_val);
        fprintf(fp,"%2d | %3d %3d\n",lmt_index,i_val,q_val);
    }
    fprintf(fp,"\n");

    fprintf(fp,"[RX_DC]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[RX1]");
    }
    else
    {
        fprintf(fp,"[RX2]");
    }

    fprintf(fp,"[BQ]\n");
    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        for(lpf_index=0;lpf_index<=12;lpf_index++)
        {
            gc080x_rx_bq_ofst_lut_get(dev_handle,chn,5-lmt_index,12-lpf_index,&i_val,&q_val);
            fprintf(fp,"%2d %2d| %3d %3d\n",lmt_index,lpf_index,i_val,q_val);
        }
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_rx_iq_file_dump (gc080x_handle_t dev_handle , FILE * fp, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    //gc080x_rx_qec_fiiq_lut_set();
    uint8_t i;
    int16_t fdiq_coeff[32];

    gc080x_rx_qec_fdiq_lut_get(dev_handle,chn,bw_index,fdiq_coeff);
    fprintf(fp,"[RX_IQ]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[RX1]\n");
    }
    else
    {
        fprintf(fp,"[RX2]\n");
    }
    for(i=0;i<32;i++)
    {
        fprintf(fp,"%2d | %-10d\n",i,fdiq_coeff[i]);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_syspll_div_dump   (gc080x_handle_t dev_handle , FILE * fp, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    fprintf(fp,"[SYSPLL]\n");
    fprintf(fp,"0x6F0 | 0x%02x\n",gc080x_adc_clk_div_lut_get(dev_handle,bw_index));
    fprintf(fp,"0x604 | 0x%02x\n",gc080x_dac_clk_div_lut_get(dev_handle,bw_index));
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_rx_band_file_dump (gc080x_handle_t dev_handle , FILE * fp, trx_chn_e chn, band_type_e band_type)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  reg_num;
    uint8_t  reg_idx;
    uint8_t  da_val;
    uint16_t da_addr;
    const uint16_t * reg_list;

    if(chn==TRX_CHN1)
    {
        reg_list = g_lut_rx1_band_addr_list;
    }
    else
    {
        reg_list = g_lut_rx2_band_addr_list;
    }
    reg_num = sizeof(g_lut_rx1_band_addr_list)/sizeof(g_lut_rx1_band_addr_list[0]);

    fprintf(fp,"[RX_BAND]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[RX1]\n");
    }
    else
    {
        fprintf(fp,"[RX2]\n");
    }

    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        da_addr = reg_list[reg_idx];
        gc080x_lut_trx_band_reg_get(dev_handle,da_addr,band_type,&da_val);
        fprintf(fp,"0x%03x|0x%02x\n",reg_list[reg_idx],da_val);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_sx_band_file_dump (gc080x_handle_t dev_handle , FILE * fp, sx_sel_e sx_sel, band_type_e band_type)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(sx_sel==SX_RX)
    {
        fprintf(fp,"[SX_BAND][RX]\n");
        fprintf(fp,"0x665/0x683 | 0x%02x\n", gc080x_sx_rx_lo_div_lut_get(dev_handle,band_type));
    }
    else
    {
        uint8_t val[2];
        fprintf(fp,"[SX_BAND][TX]\n");
        gc080x_sx_tx_lut_get(dev_handle, band_type , val);
        fprintf(fp,"0x703/0x74B | 0x%02x\n",val[0]);
        fprintf(fp,"0x72A/0x772 | 0x%02x\n",val[1]);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_sx_config_file_dump (gc080x_handle_t dev_handle,FILE * fp, uint8_t sx_config_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint16_t index;
    uint8_t  val[4];
    fprintf(fp,"[SX_CONFIG]\n");
    fprintf(fp,"     0x621 0x622 0x628 0x629 0x62A 0x62B 0x62C 0x62D 0x630 0x635\n");
    fprintf(fp,"     0x63A 0x63B 0x641 0x642 0x643 0x644 0x645 0x646 0x649 0x64E\n");
    for(index=0;index<71;index++)
    {
        addr = (uint16_t)sx_config_sel*213+3*index;
        gc080x_lut_word_get(dev_handle,SX_CONFIG_LUT,addr,val);
        fprintf(fp,"%4d|0x%02x  0x%02x  0x%02x  0x%02x  ",index,val[0],val[1],val[2],val[3]);
        addr ++;
        gc080x_lut_word_get(dev_handle,SX_CONFIG_LUT,addr,val);
        fprintf(fp,"0x%02x  0x%02x  0x%02x  0x%02x  ",val[0],val[1],val[2],val[3]);
        addr ++;
        gc080x_lut_word_get(dev_handle,SX_CONFIG_LUT,addr,val);
        fprintf(fp,"0x%02x  0x%02x\n",val[0],val[1]);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_sx_scap_file_dump (gc080x_handle_t dev_handle, FILE * fp)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val[4];
    fprintf(fp,"[SX_CAL]");
    for(addr=0;addr<256;addr++)
    {
        gc080x_lut_word_get(dev_handle,SX_CAL_LUT,addr,val);
        fprintf(fp,"%4d|%4d",addr*2  ,(((uint16_t)val[0])<<8)|((uint16_t)val[1]));
        fprintf(fp,"%4d|%4d",addr*2+1,(((uint16_t)val[2])<<8)|((uint16_t)val[3]));
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_fir_file_dump (gc080x_handle_t dev_handle, FILE * fp , trx_chn_e chn, trx_sel_e trx_sel, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(trx_sel==RX_DIR)
    {
        fprintf(fp,"[RX_FIR][RX");
    }
    else
    {
        fprintf(fp,"[TX_FIR][TX");
    }
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"1]");
    }
    else
    {
        fprintf(fp,"2]");
    }
    fprintf(fp,"[BWIDX%d]\n",bw_index);
    int16_t tap_val[64];
    uint16_t i;
    gc080x_dflt_fir_coeff_lut_get(dev_handle,chn,trx_sel,bw_index,tap_val,128);
    for(i=0;i<64;i++)
    {
        fprintf(fp,"%4d | %d\n",i,tap_val[i]);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_bw_file_dump(gc080x_handle_t dev_handle , FILE * fp ,trx_chn_e chn , uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_idx;
    uint8_t reg_num;
    const uint16_t * reg_sel;
    reg_sel = (chn==TRX_CHN1)?g_lut_tx1_bw_addr_list:g_lut_tx2_bw_addr_list;
    reg_num = sizeof(g_lut_tx1_bw_addr_list)/sizeof(g_lut_tx1_bw_addr_list[0]);

    fprintf(fp,"[TX_BW]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[TX1]");
    }
    else
    {
        fprintf(fp,"[TX2]");
    }
    fprintf(fp,"[BWIDX%d]\n",bw_index);
    uint8_t da_val;
    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        gc080x_lut_trx_bw_reg_get(dev_handle,reg_sel[reg_idx],bw_index,&da_val);
        fprintf(fp,"0x%03x | 0x%02x\n",reg_sel[reg_idx],da_val);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_dc_file_dump(gc080x_handle_t dev_handle , FILE * fp ,trx_chn_e chn , uint8_t bw_index, uint8_t bb_index_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t bb_index ;
    uint8_t val[4]   ;
    bw_type_e bw_type;
    bw_type = bw_index>=2? BW_TYPE_1 : BW_TYPE_0;

    fprintf(fp,"[TX_DC]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[TX1]\n");
    }
    else
    {
        fprintf(fp,"[TX2]\n");
    }
    fprintf(fp,"bb_idx  | tia_i  tia_q  bq_i  bq_q\n");
    for(bb_index=0;bb_index<bb_index_num;bb_index++)
    {
        lut_addr = bw_type*100+bb_index*4 + ((chn==TRX_CHN1)?1:3) ;
        gc080x_lut_word_get(dev_handle, TX_GAIN_LUT, lut_addr, val);
        fprintf(fp,"%6d | %4d %4d %4d %4d\n",bb_index,val[0],val[2],val[1],val[3]);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_iq_file_dump(gc080x_handle_t dev_handle , FILE * fp ,trx_chn_e chn , band_type_e band_type , uint8_t bw_index, uint8_t bb_index_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t bb_index;
    bw_type_e bw_type;
    fprintf(fp,"[TX_IQ]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[TX1]");
    }
    else
    {
        fprintf(fp,"[TX2]");
    }

    bw_type = bw_index>=2? BW_TYPE_1 : BW_TYPE_0;
    if(band_type==BAND_TYPE_0)
    {
        fprintf(fp,"[BAND_0]");
    }
    else
    {
        fprintf(fp,"[BAND_1]");
    }
    if(bw_type==BW_TYPE_0)
    {
        fprintf(fp,"[BWTYPE_0]\n");
    }
    else
    {
        fprintf(fp,"[BWTYPE_1]\n");
    }
    uint16_t fiiq_real;
    uint16_t fiiq_imag;
    double  fiiq_real_flt;
    double  fiiq_imag_flt;
    double  mag_ratio;
    double  phg_error;
    for(bb_index=0;bb_index<bb_index_num;bb_index++)
    {
        gc080x_tx_qec_fiiq_lut_get(dev_handle,chn,band_type,bw_type,bb_index,&fiiq_real,&fiiq_imag);
        fprintf(fp,"%4d | 0x%04x 0x%04x",bb_index,fiiq_real,fiiq_imag);
        fiiq_imag_flt = (double)fiiq_imag;
        if(fiiq_imag_flt>=pow(2.0,15.0))
        {
            fiiq_imag_flt -= pow(2.0,16.0);
        }
        fiiq_real_flt = (double)fiiq_real / pow(2.0,14.0);
        fiiq_imag_flt = fiiq_imag_flt / pow(2.0,14.0);
        phg_error = atan( fiiq_imag_flt );
        mag_ratio = cos(phg_error)/fiiq_real_flt;
        fprintf(fp,"%8.4f %8.4f\n",mag_ratio,phg_error*360.0/2/3.1415926);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_lol_file_dump(gc080x_handle_t dev_handle , FILE * fp ,trx_chn_e chn , band_type_e band_type , uint8_t bw_index, uint8_t bb_index_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t bb_index;
    bw_type_e bw_type;
    fprintf(fp,"[TX_LOL]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[TX1]");
    }
    else
    {
        fprintf(fp,"[TX2]");
    }

    bw_type = bw_index>=2? BW_TYPE_1 : BW_TYPE_0;
    if(band_type==BAND_TYPE_0)
    {
        fprintf(fp,"[BAND_0]");
    }
    else
    {
        fprintf(fp,"[BAND_1]");
    }
    if(bw_type==BW_TYPE_0)
    {
        fprintf(fp,"[BWTYPE_0]\n");
    }
    else
    {
        fprintf(fp,"[BWTYPE_1]\n");
    }

    int16_t dc_i;
    int16_t dc_q;
    for(bb_index=0;bb_index<bb_index_num;bb_index++)
    {
        gc080x_tx_lol_lut_get(dev_handle,chn,band_type,bw_type,bb_index,&dc_i,&dc_q);
        fprintf(fp,"%4d | %4d %4d\n",bb_index,dc_i,dc_q);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_band_file_dump(gc080x_handle_t dev_handle , FILE * fp , trx_chn_e chn , band_type_e band_type )
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t * reg_list;
    uint8_t reg_idx;
    uint8_t reg_num;
    uint8_t val[2];
    uint8_t da_val;

    gc080x_rx_band_lut_get(dev_handle, chn ,  band_type ,val);

    reg_list = (chn==TRX_CHN1)?g_lut_tx1_band_addr_list:g_lut_tx2_band_addr_list;
    reg_num  = (sizeof(g_lut_tx1_band_addr_list)/sizeof(g_lut_tx1_band_addr_list[0]));

    fprintf(fp,"[TX_BAND]");
    if(chn==TRX_CHN1)
    {
        fprintf(fp,"[TX1]\n");
    }
    else
    {
        fprintf(fp,"[TX2]\n");
    }

    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        gc080x_lut_trx_band_reg_get(dev_handle,reg_list[reg_idx],band_type,&da_val);
        fprintf(fp,"0x%03x | 0x%02x\n",reg_list[reg_idx], da_val);
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_pa_file_dump   (gc080x_handle_t dev_handle , FILE * fp, trx_chn_e chn, band_type_e band_type , uint8_t max_pa_idx_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_idx;
    uint8_t da_val;
    uint8_t reg_num;
    uint8_t pa_index;

    const uint16_t * list;

    list = (chn==TRX_CHN1)?g_lut_tx1_pa_addr_list:g_lut_tx2_pa_addr_list;
    fprintf(fp,"[TX_PA][TX%d]\n",chn+1);
    reg_num = sizeof(g_lut_tx1_pa_addr_list) / sizeof(g_lut_tx1_pa_addr_list[0]);

    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        fprintf(fp,"0x%03x | ",list[reg_idx]);
        for(pa_index=0;pa_index<max_pa_idx_num;pa_index++)
        {
            gc080x_lut_tx_pa_reg_get(dev_handle,list[reg_idx],band_type,pa_index,&da_val);
            fprintf(fp,"0x%02x ",da_val);
        }
        fprintf(fp,"\n");
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void _gc080x_chip_tx_bb_file_dump   (gc080x_handle_t dev_handle , FILE * fp , trx_chn_e chn, uint8_t bw_index, uint8_t max_bb_idx_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_idx;
    uint8_t da_val;
    uint8_t reg_num;
    uint8_t bb_index;
    const uint16_t * list;
    bw_type_e bw_sel;

    bw_sel = (bw_index<2)?BW_TYPE_0:BW_TYPE_1;

    list = (chn==TRX_CHN1)?g_lut_tx1_bb_addr_list:g_lut_tx2_bb_addr_list;
    fprintf(fp,"[TX_BB][TX%d]\n",chn+1);
    reg_num = sizeof(g_lut_tx1_bb_addr_list) / sizeof(g_lut_tx1_bb_addr_list[0]);

    for(reg_idx=0;reg_idx<reg_num;reg_idx++)
    {
        fprintf(fp,"0x%03x | ",list[reg_idx]);
        for(bb_index=0;bb_index<max_bb_idx_num;bb_index++)
        {
            gc080x_lut_tx_bb_reg_get(dev_handle,list[reg_idx],bw_sel,bb_index,&da_val);
            fprintf(fp,"0x%02x ",da_val);
        }
        fprintf(fp,"\n");
    }
    fprintf(fp,"\n");
    FUNC_QUIT();
}

void   gc080x_chip_lut_file_dump  (
    void            * dev_handle   ,
    char            * file_name    ,
    chip_mode_e       chip_mode    ,
    lo_hybrid_mode_e  lo_hybrid_mode,
    ena_e             sw_fcal      ,
    rx_port_e         rx_port[2]   ,
    uint8_t        bw_index     ,
    band_type_e       band_type    ,
    uint8_t           pa_index_num ,
    uint8_t           bb_index_num
)
{
    FUNC_ENTER();
    FUNC_PRINT();
    FILE * fp;
    fp = fopen(file_name,"wt");
    if(fp==NULL)
    {
        ERROR_HANDLE("cannot open the file\n");
        FUNC_QUIT();
        return;
    }

    // --------
    ena_e rx_en[2];
    ena_e tx_en[2];
    mode_to_rx_enable(chip_mode,rx_en);
    mode_to_tx_enable(chip_mode,tx_en);

    // MAIN LUT
    _gc080x_chip_mainlut_file_dump (dev_handle, fp );

    // SYSPLL
    _gc080x_chip_syspll_div_dump   (dev_handle, fp , bw_index);

    // RFPLL
    ena_e sxrx_en[2];
    mode_to_sxrx_enable(chip_mode,lo_hybrid_mode,sxrx_en);
    _gc080x_chip_sx_band_file_dump     (dev_handle, fp , SX_TX ,band_type);
    if(sxrx_en[0]==ENA_ON || sxrx_en[1]==ENA_ON)
    {
        _gc080x_chip_sx_band_file_dump (dev_handle, fp , SX_RX ,band_type);
    }

    // SX CONFIG
    _gc080x_chip_sx_config_file_dump   (dev_handle,fp, 0);

    // SX CAL LUT
    if(sw_fcal==ENA_ON)
    {
        _gc080x_chip_sx_scap_file_dump (dev_handle,fp);
    }

    // RX BW
    if(rx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_rx_bw_file_dump   (dev_handle, fp , TRX_CHN1 , bw_index);
    }
    if(rx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_rx_bw_file_dump   (dev_handle, fp , TRX_CHN2 , bw_index);
    }

    // RX DC CAL
    if(rx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_rx_dc_file_dump   (dev_handle, fp , TRX_CHN1 , rx_port[TRX_CHN1]);
    }
    if(rx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_rx_dc_file_dump   (dev_handle, fp , TRX_CHN2 , rx_port[TRX_CHN2]);
    }

    // RX IQ CAL
    if(rx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_rx_iq_file_dump   (dev_handle, fp , TRX_CHN1 , bw_index);
    }
    if(rx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_rx_iq_file_dump   (dev_handle, fp , TRX_CHN2 , bw_index);
    }

    if(rx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_rx_band_file_dump (dev_handle, fp , TRX_CHN1 , band_type);
    }

    if(rx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_rx_band_file_dump (dev_handle, fp , TRX_CHN2 , band_type);
    }

    // RX FIR
    if(rx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_fir_file_dump     (dev_handle, fp , TRX_CHN1 , RX_DIR, bw_index);
    }

    if(rx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_fir_file_dump     (dev_handle, fp , TRX_CHN2 , RX_DIR, bw_index);
    }

    // TX BAND
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_band_file_dump (dev_handle, fp , TRX_CHN1 , band_type);
    }

    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_band_file_dump (dev_handle, fp , TRX_CHN2 , band_type);
    }

    // TX BW
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_bw_file_dump   (dev_handle, fp , TRX_CHN1 , bw_index);
    }
    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_bw_file_dump   (dev_handle, fp , TRX_CHN2 , bw_index);
    }

    // TX PA
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_pa_file_dump   (dev_handle, fp , TRX_CHN1 , band_type, pa_index_num);
    }
    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_pa_file_dump   (dev_handle, fp , TRX_CHN2 , band_type, pa_index_num);
    }

    // TX BB
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_bb_file_dump   (dev_handle, fp , TRX_CHN1 , bw_index ,bb_index_num);
    }
    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_bb_file_dump   (dev_handle, fp , TRX_CHN2 , bw_index ,bb_index_num);
    }

    // TX DC CAL
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_dc_file_dump   (dev_handle, fp , TRX_CHN1 , bw_index, bb_index_num);
    }
    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_dc_file_dump   (dev_handle, fp , TRX_CHN2 , bw_index, bb_index_num);
    }

    // TX IQ CAL
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_iq_file_dump   (dev_handle, fp , TRX_CHN1 , band_type , bw_index , bb_index_num);
    }
    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_iq_file_dump   (dev_handle, fp , TRX_CHN2 , band_type , bw_index , bb_index_num);
    }

    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_tx_lol_file_dump   (dev_handle, fp , TRX_CHN1 , band_type , bw_index , bb_index_num);
    }
    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_tx_lol_file_dump   (dev_handle, fp , TRX_CHN2 , band_type , bw_index , bb_index_num);
    }

    // TX FIR
    if(tx_en[TRX_CHN1]==ENA_ON)
    {
        _gc080x_chip_fir_file_dump      (dev_handle, fp , TRX_CHN1 , TX_DIR, bw_index);
    }

    if(tx_en[TRX_CHN2]==ENA_ON)
    {
        _gc080x_chip_fir_file_dump      (dev_handle, fp , TRX_CHN2 , TX_DIR, bw_index);
    }

    fclose(fp);
    FUNC_QUIT();
}
#endif

/*
config :
    enable

    rcal_cnt
report :
    rcal_done
    rcal_ivref_ibg

change register:

*/

int8_t gc080x_cm_r_cal(gc080x_handle_t dev_handle, inn_r_cal_t * inn , out_r_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t      ret = 0;
    uint8_t     A    = 1;
    uint8_t     B    = 63;
    uint8_t     tmp;
    uint8_t     i, cnt_one = 0;
    uint8_t     ivref_ibg;
    uint8_t     average_num;
    R_CAL_DEBUG_PRINT_0();
    if(inn->cfg.calib_ena == CALIB_ENABLE)
    {
        R_CAL_DEBUG_PRINT_0();
        if( inn->cfg.average_num ==0)
        {
            average_num = 33;
        }
        else
        {
            average_num = inn->cfg.average_num;
        }
        gc080x_cm_cal_ena(dev_handle,ENA_ON);
        DUMP_REG_FILE_R_CAL_PREPARE();

        A = 1;
        B = 63;
        while (A <= B)
        {
            tmp = (A + B) / 2;
            gc080x_cm_ibg_set( dev_handle,tmp);

            cnt_one = 0;
            for (i = 0; i < average_num; i++)
            {
                cnt_one += gc080x_cm_comp_get(dev_handle);
            }
            R_CAL_DEBUG_PRINT_1();
            if (cnt_one  >  average_num/2)
            {
                B = tmp - 1;
            }
            else
            {
                A = tmp + 1;
            }
        }
        ivref_ibg = tmp;
        gc080x_cm_cal_set(dev_handle,ivref_ibg);
        out->rpt.reg_val = ivref_ibg;
        gc080x_cm_cal_ena(dev_handle,ENA_OFF);
        R_CAL_DEBUG_PRINT_2();
        DUMP_PRT_R_CAL();
    }
    else if( inn->cfg.calib_ena == CALIB_USE_PRESET_VAL )
    {
        gc080x_cm_cal_set(dev_handle, out->rpt.reg_val);
    }
    else if( inn->cfg.calib_ena == CALIB_USE_DEFAULT_VAL)
    {
        gc080x_cm_cal_set(dev_handle, 0x5e);
        out->rpt.reg_val = 0x5e;
    }
    DUMP_REG_FILE_R_CAL_DONE();

    FUNC_QUIT();
    return ret;

}

int8_t gc080x_ensm_state_cfg(gc080x_handle_t dev_handle,  sx_fsm_mode_e sx_fsm_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();    

    if(sx_fsm_mode == NORMAL_LOCK)
    {
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE0   , STATE6   , ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE7   , STATE7   , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE8   , STATE8   , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE9   , STATE9   , ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE10  , STATE12  , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE13  , STATE14_2, ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE14_3, STATE15_3, ENA_OFF);
        gc080x_ensm_flush_bypass       (dev_handle , ENA_OFF);

        gc080x_ensm_state_interval_set (dev_handle , STATE1   , 0x2);
        gc080x_ensm_state_interval_set (dev_handle , STATE2   , 0x1);
        gc080x_ensm_state_interval_set (dev_handle , STATE3   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE4   , 0x0);

        gc080x_ensm_state_interval_set (dev_handle , STATE5   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE6   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE7   , 0x1);
        gc080x_ensm_state_interval_set (dev_handle , STATE8   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE21  , 0x3);
    }
    else if(sx_fsm_mode == FAST_LOCK)
    {
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE0   , STATE0    , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE1   , STATE1    , ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE2   , STATE3    , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE4   , STATE5    , ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE6   , STATE7    , ENA_ON );

        gc080x_ensm_s0s15_bypass       (dev_handle , STATE8   , STATE8    , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE9   , STATE9    , ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE10  , STATE12   , ENA_ON );
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE13  , STATE14_2 , ENA_OFF);
        gc080x_ensm_s0s15_bypass       (dev_handle , STATE14_3, STATE15_3 , ENA_OFF);
        gc080x_ensm_flush_bypass       (dev_handle , ENA_OFF);
        
        gc080x_ensm_state_interval_set (dev_handle , STATE1   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE2   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE3   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE4   , 0x0);

        gc080x_ensm_state_interval_set (dev_handle , STATE5   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE6   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE7   , 0x0);
        gc080x_ensm_state_interval_set (dev_handle , STATE8   , 0x0);
        
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_ldo_cal_module(gc080x_handle_t dev_handle, ldo_cal_module_e module , uint16_t target , uint8_t * result)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t  ret  = 0     ;
    uint8_t step         ;
    uint8_t reg_val      ;
    int16_t tune_mid     ;
    int16_t auxadc_val   ;
    int16_t target_s     ;
    int16_t min_val      ;
    int32_t read_val     ;

    target_s = (int16_t) target;

    // step1 prepare
    gc080x_testmux_ldo_meas_en(dev_handle,module,ENA_ON);

    // step2 use /2 method to calibrate ldo output
    LDO_CAL_PRINT_0();

    //for(tune_mid=0;tune_mid<16;tune_mid++)
    //{
    //    gc080x_ldo_out_set(dev_handle,module,tune_mid);
    //    gc080x_auxadc_read(dev_handle, AUXADC1, 10, &auxadc_val);
    //    auxadc_val = auxadc_val * 3;
    //    gc080x_print("set_val %4d | auxadc_val : %d\n",tune_mid , auxadc_val);
    //}
    min_val  = 0x7FFF;
    step     =      8;
    tune_mid =      8;
    reg_val  =    0x7;
    while (step !=0)
    {
        gc080x_ldo_out_set(dev_handle,module,tune_mid);
        DUMP_REG_FILE_LDO_CAL_PREPARE(module);
        ret = gc080x_auxadc_dc_read(dev_handle, AUXADC1, 16, &read_val);
        if(ret<0)
        {
            FUNC_QUIT();
            return ret;
        }
        auxadc_val = (int16_t)(read_val * 3 / 16); // VIO LDO bypass (reg901 bit4), result need to be 3 times value;

        if(abs(auxadc_val-target) < min_val)
        {
            reg_val = (uint8_t)tune_mid;
            min_val = abs(auxadc_val-target);
        }

        LDO_CAL_PRINT_1();

        step = step / 2;
        if((auxadc_val- target_s)<0)
        {
            tune_mid = tune_mid + step;
        }
        else
        {
            tune_mid = tune_mid - step;
        }
        if(tune_mid>=16)
        {
            break;
        }
        else if(tune_mid<0)
        {
            break;
        }
    }

    if(min_val>50)
    {
        gc080x_print("ldo module %d calib failed\n",module);
        ret = GC080X_ERR_RANGE_OUT;
        return ret;
    }

    // step3 result protection
    if(module == LDO_RXFE)
    {
        if(reg_val < 0x0A)
        {
            reg_val = 0x0A;
        }
    }
    LDO_CAL_PRINT_2();

    gc080x_ldo_out_set(dev_handle,module,reg_val);
    *result = reg_val;

    // step3 recovery
    gc080x_testmux_ldo_meas_en(dev_handle,module,ENA_OFF);
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_ldo_cal(gc080x_handle_t dev_handle,inn_ldo_cal_t * inn , out_ldo_cal_t * out)
{
    int8_t ret = 0;
    FUNC_ENTER();
    FUNC_PRINT();

    // step1 prepare.
    gc080x_cm_vio_bypass_set        (dev_handle, ENA_ON );
    gc080x_cm_vio_ldo_ld_en         (dev_handle, ENA_OFF);
    gc080x_auxadc_input_div2_ena    (dev_handle, AUXADC1, ENA_ON );

    // step2 calibration
    // below module need not calibartion.
    // -- SX_VCO
    // -- RX_ADC
    out->rpt.rx_adc_ldo_out = hal_spi_bits_get(dev_handle,0x81B,3,0) ;
    out->rpt.sx_vco_ldo_out = hal_spi_bits_get(dev_handle,0x81A,3,0) ;
    //gc080x_ldo_out_set(dev_handle,module,tune_mid);

    // below module need calibration
    ret = gc080x_ldo_cal_module           (dev_handle, LDO_SXLF   , inn->target_sxlf  ,  &out->rpt.sx_lf_ldo_out  );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_SYSPLL , inn->target_syspll,  &out->rpt.syspll_ldo_out );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_TXABB  , inn->target_txabb ,  &out->rpt.tx_abb_ldo_out );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_TXDAC  , inn->target_txdac ,  &out->rpt.tx_dac_ldo_out );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_TXFE   , inn->target_txfe  ,  &out->rpt.tx_fe_ldo_out  );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_TXSX   , inn->target_txsx  ,  &out->rpt.tx_sx_ldo_out  );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_RXFE   , inn->target_rxfe  ,  &out->rpt.rx_fe_ldo_out  );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_RXSX   , inn->target_rxsx  ,  &out->rpt.rx_sx_ldo_out  );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    ret = gc080x_ldo_cal_module           (dev_handle, LDO_MDIG   , inn->target_mdig  ,  &out->rpt.mdig_ldo_out   );
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_LDO_CAL);
    }

    // step3 recovery
    gc080x_auxadc_input_div2_ena          (dev_handle, AUXADC1    , ENA_OFF );
    gc080x_auxadc_mode_clr                (dev_handle, AUXADC1          );
    gc080x_cm_vio_bypass_set              (dev_handle, ENA_OFF);
    gc080x_cm_vio_ldo_ld_en               (dev_handle, ENA_ON);

    DUMP_REG_FILE_LDO_CAL_DONE();
    DUMP_RPT_LDO_CAL();

    FUNC_QUIT();
    return ret;
}

int8_t gc080x_rx_bw_cal     (gc080x_handle_t dev_handle , inn_rx_bw_cal_t * inn , out_rx_bw_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t             ret        ;
    int32_t            dbfs_f8b_0 ;
    int32_t            dbfs_f8b_1 ;
    char               outval[50] ;
    sx_lock_man_cfg_t  sx_lock_cfg;
    sts_sx_t           sx_lock_rpt;
    uint8_t            watch_freq ;

    RX_BW_CAL_PRINT_0();

    ret = 0;

    gc080x_lpbk_rf_open            (dev_handle,inn->chn  ,inn->rx_port  , ENA_ON  );
    gc080x_rx_fe_gain_port_set     (dev_handle,inn->chn  ,inn->rx_port  , RFFE_G2     );
    gc080x_rx_bbf_gain_reg_set     (dev_handle,inn->chn  ,BBF_G12                     );
    gc080x_dac_dc_force_en         (dev_handle,inn->chn  ,SEL_I         , ENA_ON  ,(1<<12));
    gc080x_dac_dc_force_en         (dev_handle,inn->chn  ,SEL_Q         , ENA_ON  ,(1<<12));

    if(gc080x_efuse_verify_info_get(dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) < 0)
        ret = gc080x_rx_bw_reg_set           (dev_handle,inn->chn  ,NB_FREQ_1MHZ);
    else
        ret = gc080x_rx_bw_reg_set        (dev_handle,inn->chn  ,inn->bandwidth_hz);

    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_RX_BW_CAL);
    }

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_ON                                  ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.target_flo                   = inn->rx_flo - ((uint64_t)(inn->bb_sample_rate/64)) ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;

    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    if(ret<0)
    {
        FUNC_QUIT();
        return (ret|GC080X_ERR_RX_BW_CAL);
    }

    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,1,&dbfs_f8b_0);
    fn_trans_float2char(dbfs_f8b_0, 16,4, outval);
    RX_BW_CAL_PRINT_1();

    watch_freq =   (uint8_t)(((inn->bandwidth_hz*32)+ (inn->bb_sample_rate/2)) / inn->bb_sample_rate);
    //printf("input bandwidth_hz = %d\n",inn->bandwidth_hz);
    //printf("input bb_sample_rate = %d\n",inn->bb_sample_rate);
    //printf("watch freq = %d\n",watch_freq);

    sx_lock_cfg.target_flo = inn->rx_flo - (uint64_t)((uint32_t)watch_freq * inn->bb_sample_rate / 64) ;
    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    uint16_t  set_val  = 512 ;
    uint16_t  set_step = 512 ;
    int32_t   min_diff_power ;
    uint16_t  min_val        = 0;
    int32_t   target_power   = dbfs_f8b_0-3*(1<<16);
    min_diff_power  = 256*16;

    DUMP_REG_RX_BW_CAL_PREPARE();
    while (set_step !=0)
    {
        gc080x_rx_bbf_ctune_reg_set     ( dev_handle, inn->chn   , set_val                    );
        gc080x_dft_iq_mag_get            (dev_handle, inn->chn   , GC_DFT_LEN_2048          ,GC_DFT_NUM_8     ,watch_freq   ,&dbfs_f8b_1);

        if(abs(dbfs_f8b_1-target_power) < min_diff_power)
        {
            min_val = set_val;
            min_diff_power = abs(dbfs_f8b_1-target_power);
        }

        RX_BW_CAL_PRINT_2();

        set_step = set_step / 2;
        if(( dbfs_f8b_1-target_power)>0)
        {
            set_val = set_val + set_step;
        }
        else
        {
            set_val = set_val - set_step;
        }
    }

    if(inn->bandwidth_hz<=15000000)
    {
        if(min_val>200)
            min_val = 200;
        else if(min_val<10)
            min_val = 10;
    }
    else
    {
        if(min_val<8)
            min_val = 8;
    }
    gc080x_rx_bbf_ctune_reg_set      (dev_handle, inn->chn   , min_val             );
    out->rpt.bbf_c_tune = min_val;

    // recovery
    sx_lock_cfg.target_flo = inn->rx_flo;
    gc080x_sx_lock                   (dev_handle,              &sx_lock_cfg  , &sx_lock_rpt    );
    gc080x_lpbk_rf_close             (dev_handle                                               );
    gc080x_dac_dc_force_en           (dev_handle, inn->chn   , SEL_I         , ENA_OFF ,(1<<12));
    gc080x_dac_dc_force_en           (dev_handle, inn->chn   , SEL_Q         , ENA_OFF ,(1<<12));
    gc080x_rx_fe_gain_port_set       (dev_handle, inn->chn   , inn->rx_port  , RFFE_G0         );
    gc080x_rx_bbf_gain_reg_set       (dev_handle, inn->chn   , BBF_G12                         );

    DUMP_RPT_RX_BW_CAL();
    DUMP_REG_RX_BW_CAL_DONE();

    FUNC_QUIT();
    return ret;
}

int8_t gc080x_rx_bw_cal_scan     (gc080x_handle_t dev_handle , inn_rx_bw_cal_t * inn)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int32_t            dbfs_f8b_0 ;
    int32_t            dbfs_f8b_1 ;
    char               outval[50] ;
    sx_lock_man_cfg_t  sx_lock_cfg;
    sts_sx_t           sx_lock_rpt;
    uint8_t            watch_freq ;
    int8_t             ret        ;

    ret = 0;
    gc080x_lpbk_rf_open            (dev_handle,inn->chn  ,inn->rx_port  , ENA_ON          );
    gc080x_rx_fe_gain_port_set     (dev_handle,inn->chn  ,inn->rx_port  , RFFE_G2     );
    gc080x_rx_bbf_gain_reg_set     (dev_handle,inn->chn  ,BBF_G12                     );
    gc080x_dac_dc_force_en         (dev_handle,inn->chn  ,SEL_I         , ENA_ON  ,(1<<12));
    gc080x_dac_dc_force_en         (dev_handle,inn->chn  ,SEL_Q         , ENA_ON  ,(1<<12));

    if(gc080x_efuse_verify_info_get(dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) < 0)
        ret = gc080x_rx_bw_reg_set           (dev_handle,inn->chn  ,NB_FREQ_1MHZ);
    else
        ret = gc080x_rx_bw_reg_set        (dev_handle,inn->chn  ,inn->bandwidth_hz);
    CHECK_RETURN(ret," ");

    {
        inn_rx_dc_adj_t    inn_adj ;
        out_rx_dc_adj_t    out_adj ;
        inn_adj.chn              = inn->chn;
        inn_adj.rx_port          = inn->rx_port;
        inn_adj.tia_sel          = 1;
        inn_adj.write_to_lut     = 0;
        inn_adj.lmt_index        = 5-RFFE_G0;
        inn_adj.lpf_index        = 12-BBF_G12;
        inn_adj.seg_n            = 100;
        inn_adj.hold_n           = 1;
        inn_adj.ofst_word_i_init = 0x80;
        inn_adj.ofst_word_q_init = 0x80;

        gc080x_rx_dc_tia_cal_slope_calc(
            inn->rx_flo       ,
            inn_adj.lmt_index ,
            inn_adj.lpf_index ,
            &inn_adj.slope    ,
            &inn_adj.threshold
        );
        inn_adj.threshold        = 5500;

        gc080x_rx_dcc_v4(
                dev_handle     ,
                &inn_adj,
                &out_adj);
    }

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_ON                                  ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;
    sx_lock_cfg.target_flo                   = inn->rx_flo - ((uint64_t)(inn->bb_sample_rate*1/64)) ;
    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,1,&dbfs_f8b_0);
    fn_trans_float2char(dbfs_f8b_0, 16,4, outval);
    gc080x_print("[band 1/64 powr : dbfs] %s\n",outval);

    watch_freq =   (uint8_t)(((inn->bandwidth_hz*32)+ (inn->bb_sample_rate/2)) / inn->bb_sample_rate);
    sx_lock_cfg.target_flo = inn->rx_flo - (uint64_t)((uint32_t)watch_freq * inn->bb_sample_rate  / 64) ;
    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    uint16_t  set_val  = 512 ;
    int32_t   min_diff_power ;
    uint16_t  min_val  =   0 ;
    int32_t   target_power   = dbfs_f8b_0-3*(1<<16);

    min_diff_power  = (100)<<16;
    for(set_val=0;set_val<1024;set_val++)
    {
        gc080x_rx_bbf_ctune_reg_set     ( dev_handle, inn->chn   , set_val                    );
        gc080x_dft_iq_mag_get            (dev_handle, inn->chn   , GC_DFT_LEN_2048          ,GC_DFT_NUM_8     ,watch_freq   ,&dbfs_f8b_1);

        if(abs(dbfs_f8b_1-target_power) < min_diff_power)
        {
            min_val = set_val;
            min_diff_power = abs(dbfs_f8b_1-target_power);
        }

        if (dbfs_f8b_1 < (-5242880)) // -80 * 65536 = -5242880
        {
            ERROR_HANDLE("detect very small power\n");
        }

        fn_trans_float2char(dbfs_f8b_1, 16, 4, outval);
        gc080x_print("set_val %4d |dft val : %s\n",
                   set_val  ,
                   outval
        );
    }

    gc080x_rx_bbf_ctune_reg_set      (dev_handle, inn->chn   , min_val             );
    gc080x_dft_iq_mag_get            (dev_handle, inn->chn   , GC_DFT_LEN_2048          ,GC_DFT_NUM_8     ,watch_freq   ,&dbfs_f8b_1);
    fn_trans_float2char   (dbfs_f8b_1, 16,4, outval);
    gc080x_print("finally set to %u | get  %s dBFs\n",min_val,outval);

    sx_lock_cfg.target_flo                   = inn->rx_flo + ((uint64_t)(inn->bb_sample_rate/64)) ;
    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,1,&dbfs_f8b_0);
    fn_trans_float2char(dbfs_f8b_0, 16,4, outval);
    gc080x_print("[change back to band 1/64 powr : dbfs] %s\n",outval);

    // recovery
    sx_lock_cfg.target_flo                   = inn->rx_flo ;
    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    gc080x_lpbk_rf_close             (dev_handle   );
    gc080x_dac_dc_force_en           (dev_handle, inn->chn   , SEL_I         , ENA_OFF ,(1<<12));
    gc080x_dac_dc_force_en           (dev_handle, inn->chn   , SEL_Q         , ENA_OFF ,(1<<12));
    gc080x_rx_fe_gain_port_set       (dev_handle, inn->chn   , inn->rx_port  , RFFE_G0     );
    gc080x_rx_bbf_gain_reg_set       (dev_handle, inn->chn   , BBF_G12                     );

    FUNC_QUIT();
    return ret;
}

const uint16_t rx_dc_band_scope_mhz[] =
    {3000};

const uint16_t tia_slope_G0_0p1_list[] =
    {10,10};

const uint16_t tia_slope_G1_0p1_list[] =
    {5,5};

const uint16_t tia_slope_G2_0p1_list[] =
    {5,5};

const uint16_t tia_th_G0_0p1_list[] =
    {20,20};

const uint16_t tia_th_G1_0p1_list[] =
    {20,20};

const uint16_t tia_th_G2_0p1_list[] =
    {20,20};

const uint16_t bq_gain_magic_num[] = {256,287,322,362,406,455,511,573,643,722,810,908,1019};

int8_t gc080x_rx_dc_tia_cal_slope_calc(uint64_t rf_flo , uint8_t lmt_index, uint8_t lpf_index, uint16_t *tia_cal_slope ,uint16_t *tia_cal_th)
{
    uint16_t n_slope;
    uint16_t n_th   ;
    uint16_t f_scope;
    uint16_t i;
    uint16_t rf_flo_mhz = (uint16_t) (rf_flo/1000000ull);
    const uint16_t * select_slope;
    const uint16_t * select_th;
    if(lmt_index==5)
    {
        select_slope = tia_slope_G0_0p1_list;
        select_th     = tia_th_G0_0p1_list;
        n_slope      = sizeof(tia_slope_G0_0p1_list)/sizeof(tia_slope_G0_0p1_list[0]);
        n_th         = sizeof(tia_th_G0_0p1_list)/sizeof(tia_th_G0_0p1_list[0]);
        f_scope      = sizeof(rx_dc_band_scope_mhz)/sizeof(rx_dc_band_scope_mhz[0]);
    }
    else if(lmt_index==4)
    {
        select_slope = tia_slope_G1_0p1_list;
        select_th     = tia_th_G1_0p1_list;
        n_slope      = sizeof(tia_slope_G1_0p1_list)/sizeof(tia_slope_G1_0p1_list[0]);
        n_th         = sizeof(tia_th_G1_0p1_list)/sizeof(tia_th_G1_0p1_list[0]);
        f_scope      = sizeof(rx_dc_band_scope_mhz)/sizeof(rx_dc_band_scope_mhz[0]);
    }
    else
    {
        select_slope = tia_slope_G2_0p1_list;
        select_th     = tia_th_G2_0p1_list;
        n_slope = sizeof(tia_slope_G2_0p1_list)/sizeof(tia_slope_G2_0p1_list[0]);
        n_th = sizeof(tia_th_G2_0p1_list)/sizeof(tia_th_G2_0p1_list[0]);
        f_scope = sizeof(rx_dc_band_scope_mhz)/sizeof(rx_dc_band_scope_mhz[0]);
    }

    if(n_slope!=(f_scope+1) || n_th!=(n_slope))
    {
        ERROR_HANDLE("RX DC BAND SCOPE NUM MUST = NUM OF TH -1");
        return (GC080X_ERR_RX_DC_CAL|GC080X_ERR_RANGE_OUT);
    }
    *tia_cal_slope = select_slope[f_scope]*bq_gain_magic_num[lpf_index] / 256;
    *tia_cal_th    = select_th   [f_scope]*bq_gain_magic_num[lpf_index] / 256;

    for(i=0;i<f_scope;i++)
    {
        if(rf_flo_mhz<=rx_dc_band_scope_mhz[i])
        {
            *tia_cal_slope = select_slope[i];
            *tia_cal_th    = select_th   [i];
            break;
        }
    }

    return GC080X_OK;
}

#if RX_BW_USE_LUT_V23 == 1
const uint16_t rx_dc_bw_scope_mhz  [] =
    {3 , 5 , 15 , 25, 100};

const uint16_t bq_cal_slope_0p1_list[] =
    {220, 110, 60 , 25, 25 , 25};

const uint16_t bq_cal_th_0p1_list[] =
    {220, 110, 60 , 25, 25 , 25};

//const uint16_t rx_dc_bw_scope_mhz    [] =
//    {3 , 5 , 15 , 25, 100};
//
//const uint16_t bq_cal_slope_0p1_list [] =
//    {220, 110, 100 , 25, 25 , 25};
//
//const uint16_t bq_cal_th_0p1_list    [] =
//    { 10, 10 , 10 , 10, 10 , 10};

#else
const uint16_t rx_dc_bw_scope_mhz  [] =
    {3 , 5 , 15 , 25, 100};

const uint16_t bq_cal_slope_0p1_list[] =
    {220, 220, 100 , 25, 25 , 25};

const uint16_t bq_cal_th_0p1_list[] =
    {220, 120, 100 , 25, 25 , 25};
#endif

int8_t gc080x_rx_dc_bq_cal_slope_calc(uint32_t bandwidth , uint16_t *bq_cal_scope , uint16_t *bq_cal_th)
{
    uint16_t n_slope;
    uint16_t n_th   ;
    uint16_t f_scope;
    uint16_t i;
    uint16_t bw_mhz = (uint16_t) (bandwidth/1000000);

    n_slope      = sizeof(bq_cal_slope_0p1_list)    / sizeof(bq_cal_slope_0p1_list[0]);
    n_th         = sizeof(bq_cal_th_0p1_list   )    / sizeof(bq_cal_th_0p1_list   [0]);
    f_scope      = sizeof(rx_dc_bw_scope_mhz   )    / sizeof(rx_dc_bw_scope_mhz   [0]);

    if(n_slope!=(f_scope+1) || n_slope != n_th)
    {
        ERROR_HANDLE("RX DC BANDWIDTH SCOPE NUM MUST = NUM OF TH -1");
        return (GC080X_ERR_RX_DC_CAL|GC080X_ERR_RANGE_OUT);
    }
    *bq_cal_scope = bq_cal_slope_0p1_list[f_scope];
    *bq_cal_th    = bq_cal_th_0p1_list   [f_scope];
    for(i=0;i<f_scope;i++)
    {
        if(bw_mhz<=rx_dc_bw_scope_mhz[i])
        {
            *bq_cal_scope = bq_cal_slope_0p1_list[i];
            *bq_cal_th    = bq_cal_th_0p1_list   [i];
            break;
        }
    }
    return GC080X_OK;
}

inline static void _gc080x_rx_dcc_v4_rffe_gain_chg(gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e mode ,rx_port_e port, uint8_t lmt_index, uint8_t lpf_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==ANALOG_CTRL)
    {
        gc080x_rx_fe_gain_port_set(dev_handle,chn,port,(rxfe_gain_e)(5-lmt_index));
        gc080x_rx_bbf_gain_reg_set(dev_handle,chn,(bbf_gain_e)(12-lpf_index));
    }
    else
    {
        gctrl_split_gain_t split_gain;
        split_gain.lna_index = 0;
        split_gain.lmt_index = lmt_index;
        split_gain.lpf_index = lpf_index;
        gc080x_rx_gctrl_mgc_split_gain_set(dev_handle,chn,&split_gain);
    }
    FUNC_QUIT();
}

inline static void _gc080x_rx_dcc_v4_bbf_gain_chg(gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e mode , uint8_t lmt_index, uint8_t lpf_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==ANALOG_CTRL)
    {
        gc080x_rx_bbf_gain_reg_set(dev_handle,chn,(bbf_gain_e)(12-lpf_index));
    }
    else
    {
        gctrl_split_gain_t split_gain;
        split_gain.lna_index = 0;
        split_gain.lmt_index = lmt_index;
        split_gain.lpf_index = lpf_index;
        gc080x_rx_gctrl_mgc_split_gain_set(dev_handle,chn,&split_gain);
    }
    FUNC_QUIT();
}

inline static rx_gctrl_mode_e _gc080x_rx_dcc_get_gctrl_mode(gc080x_handle_t dev_handle ,trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,chn==TRX_CHN1?0x650:0x66E);
    if(val&0x1)
    {
        FUNC_QUIT();
        return ANALOG_CTRL;
    }
    else
    {
        val = gc080x_spi_get(dev_handle,chn==TRX_CHN1?0xE27:0xEA7);
        return ((rx_gctrl_mode_e)(val&0x3));
    }
}

int8_t _gc080x_rx_dcc_v4_tia_cal(gc080x_handle_t dev_handle, inn_rx_dc_cal_t * inn ,out_rx_dc_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lmt_index    ;
    int8_t  ret          ;
    uint8_t tia_ofst_i[6];
    uint8_t tia_ofst_q[6];
    uint16_t threshold[3] = {
        inn->tia_cal_th_G0_0p1,
        inn->tia_cal_th_G1_0p1,
        inn->tia_cal_th_G2_0p1};

    rx_gctrl_mode_e gctrl_mode;
    gctrl_mode = _gc080x_rx_dcc_get_gctrl_mode(dev_handle ,inn->chn);

    for(lmt_index=0;lmt_index<3;lmt_index++)
    {
        threshold[lmt_index] = ((uint16_t)inn->seg_num )*threshold[lmt_index] / 10;
    }

    for(lmt_index=0;lmt_index<6;lmt_index++)
    {
        tia_ofst_i[lmt_index] = 0x80;
        tia_ofst_q[lmt_index] = 0x80;
    }

    for(lmt_index=5;lmt_index>2;lmt_index--)
    {
        _gc080x_rx_dcc_v4_rffe_gain_chg(dev_handle,inn->chn, gctrl_mode,inn->rx_port,lmt_index,inn->tia_cal_use_lpf_index);

        RX_DC_CAL_TIA_PRINT_0();

        inn_rx_dc_adj_t    inn_adj        ;
        out_rx_dc_adj_t    out_adj        ;

        inn_adj.chn              = inn->chn;
        inn_adj.rx_port          = inn->rx_port;
        inn_adj.tia_sel          = 1;
        inn_adj.write_to_lut     = 0;
        inn_adj.lmt_index        = lmt_index;
        inn_adj.lpf_index        = inn->tia_cal_use_lpf_index;
        inn_adj.threshold        = threshold[5-lmt_index];
        inn_adj.seg_n            = inn->seg_num;
        inn_adj.hold_n           = 2;
        inn_adj.ofst_word_i_init = 0x80;
        inn_adj.ofst_word_q_init = 0x80;

        ret = gc080x_rx_dc_tia_cal_slope_calc(
            inn->rf_flo,
            lmt_index,
            inn->tia_cal_use_lpf_index,
            &inn_adj.slope,
            &inn_adj.threshold
        );
        inn_adj.threshold = ((uint16_t)inn->seg_num )* inn_adj.threshold / 10;
        CHECK_RETURN(ret," ");

        ret = gc080x_rx_dcc_v4(
            dev_handle,
            &inn_adj,
            &out_adj
        );

        tia_ofst_i[lmt_index] = out_adj.ofst_word_i;
        tia_ofst_q[lmt_index] = out_adj.ofst_word_q;
        CHECK_RETURN(ret,"rx dc cal | tia cal error");
    }

    for(lmt_index=0;lmt_index<=2;lmt_index++)
    {
        tia_ofst_i[lmt_index] = tia_ofst_i[3];
        tia_ofst_q[lmt_index] = tia_ofst_q[3];
    }

    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        out->rpt.tia_i[lmt_index] = tia_ofst_i[lmt_index];
        out->rpt.tia_q[lmt_index] = tia_ofst_q[lmt_index];
    }

    FUNC_QUIT();
    return ret;
}

int8_t _gc080x_rx_dcc_v4_bq_cal(gc080x_handle_t dev_handle, inn_rx_dc_cal_t * inn ,out_rx_dc_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t         ofst_word_i     ;
    uint8_t         ofst_word_q     ;
    uint8_t         lmt_index       ;
    uint8_t         lpf_index       ;
    int8_t          ret             ;
    uint16_t        threshold       ;
    uint16_t        slope           ;
    rx_gctrl_mode_e gctrl_mode      ;

    gctrl_mode = _gc080x_rx_dcc_get_gctrl_mode(dev_handle,inn->chn);
    threshold = ((uint16_t)inn->seg_num )*((uint16_t)inn->bq_cal_th_0p1) / 10;
    ret = gc080x_rx_dc_bq_cal_slope_calc(inn->bandwidth,&slope,&threshold);
    threshold = ((uint16_t)inn->seg_num )* threshold / 10 ;

    CHECK_RETURN(ret,"rx dc cal | bq cal error");
    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        _gc080x_rx_dcc_v4_rffe_gain_chg(dev_handle,inn->chn,gctrl_mode,inn->rx_port,lmt_index,0);
        gc080x_rx_tia_ofst_i_reg_set(dev_handle,inn->chn,out->rpt.tia_i[lmt_index]);
        gc080x_rx_tia_ofst_q_reg_set(dev_handle,inn->chn,out->rpt.tia_q[lmt_index]);

        for(lpf_index=0;lpf_index<=12;lpf_index++)
        {
            RX_DC_CAL_BQ_PRINT_0();
            _gc080x_rx_dcc_v4_bbf_gain_chg(dev_handle,inn->chn,gctrl_mode,lmt_index,lpf_index);

            if(lpf_index==0)
            {
                if(lmt_index==0)
                {
                    ofst_word_i = 0x80;
                    ofst_word_q = 0x80;
                }
                else
                {
                    ofst_word_i = out->rpt.bq_i[lmt_index-1][lpf_index];
                    ofst_word_q = out->rpt.bq_q[lmt_index-1][lpf_index];
                    //gc080x_print("curr lmt_index %d lpf_index %d - use ofst_word_i %d ofst_word_q %d\n",lmt_index,lpf_index,ofst_word_i,ofst_word_q);
                }
            }
            else
            {
                ofst_word_i = out->rpt.bq_i[lmt_index][lpf_index-1];
                ofst_word_q = out->rpt.bq_q[lmt_index][lpf_index-1];
            }

            inn_rx_dc_adj_t    inn_adj        ;
            out_rx_dc_adj_t    out_adj        ;

            inn_adj.chn              = inn->chn;
            inn_adj.rx_port          = inn->rx_port;
            inn_adj.tia_sel          = 0;
            inn_adj.write_to_lut     = 0;
            inn_adj.lmt_index        = lmt_index;
            inn_adj.lpf_index        = lpf_index;
            inn_adj.threshold        = threshold;
            inn_adj.seg_n            = inn->seg_num;
            inn_adj.hold_n           = 1;
            inn_adj.ofst_word_i_init = ofst_word_i;
            inn_adj.ofst_word_q_init = ofst_word_q;
            inn_adj.slope            = slope;

            CHECK_RETURN(ret,"rx dc cal | bq cal error");
            ret = gc080x_rx_dcc_v4 ( dev_handle , &inn_adj, &out_adj );

            out->rpt.bq_i[lmt_index][lpf_index] = out_adj.ofst_word_i;
            out->rpt.bq_q[lmt_index][lpf_index] = out_adj.ofst_word_q;

            CHECK_RETURN(ret,"rx dc cal | bq cal error");
        }
    }// END OF

    FUNC_QUIT();
    return ret;
}

void _gc080x_rx_dcc_v4_prepare(gc080x_handle_t dev_handle, inn_rx_dc_cal_t * inn ,out_rx_dc_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t      lmt_index;
    uint8_t lpf_index;
    gc080x_rx_dc_dig_init(dev_handle);
    if(inn->write_to_lut==1)
    {
        for(lmt_index=5;lmt_index>2;lmt_index--)
        {
            gc080x_rx_tia_ofst_lut_set        (dev_handle, inn->chn, inn->rx_port,5-lmt_index                 ,0x80,0x80);
            gc080x_rx_bq_ofst_lut_set         (dev_handle, inn->chn, 5-lmt_index,12-inn->tia_cal_use_lpf_index,0x80,0x80);
        }
    }
    else
    {
        gc080x_rx_tia_ofst_i_reg_set      (dev_handle, inn->chn,0x80);
        gc080x_rx_tia_ofst_q_reg_set      (dev_handle, inn->chn,0x80);
        gc080x_rx_bq_ofst_i_reg_set       (dev_handle, inn->chn,0x80);
        gc080x_rx_bq_ofst_q_reg_set       (dev_handle, inn->chn,0x80);
    }

    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        out->rpt.tia_i[lmt_index] = 0x80;
        out->rpt.tia_q[lmt_index] = 0x80;
    }
    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        for(lpf_index=0;lpf_index<=12;lpf_index++)
        {
            out->rpt.bq_i[lmt_index][lpf_index] = 0x80;
            out->rpt.bq_q[lmt_index][lpf_index] = 0x80;
        }
    }
    DUMP_REG_RX_DC_CAL_PREPARE();
    FUNC_QUIT();
}

int8_t gc080x_rx_dc_cal(gc080x_handle_t dev_handle, inn_rx_dc_cal_t * inn , out_rx_dc_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t    ret                    = 0;
    RX_DC_CAL_PRINT_0();
    _gc080x_rx_dcc_v4_prepare  (dev_handle, inn ,out);

    ret = _gc080x_rx_dcc_v4_tia_cal  (dev_handle, inn , out);
    CHECK_RETURN(ret," ");

    //for(ret=0;ret<=5;ret++)
    //{
    //    out->rpt.tia_i[ret] = 0x80;
    //    out->rpt.tia_q[ret] = 0x80;
    //}
    ret = _gc080x_rx_dcc_v4_bq_cal   (dev_handle, inn , out);
    CHECK_RETURN(ret," ");

    DUMP_RPT_RX_DC_CAL();
    FUNC_QUIT();
    return ret;
}

typedef struct _RX_DC_CANDIDATE_T
{
    uint8_t  dc_word_i;
    uint8_t  dc_word_q;
    int16_t  dc_ofst_i;
    int16_t  dc_ofst_q;
    int16_t  dc_ofst_m;
}rx_dc_candidate_t;

static uint8_t _check_dc_candidate(rx_dc_candidate_t buffer[5],uint8_t offset_i,uint8_t offset_q)
{
    uint8_t flag =0 ;
    uint8_t i;
    //for(i=0;i<5;i++)
    //{
    //    printf("         dc_buffer [%d] = %d %d | %d %d\n",
    //           i,
    //           buffer[i].dc_word_i,
    //           buffer[i].dc_word_q,
    //           buffer[i].dc_ofst_i,
    //           buffer[i].dc_ofst_q);
    //}
    for(i=0;i<5;i++)
    {
        if(offset_i==buffer[i].dc_word_i && offset_q==buffer[i].dc_word_q)
        {
            flag = 1;
            break;
        }
    }

    if(flag==1)
    {
        uint16_t min_abs = 255;
        uint8_t min_idx = 0;
        uint16_t cur_abs;
        uint8_t i;
        for(i=0;i<5;i++)
        {
            cur_abs = abs(buffer[i].dc_ofst_i) + abs(buffer[i].dc_ofst_q);
            if(cur_abs<min_abs)
            {
                min_abs   = cur_abs;
                min_idx = i;
            }
        }
        buffer[0].dc_ofst_i = buffer[min_idx].dc_ofst_i;
        buffer[0].dc_ofst_q = buffer[min_idx].dc_ofst_q;
        buffer[0].dc_word_i = buffer[min_idx].dc_word_i;
        buffer[0].dc_word_q = buffer[min_idx].dc_word_q;
    }

    return flag;
}

int8_t gc080x_rx_dcc_v4(gc080x_handle_t dev_handle,inn_rx_dc_adj_t * inn,out_rx_dc_adj_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t     ret                    ;
    uint8_t    lmt_att                ;
    uint8_t    lpf_att                ;
    uint8_t    iter_cnt               ;
    uint8_t    offset_i_old           ;
    uint8_t    offset_q_old           ;
    int32_t    dc_offset_i            ;
    int32_t    dc_offset_q            ;
    int16_t    offset_i_new           ;
    int16_t    offset_q_new           ;
    int16_t    sign                   ;
    int16_t    step_i                 ;
    int16_t    step_q                 ;
    int32_t    max_abs_value          ;
    int16_t    hold_cnt               ;
    uint16_t   hold_n                 ;
    uint16_t   seg_n                  ;
    uint16_t   threshold              ;
    trx_chn_e  chn                    ;
    rx_port_e  rx_port                ;
    uint8_t    write_to_lut           ;
    uint8_t    tia_sel                ;
    uint8_t    flag_duplicate         ;
    uint16_t   speed_scale            ;

    rx_dc_candidate_t buffer[5];
    buffer[0].dc_ofst_i = 255;
    buffer[1].dc_ofst_i = 254;
    buffer[2].dc_ofst_i = 253;
    buffer[3].dc_ofst_i = 252;
    buffer[4].dc_ofst_i = 251;
    seg_n        = inn->seg_n         ;
    hold_n       = inn->hold_n        ;
    threshold    = inn->threshold     ;
    chn          = inn->chn           ;
    rx_port      = inn->rx_port       ;
    write_to_lut = inn->write_to_lut  ;
    tia_sel      = inn->tia_sel       ;

    iter_cnt     = 0;
    hold_cnt     = 0;
    ret          = GC080X_OK;
    sign         = (tia_sel== 1)? 1:-1;
    lmt_att      = 5 - inn->lmt_index ;
    lpf_att      = 12- inn->lpf_index ;
    speed_scale  = 0;

    offset_i_old = (int16_t)inn->ofst_word_i_init;
    offset_q_old = (int16_t)inn->ofst_word_q_init;

    if(inn->tia_sel==1)
    {
        if(write_to_lut==1)
        {
            gc080x_rx_tia_ofst_lut_set(dev_handle,chn,rx_port,lmt_att,offset_i_old,offset_q_old);
        }
        else
        {
            gc080x_rx_tia_ofst_i_reg_set(dev_handle,chn,offset_i_old);
            gc080x_rx_tia_ofst_q_reg_set(dev_handle,chn,offset_q_old);
        }
    }
    else
    {
        if(write_to_lut==1)
        {
            gc080x_rx_bq_ofst_lut_set(dev_handle,chn,lmt_att,lpf_att,offset_i_old,offset_q_old);
        }
        else
        {
            gc080x_rx_bq_ofst_i_reg_set(dev_handle,chn,offset_i_old);
            gc080x_rx_bq_ofst_q_reg_set(dev_handle,chn,offset_q_old);
        }
    }

    offset_i_new = (int16_t)offset_i_old;
    offset_q_new = (int16_t)offset_q_old;

    while(iter_cnt<RX_DC_CAL_MAX_ITER_NUM)
    {
        ret = gc080x_rx_dc_multi_get(dev_handle,inn->chn,ENA_OFF,seg_n,&dc_offset_i, &dc_offset_q);
        CHECK_RETURN(ret," ");
        int i;
        for(i=4;i>0;i--)
        {
            buffer[i].dc_ofst_i = buffer[i-1].dc_ofst_i;
            buffer[i].dc_ofst_q = buffer[i-1].dc_ofst_q;
            buffer[i].dc_word_i = buffer[i-1].dc_word_i;
            buffer[i].dc_word_q = buffer[i-1].dc_word_q;
            buffer[i].dc_ofst_m = buffer[i-1].dc_ofst_m;
        }
        buffer[0].dc_ofst_i = dc_offset_i;
        buffer[0].dc_ofst_q = dc_offset_q;
        buffer[0].dc_word_i = offset_i_new;
        buffer[0].dc_word_q = offset_q_new;
        buffer[0].dc_ofst_m = abs(dc_offset_i) + abs(dc_offset_q);

        offset_i_old = offset_i_new;
        offset_q_old = offset_q_new;
        //for(i=0;i<5;i++)
        //{
        //    printf("         dc_buffer [%d] = %d %d | %d %d\n",
        //           i,
        //           buffer[i].dc_word_i,
        //           buffer[i].dc_word_q,
        //           buffer[i].dc_ofst_i,
        //           buffer[i].dc_ofst_q);
        //}

        max_abs_value = (abs(dc_offset_i) > abs(dc_offset_q)) ?  abs(dc_offset_i):abs(dc_offset_q);

        if(max_abs_value > threshold)
        {
            if( (iter_cnt>=1) && (buffer[0].dc_ofst_m>buffer[1].dc_ofst_m))
            {
                speed_scale ++;
                gc080x_print("speed up!\n");
            }
            if(tia_sel==0)
            {
                if(abs(dc_offset_i) <= (seg_n*2*inn->slope / 10 ))
                {
                    step_i = 1;
                }
                else
                {
                    step_i = (int16_t)(abs(dc_offset_i)  *10 / seg_n /inn->slope / (1<<speed_scale) );
                    if(step_i==0)
                    {
                        step_i = 1;
                    }
                    else if(step_i>16)
                    {
                        step_i = 16;
                    }
                }
            }
            else
            {
                if(abs(dc_offset_i)  <= (seg_n*2*inn->slope / 10 ) )
                {
                    step_i = 1;
                }
                else
                {
                    step_i = (int16_t)(abs(dc_offset_i)  *10 / seg_n /inn->slope / (1<<speed_scale));
                    if(step_i>32)
                    {
                        step_i = 32;
                    }
                    else if(step_i<-32)
                    {
                        step_i = -32;
                    }
                    else if(step_i==0)
                    {
                        step_i = 1;
                    }

                }
            }

            if(tia_sel==0)
            {
                if(abs(dc_offset_q) <= (seg_n*2*inn->slope / 10 ))
                {
                    step_q = 1;
                }
                else
                {
                    step_q = (int16_t)(abs(dc_offset_q)  *10 / seg_n /inn->slope / (1<<speed_scale) );

                    if(step_q==0)
                    {
                        step_q = 1;
                    }
                    else if(step_q>16)
                    {
                        step_q = 16;
                    }
                }
            }
            else
            {
                if(abs(dc_offset_q)  <= (seg_n*2*inn->slope / 10 ) )
                {
                    step_q = 1;
                }
                else
                {
                    step_q = (int16_t)(abs(dc_offset_q)  *10 / seg_n /inn->slope / (1<<speed_scale));
                    if(step_q>32)
                    {
                        step_q = 32;
                    }
                    else if(step_q<-32)
                    {
                        step_q = -32;
                    }
                    else if(step_q==0)
                    {
                        step_q = 1;
                    }

                }
            }

            if(step_i==1&& step_q==1)
            {
                if(abs(dc_offset_i)>abs(dc_offset_q))
                {
                    step_i = 1;
                    step_q = 0;
                }
                else
                {
                    step_i = 0;
                    step_q = 1;
                }
            }

            if(dc_offset_i>0)
            {
                offset_i_new = (int16_t)offset_i_old + sign*step_i;
            }
            else
            {
                offset_i_new = (int16_t)offset_i_old - sign*step_i;
            }
            if(dc_offset_q>0)
            {
                offset_q_new = (int16_t)offset_q_old + sign*step_q;
            }
            else
            {
                offset_q_new = (int16_t)offset_q_old - sign*step_q;
            }
            //printf("slope %d step_i %d step_q %d\n",inn->slope,step_i,step_q);

            RX_DC_CAL_PRINT_UPDATE();

            if(offset_i_new>255 || offset_i_new <0 || offset_q_new>255 || offset_q_new <0)
            {
                offset_i_new = (offset_i_new>255)?255:offset_i_new;
                offset_q_new = (offset_q_new>255)?255:offset_q_new;
                offset_i_new = (offset_i_new<0  )?  0:offset_i_new;
                offset_q_new = (offset_q_new<0  )?  0:offset_q_new;
            }

            if(tia_sel==1)
            {
                if(write_to_lut==1)
                {
                    gc080x_rx_tia_ofst_lut_set(dev_handle,chn,inn->rx_port,lmt_att,offset_i_old,offset_q_old);
                }
                else
                {
                    gc080x_rx_tia_ofst_i_reg_set(dev_handle,chn,offset_i_new);
                    gc080x_rx_tia_ofst_q_reg_set(dev_handle,chn,offset_q_new);
                }

            }
            else
            {
                if(write_to_lut==1)
                {
                    gc080x_rx_bq_ofst_lut_set(dev_handle,chn,lmt_att,lpf_att,offset_i_new,offset_q_new);
                }
                else
                {
                    gc080x_rx_bq_ofst_i_reg_set(dev_handle,chn,offset_i_new);
                    gc080x_rx_bq_ofst_q_reg_set(dev_handle,chn,offset_q_new);
                }
            }
            //gc080x_us_delay(5);

            hold_cnt = 0;
            flag_duplicate = _check_dc_candidate( buffer,offset_i_new,offset_q_new);

            if((offset_i_new==0 || offset_i_new == 255 || offset_q_new==0 || offset_q_new == 255))
            {
                out->ofst_word_i = offset_i_new;
                out->ofst_word_q = offset_q_new;
                FUNC_QUIT();
                return GC080X_OK;
            }
            else if(flag_duplicate==1)
            {
                out->ofst_word_i = buffer[0].dc_word_i;
                out->ofst_word_q = buffer[0].dc_word_q;
                FUNC_QUIT();
                return GC080X_OK;
            }
        }
        else
        {
            hold_cnt ++ ;
            RX_DC_CAL_PRINT_HOLD();
            if(hold_cnt==hold_n)
            {
                break;
            }
        }
        iter_cnt ++;
    }

    if(iter_cnt==RX_DC_CAL_MAX_ITER_NUM)
    {
        out->ofst_word_i = offset_i_new;
        out->ofst_word_q = offset_q_new;
        ret = GC080X_ERR_TIME_OUT;
    }
    else
    {
        out->ofst_word_i = offset_i_new;
        out->ofst_word_q = offset_q_new;
        ret = GC080X_OK;
    }

    FUNC_QUIT();
    return ret;
}

#define RX_DCT_MAX_ACCU_NUM ( 100000)
#define RX_DCT_EPS_NUM      (    1  )
#define RX_DCT_EPS_DEN      (   10  )
#define RX_DCT_EPS_Q10      ((int64_t)( (1024*RX_DCT_EPS_NUM+(RX_DCT_EPS_DEN/2)) / RX_DCT_EPS_DEN))

/* Confidence constant: z ≈ 1.96 in Q14 => round(1.96 * 2^14) */
#define Z_Q14               ((int32_t)32113)
#ifndef ULLONG_MAX
#define ULLONG_MAX          (18446744073709551615ULL)
#endif
#define VERBOSE 1
typedef struct STS_RX_DCT_DC_STD_EST{
    int32_t accum_cnt      ;
    int64_t sum_muI_q10    ;
    int64_t sum_muQ_q10    ;
    int64_t sum_muI_sq_q20 ;
    int64_t sum_muQ_sq_q20 ;
}sts_rx_dct_dc_std_est_t;

typedef struct RPT_RX_DCT_DC_STD_EST{
    int32_t accum_num      ;
    int32_t dc_i_q10       ;
    int32_t dc_q_q10       ;
}rpt_rx_dct_dc_std_est_t;

/* ===== Fixed-point printing: Q10 -> decimal string (no float) ===== */
static int64_t pow10_i(int digits)
{
    int64_t p = 1;
    int i;
    for (i = 0; i < digits; ++i) p *= 10;
    return p;
}

static void print_q10(int64_t v_q10, int decimals) {
    /* print v_q10 / 1024 with given decimal digits, rounding at last digit */
    int neg = 0;
    if (v_q10 < 0) { neg = 1; v_q10 = -v_q10; }
    int64_t int_part = v_q10 >> 10;          /* floor */
    int64_t frac_q10 = v_q10 & ((1 << 10) - 1);
    int64_t scale = pow10_i(decimals);
    /* round( frac_q10 * 10^d / 1024 ) */
    int64_t frac_scaled = (frac_q10 * scale + 512) >> 10;

    /* handle carry e.g. 1.99995 -> 2.0000 */
    if (frac_scaled >= scale) {
        int_part += 1;
        frac_scaled -= scale;
    }

    if (neg) putchar('-');
    /* print integer part */
    printf("%" PRId64, int_part);

    if (decimals > 0) {
        putchar('.');
        /* print leading zeros for fractional part */
        int64_t tmp = frac_scaled;
        int cnt = 0;
        if (tmp == 0) {
            for (cnt = 0; cnt < decimals; ++cnt) putchar('0');
        } else {
            int dcount = 0;
            int64_t p = scale / 10;
            while (p > 0) {
                int64_t digit_place = tmp / p;
                if (digit_place == 0) {
                    putchar('0');
                } else {
                    break;
                }
                p /= 10;
                dcount++;
            }
            /* Now print the scaled number without leading zeros again */
            printf("%" PRId64, frac_scaled);
            /* Fill remaining trailing zeros if any (shouldn't be needed) */
            int printed = dcount + (int)((frac_scaled == 0) ? 1 : 0); (void)printed;
        }
    }
}

/* ===== Utilities: integer rounding divisions ===== */
static int64_t div_round_s64(int64_t n, int64_t d)
{
    /* round(n/d) for signed n and positive d */
    if (d <= 0) return 0; /* avoid invalid */
    if (n >= 0)
    {
        return (n + d / 2) / d;
    }
    else
    {
        int64_t np = -n;
        return -((np + d / 2) / d);
    }
}

static uint64_t div_round_u64(uint64_t n, uint64_t d)
{
    /* round(n/d) for unsigned */
    if (d == 0)
    {
        return 0;
    }
    else
    {
        return (n + d / 2) / d;
    }
}

/* ===== Integer sqrt: floor(sqrt(x)) for uint64 ===== */
static uint64_t isqrt_u64(uint64_t x)
{
    if (x == 0) return 0;
    /* Initial guess: 1 << ceil(bitlen/2) */
    int bitlen = 0;
    uint64_t t = x;
    while (t)
    {
        t >>= 1;
        bitlen++;
    }
    uint64_t r = (uint64_t)1 << ((bitlen + 1) / 2);
    int i;
    /* Newton iterations */
    for (i = 0; i < 12; ++i)
    {
        if (r == 0) break;
        uint64_t q = x / r;
        uint64_t r2 = (r + q) >> 1;
        if (r2 == r) break;
        r = r2;
    }
    while ((r + 1) > 0 && (r + 1) <= ULLONG_MAX / (r + 1) && (r + 1) * (r + 1) <= x) r++;
    while (r > 0 && r > x / r) r--;
    return r;
}

void _gc080x_rx_dct_dc_std_est_init(sts_rx_dct_dc_std_est_t * sts,rpt_rx_dct_dc_std_est_t * rpt)
{
    memset(sts,0,sizeof(sts_rx_dct_dc_std_est_t));
    memset(rpt,0,sizeof(rpt_rx_dct_dc_std_est_t));
}

int8_t _gc080x_rx_dct_dc_std_est_accum(int16_t new_dc_i, int16_t new_dc_q, sts_rx_dct_dc_std_est_t * sts, rpt_rx_dct_dc_std_est_t * rpt)
{
    int8_t ret = 0;
    uint64_t new_dc_i_s64  = ((int64_t)new_dc_i)<<10 ;
    uint64_t new_dc_q_s64  = ((int64_t)new_dc_q)<<10 ;
    uint64_t accum_cnt_s64 ;

    sts->accum_cnt++;
    sts->sum_muI_q10    += new_dc_i_s64;
    sts->sum_muQ_q10    += new_dc_q_s64;
    sts->sum_muI_sq_q20 += new_dc_i_s64 * new_dc_i_s64;
    sts->sum_muQ_sq_q20 += new_dc_q_s64 * new_dc_q_s64;

    accum_cnt_s64 = (int64_t)sts->accum_cnt;
    if(sts->accum_cnt<2)
    {
        return ret;
    }
    /* var_mu_q20 = (Σμ^2 - (Σμ)^2/M) / (M-1) */
    int64_t termI = sts->sum_muI_sq_q20 - div_round_s64(sts->sum_muI_q10 * sts->sum_muI_q10, accum_cnt_s64);
    int64_t termQ = sts->sum_muQ_sq_q20 - div_round_s64(sts->sum_muQ_q10 * sts->sum_muQ_q10, accum_cnt_s64);
    if (termI < 0) termI = 0;
    if (termQ < 0) termQ = 0;

    /* se_q10 = sqrt( var_mu_q20 / M ) */
    int64_t var_muI_q20 = div_round_s64(termI, accum_cnt_s64-1);
    int64_t var_muQ_q20 = div_round_s64(termQ, accum_cnt_s64-1);
    uint64_t seI_sq_q20 = div_round_u64((uint64_t)(var_muI_q20 < 0 ? 0 : var_muI_q20), accum_cnt_s64);
    uint64_t seQ_sq_q20 = div_round_u64((uint64_t)(var_muQ_q20 < 0 ? 0 : var_muQ_q20), accum_cnt_s64);
    uint64_t seI_q10    = isqrt_u64(seI_sq_q20); /* sqrt(Q20)=Q10 */
    uint64_t seQ_q10    = isqrt_u64(seQ_sq_q20);

    /* half_q10 = round( z * se_q10 ) with z in Q14 -> (se_q10 * z + 2^13) / 2^14 */
    int64_t halfI_q10 = (int64_t)(( (int64_t)seI_q10 * (int64_t)Z_Q14 + (1 << 13) ) >> 14);
    int64_t halfQ_q10 = (int64_t)(( (int64_t)seQ_q10 * (int64_t)Z_Q14 + (1 << 13) ) >> 14);

#if 0
    /* mean_q10 = round(Σμ / M) */
    int64_t meanI_q10 = div_round_s64(sts->sum_muI_q10 , accum_cnt_s64);
    int64_t meanQ_q10 = div_round_s64(sts->sum_muQ_q10 , accum_cnt_s64);

    printf("k=%5" PRId32 ": DCI_hat=", sts->accum_cnt);
    print_q10(meanI_q10, 4);
    printf("  halfI=");
    print_q10(halfI_q10, 4);
    printf(" | DCQ_hat=");
    print_q10(meanQ_q10, 4);
    printf("  halfQ=");
    print_q10(halfQ_q10, 4);
    printf("\n");
#endif

    /* stop if both I/Q half-widths <= eps and M >= RX_DCT_MAX_ACCU_NUM */
    //gc080x_print("RX_DCT_EPS_Q10 %"PRIu64"\n",RX_DCT_EPS_Q10);

    if ((sts->accum_cnt >= RX_DCT_MAX_ACCU_NUM ||( halfI_q10 <= RX_DCT_EPS_Q10 && halfQ_q10 <= RX_DCT_EPS_Q10))&& sts->accum_cnt>=100)
    {
        /* Final report */
        rpt->accum_num = sts->accum_cnt;
        rpt->dc_i_q10  = (int32_t)div_round_s64(sts->sum_muI_q10, accum_cnt_s64);
        rpt->dc_q_q10  = (int32_t)div_round_s64(sts->sum_muQ_q10, accum_cnt_s64);

    #if VERBOSE
        printf("\nStop at M=%" PRId64 "\n",accum_cnt_s64);
        printf("DCI_hat = ");
        print_q10(div_round_s64(sts->sum_muI_q10, accum_cnt_s64), 4);
        printf(" LSB, halfI=");
        print_q10(halfI_q10, 4);
        printf("\n");

        printf("DCQ_hat = ");
        print_q10(div_round_s64(sts->sum_muQ_q10, accum_cnt_s64), 4);
        printf(" LSB, halfQ=");
        print_q10(halfQ_q10, 4);
        printf("\n");
    #endif

        ret = 1;
    }
    return ret;
}

uint8_t gc080x_rx_dc_track_update_decision(gc080x_handle_t dev_handle , cfg_rx_dc_track_t * cfg , sts_rx_dc_track_t * sts , int32_t dc_i_q10, int32_t dc_q_q10)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t threshold_fine = 3*(1<<10);
    uint8_t word_i;
    uint8_t word_q;
    int16_t word_i_update;
    int16_t word_q_update;
    int32_t dc_i_abs_q10;
    int32_t dc_q_abs_q10;

    // read current word
    gc080x_rx_bq_ofst_lut_get(dev_handle, cfg->chn, 5-sts->lmt_index_curr , 12-sts->lpf_index_curr, &word_i, &word_q);
    word_i_update = (int16_t)word_i;
    word_q_update = (int16_t)word_q;
    dc_i_abs_q10  = (int32_t)abs(dc_i_q10);
    dc_q_abs_q10  = (int32_t)abs(dc_q_q10);

    if(dc_i_abs_q10>threshold_fine || dc_q_abs_q10>threshold_fine)
    {
        if(dc_i_abs_q10>dc_q_abs_q10)
        {
            if(dc_i_q10>0)
            {
                word_i_update = word_i_update - 1;
            }
            else
            {
                word_i_update = word_i_update + 1;
            }
        }
        else
        {
            if(dc_q_q10>0)
            {
                word_q_update = word_q_update - 1;
            }
            else
            {
                word_q_update = word_q_update + 1;
            }
        }

        word_i_update = (word_i_update>255)?255:word_i_update;
        word_i_update = (word_i_update<0  )?  0:word_i_update;
        word_q_update = (word_q_update>255)?255:word_q_update;
        word_q_update = (word_q_update<0  )?  0:word_q_update;

        gc080x_print("update bq word %4d %4d\n",word_i_update,word_q_update);

        gc080x_rx_bq_ofst_lut_set(dev_handle,cfg->chn,5-sts->lmt_index_curr , 12-sts->lpf_index_curr, (uint8_t)word_i_update,(uint8_t)word_q_update);
        FUNC_QUIT();
        return 1;
    }
    else
    {
        sts->dig_i[sts->lmt_index_curr][sts->lpf_index_curr] = (int16_t)((dc_i_q10>0? 1:-1) * ((dc_i_abs_q10 + 512)>>10));
        sts->dig_q[sts->lmt_index_curr][sts->lpf_index_curr] = (int16_t)((dc_q_q10>0? 1:-1) * ((dc_q_abs_q10 + 512)>>10));

        gc080x_rx_dc_dig_set(dev_handle,cfg->chn,sts->dig_i[sts->lmt_index_curr][sts->lpf_index_curr],sts->dig_q[sts->lmt_index_curr][sts->lpf_index_curr]);
        gc080x_print("update dig word %4d %4d\n",
            sts->dig_i[sts->lmt_index_curr][sts->lpf_index_curr],
            sts->dig_q[sts->lmt_index_curr][sts->lpf_index_curr]
        );
        FUNC_QUIT();
        return 0;
    }
}

int8_t gc080x_rx_dc_track_act(gc080x_handle_t dev_handle , cfg_rx_dc_track_t * cfg , sts_rx_dc_track_t * sts)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t                  ret = 0;
    gctrl_split_gain_t      split_gain         ;
    uint32_t                state_wait_cnt = 0 ;

    uint32_t                seg_cnt = 0        ;
    int16_t                 dc_i_curr          ;
    int16_t                 dc_q_curr          ;
    ensm_state_e            state              ;
    uint8_t                 flag_change_type = 0;
    int8_t                  flag_accum         ;

    sts_rx_dct_dc_std_est_t sts_rx_dct_dc_std_est;
    rpt_rx_dct_dc_std_est_t rpt_rx_dct_dc_std_est;
    _gc080x_rx_dct_dc_std_est_init(&sts_rx_dct_dc_std_est,&rpt_rx_dct_dc_std_est);

    // read current gain and update digital word.
    gc080x_rx_gctrl_split_gain_get(dev_handle, cfg->chn,&split_gain);
    if((sts->lmt_index_curr != split_gain.lmt_index)||(sts->lpf_index_curr != split_gain.lpf_index))
    {
        gc080x_rx_dc_dig_set(dev_handle,cfg->chn,sts->dig_i[split_gain.lmt_index][split_gain.lpf_index],sts->dig_q[split_gain.lmt_index][split_gain.lpf_index]);
        sts->lmt_index_curr = split_gain.lmt_index;
        sts->lpf_index_curr = split_gain.lpf_index;
    }

    gc080x_print("lmt_index %d lpf_index %d\n",split_gain.lmt_index,split_gain.lpf_index);
    while(1)
    {
        gc080x_rx_gctrl_split_gain_get(dev_handle, cfg->chn,&split_gain);

        if((sts->lmt_index_curr != split_gain.lmt_index)||(sts->lpf_index_curr != split_gain.lpf_index))
        {
            FUNC_QUIT();
            return -2;
        }

        // get current state until its FDD or TDD-RX
        state = gc080x_ensm_state_get(dev_handle);
        while(state!=FDD&&state!=TDD_RX)
        {
            state_wait_cnt ++ ;
            if(state_wait_cnt==cfg->wait_state_max_num)
            {
                FUNC_QUIT();
                return -3;
            }
        }
        state_wait_cnt = 0;

        // get current dc_i_curr and dc_q_curr
        ret = gc080x_rx_dc_get (dev_handle, cfg->chn, ENA_OFF ,&dc_i_curr, &dc_q_curr);
        CHECK_RETURN(ret," ");

        // get current state until its FDD or TDD-RX
        state = gc080x_ensm_state_get(dev_handle);
        while(state!=FDD&&state!=TDD_RX)
        {
            state_wait_cnt ++ ;
            if(state_wait_cnt==cfg->wait_state_max_num)
            {
                FUNC_QUIT();
                return -3;
            }
        }

        // accumulate
        //gc080x_print("%8d | %4d %4d \n",seg_cnt,dc_i_curr,dc_q_curr);
        flag_accum = _gc080x_rx_dct_dc_std_est_accum(dc_i_curr, dc_q_curr, &sts_rx_dct_dc_std_est, &rpt_rx_dct_dc_std_est);

        seg_cnt ++;
        if(flag_accum==1)
        {
            flag_change_type = gc080x_rx_dc_track_update_decision(dev_handle,cfg,sts,rpt_rx_dct_dc_std_est.dc_i_q10,rpt_rx_dct_dc_std_est.dc_q_q10);
            _gc080x_rx_dct_dc_std_est_init(&sts_rx_dct_dc_std_est,&rpt_rx_dct_dc_std_est);

            if(flag_change_type==0)
            {
                break;
            }
        }

    }

    FUNC_QUIT();
    return 0;
}

void gc080x_rx_dc_track_init(sts_rx_dc_track_t * sts)
{
    uint8_t lmt_index;
    uint8_t lpf_index;
    for(lmt_index=0;lmt_index<=5;lmt_index++)
    {
        for(lpf_index=0;lpf_index<=12;lpf_index++)
        {
            sts->dig_i[lmt_index][lpf_index] = 0;
            sts->dig_q[lmt_index][lpf_index] = 0;
        }
    }
    sts->lmt_index_curr = 255;
    sts->lpf_index_curr = 255;
}

int8_t fn_rx_qec_fdiq_iqerr_interpo(int32_t * mag_ratio, int32_t * phg_error, uint8_t compen_num, int32_t mag_ratio_calc[16], int32_t phg_ratio_calc[16])
{
    uint8_t i;
    int32_t mag_step;
    int32_t phg_step;
    if (compen_num > 15 )
        return GC080X_ERR_RANGE_OUT;

    for (i = 0; i <= compen_num; i++)
    {
        mag_ratio_calc[i] = (mag_ratio[i]);
        phg_ratio_calc[i] = (phg_error[i]);
    }
    mag_ratio_calc[15] = mag_ratio[0];
    phg_ratio_calc[15] = phg_error[0];
    mag_step = (mag_ratio[0] - mag_ratio_calc[compen_num-1]) / (16 - compen_num );
    phg_step = (phg_error[0] - phg_ratio_calc[compen_num-1]) / (16 - compen_num );
    for (i = (compen_num ); i < 16; i++)
    {
        mag_ratio_calc[i] = mag_ratio_calc[i - 1] + mag_step;
        phg_ratio_calc[i] = phg_ratio_calc[i - 1] + phg_step;
    }

    return GC080X_OK;
}

void fn_rx_qec_fiiq_iqerr_to_word(int16_t mag_ratio_s16, int16_t phg_error_s16, uint16_t *fiiq_real, uint16_t *fiiq_imag)
{
    int64_t fiiq_k_coeff;
    int32_t CosVal;
    int32_t SinVal;
    int64_t A, B, C, D, E, F;
    //mag_ratio = (1<<24) + ((1<<24) - mag_ratio);

    int32_t mag_ratio;
    int32_t phg_error;

    mag_ratio = (((int32_t)mag_ratio_s16<<7)+(1<<24));
    phg_error = (((int32_t)phg_error_s16<<5));

    cal_cos_sin(phg_error, &CosVal, &SinVal);
    A = (int64_t) CosVal *(int64_t) mag_ratio + (1ll << 48ll);  // (X,48)
    B = (int64_t) SinVal *(int64_t) mag_ratio;  // (X,48)
    A = ROUND_SHIFT_LL(A, 24ll);
    B = ROUND_SHIFT_LL(B, 24ll);
    C = A * A;
    D = B * B;
    fiiq_k_coeff = C + D;       // (X,48)

    E = (int64_t) mag_ratio *(int64_t) mag_ratio;       // 48BIT
    E = (1ll << 48ll) - E;
    F = -2ll * (int64_t) mag_ratio *(int64_t) SinVal;

    *fiiq_real = (int16_t) ((E << 8LL) / (ROUND_SHIFT_LL(fiiq_k_coeff, 7ll)));
    *fiiq_imag = (int16_t) ((F << 8LL) / (ROUND_SHIFT_LL(fiiq_k_coeff, 7ll)));

    return ;
}

void fn_rx_qec_fdiq_iqerr_to_word(
        int16_t   mag_ratio_s16[16],
        int16_t   phg_error_s16[16],
        int16_t   fdiq_imag[32]
)
{
    int32_t dft_i         [32];
    int32_t dft_q         [32];
    int32_t cos_out;
    int32_t sin_out;
    uint8_t i;

    //char    print_str [50];
    //for(i=0;i<16;i++)
    //{
    //    printf("%d | ",i);
    //    fn_trans_float2char(mag_ratio[i], 24,4, print_str);
    //    printf("%s ",print_str);
    //    fn_trans_float2char(phg_error[i], 24,4, print_str);
    //    printf("%s | ",print_str);
    //    fn_trans_float2char(mag_ratio_intp[i], 24,4, print_str);
    //    printf("%s ",print_str);
    //    fn_trans_float2char(phg_error_intp[i], 24,4, print_str);
    //    printf("%s\n",print_str);
    //}

    int32_t mag_ratio_intp[16];
    int32_t phg_error_intp[16];

    for (i = 0; i < 16; i++)
    {
        mag_ratio_intp[i] = (((int32_t)(mag_ratio_s16[i]-mag_ratio_s16[0])<<7))+(1<<24);
        phg_error_intp[i] = (((int32_t)(phg_error_s16[i]-phg_error_s16[0])<<5));

        cal_cos_sin( phg_error_intp[i], &cos_out, &sin_out);
        dft_i[i] = (int32_t) (((int64_t) mag_ratio_intp[i] * (int64_t) cos_out) >> 24ll);
        dft_q[i] = (int32_t) (((int64_t) mag_ratio_intp[i] * (int64_t) sin_out) >> 24ll);

        if (i % 2 == 1)
        {
            dft_i[i] = dft_i[i] * -1;
            dft_q[i] = dft_q[i] * -1;
        }
    }
    dft_i[0] = 1ll << 24ll;
    dft_q[0] = 0;

    dft_i[16] = -1 * dft_i[15];
    dft_q[16] = -1 * dft_q[15];

    for (i = 17; i < 32; i++)
    {
        dft_i[i] = dft_i[32 - i];
        dft_q[i] = dft_q[32 - i] * -1;
    }
    //printf("------------------- dft result ----------------\n");
    //for(i=0;i<16;i++)
    //{
    //    printf("%d %d %d\n",i,dft_i[i],dft_q[i]);
    //}

    fn_dft_inverse_32pt_calc(dft_i, dft_q, fdiq_imag);
    return ;
}

int8_t _gc080x_rx_iq_cal_scan(gc080x_handle_t dev_handle , inn_rx_iq_cal_t * inn ,uint32_t freq_num, int32_t * mag_ratio, int32_t * phg_error)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t           freq_idx     ;
    sx_lock_man_cfg_t  sx_lock_cfg  ;
    sts_sx_t           sx_lock_rpt  ;
    dft_cfg_t          dft_cfg      ;
    dft_rpt_t          dft_rpt      ;
    int32_t            dbfs_f24b[16];
    int8_t             ret          ;

    if(inn->rx_flo<1000000000ULL)
    {
        gc080x_dac_dc_force_en                       (dev_handle, inn->chn ,SEL_I         , ENA_ON  ,(1<<10) );
        gc080x_dac_dc_force_en                       (dev_handle, inn->chn ,SEL_Q         , ENA_ON  ,(1<<10) );
    }
    else
    {
        gc080x_dac_dc_force_en                       (dev_handle, inn->chn ,SEL_I         , ENA_ON  ,(1<<12) );
        gc080x_dac_dc_force_en                       (dev_handle, inn->chn ,SEL_Q         , ENA_ON  ,(1<<12) );
    }

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_OFF                                 ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                            ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->tx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_TX                                   ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;

    dft_cfg.coh_num                          = GC_DFT_NUM_8                                   ;
    dft_cfg.dft_num                          = GC_DFT_LEN_2048                                ;
    dft_cfg.dft_iq_sel[0]                    = SEL_I                                   ;
    dft_cfg.dft_iq_sel[1]                    = SEL_Q                                   ;

    // caculate negtive freq point to caculate fiiq mag ratio and phg error.
    //sx_lock_cfg.target_flo                   = inn->rx_flo - ((uint64_t)(inn->bb_sample_rate/32)) ;
    //gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    //get_freq_div64_cos_sin( -2, &dft_cfg.cos_value[0], &dft_cfg.sin_value[0]);
    //dft_cfg.cos_value[1] = dft_cfg.cos_value[0];
    //dft_cfg.sin_value[1] = dft_cfg.sin_value[0];
    //gc080x_dft_cfg(dev_handle,inn->chn,&dft_cfg);
    //gc080x_dft_get(dev_handle,inn->chn,&dft_rpt);
    //gc080x_dft_rpt_to_iqerr(&dft_rpt,&mag_ratio[0],&phg_error[0]);
    //gc080x_dft_rpt_to_dbfs( dft_cfg.dft_num, dft_cfg.coh_num,&dft_rpt,&dbfs_f24b[0]);
    //RX_IQ_CAL_PRINT_1();

    for(freq_idx=1;freq_idx<freq_num;freq_idx++)
    {
        sx_lock_cfg.target_flo                   = inn->rx_flo + ((uint64_t)(inn->bb_sample_rate*freq_idx)/32) ;
        ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
        CHECK_RETURN(ret," ");
        //gc080x_print("freq_idx= %d | tx scap %d \n",freq_idx,gc080x_sx_scap_get(dev_handle,SX_TX));
        get_freq_div64_cos_sin( 2*freq_idx, &dft_cfg.cos_value[0], &dft_cfg.sin_value[0]);
        dft_cfg.cos_value[1] = dft_cfg.cos_value[0];
        dft_cfg.sin_value[1] = dft_cfg.sin_value[0];
        gc080x_dft_cfg(dev_handle,inn->chn,&dft_cfg);
        gc080x_dft_get(dev_handle,inn->chn,&dft_rpt);
        gc080x_dft_rpt_to_iqerr(&dft_rpt,&mag_ratio[freq_idx],&phg_error[freq_idx]);
        gc080x_dft_rpt_to_dbfs( dft_cfg.dft_num, dft_cfg.coh_num,&dft_rpt,&dbfs_f24b[freq_idx]);
        RX_IQ_CAL_PRINT_2();
    }
    //mag_ratio[0] = (mag_ratio[0] + mag_ratio[1])>>1;
    //phg_error[0] = (phg_error[0] + phg_error[1])>>1;

    mag_ratio[0] = mag_ratio[1];
    phg_error[0] = phg_error[1];
    gc080x_dac_dc_force_en                       (dev_handle, inn->chn ,SEL_I         , ENA_OFF  ,(1<<12) );
    gc080x_dac_dc_force_en                       (dev_handle, inn->chn ,SEL_Q         , ENA_OFF  ,(1<<12) );

    FUNC_QUIT();
    return GC080X_OK;
}

int8_t _gc080x_rx_iq_cal_scan_tdd(gc080x_handle_t dev_handle , inn_rx_iq_cal_t * inn , out_tx_iq_cal_tdd_t* tx_iq_info, int32_t * mag_ratio, int32_t * phg_error)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint32_t           freq_idx              ;
    sx_lock_man_cfg_t  sx_lock_cfg           ;
    sts_sx_t           sx_lock_rpt           ;
    dft_cfg_t          dft_cfg               ;
    dft_rpt_t          dft_rpt               ;
    int32_t            dbfs_f24b[16]         ;
    uint16_t           tx_fiiq_real          ;
    uint16_t           tx_fiiq_imag          ;
    int8_t             ret                   ;
    uint32_t           freq_num  = tx_iq_info->freq_num+1;

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_ON                                      ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->tx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_TX                                   ;
    sx_lock_cfg.target_flo                   = inn->rx_flo                             ;
    sx_lock_cfg.temper                       = inn->temper                             ;

    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    tone_cfg_t cfg_tone;
    cfg_tone.ena         = ENA_ON;
    cfg_tone.two_tone    = ENA_OFF;
    cfg_tone.tone_freq_0 = -2;
    cfg_tone.tone_freq_1 = 0;
    ret = gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);
    if(ret<0)
    {
        FUNC_QUIT();
        return(GC080X_ERR_RX_IQ_CAL|ret);
    }
    gc080x_tx_qec_fiiq_iqerr_to_word(
        tx_iq_info->mag_ratio[0],
        tx_iq_info->phg_error[0],
        &tx_fiiq_real,
        &tx_fiiq_imag
    );
    gc080x_tx_qec_fiiq_reg_set(dev_handle,inn->chn,tx_fiiq_real,tx_fiiq_imag);
    //gc080x_print("freq  %d : set tx mag_ratio ",-1);
    //char print_str[50];
    //fn_trans_float2char(tx_iq_info->mag_ratio[0],24,4,print_str);
    //gc080x_print("%s",print_str);
    //fn_trans_float2char(tx_iq_info->phg_error[0]*360,24,4,print_str);
    //gc080x_print("phg_error %s\n",print_str);

    dft_cfg.coh_num                          = GC_DFT_NUM_8                                   ;
    dft_cfg.dft_num                          = GC_DFT_LEN_2048                                ;
    dft_cfg.dft_iq_sel[0]                    = SEL_I                                   ;
    dft_cfg.dft_iq_sel[1]                    = SEL_Q                                   ;

    //get_freq_div64_cos_sin( -2, &dft_cfg.cos_value[0], &dft_cfg.sin_value[0]);
    //dft_cfg.cos_value[1] = dft_cfg.cos_value[0];
    //dft_cfg.sin_value[1] = dft_cfg.sin_value[0];
    //gc080x_dft_cfg(dev_handle,inn->chn,&dft_cfg);
    //gc080x_dft_get(dev_handle,inn->chn,&dft_rpt);
    //gc080x_dft_rpt_to_iqerr(&dft_rpt,&mag_ratio[0],&phg_error[0]);
    //gc080x_dft_rpt_to_dbfs( dft_cfg.dft_num, dft_cfg.coh_num,&dft_rpt,&dbfs_f24b[0]);
    //RX_IQ_CAL_PRINT_1();

    for(freq_idx=1;freq_idx<freq_num;freq_idx++)
    {
        cfg_tone.tone_freq_0 = freq_idx*2;
        cfg_tone.tone_freq_1 = 0;
        ret = gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);
        if(ret<0)
        {
            FUNC_QUIT();
            return(GC080X_ERR_RX_IQ_CAL|ret);
        }

        gc080x_tx_qec_fiiq_iqerr_to_word(
            tx_iq_info->mag_ratio[freq_idx-1],
            tx_iq_info->phg_error[freq_idx-1],
            &tx_fiiq_real,
            &tx_fiiq_imag
        );
        gc080x_tx_qec_fiiq_reg_set(dev_handle,inn->chn,tx_fiiq_real,tx_fiiq_imag);
        //gc080x_print("freq  %d : set tx mag_ratio ",freq_idx);
        //char print_str[50];
        //fn_trans_float2char(tx_iq_info->mag_ratio[freq_idx-1],24,4,print_str);
        //gc080x_print("%s",print_str);
        //fn_trans_float2char(tx_iq_info->phg_error[freq_idx-1]*360,24,4,print_str);
        //gc080x_print("phg_error %s\n",print_str);

        get_freq_div64_cos_sin( 2*freq_idx, &dft_cfg.cos_value[0], &dft_cfg.sin_value[0]);
        dft_cfg.cos_value[1] = dft_cfg.cos_value[0];
        dft_cfg.sin_value[1] = dft_cfg.sin_value[0];
        gc080x_dft_cfg(dev_handle,inn->chn,&dft_cfg);
        gc080x_dft_get(dev_handle,inn->chn,&dft_rpt);

        gc080x_dft_rpt_to_iqerr(&dft_rpt,&mag_ratio[freq_idx],&phg_error[freq_idx]);
        gc080x_dft_rpt_to_dbfs( dft_cfg.dft_num, dft_cfg.coh_num,&dft_rpt,&dbfs_f24b[freq_idx]);

        RX_IQ_CAL_PRINT_2();
    }
    //mag_ratio[0] = (mag_ratio[0] + mag_ratio[1])>>1;
    //phg_error[0] = (phg_error[0] + phg_error[1])>>1;

    mag_ratio[0]  = mag_ratio[1] - (mag_ratio[2]-mag_ratio[1]);
    phg_error[0]  = phg_error[1] - (phg_error[2]-phg_error[1]);

    cfg_tone.ena         = ENA_OFF;
    cfg_tone.two_tone    = ENA_OFF;
    cfg_tone.tone_freq_0 = -2 ;
    cfg_tone.tone_freq_1 = 0  ;
    gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);

    FUNC_QUIT();
    return GC080X_OK;
}

void fn_rx_iq_cal_coe_calc( int32_t * mag_ratio, int32_t * phg_error , uint32_t compen_num,int16_t  mag_ratio_intp[16], int16_t phg_error_intp[16], rx_iq_cal_word_t * word)
{
    int32_t mag_ratio_intp_s32[16];
    int32_t phg_error_intp_s32[16];

    //
    fn_rx_qec_fdiq_iqerr_interpo(mag_ratio ,phg_error ,compen_num , mag_ratio_intp_s32, phg_error_intp_s32);

    //
    uint8_t tap_idx;
    for(tap_idx=0;tap_idx<16;tap_idx++)
    {
        mag_ratio_intp[tap_idx] = (int16_t)(((mag_ratio_intp_s32[tap_idx]-(1<<24)) + (1<<6))>>7);  // s32.24 -> s16.17
        phg_error_intp[tap_idx] = (int16_t)(((phg_error_intp_s32[tap_idx]        ) + (1<<4))>>5);  // s32.24 -> s16.19
    }

    fn_rx_qec_fiiq_iqerr_to_word(mag_ratio_intp[0],phg_error_intp[0]  ,&word->fiiq_real  ,&word->fiiq_imag);
    fn_rx_qec_fdiq_iqerr_to_word(mag_ratio_intp   ,phg_error_intp     ,word->fdiq_coeff);
}

#if 0
void fn_rx_iq_cal_resore
{
    int32_t mag_ratio_tt;
    int32_t phg_error_tt;
    int32_t tap_index;
    for(tap_index=0;tap_index<16;tap_index++)
    {
        mag_ratio_tt = mag_ratio_orig[tap_index]-(1<<24);
        phg_error_tt = phg_error_orig[tap_index];
        out->rpt.mag_ratio[tap_index] = (int16_t)((mag_ratio_tt+(1<<6))>>7);   // s32.24 -> s16.17
        out->rpt.phg_error[tap_index] = (int16_t)((phg_error_tt+(1<<4))>>5);   // s32.24 -> s16.19
        //char print_str[50];
        //printf("%d",tap_index);
        //printf("%s   ", fn_trans_float2char((int32_t)out->rpt.mag_ratio[tap_index]       ,17,4,print_str));
        //printf("%s \n", fn_trans_float2char(((int32_t)out->rpt.phg_error[tap_index])*360 ,19,4,print_str));
        mag_ratio_orig[tap_index] = (((int32_t)out->rpt.mag_ratio[tap_index])<<7)+(1<<24);
        phg_error_orig[tap_index] = (((int32_t)out->rpt.phg_error[tap_index])<<5);
    }

}
#endif

int8_t gc080x_rx_iq_cal(gc080x_handle_t dev_handle ,inn_rx_iq_cal_t * inn, out_rx_iq_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t   ret               ;
    ena_e    sxrx_ena[2]       ;
    uint32_t freq_idx          ;
    uint32_t freq_num          ;

    int32_t  mag_ratio_orig[16];
    int32_t  phg_error_orig[16];

    int32_t  true_bandwidth    ;
    true_bandwidth = fn_calc_true_calib_bw(inn->bandwidth,inn->bb_sample_rate);
    freq_num = (32*true_bandwidth+inn->bb_sample_rate/2) /  inn->bb_sample_rate /2 + 1;
    mode_to_sxrx_enable (inn->chip_mode, inn->lo_hybrid_mode, sxrx_ena);

    for(freq_idx=0;freq_idx<16;freq_idx++)
    {
        mag_ratio_orig[freq_idx] = 1<<24;
        phg_error_orig[freq_idx] = 0;
    }
    inn_tx_iq_cal_tdd_t  inn_tdd;
    out_tx_iq_cal_tdd_t  out_tdd;

    RX_IQ_CAL_PRINT_0();

    // step1 tdd
    if(sxrx_ena[inn->chn]==ENA_OFF)
    {
        gc080x_sx_lo_init(dev_handle,2);
        inn_tdd.chn             = inn->chn            ;
        inn_tdd.chip_mode       = inn->chip_mode      ;
        inn_tdd.chip_ver        = inn->chip_ver       ;
        inn_tdd.dev_freq        = inn->dev_freq       ;
        inn_tdd.ref_freq        = inn->ref_freq       ;
        inn_tdd.rx_port         = inn->rx_port        ;
        inn_tdd.freq_num        = freq_num - 1        ;
        inn_tdd.bb_sample_rate  = inn->bb_sample_rate ;
        inn_tdd.target_flo      = inn->rx_flo         ;
        inn_tdd.rx_fvco_min     = inn->rx_fvco_min    ;
        inn_tdd.temper          = inn->temper         ;
        inn_tdd.fvco_index_min  = inn->fvco_index_min ;
        inn_tdd.fvco_iptat_min  = inn->fvco_iptat_min ;

        ret = gc080x_tx_iq_cal_tdd(dev_handle,&inn_tdd,&out_tdd);
        if(ret<0)
        {
            FUNC_QUIT();
            return (ret|GC080X_ERR_RX_IQ_CAL);
        }
        gc080x_sx_lo_init(dev_handle,1);
    }

    // step2 now is fdd
    gc080x_lpbk_rf_open                          (dev_handle, inn->chn ,inn->rx_port  , ENA_OFF          );

    if(inn->rx_flo<1000000000ULL)
    {
        gc080x_tx_qec_gain_reg_set               (dev_handle, inn->chn ,256*10                           );
    }
    else
    {
        gc080x_tx_qec_gain_reg_set               (dev_handle, inn->chn ,256*5                            );
    }

    gc080x_rx_qec_init                           (dev_handle, inn->chn);

    //inn_rx_dc_adj_t    inn_adj ;
    //out_rx_dc_adj_t    out_adj ;
    //
    //inn_adj.chn              = inn->chn;
    //inn_adj.rx_port          = inn->rx_port;
    //inn_adj.tia_sel          = 1;
    //inn_adj.write_to_lut     = 0;
    //inn_adj.lmt_index        = 5-RFFE_G0;
    //inn_adj.lpf_index        = 12-BBF_G12;
    //inn_adj.seg_n            = 100;
    //inn_adj.hold_n           = 2;
    //inn_adj.ofst_word_i_init = 0x80;
    //inn_adj.ofst_word_q_init = 0x80;
    //gc080x_rx_dc_tia_cal_slope_calc(inn->rx_flo,inn_adj.lmt_index,inn_adj.lpf_index,&inn_adj.slope,&inn_adj.threshold);
    //inn_adj.threshold        = 5500;
    //gc080x_rx_dcc_v4(
    //    dev_handle          ,
    //    &inn_adj          ,
    //    &out_adj
    //);

    //gc080x_print("i_word 0x%02x q_word 0x%02x\n",out_adj.ofst_word_i,out_adj.ofst_word_q);

    DUMP_REG_RX_IQ_CAL_PREPARE();

    // step2 scan
    if(sxrx_ena[inn->chn]==ENA_ON)
    {
        ret = _gc080x_rx_iq_cal_scan                   (dev_handle, inn      ,freq_num      , mag_ratio_orig , phg_error_orig);
        if(ret <0)
        {
            FUNC_QUIT();
            return (ret|GC080X_ERR_RX_IQ_CAL);
        }
    }
    else
    {
        ret = _gc080x_rx_iq_cal_scan_tdd               (dev_handle, inn      ,&out_tdd      , mag_ratio_orig , phg_error_orig);
        if(ret <0)
        {
            FUNC_QUIT();
            return (ret|GC080X_ERR_RX_IQ_CAL);
        }
    }

    // step3 update coefficient
    rx_iq_cal_word_t cal_word;
    fn_rx_iq_cal_coe_calc                     (mag_ratio_orig , phg_error_orig     , freq_num , out->rpt.mag_ratio, out->rpt.phg_error, &cal_word);
    gc080x_rx_qec_fiiq_reg_set                   (dev_handle, inn->chn  , cal_word.fiiq_real , cal_word.fiiq_imag);
    gc080x_rx_qec_fdiq_reg_set                   (dev_handle, inn->chn  , cal_word.fdiq_coeff );

    // step4 scan to confirm
    int32_t  mag_ratio_chk [16];
    int32_t  phg_error_chk [16];
    if(sxrx_ena[inn->chn]==ENA_ON)
    {
        ret = _gc080x_rx_iq_cal_scan             (dev_handle, inn      ,freq_num      , mag_ratio_chk  , phg_error_chk );
        if(ret <0)
        {
            FUNC_QUIT();
            return (ret|GC080X_ERR_RX_IQ_CAL);
        }
    }
    else
    {
        _gc080x_rx_iq_cal_scan_tdd               (dev_handle, inn      ,&out_tdd      , mag_ratio_chk  , phg_error_chk);
        if(ret <0)
        {
            FUNC_QUIT();
            return (ret|GC080X_ERR_RX_IQ_CAL);
        }
    }

    // step5 recovery
    gc080x_lpbk_rf_close                         (dev_handle                     );
    gc080x_tx_qec_gain_reg_set                   (dev_handle, inn->chn ,256*1    );

    DUMP_REG_RX_IQ_CAL_DONE();
    DUMP_RPT_RX_IQ_CAL();
    FUNC_QUIT();

    return GC080X_OK;
}

void fn_change_s64_to_val_exp(int64_t val_s64, int32_t * val_s32, int32_t * val_exp)
{
    int64_t i;
    int32_t bit_idx = 0;
    for(i=62ll;i>=0;i--)
    {
        if((( val_s64 >> 63ll ) ^ (val_s64 >> i))&0x1)
        {
            bit_idx = (int32_t)i;
            break;
        }
    }

    if(bit_idx<=30)
    {
        *val_s32 = (int32_t)(val_s64);
        *val_exp = 0;
    }
    else
    {
        *val_s32 = (int32_t)(val_s64 >> (int64_t)(bit_idx - 30));
        *val_exp = bit_idx-30;
    }

}

void fn_cal_sqrt_s64(uint64_t din , uint32_t * val , int32_t *exp)
{
    uint32_t guess_val = (1u<<31);
    uint64_t val_scale = 0;
    uint64_t guess_pow ;
    uint32_t step      = (1u<<30);
    int32_t  pre_scale = 0;
    uint32_t bit_idx = 0;

    val_scale = din;
    while(val_scale <  (1ull <<62ull ))
    {
        val_scale = val_scale << 2ull;
        pre_scale++;
    }

    while(step !=0)
    {
        guess_pow = (uint64_t) guess_val* (uint64_t)guess_val;
        if( guess_pow == val_scale)
        {
            break;
        }
        else if( guess_pow > val_scale)
        {
            guess_val = guess_val - step;
        }
        else
        {
            guess_val = guess_val + step;
        }
        step = step >> 1;
        bit_idx++;
    }
    *val =    guess_val;
    *exp = -1*pre_scale;
}

int32_t fn_cal_asin(int32_t a)
{
    uint32_t val;
    int32_t exp;
    int64_t b;
    b = (1ll<<48ll) - (int64_t)a*(int64_t)a;
    fn_cal_sqrt_s64( (uint64_t)b, &val, &exp);
    //cal_atan_amp(a,sqrt)
    if(exp<0)
    {
        val = val >> (-exp);
    }
    else
    {
        val = val << exp;
    }
    int32_t nco;
    uint32_t amp;
    cal_atan_amp((int32_t)val,a,&amp,&nco);
    return nco ;

}

int32_t fn_rx_qec_get_online_info(gc080x_handle_t dev_handle,int32_t rx_select,int32_t coh_num,int32_t freq_div_32,int64_t * umv_i,int64_t * umv_q,int64_t * usv)
{
    uint16_t  addr1    ;
    uint16_t  addr2    ;
    uint16_t  addr3    ;
    uint16_t  addr     ;
    uint32_t  read_val ;
    uint32_t  addr_real;
    int32_t   i        ;
    int32_t   wait_cnt ;
    int32_t   flg_ok   ;

    if (rx_select == 0)
    {
        addr1 = 0x480;
        addr2 = 0x481;
        addr3 = 0x482;
    }
    else
    {
        addr1 = 0xC80;
        addr2 = 0xC81;
        addr3 = 0xC82;
    }
    gc080x_spi_set(dev_handle, addr1,(coh_num>> 0)&0xff);
    gc080x_spi_set(dev_handle, addr2,(coh_num>> 8)&0xff);
    gc080x_spi_set(dev_handle, addr3,(coh_num>>16)&0xff);

    if (rx_select == 0)
    {
        addr1 = 0x483;
    }
    else
    {
        addr1 = 0xC83;
    }
    gc080x_spi_set(dev_handle, addr1,freq_div_32);
    gc080x_spi_set(dev_handle, addr1,freq_div_32+128); // start

    wait_cnt = 100;
    flg_ok   = 0;
    while(wait_cnt> 0)
    {
        wait_cnt--;
        gc080x_us_delay(10000);
        read_val = gc080x_spi_get(dev_handle, addr1);
        if(((read_val>>6)&0x1) == 1)
        {
            flg_ok = 1;
            break;
        }
    }

    if(flg_ok==0)
    {
        *umv_i  = 0;
        *umv_q  = 0;
        *usv    = 0;
    }
    else
    {
        *umv_i = 0;
        if(rx_select == 0)
            addr = 0x484;
        else
            addr = 0xC84;

        for(i = 0;i<=6;i++)
        {
            addr_real = addr + i;
            read_val  = gc080x_spi_get(dev_handle, addr_real);
            *umv_i     = *umv_i + (((int64_t)(read_val))<<(8ll*((int64_t)i)));
        }

        if( *umv_i > (1ll<<48ll))
        {
            *umv_i = *umv_i - (1ll<<49ll);
        }

        *umv_q = 0;
        if(rx_select == 0)
        {
            addr = 0x48C;
        }
        else
        {
            addr = 0xC8C;
        }

        for( i=0;i<=6;i++)
        {
            addr_real = addr + i;
            read_val  = gc080x_spi_get(dev_handle, addr_real);
            *umv_q    = *umv_q + (((int64_t)(read_val))<<(8ll*((int64_t )i)));
        }

        if (*umv_q > (1ll<<48ll))
        {
            *umv_q = *umv_q - (1ll<<49ll);
        }

        *usv = 0;
        if(rx_select == 0)
        {
            addr = 0x494;
        }
        else
        {
            addr = 0xC94;
        }

        for (i=0; i<=6; i++)
        {
            addr_real = addr + i;
            read_val  = gc080x_spi_get(dev_handle, addr_real);
            *usv       = *usv + (((int64_t)(read_val))<<(8ll*((int64_t)i)));
        }

        if(*usv > (1ll<<48ll))
            *usv = *usv - (1ll<<49ll);

    }

    return 0;
}

int32_t gc080x_rx_qec_blind_est(gc080x_handle_t dev_handle,trx_chn_e rx_select,int32_t coh_num ,int32_t freq_div_32,int32_t * mag_ratio,int32_t * ph_error,int64_t * usv_rpt)
{
    int64_t  umv_i        = 0;
    int64_t  umv_q        = 0;
    int64_t  usv          = 0;
    fn_rx_qec_get_online_info(
        dev_handle          ,
        rx_select    ,
        coh_num      ,
        freq_div_32  ,
        & umv_i      ,
        & umv_q      ,
        & usv
    );

    int64_t a;
    uint32_t a_sqrt_val;
    int32_t a_sqrt_exp;

    a = usv;
    fn_cal_sqrt_s64( (uint64_t)a,  &a_sqrt_val , &a_sqrt_exp);
    if(a_sqrt_val>= 2147483648ul)
    {
        a_sqrt_val = a_sqrt_val >> 1;
        a_sqrt_exp = a_sqrt_exp + 1;
    }

    int64_t b;
    uint32_t b_sqrt_val;
    int32_t b_sqrt_exp;

    b = usv - 4*umv_i;
    fn_cal_sqrt_s64( (uint64_t)b,  &b_sqrt_val , &b_sqrt_exp);
    if(b_sqrt_val>= 2147483648ul)
    {
        b_sqrt_val = b_sqrt_val >> 1;
        b_sqrt_exp = b_sqrt_exp + 1;
    }

    int32_t mag_ratio_val;
    int32_t mag_ratio_exp;

    fn_float_div(a_sqrt_val,a_sqrt_exp,b_sqrt_val,b_sqrt_exp,&mag_ratio_val,&mag_ratio_exp);
    if(mag_ratio_exp < -24)
    {
        *mag_ratio = mag_ratio_val >> ( -mag_ratio_exp - 24  ) ;
    }
    else
    {
        *mag_ratio = mag_ratio_val << ( +mag_ratio_exp + 24  ) ;
    }

    int32_t umv_q_val;
    int32_t umv_q_exp;
    fn_change_s64_to_val_exp(umv_q, &umv_q_val, &umv_q_exp);

    umv_q_exp ++;

    int32_t tt_val;
    int32_t tt_exp;
    int32_t bb_val;
    int32_t bb_exp;
    fn_float_mul(mag_ratio_val,mag_ratio_exp,umv_q_val,umv_q_exp,&tt_val,&tt_exp);
    fn_change_s64_to_val_exp(umv_q, &umv_q_val, &umv_q_exp);

    int32_t usv_val;
    int32_t usv_exp;
    fn_change_s64_to_val_exp(usv ,  &usv_val  , &usv_exp);
    fn_float_div(tt_val,tt_exp,usv_val,usv_exp,&bb_val,&bb_exp);

    int32_t asin_val;
    if(bb_exp < -24)
    {
        asin_val = bb_val >> ( -bb_exp - 24  ) ;
    }
    else
    {
        asin_val = bb_val << ( +bb_exp + 24  ) ;
    }

    int32_t asin_result = fn_cal_asin(asin_val);

     *ph_error = asin_result;

    *usv_rpt = usv;

    return 0;
}

int32_t gc080x_rx_iq_track_act(gc080x_handle_t dev_handle, trx_chn_e chn, int32_t g_dbfs_th)
{
    int32_t mag_ratio       ;
    int32_t phg_error       ;
    int16_t mag_ratio_s16   ;
    int16_t phg_error_s16   ;
    int64_t usv             ;
    int32_t usv_db          ;

    int32_t shift_bits      ;
    char    a[50]           ;

    gc080x_rx_qec_blind_est(dev_handle, chn, 122880*80, 2, &mag_ratio, &phg_error, &usv);

    shift_bits = 0;
    while (LLABS(usv) > (1ll<<28ll))
    {
        usv = usv/10ll;
        shift_bits ++;
    }
    usv_db = cal_linear_dec_to_log( (int32_t)usv , 0 , 16 , 2);
    usv_db = usv_db + (shift_bits<<16);
    usv_db = usv_db*10;
    gc080x_print("chn:%d, usv_db: %s,  g_dbfs_th: %d\n",
        chn,
        fn_trans_float2char(usv_db-9266790, 16,3,a) ,
        g_dbfs_th
    );

    if(usv_db  > (9266790 + (g_dbfs_th<<16) ))
    {
        gc080x_print("mag_ratio_adj %s",
            fn_trans_float2char(mag_ratio,24,4,a)
        );

        gc080x_print(" phg_error_adj %s",
            fn_trans_float2char(phg_error*360,24,4,a)
        );

        mag_ratio_s16 = (int16_t)(((mag_ratio-(1<<24)) + (1<<6))>>7);  // s32.24 -> s16.17
        phg_error_s16 = (int16_t)(((phg_error        ) + (1<<4))>>5);  // s32.24 -> s16.19

        uint16_t fiiq_real;
        uint16_t fiiq_imag;
        fn_rx_qec_fiiq_iqerr_to_word(mag_ratio_s16,phg_error_s16,&fiiq_real,&fiiq_imag);
        gc080x_rx_qec_fiiq_reg_set(dev_handle,chn,fiiq_real,fiiq_imag);

    }

    return 0;
}

const uint8_t ivco_ptat_edge_index[6] = { 10,11,42,48,52,58};
const int8_t  ivco_ptat_edge_val  [5] = { 21,20,16,15,14};

#if 0
void gc080x_sx_ivco_temper_cal(gc080x_handle_t dev_handle , chip_ver_e chip_ver,  rpt_sx_ivco_cal_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(chip_ver == CHIP_VERSION_F1)
    {
        int32_t      temperature      ;
        uint8_t      opt_coe          ;
        int32_t      temp_diff        ;
        uint8_t      ivco_val_ref     ;
        int32_t      ivco_val_ref_s32 ;
        int32_t      ivco_val_s32     ;
        int8_t       min_ivco_val     ;

        //min_ivco_val     = rpt->vco_iptat[16];
        min_ivco_val = 0x18;
        gc080x_efuse_chip_temper_coef_read(dev_handle,&opt_coe);
        gc080x_print("opt_coef %d\n",opt_coe);

        temperature = gc080x_testmux_temp_get(dev_handle,opt_coe);
        gc080x_print("current temperature is %d\n",temperature);
        temp_diff   = 85 - temperature;
        if(temp_diff<=0)
        {
            ivco_val_ref = 0x30; // max ivco val = 0x30;
        }
        else
        {
            ivco_val_s32 = 0x30 - (temp_diff / 3) * 1;
            if(ivco_val_s32<min_ivco_val)
            {
                ivco_val_s32 = min_ivco_val;
            }
            ivco_val_ref = (uint8_t)(ivco_val_s32);
        }
        ivco_val_ref_s32 = (int32_t)ivco_val_ref;

        uint8_t fvco_index;
        uint8_t edge_index=0;
        for(fvco_index=0;fvco_index<71;fvco_index++)
        {
            if(edge_index==5)
            {
                if(fvco_index<=58) // 53~58
                {
                    if(rpt->vco_iptat[fvco_index]>=min_ivco_val)
                    {
                        ivco_val_s32 = (ivco_val_ref_s32 - (14 - (((int32_t)fvco_index) - 52) * 2));

                        if(ivco_val_s32<min_ivco_val)
                        {
                            ivco_val_s32 = min_ivco_val;
                        }
                    }
                    else
                    {
                        ivco_val_s32 = (int32_t)rpt->vco_iptat[fvco_index];
                    }
                }
                else // 58~70
                {
                    ivco_val_s32 = (ivco_val_s32<min_ivco_val)?min_ivco_val:ivco_val_s32;
                }
            }
            else
            {
                if(rpt->vco_iptat[fvco_index]>=min_ivco_val)
                {
                    ivco_val_s32 = ivco_val_ref_s32 - ivco_ptat_edge_val[edge_index];
                    if(ivco_val_s32<min_ivco_val)
                    {
                        ivco_val_s32 = min_ivco_val;
                    }
                }
                else
                {
                    ivco_val_s32 = (int32_t)rpt->vco_iptat[fvco_index];
                }
                if(fvco_index==ivco_ptat_edge_index[edge_index])
                {
                    edge_index ++ ;
                }
            }

            //printf("fvco_index %d orig 0x%02x set 0x%02x\n",fvco_index,rpt->vco_iptat[fvco_index],(uint8_t)ivco_val_s32);
            gc080x_sx_ivco_ptat_lut_set(dev_handle,SX_CFG_LUT_FREF_SMALL,fvco_index,(uint8_t)ivco_val_s32);
            rpt->vco_iptat[fvco_index] = (uint8_t)ivco_val_s32;
        }
        FUNC_QUIT();
        return;
    }
    else
    {
        return;
    }
}
#endif

int8_t sxtrx_fcal_sw_cal_v2(gc080x_handle_t dev_handle, sx_sel_e sx_sel , ena_e frac_mmd, fcal_sw_cfg_t * cfg , lock_det_cfg_t *lock_det_cfg, fcal_sw_rpt_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t da_sxtrx_vco_scap_reg_h = 0;
    uint16_t da_sxtrx_vco_scap_reg_l = 0;
    uint16_t min                     = 0;
    uint16_t max                     = 0;
    uint16_t i                       = 0;
    uint16_t scap                    = 0;
    uint16_t scap_tmp                = 0;
    uint16_t scap_low                = 0;
    uint16_t scap_up                 = 0;
    uint16_t final_val               = 0;

    if (sx_sel == SX_RX)
    {
        da_sxtrx_vco_scap_reg_h = 0x62e;
        da_sxtrx_vco_scap_reg_l = 0x62f;
    }
    else
    {
        da_sxtrx_vco_scap_reg_h = 0x647;
        da_sxtrx_vco_scap_reg_l = 0x648;
    }

    //init
    min = cfg->scap_min;
    max = cfg->scap_max;
    i   = cfg->scap_cnt;

    // gc080x_sx_fcal_rst(dev_handle , sx_sel, ENA_ON);
    /* Close loop     : DA_SXRX_VCO_FCAL_EN = 0*/
    const uint16_t sx_scap_sel_dsm_rst[2] = {0x61E,0x637};
    gc080x_sx_fcal_rst   (dev_handle, sx_sel, frac_mmd);
    gc080x_spi_set   (dev_handle, sx_scap_sel_dsm_rst [sx_sel], 0x02);

    //coarse tune
    lock_det_rpt_t lock_det_rpt;
    gc080x_sx_scap_sel(dev_handle,sx_sel,FROM_SPI);
    SX_SW_CAL_PRINT_0();

    while (i > 0)
    {
        scap = (max + min + 1) >> 1;
        gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_h, (scap>>8) & 0xff);
        gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_l, scap & 0xff);
        gc080x_us_delay(100);
        gc080x_sx_lock_chk (dev_handle,sx_sel,lock_det_cfg,&lock_det_rpt);
        SX_SW_CAL_PRINT_1();

        if (lock_det_rpt.voltage <= lock_det_cfg->vol_low_limit)
        {
            min = scap;
        }
        else if (lock_det_rpt.voltage >= lock_det_cfg->vol_high_limit)
        {
            max = scap;
        }
        else
        {
            scap_tmp = scap;
            break;
        }

        i--;
    }

    if(lock_det_rpt.voltage  <= lock_det_cfg->vol_low_limit || lock_det_rpt.voltage  >= lock_det_cfg->vol_high_limit)
    {
        ERROR_HANDLE("SX soft cal binary search failed!!!!\n");
        rpt->flag_fcal_ok = 0;
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }

    scap = scap_tmp;
    i = 0;
    scap_low = cfg->scap_min;

    while (scap >= cfg->scap_min)
    {
        i++;
        scap--;
        gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_h, (scap>>8) & 0xff);
        gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_l, (scap   ) & 0xff);

        gc080x_sx_lock_chk(dev_handle,sx_sel,lock_det_cfg,&lock_det_rpt);

        SX_SW_CAL_PRINT_2();
        if (lock_det_rpt.voltage <= lock_det_cfg->vol_low_limit)
        {
            scap_low = scap;
            break;
        }
    }

    scap = scap_tmp;
    i = 0;
    scap_up = cfg->scap_max;
    while (scap <= cfg->scap_max)
    {
        i++;
        scap++;
        gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_h, (scap>>8) & 0xff);
        gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_l, scap & 0xff);

        gc080x_sx_lock_chk(dev_handle,sx_sel,lock_det_cfg,&lock_det_rpt);

        SX_SW_CAL_PRINT_3();

        if (lock_det_rpt.voltage >= lock_det_cfg->vol_high_limit)
        {
            scap_up = scap;
            break;
        }
    }

    final_val = (scap_low + scap_up + 1) >> 1;

    rpt->scap    = final_val;

    gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_h, (uint8_t) (rpt->scap>>8  ));
    gc080x_spi_set(dev_handle, da_sxtrx_vco_scap_reg_l, (uint8_t) (rpt->scap&0xFF));

    rpt->flag_fcal_ok  = 1;
    SX_SW_CAL_PRINT_4();
    FUNC_QUIT();
    return 0;
}

// 0x62A
fcal_div_e fn_calc_fcal_div(uint8_t val)
{
    /* get fcal_div */
    uint8_t     fcal_clk_div;
    fcal_div_e  fcal_div;
    fcal_div_e  fcal[3] = {FCAL_DIV_1,FCAL_DIV_4,FCAL_DIV_2};

    fcal_clk_div = (val>>5 ) &0x7;
    if (fcal_clk_div <=2)
    {
        fcal_div = fcal[fcal_clk_div];
    }
    else
    {
        fcal_div = fcal[0];
    }
    return fcal_div;
}

int8_t gc080x_sx_lock(gc080x_handle_t dev_handle , sx_lock_man_cfg_t * cfg, sts_sx_t * sts)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t         ret  = 0             ;
    uint8_t        lo_div               ;
    ena_e          frac_mmd             ;
    uint64_t       fvco                 ;
    uint8_t        fvco_index           ;
    uint8_t        sx_config_val[10]    ;
    lock_det_rpt_t lock_rpt;

    SX_LOCK_PRINT_0();

    /* calc lo_div */
    lo_div = fn_calc_lo_div    (cfg->fvco_min, cfg->target_flo);

    /* calc fvco */
    fvco = cfg->target_flo << ((uint64_t)lo_div);

    // set pll target
    frac_mmd = fn_sx_mmd_calc(cfg->ref_freq,fvco,sts->mmd_set);
    gc080x_sx_mmd_set (dev_handle, cfg->sx_sel,sts->mmd_set);

    /* calc sx config */
    fvco_index = fn_sx_band_index_calc(  fvco);

    //gc080x_print("sx_sel %d fvco %"PRIu64" fvco_index %d\n",cfg->sx_sel, fvco,fvco_index);
    fn_sx_band_reg_calc(cfg->ref_freq, fvco_index, sx_config_val);

    //gc080x_print("cfg->fvco_index_min = %d cfg->fvco_iptat_min = %d cfg->temper = %d\n",cfg->fvco_index_min,cfg->fvco_iptat_min,cfg->temper);
    sx_config_val[6] = fn_fvco_iptat_calc(fvco_index,cfg->fvco_index_min,cfg->fvco_iptat_min,cfg->temper);

    if(gc080x_efuse_verify_info_get(dev_handle, EFUSE_VERIFY_TRX_FREQ_TYPE) < 0)
        sx_config_val[6] = 0x00;

    //gc080x_print("fvco_index %d set ivco_ptat = 0x%02x\n",fvco_index,sx_config_val[6]);
    gc080x_sx_band_reg_set (dev_handle , cfg->sx_sel, sx_config_val);

    // lo divide
    if (cfg->sx_sel == SX_TX)
    {
        gc080x_sx_tx_lo_div_reg_set(dev_handle ,lo_div);
    }
    else
    {
        gc080x_sx_rx_lo_div_reg_set(dev_handle ,lo_div);
    }

    sts->lo_div   = lo_div         ;
    sts->lo_freq  = cfg->target_flo;
    sts->vco_freq = fvco           ;
    sts->twin     = cfg->fxo_twin  ;
    sts->tsu      = cfg->fxo_tsu   ;
    sts->frac_mmd = frac_mmd       ;
    memcpy(sts->sx_config,sx_config_val,sizeof(uint8_t)*10);

    inn_sx_hw_fcal_t inn_hw_fcal;
    if(cfg->fcal_type == FCAL_HW || cfg->fcal_type == FCAL_HW_SW)
    {
        //gc080x_sx_ivco_fc_reg_en   (dev_handle, cfg->sx_sel , ENA_ON);

        /* TARGET CNT */
        fn_sx_fcal_tcnt_calc(cfg->target_flo, cfg->dev_freq , FCAL_DIV_4 , cfg->fxo_twin , lo_div , sts->fcal_tcnt);
        //gc080x_print("%llu %d %d %d",cfg->target_flo,cfg->dev_freq , cfg->fxo_twin,sts->fcal_tcnt[0]*256+sts->fcal_tcnt[1]);
        gc080x_sx_fcal_tcnt_set(dev_handle, cfg->sx_sel, sts->fcal_tcnt);

        inn_hw_fcal.sx_sel        = cfg->sx_sel     ;
        inn_hw_fcal.frac_mmd      = frac_mmd        ;
        inn_hw_fcal.fxo_twin      = cfg->fxo_twin   ;
        inn_hw_fcal.fxo_tsu       = cfg->fxo_tsu    ;

        ret = gc080x_sx_hw_fcal_act   (dev_handle, &inn_hw_fcal );
        CHECK_RETURN(ret," ");

        sts->scap_sel             = FROM_HW_FCAL;
        sts->flag_use_sw_cal      = 0;
        sts->scap                 = gc080x_sx_scap_get(dev_handle,cfg->sx_sel);
    }

    //if(cfg->lock_check==ENA_ON || cfg->fcal_type == FCAL_HW_SW)
    {
        gc080x_sx_lock_chk(dev_handle,cfg->sx_sel,&cfg->lock_det_cfg,&lock_rpt);
#if 0
        if(cfg->sx_sel==SX_RX)
        {
            gc080x_print("sxrx ");
        }
        else
        {
            gc080x_print("sxtx ");
        }
        //gc080x_print("fvco %"PRIu64" fvco_index %d ",cfg->sx_sel, fvco,fvco_index);
        if(lock_rpt.flg_lock==1)
        {
            gc080x_print("hw fcal is pass\n");
        }
        else
        {
            gc080x_print("hw fcal is failed\n");
        }
#endif
    }

    uint32_t try_cnt = 0;
    uint8_t  iptat_old = sx_config_val[6];
    while(lock_rpt.flg_lock==0)
    {
        if(try_cnt!=2)
        {
            ret = gc080x_sx_hw_fcal_act   (dev_handle, &inn_hw_fcal );
            CHECK_RETURN(ret," ");
            gc080x_sx_lock_chk(dev_handle,cfg->sx_sel,&cfg->lock_det_cfg,&lock_rpt);
            gc080x_print("    try 0x%02x , lock : %d\n",sx_config_val[6],lock_rpt.flg_lock);
            try_cnt ++;
        }
        else
        {
            sx_config_val[6] = sx_config_val[6] + 4;
            if(sx_config_val[6]>=0x30)
            {
                sx_config_val[6] = 0x30;
            }
            
            if(gc080x_efuse_verify_info_get(dev_handle, EFUSE_VERIFY_TRX_FREQ_TYPE) < 0)
                sx_config_val[6] = 0x00;
            gc080x_sx_band_reg_set (dev_handle , cfg->sx_sel, sx_config_val);
            ret = gc080x_sx_hw_fcal_act   (dev_handle, &inn_hw_fcal );
            CHECK_RETURN(ret," ");
            gc080x_sx_lock_chk(dev_handle,cfg->sx_sel,&cfg->lock_det_cfg,&lock_rpt);
            gc080x_print("    try 0x%02x , lock : %d\n",sx_config_val[6],lock_rpt.flg_lock);
            if(sx_config_val[6] ==0x30 && try_cnt==2 && lock_rpt.flg_lock==0)
            {
                //return GC080X_ERR_UNDEFINED;
                break;
            }
            else if(sx_config_val[6] == 0x00)
                break;        
            try_cnt = 0;
        }
    }

    sx_config_val[6] = iptat_old;
    if(gc080x_efuse_verify_info_get(dev_handle, EFUSE_VERIFY_TRX_FREQ_TYPE) < 0)
        sx_config_val[6] = 0x00;
    gc080x_sx_band_reg_set (dev_handle , cfg->sx_sel, sx_config_val);
    if(cfg->fcal_type == FCAL_SW || (lock_rpt.flg_lock==0 && cfg->fcal_type == FCAL_HW_SW))
    {
        fcal_sw_rpt_t fcal_sw_rpt;
        ret = sxtrx_fcal_sw_cal_v2(dev_handle, cfg->sx_sel, frac_mmd, &cfg->fcal_sw_cfg, &cfg->lock_det_cfg , &fcal_sw_rpt);
        CHECK_RETURN(ret," ");
        sts->scap_sel             = FROM_SPI;
        sts->flag_use_sw_cal      = 1;
        sts->scap                 = fcal_sw_rpt.scap;
        //gc080x_print("sw sts->scap = %d\n",sts->scap);
        gc080x_sx_lock_chk(dev_handle,cfg->sx_sel,&cfg->lock_det_cfg,&lock_rpt);
        if(lock_rpt.flg_lock==1)
        {
            //gc080x_print("sw fcal is pass\n");
        }
        else
        {
            gc080x_print("sw fcal is failed\n");
            FUNC_QUIT();
            return GC080X_ERR_SX_UNLOCK;
        }
    }
    //gc080x_print("sx_config set 0x%02x\n",sx_config_val[6]);
    sts->manual_ena = ENA_ON;
    sts->sx_config[6] = sx_config_val[6];
    SX_LOCK_PRINT_1();
    SX_LOCK_PRINT_2();
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_sx_lock_chk(gc080x_handle_t dev_handle,sx_sel_e sx_sel, lock_det_cfg_t *cfg , lock_det_rpt_t *rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int8_t  ret = 0;
    int32_t rslt;
    
    if(sx_sel==SX_RX)
    {
        gc080x_testmux_node_cfg (dev_handle, SXRX_DC_TEST_OUT            ,ENA_ON);
        gc080x_testmux_sub_sel  (dev_handle, SXRX__SX_VCO_VCTRL_TEST_OUT ,ENA_ON);
        gc080x_testmux_mt_cfg   (dev_handle, MT1P, AUXADC1_SIG_IP        ,ENA_ON);
        //gc080x_testmux_mt_cfg   (dev_handle, MT1N, AUXADC1_SIG_IN        ,ENA_ON);
        gc080x_testmux_gnd_cfg  (dev_handle, MT1N, ENA_ON);

        gc080x_auxadc_rst(dev_handle,AUXADC1);
        gc080x_auxadc_input_div2_ena  (dev_handle, AUXADC1, ENA_OFF);
        ret = gc080x_auxadc_dc_read   (dev_handle, AUXADC1 , 20, &rslt);
        CHECK_RETURN(ret," ");
        rslt = rslt / 20;

        gc080x_testmux_node_cfg (dev_handle, SXRX_DC_TEST_OUT            ,ENA_OFF);
        gc080x_testmux_sub_sel  (dev_handle, SXRX__SX_VCO_VCTRL_TEST_OUT ,ENA_OFF);
        gc080x_testmux_mt_cfg   (dev_handle, MT1P, AUXADC1_SIG_IP        ,ENA_OFF);
        gc080x_testmux_mt_cfg   (dev_handle, MT1N, AUXADC1_SIG_IN        ,ENA_OFF);
        gc080x_testmux_gnd_cfg  (dev_handle, MT1N, ENA_OFF);
    }
    else
    {
        gc080x_testmux_node_cfg (dev_handle, SXTX_DC_TEST_OUT            ,ENA_ON);
        gc080x_testmux_sub_sel  (dev_handle, SXTX__SX_VCO_VCTRL_TEST_OUT ,ENA_ON);
        gc080x_testmux_mt_cfg   (dev_handle, MT2P, AUXADC2_SIG_IP        ,ENA_ON);
        gc080x_testmux_gnd_cfg  (dev_handle, MT2N, ENA_ON);

        gc080x_auxadc_rst(dev_handle,AUXADC2);
        gc080x_auxadc_input_div2_ena(dev_handle, AUXADC2, ENA_OFF);
        ret = gc080x_auxadc_dc_read   (dev_handle, AUXADC2, 20, &rslt);
        CHECK_RETURN(ret," ");
        rslt = rslt / 20;

        gc080x_testmux_node_cfg (dev_handle, SXTX_DC_TEST_OUT            ,ENA_OFF);
        gc080x_testmux_sub_sel  (dev_handle, SXTX__SX_VCO_VCTRL_TEST_OUT ,ENA_OFF);
        gc080x_testmux_mt_cfg   (dev_handle, MT2P, AUXADC2_SIG_IP        ,ENA_OFF);
        gc080x_testmux_mt_cfg   (dev_handle, MT2N, AUXADC2_SIG_IN        ,ENA_OFF);
        gc080x_testmux_gnd_cfg  (dev_handle, MT2N, ENA_OFF);
    }
    rpt->voltage = (uint16_t)rslt;
    //gc080x_print("sx lock voltage %d\n",rpt->voltage);
    if(rpt->voltage>cfg->vol_high_limit ||rpt->voltage<cfg->vol_low_limit)
    {
        rpt->flg_lock = 0;
    }
    else
    {
        rpt->flg_lock = 1;
    }

    FUNC_QUIT();
    return ret;
}

#if 0 
typedef sx_fsm_lock_mode
{
    FAST_LOCK;
    
}

void gc080x_sx_fcal_manual_set(gc080x_handle_t dev_handle, trx_sel_e trx_sel , uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint16_t addr;
    
    addr = (trx_sel==RX_DIR)?0x634:0x64D;
    val  = gc080x_spi_get(dev_handle);
    gc080x_spi_set(dev_handle, val & 0xF7 |  ((enable&0x1)<<3));
    FUNC_QUIT();
}

void gc080x_sx_scap_sel (gc080x_handle_t dev_handle, trx_sel_e trx_sel , scap_source_e source_sel )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    addr = (trx_sel==RX_DIR)?0x00E : 0x019;
    val  = gc080x_spi_get(addr);
    val  = val&0x
    uint8_t sel_bit;
    if(source_sel==FROM_LUT)
    {
        sel_bit = 0x00;  // SXTX_FCAL_USE_HW = 0 ; SXTX_VCO_SCAP_USE_HW = 0;
        gc080x_sx_fcal_manual_set(dev_handle,trx_sel,0);
    }
    else if(source_sel== FROM_FCAL)
    {
        sel_bit = 0x11;  // SXTX_FCAL_USE_HW = 1 ; SXTX_VCO_SCAP_USE_HW = 1;
        gc080x_sx_fcal_manual_set(dev_handle,trx_sel,0);
    }
    else if(source_sel == FROM_SPI)
    {
        sel_bit = 0x01;  // SXTX_FCAL_USE_HW = 0 ; SXTX_VCO_SCAP_USE_HW = 1;
        gc080x_sx_fcal_manual_set(dev_handle,trx_sel,1);
    }    
    FUNC_QUIT();
}

//0x010 SXRX_FCAL_TCNT_0
//0x011 SXRX_FCAL_TCNT_1
uint8_t gc080x_sx_lock_fsm_cfg(gc080x_handle_t dev_handle, sx_fast_fsm_cfg * cfg )
{
    FUNC_ENTER();
    FUNC_PRINT();    
    if(cfg->fcal_type = FCAL_HW FCAL_SW )
    {
        gc080x_sx_scap_sel(dev_handle, cfg->sx_sel , FROM_FCAL);
    }
    else if(cfg->fcal_type == )
    {
        
    }
    gc080x_ensm_state_interval_set(STATE1,0);
    gc080x_ensm_state_interval_set(STATE2,0);
    gc080x_ensm_state_interval_set(STATE3,0);
    FUNC_QUIT();
}

uint8_t gc080x_sx_hwcal_

// INPUT 
//     1.SX_FSM_MODE : 

// OUTPUT
//     1、LUT 0x637/0x638 in state 
//

//           0x019           0xCE    0xDX    0x8E
// 7 SXTX_FCAL_USE_HW           1       1       1
// 6 SXTX_VCO_SCAP_USE_HW       1       1       0
// 5 SXTX_FCAL_CAL_JUMP           0       0       0
// 4 SXTX_FCAL_HW_EN           0       1       0
// 3 SXTX_XTAL_CLK_SEL[1]       1       X       1
// 2 SXTX_XTAL_CLK_SEL[0]       1       X       1
// 1 SXTX_SCAL_DLY_SEL[1]       1       X       1
// 0 SXTX_SCAL_DLY_SEL[0]       0       X       0

//           0x00E           0xCE
// 7 SXRX_FCAL_USE_HW           1
// 6 SXRX_VCO_SCAP_USE_HW      1
// 5 SXRX_FCAL_CAL_JUMP           0
// 4 SXRX_FCAL_HW_EN           0
// 3 SXRX_XTAL_CLK_SEL[1]      1
// 2 SXRX_XTAL_CLK_SEL[0]      1
// 1 SXRX_SCAL_DLY_SEL[1]      1
// 0 SXRX_SCAL_DLY_SEL[0]      0

// LO_CHANGE_OLD = NORMAL + LOCK

//typedef enum LO_CHANGE_MODE
//{
//     LO_CHANGE_OLD,
//     LO_CHANGE_NORMAL,
//     LO_CHANGE_FAST_LOCK,
//     LO_CHANGE_TRACKING,
//   LO_CHANGE_FAST_LOCK_ATTACH_TRX_LO,
//}LO_CHANGE_MODE_ENUM;

// 0xCF
uint8_t sx_ensm_state_bypass_1to7 [5] = {};
uint8_t sx_ensm_state_intval_1to4 [5] = {};
uint8_t sx_ensm_state_intval_5to8 [5] = {};

void gc080x_sx_rx_band_fsm(gc080x_handle_t dev_handle,sx_fsm_mode_e sx_fsm_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint64_t fvco, fref;

    if(sx_fsm_mode== LO_CHANGE_FAST_LOCK_ATTACH_TRX_LO || sx_fsm_mode==LO_CHANGE_FAST_LOCK )
    {
        gc080x_spi_set(dev_handle, 0x00E, 0x8e);
        regCF = gc080x_spi_get(dev_handle, 0x0CF);
        regCF = (regCF & 0x80) | 0x4d;
        gc080x_spi_set(dev_handle, 0x0CF, regCF);
        gc080x_spi_set(dev_handle, 0x0D1, 0x00);
        gc080x_spi_set(dev_handle, 0x0D2, 0x00);
        
        // 0x0C4

        // 0x0C5
        
    }
    else if(sx_fsm_mode == LO_CHANGE_TRACKING)
    {
        gc080x_spi_set(dev_handle, 0x00E, 0x8e);
        
        regCF = gc080x_spi_get(dev_handle, 0x0CF);
        regCF = (regCF & 0x80) | 0x47;
        gc080x_spi_set(dev_handle, 0x0CF, regCF);    
    }
    else  
    {
        //  LO_CHANGE_NORMAL / LO_CHANGE_OLD 
        gc080x_spi_set(dev_handle, 0x00E, 0xCE);
        regCF = gc080x_spi_get(dev_handle, 0x0CF);
        regCF = regCF & 0x80;
        gc080x_spi_set(dev_handle, 0x0CF, regCF);        
    }

    gc080x_spi_set(dev_handle, 0x0C7, index);    
    FUNC_QUIT();
}

#endif

void gc080x_sx_lock_ensm_cfg (gc080x_handle_t dev_handle, sx_lock_fsm_cfg_t * cfg , sts_sx_t * sts)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  lo_div               ;
    uint64_t fvco                 ;
    uint8_t  sx_config_index      ;

    /* Calc lo_div */
    lo_div = fn_calc_lo_div(cfg->fvco_min, cfg->target_flo);
    fvco   = cfg->target_flo << lo_div;
    sts->lo_freq = cfg->target_flo;
    sts->lo_div  = lo_div;

    sx_config_index   = fvco_index_calc_gc080x(fvco);

    gc080x_sx_config_index_set(dev_handle, cfg->sx_sel, sx_config_index);

    /* Set MMD */
    sts->frac_mmd = fn_sx_mmd_calc(cfg->ref_freq, fvco ,sts->mmd_set);
    gc080x_sx_mmd_set(dev_handle,cfg->sx_sel,sts->mmd_set);

    /* FCAL Setting*/
    if(cfg->sx_fsm_mode == NORMAL_LOCK)
    {
        fn_sx_fcal_tcnt_calc( cfg->target_flo, cfg->dev_freq , FCAL_DIV_4 , cfg->fxo_twin, lo_div,sts->fcal_tcnt);
        gc080x_sx_fcal_tcnt_set       (dev_handle, cfg->sx_sel  , sts->fcal_tcnt);
        gc080x_sx_scap_sel           ( dev_handle, cfg->sx_sel  , FROM_HW_FCAL);
        gc080x_sx_fcal_tsu_win_set   ( dev_handle, cfg->sx_sel  , cfg->fxo_tsu , cfg->fxo_twin);
    }
    else if(cfg->sx_fsm_mode == FAST_LOCK)
    {
        gc080x_sx_scap_sel           ( dev_handle, cfg->sx_sel  , FROM_SCAP_LUT);
        gc080x_sx_fcal_tsu_win_set   ( dev_handle, cfg->sx_sel  , cfg->fxo_tsu , cfg->fxo_twin);
        //gc080x_sx_scap_lut_index_set ( dev_handle, cfg->sx_sel  , cfg->sx_sel==SX_RX? 0 : 256 );
        gc080x_sx_scap_lut_index_set ( dev_handle, cfg->sx_sel  , cfg->sx_sel==SX_RX? 63 : 84 );
    }

    /* LUT Update */
    if(cfg->sx_sel == SX_RX)
    {
        gc080x_sx_rx_lo_div_lut_set(dev_handle,  BAND_TYPE_0, sts->lo_div);
    }
    else
    {
        gc080x_sx_tx_lo_div_lut_set(dev_handle,  BAND_TYPE_0, sts->lo_div);
    }

    if(cfg->sx_fsm_mode == FAST_LOCK)
    {
        gc080x_sx_scap_lut_set(dev_handle,cfg->sx_sel==SX_RX? 63 : 84  ,sts->scap);
    }

    sts->manual_ena = ENA_OFF;

    FUNC_QUIT();
}

const uint16_t sxtrx_ctrl_reg_22[2]     = {0x634,0x64D};
const uint16_t sxtrx_ctrl_reg_12[2]     = {0x62A,0x643};
const uint16_t sxtrx_ctrl_reg_1[2]      = {0x61F,0x638};
const uint16_t sxtrx_fcal_ctrl_reg_0[2] = {0x00E,0x019};
const uint16_t sx_ctrl_reg_6            = 0x61A;
const uint16_t syspll_reg_0             = 0x600;
const uint16_t syspll_reg_2             = 0x602;
const uint16_t ldo_reg_26               = 0x81A;
const uint16_t da_vco_ibias_ptat[2]     = {0x62C,0x645};
const uint16_t cm_reg_1                 = 0x901;
const uint16_t cm_reg_1_r               = 0x05D;

void _gc080x_sx_range_cal_common_save(gc080x_handle_t dev_handle ,sx_sel_e sx_sel ,sx_range_cal_save_reg_t *regs)
{
    FUNC_ENTER();
    FUNC_PRINT();
    regs->sxtrx_ctrl_reg_22_bak     = gc080x_spi_get(dev_handle, sxtrx_ctrl_reg_22    [sx_sel]);
    regs->sxtrx_ctrl_reg_12_bak     = gc080x_spi_get(dev_handle, sxtrx_ctrl_reg_12    [sx_sel]);
    regs->sxtrx_ctrl_reg_1_bak      = gc080x_spi_get(dev_handle, sxtrx_ctrl_reg_1     [sx_sel]);
    regs->sxtrx_fcal_ctrl_reg_0_bak = gc080x_spi_get(dev_handle, sxtrx_fcal_ctrl_reg_0[sx_sel]);
    regs->sx_ctrl_reg_6_bak         = gc080x_spi_get(dev_handle, sx_ctrl_reg_6                );
    regs->syspll_reg_0_bak          = gc080x_spi_get(dev_handle, syspll_reg_0                 );
    regs->syspll_reg_2_bak          = gc080x_spi_get(dev_handle, syspll_reg_2                 );
    regs->ldo_reg_26_bak            = gc080x_spi_get(dev_handle, ldo_reg_26                   );
    regs->cm_reg_1_bak              = gc080x_spi_get(dev_handle, cm_reg_1_r                   );//read 0x901 reg val form 0x05D
    regs->sxtrx_ctrl_reg_14_bak     = gc080x_spi_get(dev_handle, da_vco_ibias_ptat[sx_sel]    );
    FUNC_QUIT();
}

void _gc080x_sx_range_cal_common_set(gc080x_handle_t dev_handle , sx_sel_e sx_sel )
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_22[sx_sel]    , 0x04);
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_12[sx_sel]    , 0x29);
    gc080x_spi_set(dev_handle, sxtrx_fcal_ctrl_reg_0[sx_sel], 0x5E);
    gc080x_spi_set(dev_handle, sx_ctrl_reg_6                , 0x4F);
    gc080x_spi_set(dev_handle, syspll_reg_0                 , 0x03);
    gc080x_spi_set(dev_handle, syspll_reg_2                 , 0x02);
    gc080x_spi_set(dev_handle, cm_reg_1                     , 0xD0);
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_1[sx_sel]     , 0x1F);
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_1[sx_sel]     , 0x9F);
    FUNC_QUIT();
}

void _gc080x_sx_range_cal_common_recovery(gc080x_handle_t dev_handle , sx_sel_e sx_sel,sx_range_cal_save_reg_t *regs)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_22    [sx_sel], regs->sxtrx_ctrl_reg_22_bak    );
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_12    [sx_sel], regs->sxtrx_ctrl_reg_12_bak    );
    gc080x_spi_set(dev_handle, sxtrx_fcal_ctrl_reg_0[sx_sel], regs->sxtrx_fcal_ctrl_reg_0_bak);
    gc080x_spi_set(dev_handle, sxtrx_ctrl_reg_1     [sx_sel], regs->sxtrx_ctrl_reg_1_bak     );
    gc080x_spi_set(dev_handle, sx_ctrl_reg_6                , regs->sx_ctrl_reg_6_bak        );
    gc080x_spi_set(dev_handle, syspll_reg_0                 , regs->syspll_reg_0_bak         );
    gc080x_spi_set(dev_handle, syspll_reg_2                 , regs->syspll_reg_2_bak         );
    gc080x_spi_set(dev_handle, cm_reg_1                     , regs->cm_reg_1_bak             );
    gc080x_spi_set(dev_handle, ldo_reg_26                   , regs->ldo_reg_26_bak           );
    FUNC_QUIT();
}

const uint16_t addr_sx_scap_h[2] = {0x62E,0x647};
const uint16_t addr_sx_scap_l[2] = {0x62F,0x648};
void gc080x_sx_scap_reg_set (gc080x_handle_t dev_handle , sx_sel_e sx_sel,uint16_t scap)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle,addr_sx_scap_l[sx_sel],(uint8_t)((scap   )&0xFF));
    gc080x_spi_set(dev_handle,addr_sx_scap_h[sx_sel],(uint8_t)((scap>>8)&0xFF));
    FUNC_QUIT();
}
const uint16_t addr_sx_scap_vld[2] = {0x00F,0x01A};
void gc080x_sx_scap_reg_act (gc080x_handle_t dev_handle , sx_sel_e sx_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val;
    uint16_t addr;
    addr = addr_sx_scap_vld[sx_sel];
    val  = gc080x_spi_get(dev_handle,addr);
    if((val&0x1)==0x1)
    {
        gc080x_spi_set(dev_handle,addr,(val&0xFE));
    }
    gc080x_spi_set(dev_handle,addr,(val|0x1));
    gc080x_us_delay(100);
    gc080x_spi_set(dev_handle,addr,(val&0xFE));
    FUNC_QUIT();
}

void gc080x_sx_vco_ibias_patat_set(gc080x_handle_t dev_handle , sx_sel_e sx_sel,int8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle,da_vco_ibias_ptat[sx_sel],val);
    FUNC_QUIT();
}

const uint16_t rg_sx_fcal_cnt_h[2] = {0x013,0x01E};
const uint16_t rg_sx_fcal_cnt_l[2] = {0x014,0x01F};
uint16_t gc080x_sx_fcal_tcnt_get(gc080x_handle_t dev_handle , sx_sel_e sx_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t fcal_cnt;
    fcal_cnt = gc080x_spi_get(dev_handle,rg_sx_fcal_cnt_h[sx_sel]) << 8;
    fcal_cnt = gc080x_spi_get(dev_handle,rg_sx_fcal_cnt_l[sx_sel]) | fcal_cnt;
    FUNC_QUIT();
    return fcal_cnt;
}

int8_t _gc080x_sx_range_cal_max_vco_calc (gc080x_handle_t dev_handle ,sx_sel_e sx_sel, inn_sx_range_cal_t * inn, out_sx_range_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  set_val;
    uint16_t fcal_cnt;
    uint64_t vco_max;
    gc080x_sx_scap_reg_set(dev_handle , sx_sel, 0x0000);
    SX_RANGE_CAL_MAX_VCO_PRINT_0();

    // here is used to find minimal ibias_patat to make sure min scap(MAX FVCO) can boot up.
    for(set_val=0x09;set_val<=0x20;set_val++)
    {
        gc080x_sx_vco_ibias_patat_set(dev_handle,sx_sel,set_val);
        gc080x_us_delay(10000);
        gc080x_sx_scap_reg_act (dev_handle,sx_sel);
        fcal_cnt = gc080x_sx_fcal_tcnt_get(dev_handle,sx_sel);
        vco_max = (uint64_t)fcal_cnt  * (uint64_t)inn->dev_freq / 32ull;
        SX_RANGE_CAL_MAX_VCO_PRINT_1();
        if(vco_max>= 10000000000ull)
        {
            break;
        }
    }
    if(set_val>=0x20)
    {
        ERROR_HANDLE("sx vco range cal failed, find fvco max error");
        FUNC_QUIT();
        return GC080X_ERR_RANGE_OUT;
    }
    out->vco_max[sx_sel]         = vco_max;
    out->vco_ibias_patat[sx_sel] = set_val;
    FUNC_QUIT();
    return GC080X_OK;
}

int8_t _gc080x_sx_range_cal_min_vco_calc (gc080x_handle_t dev_handle ,sx_sel_e sx_sel, inn_sx_range_cal_t * inn, out_sx_range_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t ldo_out_sxlf_orig;
    uint8_t ldo_out_sxlf_curr;
    uint16_t set_val;
    uint16_t fcal_cnt;
    uint64_t vco_min;
    uint64_t vco_ldo_max;
    uint64_t vco_ldo_min;
    gc080x_sx_vco_ibias_patat_set(dev_handle,sx_sel,0x30);
    gc080x_ldo_out_get(dev_handle,LDO_SXLF,&ldo_out_sxlf_orig);
    ldo_out_sxlf_curr = ldo_out_sxlf_orig;
    SX_RANGE_CAL_MIN_VCO_PRINT_0();
    for(set_val=0x07FF;set_val>=0x0101;set_val = set_val -5)
    {
        if(ldo_out_sxlf_curr!=ldo_out_sxlf_orig)
        {
            gc080x_ldo_out_set(dev_handle, LDO_SXLF , ldo_out_sxlf_orig);
            ldo_out_sxlf_curr = ldo_out_sxlf_orig;
        }
        gc080x_us_delay(10000);
        gc080x_sx_scap_reg_set(dev_handle,sx_sel,set_val);
        gc080x_sx_scap_reg_act(dev_handle,sx_sel);
        fcal_cnt = gc080x_sx_fcal_tcnt_get(dev_handle,sx_sel);
        vco_min = (uint64_t)fcal_cnt  * (uint64_t)inn->dev_freq / 32ull;
        SX_RANGE_CAL_MIN_VCO_PRINT_1();
        if(vco_min>=5000000000ULL && vco_min <= 8000000000ULL)
        {
            ldo_out_sxlf_curr = 0xF;
            gc080x_ldo_out_set(dev_handle,LDO_SXLF,ldo_out_sxlf_curr);
            gc080x_sx_scap_reg_act(dev_handle,sx_sel);
            fcal_cnt = gc080x_sx_fcal_tcnt_get(dev_handle,sx_sel);
            vco_ldo_max = (uint64_t)fcal_cnt  * (uint64_t)inn->dev_freq / 32ull;

            ldo_out_sxlf_curr = 0x0;
            gc080x_ldo_out_set(dev_handle,LDO_SXLF,ldo_out_sxlf_curr);
            gc080x_sx_scap_reg_act(dev_handle,sx_sel);
            fcal_cnt = gc080x_sx_fcal_tcnt_get(dev_handle,sx_sel);
            vco_ldo_min = (uint64_t)fcal_cnt  * (uint64_t)inn->dev_freq / 32ull;
            SX_RANGE_CAL_MIN_VCO_PRINT_2();
            if(vco_ldo_max<(vco_ldo_min+10000000ULL))
            {
                break;
            }
        }
    }
    if(set_val<0x0101)
    {
        ERROR_HANDLE("sx vco range cal failed, find fvco min error");
        FUNC_QUIT();
        return GC080X_ERR_RANGE_OUT;
    }
    else
    {
        out->vco_min[sx_sel] = vco_min;
        FUNC_QUIT();
        return GC080X_OK;
    }

}

uint64_t _gc080x_sx_range_cal_opt_min_vco_cal(uint64_t vco_min,uint64_t vco_max)
{
    uint64_t FvcoResult;
    if ((vco_max - vco_min) > vco_min)
    {
        FvcoResult = (vco_max + vco_min) / 3;
    }
    else
    {
        FvcoResult = (vco_max - 200000000ULL) >> 1ull;
    }

    return FvcoResult;
}

int8_t gc080x_sx_range_cal_single(gc080x_handle_t dev_handle, sx_sel_e sx_sel , inn_sx_range_cal_t * inn,out_sx_range_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret = 0;
    sx_range_cal_save_reg_t save_reg;

    SX_RANGE_CAL_PRINT_0();
    DUMP_REG_FILE_SX_RANGE_CAL_PREPARE();

    {
        _gc080x_sx_range_cal_common_save    (dev_handle,sx_sel,&save_reg);
    }
    {
        _gc080x_sx_range_cal_common_set     (dev_handle,sx_sel);
    }

    {
        ret = _gc080x_sx_range_cal_max_vco_calc   (dev_handle,sx_sel,inn,out);
        CHECK_RETURN(ret," ");
    }

    {
        ret = _gc080x_sx_range_cal_min_vco_calc   (dev_handle,sx_sel,inn,out);
        CHECK_RETURN(ret," ");
    }

    {
        _gc080x_sx_range_cal_common_recovery (dev_handle,sx_sel,&save_reg);
    }

    {
        out->vco_opt[sx_sel] = _gc080x_sx_range_cal_opt_min_vco_cal(out->vco_min[sx_sel],out->vco_max[sx_sel]);
    }

    DUMP_REG_FILE_SX_RANGE_CAL_DONE();
    SX_RANGE_CAL_PRINT_1();
    DUMP_RPT_SX_RANGE_CAL();
    FUNC_QUIT();
    return ret;
}

void fn_sx_ivco_ptat_update_vco_max(out_sx_range_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint64_t max_fvco_sel ;
    uint8_t  fvco_index   ;
    uint8_t  fvco_iptat   ;

    max_fvco_sel  = (out->vco_max[SX_RX]>out->vco_max[SX_TX])?out->vco_max        [SX_RX]:out->vco_max        [SX_TX];
    fvco_iptat    = (out->vco_max[SX_RX]>out->vco_max[SX_TX])?out->vco_ibias_patat[SX_RX]:out->vco_ibias_patat[SX_TX];

    fvco_index        = fvco_index_calc_gc080x(max_fvco_sel);
    out->fvco_index_min = fvco_index;
    out->fvco_iptat_min = fvco_iptat;

    //gc080x_print("sx range cal : fvco_index_min %d \n",out->fvco_index_min);
    //gc080x_print("sx range cal : fvco_iptat_min %d \n",out->fvco_iptat_min);
    FUNC_QUIT();
}

int8_t gc080x_sx_range_cal(gc080x_handle_t dev_handle, inn_sx_range_cal_t * inn, out_sx_range_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret =0;

    // must do sxtx vco range cal first ,then sxrx.
    ret = gc080x_sx_range_cal_single(dev_handle, SX_TX, inn, out);
    if(ret<0)
    {
        FUNC_QUIT();
        return (GC080X_ERR_SX_RANGE_CAL | ret);
    }

    ret = gc080x_sx_range_cal_single(dev_handle, SX_RX, inn, out);
    if(ret<0)
    {
        FUNC_QUIT();
        return (GC080X_ERR_SX_RANGE_CAL | ret);
    }

    fn_sx_ivco_ptat_update_vco_max(out);
    FUNC_QUIT();
    return GC080X_OK;
}

typedef struct syspll_select_struct
{
    unsigned short addr;
    /*2.5GHz<=Fvco<3G*/
    unsigned char val1;
    /*2.2GHz<=Fvco<2.5G*/
    unsigned char val2;
    /*1.8GHz<=Fvco<2.2G*/
    unsigned char val3;
    /*1.25G<Fvco<1.8G*/
    unsigned char val4;
}syspll_select_t;

typedef struct syspll_range_struct
{
    unsigned long long f_max;
    unsigned long long f_min;
}syspll_range_t;

int8_t gc080x_syspll_sw_lock(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret = 0;
    lock_det_cfg_t lock_det_cfg;
    lock_det_cfg.vol_low_limit   = 350;
    lock_det_cfg.vol_high_limit  = 650;
    lock_det_rpt_t lock_det_rpt;
    lock_det_rpt.flg_lock=0;
    uint8_t max_scap = 0x00;
    uint8_t min_scap = 0x3F;
    uint8_t i,result_scap;
    uint8_t step = 5;

    for( i = 0; i < 0x3F; i += step )
    {
        gc080x_spi_set(dev_handle, 0x600, 0x02);
        gc080x_spi_set(dev_handle, 0x60A, i);
        gc080x_us_delay(1);
        gc080x_spi_set(dev_handle, 0x600, 0x0A);
        gc080x_us_delay(1);
        gc080x_syspll_lock_chk(dev_handle, &lock_det_cfg , &lock_det_rpt);
        gc080x_print("60A:%02x, voltage:%d.\n", gc080x_spi_get(dev_handle, 0x60A), lock_det_rpt.voltage);
        if(lock_det_rpt.flg_lock==1)
        {
            step = 2;
            if(min_scap > i)
                min_scap = i;

            if(max_scap < i)
                max_scap = i;
        }
    }
    result_scap = min_scap + (max_scap - min_scap)/2;
    lock_det_cfg.vol_low_limit   = 250;
    lock_det_cfg.vol_high_limit  = 750;

    gc080x_spi_set(dev_handle, 0x600, 0x02);
    gc080x_spi_set(dev_handle, 0x60A, result_scap);
    gc080x_us_delay(1);
    gc080x_spi_set(dev_handle, 0x600, 0x0A);
    gc080x_us_delay(1);

    ret = gc080x_syspll_lock_chk(dev_handle, &lock_det_cfg , &lock_det_rpt);
    gc080x_print("voltage:%d.\n", lock_det_rpt.voltage);
    CHECK_RETURN(ret," ");
    if(lock_det_rpt.flg_lock==0)
    {
        ERROR_HANDLE("syspll sw cal unlocked");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }
    else
    {
        printf("syspll sw cal lock.\n");
        FUNC_QUIT();
        return 0;
    }
}

int8_t gc080x_syspll_hw_lock(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint32_t cnt = 0;
    uint8_t  val;

    gc080x_spi_set(dev_handle, 0x600, 0x13);
    gc080x_us_delay(10);

    DUMP_REG_FILE_SYSPLL_LOCK_PREPARE();
    /* fcal off */
    cnt = 0;
    do
    {
        gc080x_us_delay(5);
        val = gc080x_spi_get(dev_handle,0x028);
        val = BITS_GET(val,BIT5,BIT5);
        if (val == 1)
        {
            gc080x_spi_set(dev_handle, 0x600, 0x03);
            break;
        }

        if (cnt++ > 200)
        {
            ERROR_HANDLE("syspll: error\n");
            FUNC_QUIT();
            return GC080X_ERR_UNDEFINED;
        }
    } while (1);

    DUMP_REG_FILE_SYSPLL_LOCK_DONE();

    gc080x_us_delay(1000);

    lock_det_cfg_t lock_det_cfg;
    lock_det_cfg.vol_low_limit   = 250;
    lock_det_cfg.vol_high_limit  = 750;
    lock_det_rpt_t lock_det_rpt;
    lock_det_rpt.flg_lock=0;
    uint32_t try_cnt = 0;
    while(lock_det_rpt.flg_lock==0 && try_cnt<5)
    {
        gc080x_syspll_lock_chk (dev_handle, &lock_det_cfg , &lock_det_rpt);
        gc080x_print("syspll votage is %d\n",lock_det_rpt.voltage);

        gc080x_spi_set(dev_handle, 0x600, 0x01);
        gc080x_us_delay(10);
        gc080x_spi_set(dev_handle, 0x600, 0x03);
        gc080x_us_delay(10);
        gc080x_spi_set(dev_handle, 0x600, 0x07);
        gc080x_us_delay(10);
        gc080x_spi_set(dev_handle, 0x600, 0x03);
        gc080x_us_delay(10);
        gc080x_spi_set(dev_handle, 0x600, 0x13);
        gc080x_us_delay(10);

        /* fcal off */
        cnt = 0;
        do
        {
            gc080x_us_delay(5);
            val = gc080x_spi_get(dev_handle,0x028);
            val = BITS_GET(val,BIT5,BIT5);
            if (val == 1)
            {
                gc080x_spi_set(dev_handle, 0x600, 0x03);
                break;
            }

            if (cnt++ > 200)
            {
                ERROR_HANDLE("syspll: error\n");
                FUNC_QUIT();
                return GC080X_ERR_UNDEFINED;
            }
        } while (1);
        try_cnt = try_cnt + 1;
    }

    if(lock_det_rpt.flg_lock==0)
    {
        ERROR_HANDLE("syspll unlocked");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_syspll_lock(gc080x_handle_t dev_handle, uint32_t dev_freq, uint64_t vco_freq)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    uint64_t mmd_div;
    uint64_t mmd_mod, bk;
    uint64_t u64tmp;
    uint32_t flag, i;

    //printf("xtal %d , vco_freq %" PRIu64 "\n",dev_freq,vco_freq);

    syspll_select_t select[] = {
        {0x606, 0x08, 0x08, 0x08, 0x08},
        {0x607, 0x88, 0x88, 0x88, 0x08},
        {0x608, 0x08, 0x08, 0x08, 0x08},
        {0x609, 0x08, 0x08, 0x08, 0x08},
        {0x60C, 0x10, 0x10, 0x10, 0x08},
    };
    syspll_range_t f_range[] =
    {
        {2500000000ULL, 3000000000ULL},
        {2200000000ULL, 2500000000ULL},
        {1800000000ULL, 2200000000ULL},
        {1250000000ULL, 1800000000ULL},
    };
    uint32_t select_len = sizeof(select)  / sizeof(select[0]);
    uint32_t range_len  = sizeof(f_range) / sizeof(f_range[0]);
    uint8_t  reg_6f1_val = 0;
    uint8_t  reg_605_val = 0;
    uint8_t  reg_605_read_val = 0;
    uint64_t syspll_list[][2] =
    {
        {3035000000ULL, 3600000000ULL},
        {2850000000ULL, 3035000000ULL},
        {2700000000ULL, 2850000000ULL},
        {2600000000ULL, 2700000000ULL},
        {2450000000ULL, 2600000000ULL},
        {2300000000ULL, 2450000000ULL},
        {2200000000ULL, 2300000000ULL},
        {2010000000ULL, 2200000000ULL},
        {1800000000ULL, 2010000000ULL},
        {1600000000ULL, 1800000000ULL},
    };
    uint8_t reg_val[][2] =
    {
        {0x0, 0x3},
        {0x1, 0x3},
        {0x2, 0x3},
        {0x1, 0x2},
        {0x2, 0x2},
        {0x1, 0x1},
        {0x2, 0x1},
        {0x3, 0x1},
        {0x2, 0x0},
        {0x3, 0x0},
    };
    uint32_t syspll_list_len = sizeof(syspll_list)/sizeof(syspll_list[0]);

    if ((vco_freq<1600000000ULL) || (vco_freq>3600000000ULL))
    {
        FUNC_QUIT();
        return (GC080X_ERR_SYSPLL_CAL|GC080X_ERR_PARA);
    }

    /* MMD INT */
    u64tmp = vco_freq;
    //LOG_INFO("syspll: fvco=%llu, xtal=%lu\r\n", u64tmp, dev_freq);
    mmd_mod = do_div(&u64tmp, dev_freq);
    bk = mmd_mod;
    mmd_div = u64tmp;
    //LOG_INFO("syspll: mmd_mod=%llu, mmd_div=%llu\r\n", mmd_mod, mmd_div);

    gc080x_spi_set(dev_handle, 0x610, (mmd_div >> 8) & 7);
    gc080x_spi_set(dev_handle, 0x611, mmd_div & 0xff);

    /* MMD FRAC */
    u64tmp = (mmd_mod << 23);
    //LOG_INFO("syspll: 1=%llu, 2=%lu\r\n", u64tmp, dev_freq);
    do_div(&u64tmp, dev_freq);
    //LOG_INFO("syspll: a1=%llu, a2=%lu\r\n", u64tmp, dev_freq);
    u64tmp = u64tmp + get_round_case(mmd_mod << 23, dev_freq);
    //LOG_INFO("syspll: v=%llu\r\n", u64tmp);

    gc080x_spi_set(dev_handle, 0x60D, (u64tmp >> 16) & 0xff);
    gc080x_spi_set(dev_handle, 0x60E, (u64tmp >> 8) & 0xff);
    gc080x_spi_set(dev_handle, 0x60F, u64tmp & 0xff);

    /* TARGET CNT */
    u64tmp = (vco_freq << 1);
    mmd_mod = do_div(&u64tmp, dev_freq);
    mmd_div = u64tmp;

    gc080x_spi_set(dev_handle, 0x026, (mmd_div >> 8) & 0xff);
    gc080x_spi_set(dev_handle, 0x027, mmd_div & 0xff);

    /* CNT WIN */
    gc080x_spi_set(dev_handle, 0x024, 0x01);

    for (i = 0; i < syspll_list_len; i++)
    {
        if ((vco_freq < syspll_list[i][1]) && (vco_freq >= syspll_list[i][0]))
        {
            reg_6f1_val = reg_val[i][0];
            reg_605_val = reg_val[i][1];
            break;
        }
    }

    /* band related setting */
    gc080x_spi_set(dev_handle, 0x6F1, (reg_6f1_val << 4) | 0x0b);
    reg_605_read_val = gc080x_spi_get(dev_handle, 0x605);
    reg_605_read_val = reg_605_read_val & (~0x60);
    gc080x_spi_set(dev_handle, 0x605, (reg_605_val << 5) | reg_605_read_val);

    for (i=0; i<range_len; i++)
    {
        flag = 0;
        if ((vco_freq <f_range[i].f_max) && (vco_freq >= f_range[i].f_min))
        {
            flag = i;
            break;
        }
    }
        if(flag==range_len)
        {
            ERROR_HANDLE("syspll out of range");
            FUNC_QUIT();
            return (GC080X_ERR_SYSPLL_CAL|GC080X_ERR_RANGE_OUT);
        }
    for (i=0; i<select_len; i++)
    {
        if (flag==0)
        {
            gc080x_spi_set(dev_handle, select[i].addr, select[i].val1);
        }
        else if (flag==1)
        {
            gc080x_spi_set(dev_handle, select[i].addr, select[i].val2);
        }
        else if (flag==2)
        {
            gc080x_spi_set(dev_handle, select[i].addr, select[i].val3);
        }
        else if (flag==3)
        {
            gc080x_spi_set(dev_handle, select[i].addr, select[i].val4);
        }
        else
        {
            gc080x_spi_set(dev_handle, select[i].addr, select[i].val1);
        }
    }

    /* open fcal */
    gc080x_spi_set(dev_handle, 0x600, 0x01);
    gc080x_us_delay(1000);

    if (bk == 0)
    {
        gc080x_spi_set(dev_handle, 0x613, 0x01);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x613, 0x1e);
        gc080x_spi_set(dev_handle, 0x612, 0x94);
    }

    gc080x_spi_set(dev_handle, 0x602, 0x00);

    if (bk == 0)
    {
        gc080x_spi_set(dev_handle, 0x601, 0x8F);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x601, 0x9F);
    }

    gc080x_spi_set(dev_handle, 0x60b, 0x03);
    gc080x_spi_set(dev_handle, 0x600, 0x01);
    gc080x_us_delay(10);
    gc080x_spi_set(dev_handle, 0x600, 0x03);
    gc080x_us_delay(10);
    gc080x_spi_set(dev_handle, 0x600, 0x07);
    gc080x_us_delay(10);
    gc080x_spi_set(dev_handle, 0x600, 0x03);
    gc080x_us_delay(10);

    if(dev_freq <= XTAL_MAX_FREQ_100M_HZ) // Hw fcal Xtal Max freq:100M
        ret = gc080x_syspll_hw_lock(dev_handle);
    else
        ret = gc080x_syspll_sw_lock(dev_handle);

    FUNC_QUIT();
    return ret;
}

int8_t  gc080x_syspll_lock_chk(gc080x_handle_t dev_handle,lock_det_cfg_t *cfg , lock_det_rpt_t *rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt;
    int8_t  ret;
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_TEST           , ENA_ON);
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_CP_TEST        , ENA_ON);
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_VCO_TEST       , ENA_ON);
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_TSIG1          , ENA_ON);
    gc080x_testmux_sub_sel   (dev_handle, SYSPLL__VC_TEST       , ENA_ON);
    gc080x_testmux_mt_cfg    (dev_handle, MT1P, AUXADC1_SIG_IP  , ENA_ON);
    gc080x_testmux_mt_cfg    (dev_handle, MT1N, AUXADC1_SIG_IN  , ENA_ON);
    gc080x_testmux_gnd_cfg   (dev_handle, MT1N, ENA_ON);

    gc080x_auxadc_input_div2_ena(dev_handle, AUXADC2, ENA_OFF);
    gc080x_auxadc_rst(dev_handle,AUXADC1);
    ret = gc080x_auxadc_dc_read(dev_handle, AUXADC1, 20, &rslt);
    CHECK_RETURN(ret," ");
    rslt = rslt / 20;

    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_TEST           , ENA_OFF);
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_CP_TEST        , ENA_OFF);
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_VCO_TEST       , ENA_OFF);
    gc080x_testmux_node_cfg  (dev_handle, SYSPLL_TSIG1          , ENA_OFF);
    gc080x_testmux_sub_sel   (dev_handle, SYSPLL__VC_TEST       , ENA_OFF);
    gc080x_testmux_mt_cfg    (dev_handle, MT1P, AUXADC1_SIG_IP  , ENA_OFF);
    gc080x_testmux_mt_cfg    (dev_handle, MT1N, AUXADC1_SIG_IN  , ENA_OFF);
    gc080x_testmux_gnd_cfg   (dev_handle, MT1N, ENA_OFF);

    rpt->voltage = rslt;
    if(rpt->voltage>cfg->vol_high_limit ||rpt->voltage<cfg->vol_low_limit)
    {
        rpt->flg_lock = 0;
    }
    else
    {
        rpt->flg_lock = 1;
    }
    if(rpt->flg_lock==0)
    {
        FUNC_QUIT();
        return GC080X_ERR_RANGE_OUT;
    }
    else
    {
        FUNC_QUIT();
        return GC080X_OK;
    }

}

//typedef enum TEST_MUX_STATUS_E{
//    TMUX_IDLE     = 0,
//    TMUX_RX_PDT   ,
//    TMUX_TEMPER   ,
//    TMUX_SX_LOCK
//}tmux_status_e;
tmux_status_e gc080x_testmux_status_get(gc080x_handle_t dev_handle , auxadc_sel_e aux_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    tmux_status_e  status;
    uint8_t val;
    if(aux_sel == AUXADC1)
    {
        val = gc080x_spi_get(dev_handle,0x668);
    }
    else
    {
        val = gc080x_spi_get(dev_handle,0x686);
    }

    if((val>>7))
    {
        status = TMUX_RX_PDT;
        FUNC_QUIT();
        return status;
    }

    if(aux_sel == AUXADC1)
    {
        val = gc080x_spi_get(dev_handle,0x841);
        if(val>>4)
        {
            status = TMUX_TEMPER;
            FUNC_QUIT();
            return status;
        }
    }

    val = gc080x_spi_get(dev_handle,0x82A);
    if(aux_sel == AUXADC1)
    {
        if(val>>5 || val>>6)
        {
            status = TMUX_SX_LOCK;
            FUNC_QUIT();
            return status;
        }
    }

    status = TMUX_IDLE;

    FUNC_QUIT();
    return status;
}

/* chip internal temperature */
int8_t gc080x_testmux_temp_get(gc080x_handle_t dev_handle , chip_ver_e chip_ver , uint8_t opt_coe)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt    ;
    int32_t temp    ;
    int32_t temp25_to_mv;

    if(chip_ver==CHIP_VERSION_F1|| chip_ver==CHIP_VERSION_F2)
    {
        gc080x_testmux_node_cfg       (dev_handle,CM_DC_TP,ENA_ON);
        gc080x_testmux_sub_sel        (dev_handle,VFB_DC  ,ENA_ON);
        gc080x_testmux_gnd_cfg        (dev_handle,MT1N    ,ENA_ON);

        // do not need connect MT1P to AUXADC1
        gc080x_auxadc_rst             (dev_handle,AUXADC1);
        gc080x_auxadc_input_div2_ena  (dev_handle,AUXADC1 , ENA_OFF);

        //gc080x_chip_reg_to_file_dump(dev_handle,"sx_lock_check_sxrx.txt");

        gc080x_auxadc_dc_read   (dev_handle,AUXADC1 , 20, &rslt);
        rslt = rslt / 20;

        if(opt_coe==0)
        {
            temp25_to_mv = 585;
        }
        else
        {
            temp25_to_mv = ((int32_t)opt_coe) + 500;  // coef in efuse has been extract of 500
        }
        //temp = (int32_t)(25.0 + (rslt - temp25_to_mv ) / 1.9938);
        temp = 25 + ((rslt - temp25_to_mv) * 16435) / 32768;

        gc080x_testmux_node_cfg       (dev_handle,CM_DC_TP,ENA_OFF);
        gc080x_testmux_sub_sel        (dev_handle,VFB_DC  ,ENA_OFF);
        gc080x_testmux_gnd_cfg        (dev_handle,MT1N    ,ENA_OFF);

        if(temp>127)
        {
            temp = 127;
        }
        else if(temp<-60)
        {
            temp = -60;
        }
    }
    else
    {
        temp = -128;
    }

    FUNC_QUIT();
    return temp;
}

#if 0
/* chip internal temperature */
int32_t chip_temp_read(gc080x_handle_t dev_handle, uint8_t number)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int32_t rslt = GC080X_OK;

    gc080x_testmux_clr(dev_handle);
    gc080x_testmux_node_cfg(dev_handle, CM_DC_TP, 1);
    if (number != CHIP_VERSION_F1 && number != CHIP_VERSION_F2) {
        gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 1);
        gc080x_testmux_mt_cfg(dev_handle, MT1N, AUXADC1_SIG_IN, 1);
        gc080x_testmux_gnd_cfg(dev_handle, MT1N, 1);
    }
    gc080x_ldo_adc_ena(dev_handle,TRX_CHN1,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, 0);
    gc080x_auxadc_input_div2_ena(dev_handle, AUXADC1, ENA_OFF);
    //rslt = gc080x_auxadc_read(dev_handle, 0);
    gc080x_auxadc_read(dev_handle, 0, 20, &rslt);

    gc080x_testmux_node_cfg(dev_handle, CM_DC_TP, 0);
    if (number != CHIP_VERSION_F1 && number != CHIP_VERSION_F2) {
        gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 0);
        gc080x_testmux_mt_cfg(dev_handle, MT1N, AUXADC1_SIG_IN, 0);
        gc080x_testmux_gnd_cfg(dev_handle, MT1N, 0);
    }
    FUNC_QUIT();
    return rslt;
}

/* syspll DC sub */
int32_t syspll_dc_read(gc080x_handle_t dev_handle,
             sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int32_t rslt = GC080X_OK;

    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_TEST, 1);
    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_CP_TEST, 1);
    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_VCO_TEST, 1);
    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_TSIG1, 1);
    gc080x_testmux_sub_sel    (dev_handle, test);
    gc080x_testmux_mt_cfg     (dev_handle, MT1P, AUXADC1_SIG_IP, 1);
    gc080x_testmux_mt_cfg     (dev_handle, MT1N, AUXADC1_SIG_IN, 1);
    gc080x_testmux_gnd_cfg    (dev_handle, MT1N, 1);

    gc080x_ldo_adc_ena(dev_handle,TRX_CHN1,ENA_ON);
    //gc080x_ldo_on             (dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on             (dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init        (dev_handle);
    gc080x_auxadc_rst         (dev_handle, 0);
    gc080x_auxadc_input_div2_ena    (dev_handle, AUXADC1, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, 0);
    gc080x_auxadc_read       (dev_handle, 0, 20, &rslt);

    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_TEST, 0);
    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_CP_TEST, 0);
    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_VCO_TEST, 0);
    gc080x_testmux_node_cfg   (dev_handle, SYSPLL_TSIG1, 0);
    gc080x_testmux_mt_cfg     (dev_handle, MT1P, AUXADC1_SIG_IP, 0);
    gc080x_testmux_mt_cfg     (dev_handle, MT1N, AUXADC1_SIG_IN, 0);
    gc080x_testmux_gnd_cfg    (dev_handle, MT1N, 0);
    FUNC_QUIT();
    return rslt;
}

/* SX_MBIAS_DC sub */
int32_t sx_mbias_dc_read(gc080x_handle_t dev_handle,
                  sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;

    gc080x_testmux_node_cfg   (dev_handle, SX_VCO_DC_TEST_OUT, 1);
    gc080x_testmux_sub_sel    (dev_handle, test);
    gc080x_testmux_mt_cfg     (dev_handle, MT2P, AUXADC2_SIG_IP, 1);

    gc080x_ldo_adc_ena(dev_handle,TRX_CHN1,ENA_ON);
    //gc080x_ldo_on             (dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on             (dev_handle, RX2_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init        (dev_handle);
    gc080x_auxadc_rst         (dev_handle, 1);
    gc080x_auxadc_input_div2_ena    (dev_handle, AUXADC2, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, 1);
    gc080x_auxadc_read       (dev_handle, 1, 20, &rslt);

    gc080x_testmux_node_cfg   (dev_handle, SX_VCO_DC_TEST_OUT, 0);
    gc080x_testmux_mt_cfg     (dev_handle, MT2P, AUXADC2_SIG_IP, 0);
    FUNC_QUIT();
    return rslt;
}

/* SXRX_DC sub */
int32_t sxrx_dc_read(gc080x_handle_t dev_handle,
                 sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;

    gc080x_testmux_node_cfg   (dev_handle, SXRX_DC_TEST_OUT, 1);
    gc080x_testmux_sub_sel    (dev_handle, test);
    gc080x_testmux_mt_cfg     (dev_handle, MT1P, AUXADC1_SIG_IP, 1);
    gc080x_testmux_mt_cfg     (dev_handle, MT1N, AUXADC1_SIG_IN, 1);
    gc080x_testmux_gnd_cfg    (dev_handle, MT1N, 1);

    gc080x_ldo_adc_ena        (dev_handle,TRX_CHN1,ENA_ON);
    //gc080x_ldo_on             (dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on             (dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init        (dev_handle);
    gc080x_auxadc_rst         (dev_handle, 0);
    gc080x_auxadc_input_div2_ena    (dev_handle, AUXADC1, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, 0);
    gc080x_auxadc_read       (dev_handle, 0, 20, &rslt);

    gc080x_testmux_node_cfg   (dev_handle, SXRX_DC_TEST_OUT, 0);
    gc080x_testmux_mt_cfg     (dev_handle, MT1P, AUXADC1_SIG_IP, 0);
    gc080x_testmux_mt_cfg     (dev_handle, MT1N, AUXADC1_SIG_IN, 0);
    gc080x_testmux_gnd_cfg    (dev_handle, MT1N, 0);

    FUNC_QUIT();
    return rslt;
}

/* SXTX_DC sub */
int32_t sxtx_dc_read(gc080x_handle_t dev_handle,
                sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;

    gc080x_testmux_node_cfg(dev_handle, SXTX_DC_TEST_OUT, 1);
    gc080x_testmux_sub_sel(dev_handle, test);
    gc080x_testmux_mt_cfg(dev_handle, MT2P, AUXADC2_SIG_IP, 1);
    gc080x_testmux_mt_cfg(dev_handle, MT2N, AUXADC2_SIG_IN, 1);
    gc080x_testmux_gnd_cfg(dev_handle, MT2N, 1);

    gc080x_ldo_adc_ena(dev_handle,TRX_CHN2,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on(dev_handle, RX2_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, 1);
    gc080x_auxadc_input_div2_ena(dev_handle, AUXADC2, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, 1);
    gc080x_auxadc_read(dev_handle, 1, 20, &rslt);

    gc080x_testmux_node_cfg(dev_handle, SXTX_DC_TEST_OUT, 0);
    gc080x_testmux_mt_cfg(dev_handle, MT2P, AUXADC2_SIG_IP, 0);
    gc080x_testmux_mt_cfg(dev_handle, MT2N, AUXADC2_SIG_IN, 0);
    gc080x_testmux_gnd_cfg(dev_handle, MT2N, 0);

    FUNC_QUIT();
    return rslt;
}

int32_t xo_dc_read(gc080x_handle_t dev_handle, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;

    gc080x_testmux_node_cfg(dev_handle, SX_XO_DC_TEST_OUT, 1);
    gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 1);

    gc080x_ldo_adc_ena(dev_handle,TRX_CHN1,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, 0);
    gc080x_auxadc_input_div2_ena(dev_handle, AUXADC1, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, 0);
    gc080x_auxadc_read(dev_handle, 0, 20, &rslt);

    gc080x_testmux_node_cfg(dev_handle, SX_XO_DC_TEST_OUT, 0);
    gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 0);

    FUNC_QUIT();
    return rslt;
}

/* LDO DC sub */
int32_t ldo_erramp_dc_read(gc080x_handle_t dev_handle,
                          internal_tested_node_e node,
                        sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;

    gc080x_testmux_node_cfg(dev_handle, node, 1);
    gc080x_testmux_sub_sel(dev_handle, test);
    gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 1);

    gc080x_ldo_adc_ena(dev_handle,TRX_CHN1,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, 0);
    gc080x_auxadc_input_div2_ena(dev_handle, AUXADC1, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, 0);
    gc080x_auxadc_read(dev_handle, 0, 20, &rslt);

    gc080x_testmux_node_cfg(dev_handle, node, 0);
    gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 0);

    FUNC_QUIT();
    return rslt;
}

/* RXFE DC sub */
int32_t rxfe_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                        sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;

    if (chn == TRX_CHN1)
    {
        gc080x_testmux_node_cfg(dev_handle, RX1_DC_T1P, 1);
        gc080x_testmux_node_cfg(dev_handle, RX1FE_DC_TEST, 1);
        gc080x_testmux_sub_sel(dev_handle, test);
        gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 1);

        gc080x_ldo_adc_ena(dev_handle,TRX_CHN1,ENA_ON);
        //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
        //gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

        gc080x_auxadc_init(dev_handle);
        gc080x_auxadc_rst(dev_handle, 0);
        gc080x_auxadc_input_div2_ena(dev_handle, AUXADC1, div2_en);
        //rslt = gc080x_auxadc_read(dev_handle, 0);
        gc080x_auxadc_read(dev_handle, 0, 20, &rslt);

        gc080x_testmux_node_cfg(dev_handle, RX1_DC_T1P, 0);
        gc080x_testmux_node_cfg(dev_handle, RX1FE_DC_TEST, 0);
        gc080x_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 0);
    }
    else if (chn == TRX_CHN2)
    {
        gc080x_testmux_node_cfg(dev_handle, RX2_DC_T2P, 1);
        gc080x_testmux_node_cfg(dev_handle, RX2FE_DC_TEST, 1);
        gc080x_testmux_sub_sel(dev_handle, test);
        gc080x_testmux_mt_cfg(dev_handle, MT2P, AUXADC2_SIG_IP, 1);

        gc080x_ldo_adc_ena(dev_handle,TRX_CHN2,ENA_ON);
        //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
        //gc080x_ldo_on(dev_handle, RX2_ADC_LDO_PASS_MOS, 1);

        gc080x_auxadc_init(dev_handle);
        gc080x_auxadc_rst(dev_handle, 1);
        gc080x_auxadc_input_div2_ena(dev_handle, AUXADC2, div2_en);
        //rslt = gc080x_auxadc_read(dev_handle, 1);
        gc080x_auxadc_read(dev_handle, 1, 20, &rslt);

        gc080x_testmux_node_cfg(dev_handle, RX2_DC_T2P, 0);
        gc080x_testmux_node_cfg(dev_handle, RX2FE_DC_TEST, 0);
        gc080x_testmux_mt_cfg(dev_handle, MT2P, AUXADC2_SIG_IP, 0);
    }
    else
    {
        rslt = GC080X_ERR_PARA;
    }

    FUNC_QUIT();
    return rslt;
}

int32_t rxbbf_ac_read(gc080x_handle_t dev_handle,
                      trx_chn_e chn, rxbbf_ac_test_e ac,
                        connected_wire_e test, uint8_t div2_en)
{
    int32_t rslt = GC080X_OK;
    uint8_t index, map;
    internal_tested_node_e node[2][8] = {
        {RX1_TIA_IN_T1N, RX1_TIA_IP_T1P,
             RX1_TIA_QN_T1N, RX1_TIA_QP_T1P,
             RX1_IF_IN_T1N, RX1_IF_IP_T1P,
             RX1_IF_QN_T1N, RX1_IF_QP_T1P},
        {RX2_TIA_IN_T2N, RX2_TIA_IP_T2P,
             RX2_TIA_QN_T2N, RX2_TIA_QP_T2P,
             RX2_IF_IN_T2N, RX2_IF_IP_T2P,
             RX2_IF_QN_T2N, RX2_IF_QP_T2P}
    };
    connected_wire_e wire[2][2] = {
        {PAD_T1N, PAD_T1P},
        {PAD_T2N, PAD_T2P}
    };
    connected_wire_e auxadc[2][2] = {
        {AUXADC1_SIG_IN, AUXADC1_SIG_IP},
        {AUXADC2_SIG_IN, AUXADC2_SIG_IP}
    };

    //index = (chn == TRX_CHN1) ? 0 : 1;
    if (test == MT1P || test == MT2P)
        map = 1;
    else if (test == MT1N || test == MT2N)
        map = 0;
    else
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    index = (chn == TRX_CHN1) ? 0 : 1;

    switch (ac) {
    case BBFI_TIA:
        gc080x_testmux_node_cfg(dev_handle, node[index][0], 1);
        gc080x_testmux_node_cfg(dev_handle, node[index][1], 1);
        break;
    case BBFQ_TIA:
        gc080x_testmux_node_cfg(dev_handle, node[index][2], 1);
        gc080x_testmux_node_cfg(dev_handle, node[index][3], 1);
        break;
    case BBFI_IF:
        gc080x_testmux_node_cfg(dev_handle, node[index][4], 1);
        gc080x_testmux_node_cfg(dev_handle, node[index][5], 1);
        break;
    case BBFQ_IF:
        gc080x_testmux_node_cfg(dev_handle, node[index][6], 1);
        gc080x_testmux_node_cfg(dev_handle, node[index][7], 1);
        break;
    default:
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }

    gc080x_testmux_mt_cfg(dev_handle, test, wire[index][map], 1);
    gc080x_testmux_mt_cfg(dev_handle, test, auxadc[index][map], 1);

    gc080x_ldo_adc_ena(dev_handle,chn,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //if (index)
    //    gc080x_ldo_on(dev_handle, RX2_ADC_LDO_PASS_MOS, 1);
    //else
    //    gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, index);
    gc080x_auxadc_input_div2_ena(dev_handle, (auxadc_sel_e)index, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, index);
    gc080x_auxadc_read(dev_handle, index, 20, &rslt);

    switch (ac) {
    case BBFI_TIA:
        gc080x_testmux_node_cfg(dev_handle, node[index][0], 0);
        gc080x_testmux_node_cfg(dev_handle, node[index][1], 0);
        break;
    case BBFQ_TIA:
        gc080x_testmux_node_cfg(dev_handle, node[index][2], 0);
        gc080x_testmux_node_cfg(dev_handle, node[index][3], 0);
        break;
    case BBFI_IF:
        gc080x_testmux_node_cfg(dev_handle, node[index][4], 0);
        gc080x_testmux_node_cfg(dev_handle, node[index][5], 0);
        break;
    case BBFQ_IF:
        gc080x_testmux_node_cfg(dev_handle, node[index][6], 0);
        gc080x_testmux_node_cfg(dev_handle, node[index][7], 0);
        break;
    default:
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }

    gc080x_testmux_mt_cfg(dev_handle, test, wire[index][map], 0);
    gc080x_testmux_mt_cfg(dev_handle, test, auxadc[index][map], 0);

    FUNC_QUIT();
    return rslt;
}

int32_t tx_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                     sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;
    uint8_t index;
    connected_wire_e wire[2] = {PAD_T1P, PAD_T2P};
    connected_wire_e auxadc[2] = {AUXADC1_SIG_IP, AUXADC2_SIG_IP};
    connected_wire_e mt[2] = {MT1P, MT2P};
    internal_tested_node_e node;

    index = (chn == TRX_CHN1) ? 0 : 1;
    gc080x_testmux_mt_cfg(dev_handle, mt[index], wire[index], 1);
    gc080x_testmux_mt_cfg(dev_handle, mt[index], auxadc[index], 1);

    switch (test) {
    case TX1ABB__AVSS:
    case TX1ABB__AVDD12:
    case TX1ABB__VOCM:
    case TX1ABB__VICM:
    case TX1ABB__VBN:
    case TX1ABB__VBNCAS:
    case TX1ABB__VBPCAS:
    case TX1ABB__VBP:
    case TX2ABB__AVSS:
    case TX2ABB__AVDD12:
    case TX2ABB__VOCM:
    case TX2ABB__VICM:
    case TX2ABB__VBN:
    case TX2ABB__VBNCAS:
    case TX2ABB__VBPCAS:
    case TX2ABB__VBP:
        node = (chn == TRX_CHN1) ? TX1ABB_OP_DC_TEST : TX2ABB_OP_DC_TEST;
        break;
    case TX1ABB__BB0:
    case TX1ABB__BB4:
    case TX2ABB__BB0:
    case TX2ABB__BB4:
        node = (chn == TRX_CHN1) ? TX1ABB_PGEN_DC_TEST : TX2ABB_PGEN_DC_TEST;
        break;
    case TX1IQM__FRAC_DCVC:
    case TX1IQM__FRAC_DCP:
    case TX1IQM__FRAC_DCM:
    case TX1IQM__DLL_VCTRL:
    case TX1IQM__DLL_CP_VBP:
    case TX1IQM__DLL_CP_VBN:
    case TX1IQM__VBLO:
    case TX1IQM__AVDD12:
    case TX2IQM__FRAC_DCVC:
    case TX2IQM__FRAC_DCP:
    case TX2IQM__FRAC_DCM:
    case TX2IQM__DLL_VCTRL:
    case TX2IQM__DLL_CP_VBP:
    case TX2IQM__DLL_CP_VBN:
    case TX2IQM__VBLO:
    case TX2IQM__AVDD12:
        node = (chn == TRX_CHN1) ? TX1IQM_DC_TEST : TX2IQM_DC_TEST;
        break;
    case TX1PA__VBNMOS_DA:
    case TX1PA__VBPMOS_DA:
    case TX1PA__VCM_DA:
    case TX1PA__VBNMOS_PA:
    case TX1PA__VBPMOS_PA:
    case TX1PA__VCM_PA:
    case TX1PA__AVDD12_1:
    case TX1PA__AVDD12_2:
    case TX2PA__VBNMOS_DA:
    case TX2PA__VBPMOS_DA:
    case TX2PA__VCM_DA:
    case TX2PA__VBNMOS_PA:
    case TX2PA__VBPMOS_PA:
    case TX2PA__VCM_PA:
    case TX2PA__AVDD12_1:
    case TX2PA__AVDD12_2:
        node = (chn == TRX_CHN1) ? TX1PA_DC_TEST : TX2PA_DC_TEST;
        break;
    default:
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }

    gc080x_testmux_node_cfg(dev_handle, node, 1);
    node = (chn == TRX_CHN1) ? TX1_TEST_DC : TX2_TEST_DC;
    gc080x_testmux_node_cfg(dev_handle, node, 1);
    gc080x_testmux_sub_sel(dev_handle, test);

    gc080x_ldo_adc_ena(dev_handle,chn,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //if (index)
    //    gc080x_ldo_on(dev_handle, RX2_ADC_LDO_PASS_MOS, 1);
    //else
    //    gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, index);
    gc080x_auxadc_input_div2_ena(dev_handle, (auxadc_sel_e)index, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, index);
    gc080x_auxadc_read(dev_handle, index, 20, &rslt);

    gc080x_testmux_clr(dev_handle);

    FUNC_QUIT();
    return rslt;
}

/* RXADC */
int32_t rxadc_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                           sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;
    uint8_t index;
    connected_wire_e mt[2] = {MT1P, MT2P};
    internal_tested_node_e node1, node2;
    connected_wire_e auxadc[2] = {AUXADC1_SIG_IP, AUXADC2_SIG_IP};

    node1 = (chn == TRX_CHN1) ? RX1_DC_T1P : RX2_DC_T2P;
    node2 = (chn == TRX_CHN1) ? RX1SX_LO_DC_TEST : RX2SX_LO_DC_TEST;
    index = (chn == TRX_CHN1) ? 0 : 1;

    gc080x_testmux_node_cfg(dev_handle, node1, 1);
    gc080x_testmux_node_cfg(dev_handle, node2, 1);

    switch (test) {
    case RXADC__SUB1ADC_I_REF:
    case RXADC__SUB2ADC_I_REF:
    case RXADC__REFADC_I_REF:
    case RXADC__VB1V_GEN_I:
        gc080x_testmux_sub_sel(dev_handle, RXADC__I);
        break;
    case RXADC__SUB1ADC_Q_REF:
    case RXADC__SUB2ADC_Q_REF:
    case RXADC__REFADC_Q_REF:
    case RXADC__VB1V_GEN_Q:
        gc080x_testmux_sub_sel(dev_handle, RXADC__Q);
        break;
    default:
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }

    gc080x_testmux_sub_sel(dev_handle, test);
    gc080x_testmux_mt_cfg(dev_handle, mt[index], auxadc[index], 1);

    gc080x_ldo_adc_ena(dev_handle,chn,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //if (index)
    //    gc080x_ldo_on(dev_handle, RX2_ADC_LDO_PASS_MOS, 1);
    //else
    //    gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, index);
    gc080x_auxadc_input_div2_ena(dev_handle, (auxadc_sel_e)index, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, index);
    gc080x_auxadc_read(dev_handle, index, 20, &rslt);

    gc080x_testmux_clr(dev_handle);

    FUNC_QUIT();
    return rslt;
}

/* TXDAC */
int32_t txdac_dc_read(gc080x_handle_t dev_handle, trx_chn_e chn,
                          sub_tested_obj_e test, uint8_t div2_en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t rslt = GC080X_OK;
    uint8_t index;
    connected_wire_e auxadc[2] = {AUXADC1_SIG_IP, AUXADC2_SIG_IP};
    connected_wire_e mt[2] = {MT1P, MT2P};

    index = (chn == TRX_CHN1) ? 0 : 1;
    gc080x_testmux_sub_sel(dev_handle, test);
    gc080x_testmux_mt_cfg(dev_handle, mt[index], auxadc[index], 1);

    gc080x_ldo_adc_ena(dev_handle,chn,ENA_ON);
    //gc080x_ldo_on(dev_handle, RX_ADC_LDO_ErrAmp, 1);
    //if (index)
    //    gc080x_ldo_on(dev_handle, RX2_ADC_LDO_PASS_MOS, 1);
    //else
    //    gc080x_ldo_on(dev_handle, RX1_ADC_LDO_PASS_MOS, 1);

    gc080x_auxadc_init(dev_handle);
    gc080x_auxadc_rst(dev_handle, index);
    gc080x_auxadc_input_div2_ena(dev_handle,  (auxadc_sel_e)index, div2_en);
    //rslt = gc080x_auxadc_read(dev_handle, index);
    gc080x_auxadc_read(dev_handle, index, 20, &rslt);

    gc080x_testmux_clr(dev_handle);
    FUNC_QUIT();
    return rslt;
}

#endif

int8_t gc080x_tx_full_atten_set(gc080x_handle_t dev_handle, const tx_full_atten_table_t * table  , uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t pa_index;
    uint8_t bb_index;
    int8_t  ret = 0;

    if(table != NULL)
    {
        ret = gc080x_tx_bb_index_set (dev_handle, table[index].pa_index);
        CHECK_RETURN(ret," ");
        ret = gc080x_tx_pa_index_set (dev_handle, table[index].bb_index);
        CHECK_RETURN(ret," ");

#if EN_TX_FULL_GAIN_WITH_DIG==1
        gc080x_tx_qec_gain_reg_set(dev_handle,TRX_CHN1,table[index].dig_f8b_0);
        gc080x_tx_qec_gain_reg_set(dev_handle,TRX_CHN2,table[index].dig_f8b_1);

        uint8_t bw_index = gc080x_ensm_bw_index_get(dev_handle);
        gc080x_tx_qec_gain_lut_set(dev_handle,TRX_CHN1,bw_index,table[index].dig_f8b_0);
        gc080x_tx_qec_gain_lut_set(dev_handle,TRX_CHN2,bw_index,table[index].dig_f8b_1);
#endif
    }
    else
    {
        if(index<=5)
        {
            pa_index = 0;
        }
        else
        {
            pa_index = index / 3;
        }
        if(pa_index >8)
        {
            pa_index = 8;
        }
        bb_index = index - pa_index*3;
        gc080x_tx_bb_index_set (dev_handle, bb_index);
        ret = gc080x_tx_pa_index_set (dev_handle, pa_index);
        CHECK_RETURN(ret," ");
    }
    FUNC_QUIT();
    return GC080X_OK;
}

void gc080x_tx_ifbuf_ena(gc080x_handle_t dev_handle, trx_chn_e chn , ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();

    // must close dac or cause many spurs
    gc080x_dac_ena        (dev_handle, chn, ena==ENA_ON ? ENA_OFF: ENA_ON);
    gc080x_dac_manual_ena (dev_handle, chn, ena);
    gc080x_tx_abb_ext_en  (dev_handle, chn, ena);
    
    FUNC_QUIT();
}

int8_t gc080x_tx_bw_cal_scan(gc080x_handle_t dev_handle , inn_tx_bw_cal_t * inn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret;
    uint8_t        regVal      ;
    tone_cfg_t     cfg_tone    ;
    int32_t        dbfs_f16b    ;
    char           outval[50]  ;
    sx_lock_man_cfg_t  sx_lock_cfg ;
    sts_sx_t           sx_lock_rpt ;

    gc080x_lpbk_rf_open            (dev_handle,inn->chn,inn->rx_port  , ENA_OFF );

    cfg_tone.ena         = ENA_ON;
    cfg_tone.two_tone    = ENA_ON;
    cfg_tone.tone_freq_0 = 1;
    cfg_tone.tone_freq_1 = ((inn->bandwidth_hz*32)+ (inn->bb_sample_rate/2)) / inn->bb_sample_rate ;
    ret = gc080x_tone_ena          (dev_handle, inn->chn ,&cfg_tone);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_BW_CAL);
    }

    gc080x_tx_qec_gain_reg_set     (dev_handle, inn->chn ,256*5    );

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_ON                                  ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.target_flo                   = inn->tx_flo - ((uint64_t)(inn->bb_sample_rate/64)) ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;
    gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);

    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,2,&dbfs_f16b);
    fn_trans_float2char(dbfs_f16b, 16,4, outval);
    gc080x_print("[bandmiddle %d/64 powr : dbfs] %s\n",cfg_tone.tone_freq_0,outval);

    sx_lock_cfg.target_flo = sx_lock_cfg.target_flo + (uint64_t)(((uint32_t)(cfg_tone.tone_freq_1-1))*(inn->bb_sample_rate)/ 64) ;
    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_BW_CAL);
    }

    rpt_tx_bw_cal_t rpt;
    rpt.cbq = (inn->bandwidth_hz<=20000000)?0x00:0xFF;
    for(regVal=0; regVal<247; regVal=regVal+8)
    {
        rpt.cc1 = regVal;
        rpt.cc2 = regVal;
        gc080x_tx_bw_cal_reg_set(dev_handle, inn->chn, &rpt);
        gc080x_dft_iq_mag_get   (dev_handle, inn->chn, GC_DFT_LEN_2048          , GC_DFT_NUM_8 , 2 , &dbfs_f16b);
        fn_trans_float2char(dbfs_f16b, 16,4, outval);
        gc080x_print("[set %4d bandedge   %d/64 powr : dbfs] %s\n",
            regVal,
            cfg_tone.tone_freq_1,
            outval
        );
    }
    gc080x_lpbk_rf_close                         (dev_handle );

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_bw_cal(gc080x_handle_t dev_handle ,  inn_tx_bw_cal_t * inn ,out_tx_bw_cal_t * out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t             ret = 0    ;
    tone_cfg_t         cfg_tone   ;
    int32_t            dbfs_f16b_0 ;
    int32_t            dbfs_f16b_1 ;
    char               outval[50] ;

    sx_lock_man_cfg_t  sx_lock_cfg;
    sts_sx_t           sx_lock_rpt;
    rpt_tx_bw_cal_t    cal_rslt;

    TX_BW_CAL_PRINT_0();

    /* set default bw val*/
    uint8_t regs_val[15];
    ret = fn_caculate_tx_bandwidth_regs_val(inn->chip_mode, inn->bandwidth_hz,  regs_val);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_BW_CAL);
    }

    gc080x_tx_bw_reg_set           (dev_handle , inn->chn , regs_val);

    /* open lpbk */
    gc080x_lpbk_rf_open            (dev_handle , inn->chn , inn->rx_port  , ENA_OFF);

#if TX_BW_CAL_USE_DIFF_METHOD ==1
    /* send tone , which loopback to RX */
    cfg_tone.ena         = ENA_ON;
    cfg_tone.two_tone    = ENA_ON;
    cfg_tone.tone_freq_0 = 1;
    cfg_tone.tone_freq_1 = ((inn->bandwidth_hz*32)+ (inn->bb_sample_rate/2)) / inn->bb_sample_rate ;
    ret = gc080x_tone_ena                (dev_handle , inn->chn , &cfg_tone);
    CHECK_RETURN(ret," ");

    /* adjust tx tone power */
    gc080x_tx_qec_gain_reg_set     (dev_handle , inn->chn , 256*5    );

    /* change rx lo frequency , not tx lo frequency because of narrow bw support requirement*/
    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_ON                                      ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.target_flo                   = inn->tx_flo - ((uint64_t)(inn->bb_sample_rate/64)) ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;

    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    CHECK_RETURN(ret," ");

    /* get near-zeor frequency magnitude */
    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,2,&dbfs_f16b_0);

    TX_BW_CAL_PRINT_1();

    sx_lock_cfg.target_flo = sx_lock_cfg.target_flo + (uint64_t)(((uint32_t)(cfg_tone.tone_freq_1-1))*(inn->bb_sample_rate)/ 64) ;

    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    CHECK_RETURN(ret," ");

    uint8_t  set_val        ;
    uint8_t  set_step       ;
    int32_t  min_diff_power ;
    uint8_t  min_val        ;
    int32_t  target_power   ;

    set_val         = 0x80;
    min_diff_power  = 256*16;
    set_step        = 128;
    min_val         = 0;
    target_power    = dbfs_f16b_0-3*(1<<16);
#else
    /* send tone , which loopback to RX */
    cfg_tone.ena         = ENA_ON;
    cfg_tone.two_tone    = ENA_OFF;
    cfg_tone.tone_freq_0 = ((inn->bandwidth_hz*32)+ (inn->bb_sample_rate/2)) / inn->bb_sample_rate;
    cfg_tone.tone_freq_1 = 0;
    ret = gc080x_tone_ena          (dev_handle , inn->chn , &cfg_tone);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_BW_CAL);
    }
    /* adjust tx tone power */
    gc080x_tx_qec_gain_reg_set     (dev_handle , inn->chn , 256*5    );

    /* change rx lo frequency , not tx lo frequency because of narrow bw support requirement*/
    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_ON                                  ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.target_flo                   = inn->tx_flo - ((uint64_t)(inn->bb_sample_rate/64)) +  (uint64_t)(((uint32_t)(cfg_tone.tone_freq_0-1))*(inn->bb_sample_rate)/ 64) ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;

    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_BW_CAL);
    }

    // set to initial value
    cal_rslt.cc1 = 0x08;
    cal_rslt.cc2 = 0x08;
    cal_rslt.cbq = regs_val[0];
    gc080x_tx_bw_cal_reg_set         (dev_handle,inn->chn  , &cal_rslt                    );

    /* get near-zeor frequency magnitude */
    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,2,&dbfs_f16b_0);

    uint8_t  set_val        ;
    uint8_t  set_step       ;
    int32_t  min_diff_power ;
    uint8_t  min_val        ;
    int32_t  target_power   ;

    set_val         = 0x80;
    min_diff_power  = 200<<16;
    set_step        = 128;
    min_val         = 0;

    int32_t bw =  (int32_t)inn->bandwidth_hz / 1000;
    if (inn->bandwidth_hz <= 20000000UL)
    {
        target_power = dbfs_f16b_0 - (bw / 30 )*(1<<16) / 1000;
    }
    else
    {
        //target_power = dbfs_f16b_0 - (-0.0007 * bw * bw + 0.163 * bw - 0.71);
        target_power = dbfs_f16b_0 - (  ((-4587 * bw)/100/1000 * bw/1000) + (10682 * bw/1000) - 46531);
    }

    TX_BW_CAL_PRINT_1();

#endif

    DUMP_REG_TX_BW_CAL_PREPARE();

    while (set_step !=0)
    {
        if(inn->bandwidth_hz>20000000)
        {
            cal_rslt.cbq = set_val;
        }

        cal_rslt.cc1 = set_val;
        cal_rslt.cc2 = set_val;
        gc080x_tx_bw_cal_reg_set         (dev_handle,inn->chn  , &cal_rslt                    );
        gc080x_dft_iq_mag_get            (dev_handle,inn->chn  ,GC_DFT_LEN_2048          , GC_DFT_NUM_8     ,2   ,&dbfs_f16b_1);

        if(abs(dbfs_f16b_1-target_power) < min_diff_power)
        {
            min_val = set_val;
            min_diff_power = abs(dbfs_f16b_1-target_power);
        }
        fn_trans_float2char(dbfs_f16b_1, 16, 4, outval);
        TX_BW_CAL_PRINT_2();

        set_step = set_step / 2;
        if(( dbfs_f16b_1-target_power)>0)
        {
            set_val = set_val + set_step;
        }
        else
        {
            set_val = set_val - set_step;
        }
    }

    if(min_val>=240)
        min_val = 240;

    cal_rslt.cc1 = min_val;
    cal_rslt.cc2 = min_val;
    cal_rslt.cbq = (inn->bandwidth_hz>20000000)?min_val:0;
    gc080x_tx_bw_cal_reg_set         (dev_handle, inn->chn, &cal_rslt);

    out->rpt.cbq  = cal_rslt.cbq;
    out->rpt.cc1  = cal_rslt.cc1;
    out->rpt.cc2  = cal_rslt.cc2;

    // recovery
    gc080x_lpbk_rf_close               (dev_handle);
    cfg_tone.ena         = ENA_OFF;
    cfg_tone.two_tone    = ENA_OFF;
    gc080x_tone_ena                  (dev_handle, inn->chn ,&cfg_tone);
    gc080x_tx_qec_gain_reg_set       (dev_handle, inn->chn ,256*1    );

    DUMP_REG_TX_BW_CAL_DONE();
    DUMP_RPT_TX_BW_CAL();

    FUNC_QUIT();
    return ret;
}

#define DAC_CAL_MAX_RD_NUM ( 10000 )
int8_t gc080x_dac_cal(gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t div_n ;

    div_n = gc080x_dac_clk_div_reg_get(dev_handle);

    // write 0x604 to 0x1F
    gc080x_dac_clk_div_reg_set(dev_handle , 180);

    iq_sel_e iq_sel;
    uint16_t  read_cnt= 0;
    for(iq_sel=SEL_I;iq_sel<=SEL_Q;iq_sel++)
    {
        gc080x_dac_cal_en_set(dev_handle,chn,iq_sel,ENA_ON);
        DUMP_REG_FILE_DAC_CAL_PREPARE(chn,iq_sel);
        gc080x_us_delay(100);
        while(read_cnt<DAC_CAL_MAX_RD_NUM)
        {
            read_cnt++;
            if(gc080x_dac_cal_done_get(dev_handle,chn,iq_sel))
            {
                break;
            }
            else
            {
                gc080x_us_delay(100);
            }
        }
        if(read_cnt==DAC_CAL_MAX_RD_NUM)
        {
            ERROR_HANDLE("tx dac cal timeout");

        }
        gc080x_dac_cal_en_set(dev_handle,chn,iq_sel,ENA_OFF);
    }

    gc080x_dac_clk_div_reg_set(dev_handle , div_n);
    //gc080x_dac_cal_print(dev_handle, chn );

    DUMP_REG_FILE_DAC_CAL_DONE(chn);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_dc_cal(gc080x_handle_t dev_handle , inn_tx_dc_cal_t *inn ,out_tx_dc_cal_t * out )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t             ret       ;
    iq_sel_e           iq_sel    ;
    tx_dcc_module_e    module    ;
    int32_t            read_val  ;
    int16_t            set_reg   ;
    int16_t            set_step  ;
    int32_t            min_val   ;
    int8_t             min_reg   ;
    int8_t          *  ptr[2][2] ;
    trx_chn_e          chn       ;
    auxadc_sel_e       auxadc_sel;

    auxadc_sel = (inn->chn==TRX_CHN1)?AUXADC1:AUXADC2;

    chn       = inn->chn         ;
    ptr[0][0] = &out->rpt.tia_i  ;
    ptr[0][1] = &out->rpt.bbf_i  ;
    ptr[1][0] = &out->rpt.tia_q  ;
    ptr[1][1] = &out->rpt.bbf_q  ;

    out->rpt.bbf_i = 0x00;
    out->rpt.bbf_q = 0x00;
    out->rpt.tia_i = 0x00;
    out->rpt.tia_q = 0x00;

    gc080x_dac_dc_force_en(dev_handle,chn,SEL_I,ENA_ON,0);
    gc080x_dac_dc_force_en(dev_handle,chn,SEL_Q,ENA_ON,0);

    //uint8_t  reg_0x705;
    //uint8_t  reg_0x706;
    //uint8_t  reg_0x707;
    //const uint16_t tx_cbq_reg   [2] = {0x705,0x74D};
    //const uint16_t tx_ctune_reg1[2] = {0x706,0x74E};
    //const uint16_t tx_ctune_reg2[2] = {0x707,0x74F};
    //reg_0x705 = gc080x_spi_get(dev_handle,tx_cbq_reg   [inn->chn]);
    //reg_0x706 = gc080x_spi_get(dev_handle,tx_ctune_reg1[inn->chn]);
    //reg_0x707 = gc080x_spi_get(dev_handle,tx_ctune_reg2[inn->chn]);
    //gc080x_spi_set(dev_handle,tx_cbq_reg   [inn->chn],0x80);
    //gc080x_spi_set(dev_handle,tx_ctune_reg1[inn->chn],0x80);
    //gc080x_spi_set(dev_handle,tx_ctune_reg2[inn->chn],0x80);

    TX_DC_CAL_PRINT_0();

    for(iq_sel=SEL_I;iq_sel<=SEL_Q;iq_sel++)
    {
        for(module=TX_TIA;module<=TX_BBF;module++)
        {
            TX_DC_CAL_PRINT_1();

            set_reg  = 0;
            set_step = 128;
            //set_step = 16;
            min_val  = 10000;
            min_reg  = 0x0;
            gc080x_testmux_tx_dc_meas_en(dev_handle,chn,iq_sel,module,ENA_ON);

            while(set_step!=0)
            {
                gc080x_tx_dc_ofst_reg_set(dev_handle,chn,iq_sel,module,set_reg);
                ret = gc080x_auxadc_ac_read    (dev_handle,auxadc_sel,24    ,&read_val);
                if(ret<0)
                {
                    FUNC_QUIT();
                    return(ret|GC080X_ERR_TX_DC_CAL);
                }
                DUMP_REG_FILE_TX_DC_CAL_PREPARE();
                TX_DC_CAL_PRINT_2();
                if(abs(read_val)<=min_val)
                {
                    min_val = abs(read_val) ;
                    min_reg = set_reg  ;
                }
                set_step = set_step >> 1;
                if(read_val>0)
                {
                    set_reg = set_reg - set_step;
                }
                else
                {
                    set_reg = set_reg + set_step;
                }
            }
            gc080x_testmux_tx_dc_meas_en(dev_handle,chn,iq_sel,module,ENA_OFF);
            gc080x_tx_dc_ofst_reg_set   (dev_handle,chn,iq_sel,module,min_reg);

            TX_DC_CAL_PRINT_3();
            *(ptr[iq_sel][module])= min_reg;

        }
    }

    gc080x_dac_dc_force_en(dev_handle,chn,SEL_I,ENA_OFF,0);
    gc080x_dac_dc_force_en(dev_handle,chn,SEL_Q,ENA_OFF,0);

    //gc080x_spi_set(dev_handle,tx_cbq_reg   [inn->chn],reg_0x705);
    //gc080x_spi_set(dev_handle,tx_ctune_reg1[inn->chn],reg_0x706);
    //gc080x_spi_set(dev_handle,tx_ctune_reg2[inn->chn],reg_0x707);

    DUMP_REG_FILE_TX_DC_CAL_DONE();
    DUMP_RPT_TX_DC_CAL();
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_dcc_scan(gc080x_handle_t dev_handle , trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    iq_sel_e           iq_sel;
    tx_dcc_module_e    module;
    int16_t            set_val;
    int32_t            read_val;
    auxadc_sel_e       auxadc_sel;

    auxadc_sel = (chn==TRX_CHN1)? AUXADC1:AUXADC2;
    gc080x_dac_dc_force_en(dev_handle,chn,SEL_I,ENA_ON,0);
    gc080x_dac_dc_force_en(dev_handle,chn,SEL_Q,ENA_ON,0);

    int32_t            min_val;
    int8_t             min_set;

    for(iq_sel=SEL_I;iq_sel<=SEL_Q;iq_sel++)
    {
        for(module=TX_TIA;module<=TX_BBF;module++)
        {
            min_val = 1000;
            min_set = 0;
            gc080x_testmux_tx_dc_meas_en(dev_handle,chn,iq_sel,module,ENA_ON);

            char print_val[50];
            sprintf(print_val,"now scan %s %s\n",
                    (iq_sel == SEL_I)?"BrI":"BrQ",
                    (module ==TX_TIA)?"TIA":"BQ");
            gc080x_print("%s",print_val);
            for(set_val=-128;set_val<=127;set_val++)
            {
                gc080x_tx_dc_ofst_reg_set(dev_handle,chn,iq_sel,module,(int8_t)set_val);
                gc080x_auxadc_ac_read(dev_handle,auxadc_sel,100,&read_val);
                gc080x_print("%4d|%d\n",set_val,read_val);
                if(abs(read_val)<min_val)
                {
                    min_val = abs(read_val);
                    min_set = set_val;
                }
            }
            gc080x_print("final set %d\n",min_set);
            gc080x_tx_dc_ofst_reg_set   (dev_handle,chn,iq_sel,module,min_set);
            gc080x_testmux_tx_dc_meas_en(dev_handle,chn,iq_sel,module,ENA_OFF);

        }
    }

    gc080x_dac_dc_force_en(dev_handle,chn,SEL_I,ENA_OFF,0);
    gc080x_dac_dc_force_en(dev_handle,chn,SEL_Q,ENA_OFF,0);
    FUNC_QUIT(); 
    return 0;
}

static inline int32_t cal_rsb_mag_ratio (int32_t mag_ratio_curr, uint8_t rsb_cnt, int32_t step)
{
    int32_t mag_ratio_set;
    switch(rsb_cnt)
    {
    case 0:
        mag_ratio_set = mag_ratio_curr;
        break;
    case 1:
        mag_ratio_set = mag_ratio_curr;
        break;
    case 2:
        mag_ratio_set = mag_ratio_curr + step;
        break;
    case 3:
        mag_ratio_set = mag_ratio_curr - step;
        break;
    case 4:
        mag_ratio_set = mag_ratio_curr + step;
        break;
    default :
        mag_ratio_set = mag_ratio_curr + step;
    }
    return mag_ratio_set;
}

static inline int32_t cal_rsb_phg_error (int32_t phg_error_curr, uint8_t rsb_cnt, int32_t step)
{
    int32_t phg_error_set;
    switch(rsb_cnt)
    {
    case 0:
        phg_error_set = phg_error_curr + step;
        break;
    case 1:
        phg_error_set = phg_error_curr - step;
        break;
    case 2:
        phg_error_set = phg_error_curr;
        break;
    case 3:
        phg_error_set = phg_error_curr;
        break;
    case 4:
        phg_error_set = phg_error_curr + step;
        break;
    default :
        phg_error_set = phg_error_curr + step;
    }
    return phg_error_set;
}

int8_t gc080x_tx_iq_cal_5tone   (gc080x_handle_t dev_handle , trx_chn_e chn, int32_t target, int32_t * mag_ratio , int32_t * phg_error)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t    iter_cnt       = 0;
    uint8_t    rsb_cnt        = 0;
    uint8_t    min_rsb_index  = 0;
    int32_t    mag_ratio_diff = 1000000;
    int32_t    phg_error_diff = 0;
    int32_t    mag_ratio_step = TX_QEC_MAG_ERROR_INIT_STEP;
    int32_t    phg_error_step = TX_QEC_PHG_ERROR_INIT_STEP;
    int32_t    mag_ratio_curr = * mag_ratio;
    int32_t    phg_error_curr = * phg_error;
    int32_t    mag_ratio_set   ;
    int32_t    phg_error_set   ;
    uint16_t   fiiq_real       ;
    uint16_t   fiiq_imag       ;
    dft_rpt_t  rpt_dft[5]      ;
    int32_t    dbfs_rsb[7]     ;
    int8_t     ret             ;
    // keep dbfs_rsb[6] with old calibration result.
    dbfs_rsb[6] = 0;
    for(iter_cnt=0;iter_cnt<TX_QEC_MAX_ITER_NUM;iter_cnt++)
    {
        TX_IQ_CAL_PRINT_ITER_0();
        for(rsb_cnt =0; rsb_cnt <5 ;rsb_cnt++)
        {
            mag_ratio_set = cal_rsb_mag_ratio(mag_ratio_curr,rsb_cnt,mag_ratio_step);
            phg_error_set = cal_rsb_phg_error(phg_error_curr,rsb_cnt,phg_error_step);
            gc080x_tx_qec_fiiq_iqerr_to_word(mag_ratio_set, phg_error_set, &fiiq_real, &fiiq_imag);
            gc080x_tx_qec_fiiq_reg_set(dev_handle,chn,fiiq_real,fiiq_imag);
            ret = gc080x_dft_get(dev_handle,chn,&rpt_dft[rsb_cnt]);
            if(ret<0)
            {
                FUNC_QUIT();
                return(ret|GC080X_ERR_TX_IQ_CAL);
            }
            gc080x_dft_rpt_to_dbfs(GC_DFT_LEN_2048,GC_DFT_NUM_8,&rpt_dft[rsb_cnt],&dbfs_rsb[rsb_cnt]);
            TX_IQ_CAL_PRINT_ITER_1();
        }
        fn_cal_rsb_adj(rpt_dft,mag_ratio_step,phg_error_step,&mag_ratio_diff,&phg_error_diff);
        mag_ratio_set = mag_ratio_curr - mag_ratio_diff;
        phg_error_set = phg_error_curr - phg_error_diff;
        gc080x_tx_qec_fiiq_iqerr_to_word(mag_ratio_set, phg_error_set, &fiiq_real, &fiiq_imag);
        gc080x_tx_qec_fiiq_reg_set(dev_handle,chn,fiiq_real,fiiq_imag);
        ret = gc080x_dft_get(dev_handle,chn,&rpt_dft[0]);
        if(ret<0)
        {
            FUNC_QUIT();
            return(ret|GC080X_ERR_TX_IQ_CAL);
        }
        gc080x_dft_rpt_to_dbfs(GC_DFT_LEN_2048,GC_DFT_NUM_8,&rpt_dft[0],&dbfs_rsb[5]);
        min_rsb_index = rsb_find_min(dbfs_rsb);
        if(min_rsb_index<5) // use rsb value
        {
            mag_ratio_curr = cal_rsb_mag_ratio(mag_ratio_curr,min_rsb_index,mag_ratio_step);
            phg_error_curr = cal_rsb_phg_error(phg_error_curr,min_rsb_index,phg_error_step);
            dbfs_rsb[6]    = dbfs_rsb[min_rsb_index];
        }
        else if(min_rsb_index==5) // update to new calc result
        {
            mag_ratio_curr = mag_ratio_set;
            phg_error_curr = phg_error_set;
            dbfs_rsb[6]    = dbfs_rsb[5];
        }
        TX_IQ_CAL_PRINT_ITER_2();

        // if min_rsb_index==6 , then mag_ratio_curr and phg_error_curr is not update.
        // rsb[6] is not update too.

        // round((10^(0.05/20)-1)*2^24) = 96856
        // round(0.02/360*2^24) = 932

        if(abs(mag_ratio_diff)<96856 && abs(phg_error_diff)<932 &&  dbfs_rsb[6] <target )
        {
            //printf("target   : %d\n",target);
            //printf("dbfs_rsb : %d\n",dbfs_rsb[6]);
            break;
        }
    }
    *mag_ratio = mag_ratio_curr;
    *phg_error = phg_error_curr;

    FUNC_QUIT();
    return GC080X_OK;
}

int8_t gc080x_tx_iq_cal(gc080x_handle_t dev_handle , inn_tx_iq_cal_t * inn , out_tx_iq_cal_t *out)
{
    FUNC_ENTER();
    FUNC_PRINT();

    tone_cfg_t         cfg_tone   ;
    sx_lock_man_cfg_t  sx_lock_cfg;
    sts_sx_t           sx_lock_rpt;
    uint8_t            scan_index ;
    uint8_t            tx_bb_index;
    int8_t             ret        ;

    gc080x_lpbk_rf_open                           (dev_handle,inn->chn,inn->rx_port  , ENA_OFF  );
    gc080x_tx_pa_gain_reg_set(dev_handle,inn->chn,0);
    gc080x_tx_bb_gain_reg_set(dev_handle,inn->chn,0);

    gc080x_dflt_tx_hbf_reset(dev_handle,inn->chn);
    gc080x_rx_bbf_gain_reg_set(dev_handle,inn->chn,BBF_G0);

    cfg_tone.ena         = ENA_ON;
    cfg_tone.two_tone    = ENA_OFF;
    cfg_tone.tone_freq_0 = 2;
    cfg_tone.tone_freq_1 = 0;

    gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);
    gc080x_tx_qec_gain_reg_set     (dev_handle, inn->chn ,256*10    );

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_OFF                                 ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.target_flo                   = inn->tx_flo - ((uint64_t)(inn->bb_sample_rate/64*4)) ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;
    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_IQ_CAL);
    }
    dft_cfg_t cfg_dft;
    int32_t dbfs_found;
    int32_t dbfs_target;
    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,6,&dbfs_found);
    char print_str[50];
    fn_trans_float2char(dbfs_found, 16,4, print_str);
    gc080x_print("found %s\n",print_str);

    get_freq_div64_cos_sin( 2, &cfg_dft.cos_value[0], &cfg_dft.sin_value[0]);
    cfg_dft.cos_value[1]  = cfg_dft.cos_value[0];
    cfg_dft.sin_value[1]  = cfg_dft.sin_value[0];
    cfg_dft.dft_iq_sel[0] = SEL_I;
    cfg_dft.dft_iq_sel[1] = SEL_Q;
    cfg_dft.dft_num       = GC_DFT_LEN_2048;
    cfg_dft.coh_num       = GC_DFT_NUM_8;
    gc080x_dft_cfg(dev_handle,inn->chn,&cfg_dft);
    out->rpt.mag_ratio[0] = 16441671;
    out->rpt.phg_error[0] = 0;

    for(scan_index=0;scan_index<inn->bb_index_num;scan_index++)
    {
        tx_bb_index = inn->bb_index_vec[scan_index];
        gc080x_tx_bb_gain_reg_set(dev_handle,inn->chn,tx_bb_index);
        dbfs_target = dbfs_found - (65<<16) - (((int32_t)scan_index)<<16);
        if(scan_index!=0)
        {
            out->rpt.mag_ratio[scan_index] = out->rpt.mag_ratio[scan_index-1];
            out->rpt.phg_error[scan_index] = out->rpt.phg_error[scan_index-1];
        }
        DUMP_REG_TX_IQ_CAL_PREPARE();
        ret = gc080x_tx_iq_cal_5tone(dev_handle, inn->chn, dbfs_target, &(out->rpt.mag_ratio[scan_index]),&(out->rpt.phg_error[scan_index]));
        if(ret<0)
        {
            FUNC_QUIT();
            return(ret|GC080X_ERR_TX_IQ_CAL);
        }
    }

    // recovery
    gc080x_lpbk_rf_close           (dev_handle );
    cfg_tone.ena         = ENA_OFF;
    cfg_tone.two_tone    = ENA_OFF;
    uint16_t fiiq_real;
    uint16_t fiiq_imag;
    gc080x_tx_qec_fiiq_iqerr_to_word(out->rpt.mag_ratio[0],out->rpt.phg_error[0],&fiiq_real,&fiiq_imag);
    gc080x_tx_qec_fiiq_reg_set     (dev_handle, inn->chn ,fiiq_real,fiiq_imag);
    gc080x_tx_bb_gain_reg_set      (dev_handle, inn->chn ,        0);
    gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);
    gc080x_tx_qec_gain_reg_set     (dev_handle, inn->chn ,256*1    );

    DUMP_RPT_TX_IQ_CAL();
    DUMP_REG_TX_IQ_CAL_DONE();
    FUNC_QUIT();
    return GC080X_OK;
}

int8_t gc080x_tx_iq_cal_tdd(gc080x_handle_t dev_handle , inn_tx_iq_cal_tdd_t * inn , out_tx_iq_cal_tdd_t *out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t             ret        ;
    tone_cfg_t         cfg_tone   ;
    sx_lock_man_cfg_t  sx_lock_cfg;
    sts_sx_t           sx_lock_rpt;
    uint8_t            scan_index ;

    gc080x_lpbk_rf_open            (dev_handle , inn->chn,inn->rx_port  , ENA_OFF );
    gc080x_tx_pa_gain_reg_set      (dev_handle , inn->chn,0);
    gc080x_tx_bb_gain_reg_set      (dev_handle , inn->chn,0);

    gc080x_rx_bbf_gain_reg_set     (dev_handle , inn->chn,BBF_G0);
    gc080x_tx_qec_gain_reg_set     (dev_handle , inn->chn ,256*10    );

    dft_cfg_t cfg_dft;
    get_freq_div64_cos_sin( 2, &cfg_dft.cos_value[0], &cfg_dft.sin_value[0]);
    cfg_dft.cos_value[1]  = cfg_dft.cos_value[0];
    cfg_dft.sin_value[1]  = cfg_dft.sin_value[0];
    cfg_dft.dft_iq_sel[0] = SEL_I;
    cfg_dft.dft_iq_sel[1] = SEL_Q;
    cfg_dft.dft_num       = GC_DFT_LEN_2048;
    cfg_dft.coh_num       = GC_DFT_NUM_8;
    gc080x_dft_cfg(dev_handle,inn->chn,&cfg_dft);

    cfg_tone.ena          = ENA_ON;
    cfg_tone.two_tone     = ENA_OFF;
    cfg_tone.tone_freq_0  = 2;
    cfg_tone.tone_freq_1  = 0;
    gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);

    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_OFF                                 ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.target_flo                   = inn->target_flo - ((uint64_t)(inn->bb_sample_rate/64*4)) ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;

    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    if(ret<0)
    {
        FUNC_QUIT();
        return(ret|GC080X_ERR_TX_IQ_CAL);
    }

    int32_t dbfs_found;
    int32_t dbfs_target;
    gc080x_dft_iq_mag_get(dev_handle,inn->chn,GC_DFT_LEN_2048,GC_DFT_NUM_8,6,&dbfs_found);
    char print_str[50];
    fn_trans_float2char(dbfs_found, 16,4, print_str);
    gc080x_print("found %s\n",print_str);

    get_freq_div64_cos_sin( 2, &cfg_dft.cos_value[0], &cfg_dft.sin_value[0]);
    cfg_dft.cos_value[1]  = cfg_dft.cos_value[0];
    cfg_dft.sin_value[1]  = cfg_dft.sin_value[0];
    cfg_dft.dft_iq_sel[0] = SEL_I;
    cfg_dft.dft_iq_sel[1] = SEL_Q;
    cfg_dft.dft_num       = GC_DFT_LEN_2048;
    cfg_dft.coh_num       = GC_DFT_NUM_8;
    gc080x_dft_cfg(dev_handle,inn->chn,&cfg_dft);
    out->mag_ratio[0]     = 16441671;
    out->phg_error[0]     = 0;

    //gc080x_tx_pa_gain_reg_set (this behaviou has done during tx bw cal.)
    for(scan_index=0;scan_index<inn->freq_num;scan_index++)
    {
        cfg_tone.tone_freq_0 = 2*(scan_index+1);
        cfg_tone.tone_freq_1 = 0;
        gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);

        sx_lock_cfg.target_flo  = inn->target_flo - ((uint64_t)(inn->bb_sample_rate/32 + inn->bb_sample_rate*(scan_index+1)/32)) ;
        ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
        if(ret<0)
        {
            FUNC_QUIT();
            return(ret|GC080X_ERR_TX_IQ_CAL);
        }

        dbfs_target = dbfs_found - (65<<16) - (((int32_t)scan_index)<<16);
        if(scan_index!=0)
        {
            out->mag_ratio[scan_index] = out->mag_ratio[scan_index-1];
            out->phg_error[scan_index] = out->phg_error[scan_index-1];
        }
        DUMP_REG_TX_IQ_CAL_PREPARE();
        ret = gc080x_tx_iq_cal_5tone(dev_handle, inn->chn, dbfs_target, &(out->mag_ratio[scan_index]),&(out->phg_error[scan_index]));
        if(ret<0)
        {
            FUNC_QUIT();
            return(ret|GC080X_ERR_TX_IQ_CAL);
        }

        //gc080x_print("freq  %d : found tx mag_ratio ",scan_index);
        //char print_str[50];
        //fn_trans_float2char(out->mag_ratio[scan_index],24,4,print_str);
        //gc080x_print("%s",print_str);
        //fn_trans_float2char(out->phg_error[scan_index]*360,24,4,print_str);
        //gc080x_print(" phg_error %s\n",print_str);
    }

    // recovery
    gc080x_lpbk_rf_close           (dev_handle);
    cfg_tone.ena         = ENA_OFF;
    cfg_tone.two_tone    = ENA_OFF;
    uint16_t fiiq_real;
    uint16_t fiiq_imag;
    gc080x_tx_qec_fiiq_iqerr_to_word(out->mag_ratio[0],out->phg_error[0],&fiiq_real,&fiiq_imag);
    gc080x_tx_qec_fiiq_reg_set     (dev_handle, inn->chn ,fiiq_real,fiiq_imag);
    gc080x_tx_bb_gain_reg_set      (dev_handle, inn->chn ,        0);
    gc080x_tone_ena                (dev_handle, inn->chn ,&cfg_tone);
    gc080x_tx_qec_gain_reg_set     (dev_handle, inn->chn ,256*1    );
    out->freq_num = inn->freq_num;
    FUNC_QUIT();
    return GC080X_OK;
}

static inline int32_t cal_rsb_lol_i (int32_t lol_curr, uint8_t rsb_cnt, int32_t step)
{
    int32_t lol_set;
    switch(rsb_cnt)
    {
    case 0:
        lol_set = lol_curr;
        break;
    case 1:
        lol_set = lol_curr;
        break;
    case 2:
        lol_set = lol_curr + step;
        break;
    case 3:
        lol_set = lol_curr - step;
        break;
    case 4:
        lol_set = lol_curr + step;
        break;
    default :
        lol_set = lol_curr + step;
    }
    return lol_set;
}

static inline int32_t cal_rsb_lol_q (int32_t lol_curr, uint8_t rsb_cnt, int32_t step)
{
    int32_t lol_set;
    switch(rsb_cnt)
    {
    case 0:
        lol_set = lol_curr + step;
        break;
    case 1:
        lol_set = lol_curr - step;
        break;
    case 2:
        lol_set = lol_curr ;
        break;
    case 3:
        lol_set = lol_curr ;
        break;
    case 4:
        lol_set = lol_curr + step;
        break;
    default :
        lol_set = lol_curr + step;
    }
    return lol_set;
}

#define TX_LOL_CROSS_DET        ( 0 )
#define TX_LOL_CAL_TONE_FREQ_PT ( 2 )
#define TX_LOL_CAL_DEVI_FREQ_PT ( 2 )
#define TX_LOL_CAL_BACKOFF_DBFS ( 10)

int8_t gc080x_tx_lol_cal_5tone(gc080x_handle_t dev_handle , trx_chn_e chn, int16_t * lol_i , int16_t * lol_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t    iter_cnt       = 0;
    uint8_t    rsb_cnt        = 0;
    uint8_t    min_rsb_index  = 0;
    int32_t    lol_i_diff     = 0;
    int32_t    lol_q_diff     = 0;
    int32_t    lol_i_step     = TX_LOL_INIT_STEP;
    int32_t    lol_q_step     = TX_LOL_INIT_STEP;
    int32_t    lol_i_curr     = (int32_t)(* lol_i);
    int32_t    lol_q_curr     = (int32_t)(* lol_q);
    int32_t    lol_i_set       ;
    int32_t    lol_q_set       ;
    dft_rpt_t  rpt_dft[5]      ;
    int32_t    dbfs_rsb[7]     ;
    int8_t     ret             ;

    trx_chn_e  tx_chn;
    trx_chn_e  rx_chn;

    tx_chn = chn;

#if TX_LOL_CROSS_DET==1
    rx_chn = (trx_chn_e)((~chn)&0x1);
#else
    rx_chn = tx_chn;
#endif

    ret = 0;
    dbfs_rsb[6] = 0;// keep dbfs_rsb[6] with old calibration result.
    //gc080x_tx_port_reg_set(dev_handle,tx_chn,TX_PORT_A,ENA_ON);

    for(iter_cnt=0;iter_cnt<TX_LOL_MAX_ITER_NUM;iter_cnt++)
    {
        TX_LOL_CAL_PRINT_ITER_0();
        for(rsb_cnt =0; rsb_cnt <5 ;rsb_cnt++)
        {
            lol_i_set = cal_rsb_lol_i(lol_i_curr,rsb_cnt,lol_i_step);
            lol_q_set = cal_rsb_lol_q(lol_q_curr,rsb_cnt,lol_q_step);

            gc080x_tx_lol_reg_set(dev_handle,tx_chn,lol_i_set,lol_q_set);

            gc080x_dft_get(dev_handle,rx_chn,&rpt_dft[rsb_cnt]);
            gc080x_dft_rpt_to_dbfs(GC_DFT_LEN_2048,GC_DFT_NUM_8,&rpt_dft[rsb_cnt],&dbfs_rsb[rsb_cnt]);
            TX_LOL_CAL_PRINT_ITER_1();
        }

        fn_cal_rsb_adj(rpt_dft,lol_i_step<<8,lol_q_step<<8,&lol_i_diff,&lol_q_diff);
        lol_i_diff = lol_i_diff>>8;
        lol_q_diff = lol_q_diff>>8;
        lol_i_set = lol_i_curr - lol_i_diff;
        lol_q_set = lol_q_curr - lol_q_diff;

        gc080x_tx_lol_reg_set(dev_handle,tx_chn,(int16_t)lol_i_set,(int16_t)lol_q_set);

        gc080x_dft_get(dev_handle,rx_chn,&rpt_dft[0]);
        gc080x_dft_rpt_to_dbfs(GC_DFT_LEN_2048,GC_DFT_NUM_8,&rpt_dft[0],&dbfs_rsb[5]);
        min_rsb_index = rsb_find_min(dbfs_rsb);
        if(min_rsb_index<5) // use rsb value
        {
            lol_i_curr = cal_rsb_lol_i(lol_i_curr,min_rsb_index,lol_i_step);
            lol_q_curr = cal_rsb_lol_q(lol_q_curr,min_rsb_index,lol_q_step);
            dbfs_rsb[6]= dbfs_rsb[min_rsb_index];
        }
        else if(min_rsb_index==5) // update to new calc result
        {
            lol_i_curr = lol_i_set;
            lol_q_curr = lol_q_set;
            dbfs_rsb[6]= dbfs_rsb[5];
        }

        TX_LOL_CAL_PRINT_ITER_2();

        if(abs(lol_i_diff)<40 && abs(lol_q_diff)<40)
        {
            break;
        }
    }

    *lol_i = (int16_t)lol_i_curr;
    *lol_q = (int16_t)lol_q_curr;
    //gc080x_tx_port_reg_set(dev_handle,tx_chn,TX_PORT_A,ENA_OFF);
    
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_tx_lol_cal(gc080x_handle_t dev_handle , inn_tx_lol_cal_t * inn , out_tx_lol_cal_t *out)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t             ret     = 0;
    tone_cfg_t         cfg_tone   ;
    sx_lock_man_cfg_t  sx_lock_cfg;
    sts_sx_t           sx_lock_rpt;
    uint8_t            scan_index ;
    uint8_t            tx_bb_index;
    trx_chn_e          tx_chn     ;
    trx_chn_e          rx_chn     ;

    tx_chn = inn->chn;

#if TX_LOL_CROSS_DET
    gc080x_lpbk_rf_open                          (dev_handle,TRX_CHN1,inn->rx_port  , ENA_OFF  );
    gc080x_lpbk_rf_open                          (dev_handle,TRX_CHN2,inn->rx_port  , ENA_OFF  );
    rx_chn = (trx_chn_e)((~inn->chn)&0x1);
#else
    gc080x_lpbk_rf_open                          (dev_handle,inn->chn,inn->rx_port  , ENA_OFF );
    rx_chn = tx_chn;
#endif

    if(inn->chn==TRX_CHN1)
    {
        gc080x_spi_set(dev_handle,0x74A,0x00);
        gc080x_spi_set(dev_handle,0x71b,0x4d);
        gc080x_spi_set(dev_handle,0x71c,0x4d);
        gc080x_spi_set(dev_handle,0x71f,0x00);
        gc080x_spi_set(dev_handle,0x73d,0x00);
        gc080x_spi_set(dev_handle,0x73e,0x00);
        gc080x_spi_set(dev_handle,0x73f,0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle,0x702,0x00);
        gc080x_spi_set(dev_handle,0x763,0x4d);
        gc080x_spi_set(dev_handle,0x764,0x4d);
        gc080x_spi_set(dev_handle,0x767,0x00);
        gc080x_spi_set(dev_handle,0x785,0x00);
        gc080x_spi_set(dev_handle,0x786,0x00);
        gc080x_spi_set(dev_handle,0x787,0x00);
    }

    gc080x_dac_dc_force_en(dev_handle,tx_chn,SEL_I,ENA_OFF,0);
    gc080x_dac_dc_force_en(dev_handle,tx_chn,SEL_Q,ENA_OFF,0);
    cfg_tone.ena         = ENA_ON;
    cfg_tone.two_tone    = ENA_OFF;
    cfg_tone.tone_freq_0 = TX_LOL_CAL_TONE_FREQ_PT;
    gc080x_tone_ena                (dev_handle, tx_chn ,&cfg_tone);

    gc080x_tx_qec_gain_reg_set     (dev_handle, tx_chn ,256*TX_LOL_CAL_BACKOFF_DBFS   );
    sx_lock_cfg.chip_ver                     = inn->chip_ver                           ;
    sx_lock_cfg.fcal_type                    = FCAL_HW_SW                              ;
    sx_lock_cfg.lock_check                   = ENA_OFF                                 ;
    sx_lock_cfg.ref_freq                     = inn->ref_freq                           ;
    sx_lock_cfg.dev_freq                     = inn->dev_freq                           ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                     ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                     ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                        ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                        ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET            ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e) FXO_TSU_SET              ;
    sx_lock_cfg.fvco_min                     = inn->rx_fvco_min                        ;
    sx_lock_cfg.sx_sel                       = SX_RX                                   ;
    sx_lock_cfg.temper                       = inn->temper                             ;
    sx_lock_cfg.fvco_index_min               = inn->fvco_index_min                     ;
    sx_lock_cfg.fvco_iptat_min               = inn->fvco_iptat_min                     ;
    sx_lock_cfg.target_flo                   = inn->tx_flo - ((uint64_t)(inn->bb_sample_rate/64*(TX_LOL_CAL_DEVI_FREQ_PT))) ;
    ret = gc080x_sx_lock (dev_handle, &sx_lock_cfg,&sx_lock_rpt);
    if(ret<0)
    {
        FUNC_QUIT();
        return (ret|GC080X_ERR_TX_LOL_CAL);
    }
    dft_cfg_t cfg_dft;
    get_freq_div64_cos_sin( TX_LOL_CAL_DEVI_FREQ_PT, &cfg_dft.cos_value[0], &cfg_dft.sin_value[0]);
    cfg_dft.cos_value[1]  = cfg_dft.cos_value[0];
    cfg_dft.sin_value[1]  = cfg_dft.sin_value[0];
    cfg_dft.dft_iq_sel[0] = SEL_I;
    cfg_dft.dft_iq_sel[1] = SEL_Q;
    cfg_dft.dft_num       = GC_DFT_LEN_2048;
    cfg_dft.coh_num       = GC_DFT_NUM_8;

    gc080x_dft_cfg(dev_handle,rx_chn,&cfg_dft);

    //gc080x_tx_pa_gain_reg_set (this behaviou has done during tx bw cal.)
    out->rpt.dc_i[0] = 0;
    out->rpt.dc_q[0] = 0;
    for(scan_index=0;scan_index<inn->bb_index_num;scan_index++)
    {
        tx_bb_index = inn->bb_index_vec[scan_index];
        gc080x_tx_bb_gain_reg_set(dev_handle,tx_chn,tx_bb_index);

        if(scan_index!=0)
        {
            out->rpt.dc_i[scan_index] = out->rpt.dc_i[scan_index-1];
            out->rpt.dc_q[scan_index] = out->rpt.dc_q[scan_index-1];
        }
        DUMP_REG_TX_LOL_CAL_PREPARE();
        ret = gc080x_tx_lol_cal_5tone(dev_handle, tx_chn, &(out->rpt.dc_i[scan_index]),&(out->rpt.dc_q[scan_index]));
        if(ret<0)
        {
            FUNC_QUIT();
            return (ret|GC080X_ERR_TX_LOL_CAL);
        }
    }

    // recovery
    gc080x_lpbk_rf_close           (dev_handle );
    gc080x_tx_bb_gain_reg_set      (dev_handle, tx_chn ,        0);

    cfg_tone.ena         = ENA_OFF;
    cfg_tone.two_tone    = ENA_OFF;
    gc080x_tone_ena                (dev_handle, tx_chn ,&cfg_tone);
    gc080x_dac_dc_force_en(dev_handle,tx_chn,SEL_I,ENA_ON,0);
    gc080x_dac_dc_force_en(dev_handle,tx_chn,SEL_Q,ENA_ON,0);

    if(tx_chn==TRX_CHN1)
    {
        gc080x_spi_set(dev_handle, 0x74A , 0x0F);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x702 , 0x0F);
    }

    gc080x_tx_qec_gain_reg_set     (dev_handle, tx_chn ,256*1    );

    DUMP_RPT_TX_LOL_CAL();

    FUNC_QUIT();
    return ret;

}

