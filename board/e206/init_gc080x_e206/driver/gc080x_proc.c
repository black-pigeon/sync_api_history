/***************************************************************************//**
 *   @file   gc080x_proc.c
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

#include "./gc080x_proc.h"
void        rf_chip_sts_init             (chip_status_t * status)
{
    status->sts_sw   = PHY_START;
    status->sts_tmux = TMUX_IDLE;
}

// Function to initialize chip_config_t with default values
// Based on rf_chip_cfg_v23 function preset values
void         rf_chip_cfg_init            (chip_config_t * config  )
{
    // Clear all memory
    memset(config, 0, sizeof(chip_config_t));

    // Basic configuration defaults (from rf_chip_cfg_v23)
    config->cfg_basic.mode           = CH1_FDD;
    config->cfg_basic.dev_freq       = 30720000UL;  // 30.72MHz as in rf_chip_cfg_v23
    config->cfg_basic.ensm_ctrl_mode = ENSM_SWITCH_VIA_SPI;
    config->cfg_basic.init_bw_index  = 0;

    // Digital interface setting based on mode
    if (config->cfg_basic.mode == CH1_FDD || config->cfg_basic.mode == CH2_FDD ||
        config->cfg_basic.mode == CH1_TDD || config->cfg_basic.mode == CH2_TDD ||
        config->cfg_basic.mode == RX1_TX2_FDD || config->cfg_basic.mode == RX2_TX1_FDD) {
        config->cfg_basic.dig_if = LVDS_1R1T_DP_FDD_DDR;
    }
    else
    {
        config->cfg_basic.dig_if = LVDS_2R2T_DP_FDD_DDR;
    }

    // Initial state based on mode
    if (config->cfg_basic.mode <= CH1_CH2_FDD)
    {
        config->cfg_basic.init_state = FDD;
    } else {
        config->cfg_basic.init_state = TDD_TX;
    }

    // Port configurations
    config->cfg_basic.rx_port[0] = MIXA_DIFF;
    config->cfg_basic.rx_port[1] = MIXA_DIFF;
    config->cfg_basic.tx_port[0] = TX_PORT_A;
    config->cfg_basic.tx_port[1] = TX_PORT_A;

    // Frequency settings (default values)
    config->cfg_basic.rx_flo_hz = 2800000000ULL;
    config->cfg_basic.tx_flo_hz = 2700000000ULL;

    // Bandwidth configuration
    config->cfg_basic.bw_num = 1;
    int bw_index = 0;
    for(bw_index=0;bw_index<MAX_BW_NUM;bw_index++)
    {
        g_bw_list[bw_index] = bw_index;  // LTE1p4M

        // Bandwidth configuration for LTE20M (preset_bw = 4)
        config->cfg_basic.bw_cfg[bw_index].bb_sample_rate  = 30720000UL;     // 1920000UL*(1<<0)
        config->cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz    = 20000000UL;    // 1250000UL*(1<<0)
        config->cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz    = 20000000UL;    // Same as rx_ana_bw_hz
        config->cfg_basic.bw_cfg[bw_index].tx_fir_tap_n    = 128;
        config->cfg_basic.bw_cfg[bw_index].rx_fir_tap_n    = 128;
        // FIR coefficients would be set from arrays (not available here, set to NULL)
        config->cfg_basic.bw_cfg[bw_index].rx_fir_coeff[TRX_CHN1] = NULL;
        config->cfg_basic.bw_cfg[bw_index].rx_fir_coeff[TRX_CHN2] = NULL;
        config->cfg_basic.bw_cfg[bw_index].tx_fir_coeff[TRX_CHN1] = NULL;
        config->cfg_basic.bw_cfg[bw_index].tx_fir_coeff[TRX_CHN2] = NULL;

    }

    // Calibration configuration defaults (from rf_chip_cfg_v23)
    config->cfg_advance.xo_mul_num                          = XO_MUL_AUTO           ;
    config->cfg_advance.lo_hybrid_mode                      = LO_AUTO_SEL           ;
    config->cfg_advance.sx_man_fcal_mode                    = FCAL_HW               ;
    config->cfg_advance.sx_fsm_fcal_mode                    = FAST_LOCK             ;
    config->cfg_advance.force_rg_lut_algin                  = ENA_ON                ;
    config->cfg_advance.sx_fc_mode                          = SX_FC_MODE_AUTO       ;

    config->cfg_calib.cfg_r_cal.calib_ena                   = CALIB_ENABLE          ;
    config->cfg_calib.cfg_r_cal.average_num                 = 20                    ;

    config->cfg_calib.cfg_ldo_cal.calib_ena                 = CALIB_ENABLE          ;
    config->cfg_calib.cfg_ldo_cal.target_sxlf               = 1200                  ;
    config->cfg_calib.cfg_ldo_cal.target_syspll             = 1070                  ;
    config->cfg_calib.cfg_ldo_cal.target_txabb              = 1200                  ;
    config->cfg_calib.cfg_ldo_cal.target_txdac              = 1080                  ;
    config->cfg_calib.cfg_ldo_cal.target_txfe               = 1200                  ;
    config->cfg_calib.cfg_ldo_cal.target_txsx               = 1200                  ;
    config->cfg_calib.cfg_ldo_cal.target_rxfe               = 1250                  ;
    config->cfg_calib.cfg_ldo_cal.target_rxsx               = 1200                  ;
    config->cfg_calib.cfg_ldo_cal.target_mdig               = 1150                  ;

    config->cfg_calib.cfg_sx_range_cal.calib_ena            = CALIB_ENABLE          ;
    config->cfg_calib.cfg_tx_dac_cal.calib_ena              = CALIB_ENABLE          ;
    config->cfg_calib.cfg_tx_bw_cal.calib_ena               = CALIB_ENABLE          ;
    config->cfg_calib.cfg_tx_dc_cal.calib_ena               = CALIB_ENABLE          ;
    config->cfg_calib.cfg_tx_iq_cal.calib_ena               = CALIB_ENABLE          ;
    config->cfg_calib.cfg_tx_lol_cal.calib_ena              = CALIB_ENABLE          ;
    config->cfg_calib.cfg_rx_dc_cal.calib_ena               = CALIB_ENABLE          ;
    config->cfg_calib.cfg_rx_bw_cal.calib_ena               = CALIB_ENABLE          ;
    config->cfg_calib.cfg_rx_imb_cal.calib_ena              = CALIB_USE_PRESET_VAL  ;
    config->cfg_calib.cfg_rx_iq_cal.calib_ena               = CALIB_ENABLE          ;

    // RX gain control defaults
    gc080x_rx_gctrl_default_cfg_set(MANUAL_CTRL,RX_GCTRL_SPLIT_TABLE,&(config->cfg_basic.rx_gctrl_cfg) );

    // TX gain control defaults (from gc080x_api_phy_init and rf_chip_cfg_v23)
    config->cfg_basic.tx_gctrl_cfg.init_pa_index    = 0;
    config->cfg_basic.tx_gctrl_cfg.init_bb_index    = 0;
    config->cfg_basic.tx_gctrl_cfg.init_dig_index_0 = 0;
    config->cfg_basic.tx_gctrl_cfg.init_dig_index_1 = 0;
}

FILE * fp_calib = NULL;
int8_t proc_chip_init(gc080x_phy_t *phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    DUMP_CALIB_FILE_OPEN();

    if(phy->status.sts_sw!=PHY_START&&phy->status.sts_sw!=PHY_INIT_OK&&phy->status.sts_sw!=PHY_START)
    {
        ERROR_HANDLE("please use gc080x_phy_init to init phy struct first.\n");
        return GC080X_ERR_CONFIG;
    }
    gc080x_print("GC080X SW Ver: %s\n",SW_VERSION);

    ret = proc_setup       (phy);
    CHECK_RETURN(ret," ");

    ret = proc_calib       (phy,ENA_OFF);
    CHECK_RETURN(ret," ");

    ret = proc_fsm_prepare (phy,phy->config.cfg_basic.init_bw_index,phy->config.cfg_advance.force_rg_lut_algin);
    CHECK_RETURN(ret," ");

    phy->status.sts_sw = PHY_INIT_OK;

    DUMP_CALIB_FILE_CLOSE();
    FUNC_QUIT();
    return ret;
}

int8_t proc_calib_freq_change (gc080x_phy_t * phy, trx_sel_e trx_sel , sx_sel_e sx_sel, uint64_t flo_hz)
{
    FUNC_ENTER();
    FUNC_PRINT();

    sx_lock_man_cfg_t sx_lock_cfg ;
    ena_e             chan_en[2]  ;
    trx_chn_e         chan_idx    ;
    int8_t            ret = 0     ;

    chan_status_calib_get(phy->config.cfg_basic.mode,chan_en);

    for(chan_idx = TRX_CHN1 ; chan_idx<=TRX_CHN2;chan_idx++)
    {
        if(chan_en[chan_idx]==ENA_ON)
        {
            if(trx_sel==TX_DIR)
            {
                gc080x_tx_band_reg_set (phy->dev_handle, chan_idx , flo_hz ,phy->calib.rpt_sx_range_cal.vco_min[SX_TX]);
            }
            else
            {
                gc080x_rx_band_reg_set (phy->dev_handle, chan_idx );
            }
        }
    }

    sx_lock_cfg.chip_ver                     = phy->status.chip_ver                        ;
    sx_lock_cfg.fcal_type                    = phy->config.cfg_advance.sx_man_fcal_mode    ;
    sx_lock_cfg.lock_check                   = ENA_ON                                      ;
    sx_lock_cfg.dev_freq                     = phy->config.cfg_basic.dev_freq              ;
    sx_lock_cfg.ref_freq                     = phy->status.ref_freq                        ;
    sx_lock_cfg.fcal_sw_cfg.scap_cnt         = SX_SW_FCAL_SCAP_CNT                         ;
    sx_lock_cfg.fcal_sw_cfg.scap_max         = SX_SW_FCAL_SCAP_MAX                         ;
    sx_lock_cfg.fcal_sw_cfg.scap_min         = SX_SW_FCAL_SCAP_MIN                         ;
    sx_lock_cfg.lock_det_cfg.vol_low_limit   = SX_DET_LIMIT_MIN                            ;
    sx_lock_cfg.lock_det_cfg.vol_high_limit  = SX_DET_LIMIT_MAX                            ;
    sx_lock_cfg.fxo_twin                     = (sx_fxo_twin_e) FXO_TWIN_SET                ;
    sx_lock_cfg.fxo_tsu                      = (sx_fxo_tsu_e ) FXO_TSU_SET                 ;
    sx_lock_cfg.temper                       = phy->status.temper                          ;
    sx_lock_cfg.fvco_index_min               = phy->calib.rpt_sx_range_cal.fvco_index_min  ;
    sx_lock_cfg.fvco_iptat_min               = phy->calib.rpt_sx_range_cal.fvco_iptat_min  ;
    sx_lock_cfg.fvco_min                     = phy->calib.rpt_sx_range_cal.vco_min[sx_sel] ;
    sx_lock_cfg.sx_sel                       = sx_sel                                      ;
    sx_lock_cfg.target_flo                   = flo_hz                                      ;

    ret = gc080x_sx_lock  (phy->dev_handle, &sx_lock_cfg,&phy->status.sts_sx[sx_sel]);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return ret;
}

int8_t proc_dac_cal(gc080x_phy_t *phy)
{
    FUNC_ENTER();
    FUNC_PRINT();

    trx_chn_e     chan_index  ;
    ena_e         chan_ena[2] ;
    chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
    for(chan_index = TRX_CHN1 ; chan_index <= TRX_CHN2 ; chan_index ++)
    {
        if(chan_ena[chan_index]==ENA_ON)
        {
            {
                gc080x_dac_cal(phy->dev_handle,chan_index);
            }
        }
    }

    FUNC_QUIT();
    return 0;
}

int8_t proc_tx_dc_cal(gc080x_phy_t * phy, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    trx_chn_e     chan_index ;
    ena_e         chan_ena[2];

    if(bw_index ==0)
    {
        //chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
        mode_to_tx_enable(phy->config.cfg_basic.mode,chan_ena);
        for(chan_index = TRX_CHN1 ; chan_index <= TRX_CHN2 ; chan_index ++)
        {
            if(chan_ena[chan_index]==ENA_ON)
            {
                gc080x_tx_bb_gain_reg_set(phy->dev_handle,chan_index,0);
                if(phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena==CALIB_ENABLE)
                {
                    inn_tx_dc_cal_t inn;
                    out_tx_dc_cal_t out;
                    inn.chn = chan_index;
                    ret = gc080x_tx_dc_cal (phy->dev_handle,&inn,&out);
                    CHECK_RETURN(ret," ");
                    memcpy(&phy->calib.rpt_tx_dc_cal[chan_index],&out.rpt,sizeof(rpt_tx_dc_cal_t));
                }
                else if(phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
                {
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_I,TX_TIA ,0x0);
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_Q,TX_TIA ,0x0);
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_I,TX_BBF ,0x0);
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_Q,TX_BBF ,0x0);

                    phy->calib.rpt_tx_dc_cal[chan_index].bbf_i = 0x0;
                    phy->calib.rpt_tx_dc_cal[chan_index].bbf_q = 0x0;
                    phy->calib.rpt_tx_dc_cal[chan_index].tia_i = 0x0;
                    phy->calib.rpt_tx_dc_cal[chan_index].tia_q = 0x0;

                }
                else if(phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena==CALIB_USE_PRESET_VAL)
                {
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_I,TX_TIA,phy->calib.rpt_tx_dc_cal[chan_index].tia_i);
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_Q,TX_TIA,phy->calib.rpt_tx_dc_cal[chan_index].tia_q);
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_I,TX_BBF,phy->calib.rpt_tx_dc_cal[chan_index].bbf_i);
                    gc080x_tx_dc_ofst_reg_set(phy->dev_handle,chan_index,SEL_Q,TX_BBF,phy->calib.rpt_tx_dc_cal[chan_index].bbf_q);
                }
            }
        }
        gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_ON,0);
        gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_ON,0);
    }

    FUNC_QUIT();
    return 0;
}

int8_t proc_tx_bw_cal(gc080x_phy_t * phy,  uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t        ret        = 0;
    trx_chn_e     chan_index ;
    ena_e         chan_ena[2];
    ena_e         tx_ena  [2];
    uint8_t       hbf_rx_num ;
    uint8_t       hbf_tx_num ;

    chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
    mode_to_tx_enable    (phy->config.cfg_basic.mode,tx_ena  );

    //if(
    //        phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena  ==CALIB_ENABLE ||
    //        phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena  ==CALIB_ENABLE ||
    //        phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena  ==CALIB_ENABLE ||
    //        phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena ==CALIB_ENABLE)
    {

        hbf_rx_num = fn_cal_hbf_num (phy->status.sts_bw[bw_index].rx_osr, ENA_ON);
        hbf_tx_num = fn_cal_hbf_num (phy->status.sts_bw[bw_index].tx_osr, ENA_ON);
        gc080x_adc_clk_div_reg_set  (phy->dev_handle, phy->status.sts_bw[bw_index].adc_div_ratio);
        gc080x_dac_clk_div_reg_set  (phy->dev_handle, phy->status.sts_bw[bw_index].dac_div_ratio);
        gc080x_dif_clock_set        (phy->dev_handle, phy->status.sts_bw[bw_index].rx_osr       , LVDS_1R1T_DP_FDD_DDR);

        int i =0;
        int8_t flg_failed;
        for(i=0;i<10;i++)
        {
            ret = proc_calib_freq_change  (phy, RX_DIR , SX_RX , phy->config.cfg_basic.tx_flo_hz - 1920000ULL);
            flg_failed = ret;
            ret = proc_calib_freq_change  (phy, TX_DIR , SX_TX , phy->config.cfg_basic.tx_flo_hz );
            if(ret==0 && flg_failed == 0)
            {
                break;
            }
        }
        if(ret!=0||flg_failed!=0)
        {
            return (GC080X_ERR_TX_BW_CAL | GC080X_ERR_SX_UNLOCK);
        }
        for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
        {
            if(chan_ena[chan_index]==ENA_ON )
            {
                gc080x_rx_fe_gain_port_set     (phy->dev_handle, chan_index     , phy->config.cfg_basic.rx_port[chan_index],RFFE_G0);
                gc080x_rx_bbf_gain_reg_set     (phy->dev_handle, chan_index     , BBF_G12 );
                gc080x_rx_bq_ofst_i_reg_set    (phy->dev_handle, chan_index     , 0x80);
                gc080x_rx_bq_ofst_q_reg_set    (phy->dev_handle, chan_index     , 0x80);
                gc080x_tx_bb_gain_reg_set      (phy->dev_handle, chan_index     , 0);
                gc080x_tx_pa_gain_reg_set      (phy->dev_handle, chan_index     , 0);
                gc080x_dflt_rx_hbf_ena_set     (phy->dev_handle, chan_index     , hbf_rx_num);
                gc080x_dflt_tx_hbf_ena_reg_set (phy->dev_handle, chan_index     , hbf_tx_num);

                uint32_t rx_bandwidth;
    #if TX_BW_CAL_USE_V23_RX_BW == 1
                rx_bandwidth = phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz;
    #else
                rx_bandwidth = (phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate >= MAX_RX_ANA_BANDWIDTH) ? MAX_RX_ANA_BANDWIDTH : phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate ;
    #endif

                rx_bandwidth = (gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) == 0)?rx_bandwidth:NB_FREQ_1MHZ;
                ret = gc080x_rx_bw_reg_set           (phy->dev_handle, chan_index     , rx_bandwidth);
                CHECK_RETURN(ret," ");

                inn_rx_dc_adj_t    inn_adj ;
                out_rx_dc_adj_t    out_adj ;

                inn_adj.chn              = chan_index;
                inn_adj.rx_port          = phy->config.cfg_basic.rx_port[chan_index];
                inn_adj.tia_sel          = 1;
                inn_adj.write_to_lut     = 0;
                inn_adj.lmt_index        = 5-RFFE_G0;
                inn_adj.lpf_index        = 12-BBF_G12;
                inn_adj.seg_n            = 100;
                inn_adj.hold_n           = 1;
                inn_adj.ofst_word_i_init = 0x80;
                inn_adj.ofst_word_q_init = 0x80;

                gc080x_rx_dc_tia_cal_slope_calc(phy->config.cfg_basic.tx_flo_hz,inn_adj.lmt_index,inn_adj.lpf_index,&inn_adj.slope,&inn_adj.threshold);
                inn_adj.threshold        = 5500;
                ret = gc080x_rx_dcc_v4(
                        phy->dev_handle     ,
                        &inn_adj            ,
                        &out_adj);
                if(ret<0)
                {
                    FUNC_QUIT();
                    return (ret|GC080X_ERR_RX_DC_CAL);
                }

                gc080x_rx_bbf_gain_reg_set     (phy->dev_handle, chan_index     , BBF_G0 );
                uint16_t threshold ;
                uint16_t slope;
                ret = gc080x_rx_dc_bq_cal_slope_calc(rx_bandwidth,&slope,&threshold);
                threshold = ((uint16_t)inn_adj.seg_n )* threshold / 10 ;
                inn_adj.tia_sel          = 0;
                inn_adj.ofst_word_i_init = 0x80;
                inn_adj.ofst_word_q_init = 0x80;
                inn_adj.slope            = slope;
                inn_adj.threshold        = threshold;
                ret = gc080x_rx_dcc_v4 ( phy->dev_handle, &inn_adj, &out_adj );
                if(ret<0)
                {
                    FUNC_QUIT();
                    return (ret|GC080X_ERR_RX_DC_CAL);
                }
            }
        }
    }

    for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
    {
        if(tx_ena[chan_index]==ENA_ON )
        {
            if(phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena==CALIB_ENABLE)
            {
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_OFF,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_OFF,0);

                inn_tx_bw_cal_t inn;
                out_tx_bw_cal_t out;
                inn.chn            = chan_index                                            ;
                inn.chip_ver       = phy->status.chip_ver                                  ;
                inn.chip_mode      = phy->config.cfg_basic.mode                            ;
                inn.temper         = phy->status.temper                                    ;
                inn.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min            ;
                inn.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min            ;
                inn.rx_port        = phy->config.cfg_basic.rx_port[chan_index]             ;
                inn.bandwidth_hz   = phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz   ;
                inn.dev_freq       = phy->config.cfg_basic.dev_freq                        ;
                inn.ref_freq       = phy->status.ref_freq                                    ;
                inn.rx_fvco_min    = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]            ;
                inn.tx_flo         = phy->config.cfg_basic.tx_flo_hz                       ;
                inn.bb_sample_rate = phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate ;

                inn.bandwidth_hz = (gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) == 0)?inn.bandwidth_hz:NB_FREQ_1MHZ;
                //gc080x_tx_bw_cal_scan(phy->dev_handle,  &in_tx_bw_cal);
                ret = gc080x_tx_bw_cal (phy->dev_handle,  &inn , &out);
                if(ret<0)
                {
                    FUNC_QUIT();
                    return (ret|GC080X_ERR_TX_BW_CAL);
                }
                memcpy(&phy->calib.rpt_tx_bw_cal[chan_index][bw_index],&out.rpt,sizeof(rpt_tx_bw_cal_t));
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_ON,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_ON,0);
            }
            else if(phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
            {
                uint8_t regs_val[15];
                ret = fn_caculate_tx_bandwidth_regs_val(phy->config.cfg_basic.mode, phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz, regs_val);
                CHECK_RETURN(ret," ");
                gc080x_tx_bw_reg_set(phy->dev_handle,chan_index,regs_val);
                phy->calib.rpt_tx_bw_cal[chan_index][bw_index].cbq   = regs_val[0];
                phy->calib.rpt_tx_bw_cal[chan_index][bw_index].cc1   = regs_val[1];
                phy->calib.rpt_tx_bw_cal[chan_index][bw_index].cc2   = regs_val[2];
            }
            else if(phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena==CALIB_USE_PRESET_VAL)
            {
                uint8_t regs_val[15];
                ret = fn_caculate_tx_bandwidth_regs_val(phy->config.cfg_basic.mode, phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz, regs_val);
                CHECK_RETURN(ret," ");
                gc080x_tx_bw_reg_set    (phy->dev_handle,chan_index,regs_val);
                gc080x_tx_bw_cal_reg_set(phy->dev_handle,chan_index,&phy->calib.rpt_tx_bw_cal[chan_index][bw_index]);
            }

        }

        CHECK_RETURN(ret,"tx_bw_cal failed\n");
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_tx_lol_cal(gc080x_phy_t * phy,  uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t           ret = 0;
    trx_chn_e        chan_index;
    ena_e            chan_ena[2];
    inn_tx_lol_cal_t inn;
    out_tx_lol_cal_t out;
    uint8_t          bb_index;

    //chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
    mode_to_tx_enable(phy->config.cfg_basic.mode,chan_ena);

    for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
    {
        if(chan_ena[chan_index]==ENA_ON )
        {
             if(phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena==CALIB_ENABLE)
            {
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_OFF,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_OFF,0);

                inn.bb_index_num = MAX_TX_BB_INDEX_USED_NUM;
                for(bb_index=0;bb_index<inn.bb_index_num;bb_index++)
                {
                    inn.bb_index_vec[bb_index] = bb_index;
                }
                inn.bb_sample_rate = phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate;
                inn.chip_mode      = phy->config.cfg_basic.mode                           ;
                inn.chip_ver       = phy->status.chip_ver                                 ;
                inn.rx_fvco_min    = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]           ;
                inn.rx_port        = phy->config.cfg_basic.rx_port[chan_index]            ;
                inn.tx_flo         = phy->config.cfg_basic.tx_flo_hz                      ;
                inn.dev_freq       = phy->config.cfg_basic.dev_freq                       ;
                inn.ref_freq       = phy->status.ref_freq                                   ;
                inn.temper         = phy->status.temper                                   ;
                inn.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min           ;
                inn.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min           ;
                inn.chn            = chan_index;

                ret = gc080x_tx_lol_cal(phy->dev_handle,&inn,&out);
                CHECK_RETURN(ret," ");

                memcpy(&phy->calib.rpt_tx_lol_cal[chan_index][bw_index],&out.rpt,sizeof(rpt_tx_lol_cal_t));

                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_ON,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_ON,0);

            }
            else if(phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
            {
                gc080x_tx_lol_rpt_init(&phy->calib.rpt_tx_lol_cal[chan_index][bw_index]);
                gc080x_tx_lol_reg_set(
                    phy->dev_handle                                        ,
                    chan_index                                             ,
                    phy->calib.rpt_tx_lol_cal[chan_index][bw_index].dc_i[0],
                    phy->calib.rpt_tx_lol_cal[chan_index][bw_index].dc_q[0]
                );
            }
            else if(phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena==CALIB_USE_PRESET_VAL)
            {
                gc080x_tx_lol_reg_set(
                    phy->dev_handle                                        ,
                    chan_index                                             ,
                    phy->calib.rpt_tx_lol_cal[chan_index][bw_index].dc_i[0],
                    phy->calib.rpt_tx_lol_cal[chan_index][bw_index].dc_q[0]
                );
            }

        }
    }
    FUNC_QUIT();
    return 0;
}

int8_t proc_tx_iq_cal(gc080x_phy_t * phy,  uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    trx_chn_e       chan_index ;
    ena_e           chan_ena[2];
    uint8_t         bb_index   ;
    int8_t          ret = 0    ;

    //chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
    mode_to_tx_enable(phy->config.cfg_basic.mode,chan_ena);
    for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
    {
        if(chan_ena[chan_index]==ENA_ON  )
        {
            if(phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena == CALIB_ENABLE)
            {
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_OFF,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_OFF,0);

                inn_tx_iq_cal_t inn;
                out_tx_iq_cal_t out;

                inn.bb_index_num = MAX_TX_BB_INDEX_USED_NUM;
                for(bb_index=0;bb_index<MAX_TX_BB_INDEX_USED_NUM;bb_index++)
                {
                    inn.bb_index_vec[bb_index] = bb_index;
                }

                inn.bb_sample_rate = phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate;
                inn.chip_mode      = phy->config.cfg_basic.mode                           ;
                inn.chip_ver       = phy->status.chip_ver                                 ;
                inn.rx_fvco_min    = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]           ;
                inn.rx_port        = phy->config.cfg_basic.rx_port[chan_index]            ;
                inn.tx_flo         = phy->config.cfg_basic.tx_flo_hz                      ;
                inn.temper         = phy->status.temper                                   ;
                inn.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min           ;
                inn.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min           ;
                inn.dev_freq       = phy->config.cfg_basic.dev_freq                       ;
                inn.ref_freq       = phy->status.ref_freq                                   ;
                inn.chn            = chan_index                                           ;

                ret = gc080x_tx_iq_cal(phy->dev_handle,&inn,&out);
                CHECK_RETURN(ret," ");

                memcpy(&phy->calib.rpt_tx_iq_cal[chan_index][bw_index],&out.rpt,sizeof(rpt_tx_iq_cal_t));

                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_ON,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_ON,0);

            }
            else if(phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena == CALIB_USE_DEFAULT_VAL)
            {
                uint16_t fiiq_real;
                uint16_t fiiq_imag;

                for(bb_index=0;bb_index<=MAX_TX_BB_INDEX_USED_NUM;bb_index++)
                {
                    gc080x_tx_qec_rpt_init(&phy->calib.rpt_tx_iq_cal[chan_index][bw_index]);
                }
                gc080x_tx_qec_fiiq_iqerr_to_word(phy->calib.rpt_tx_iq_cal[chan_index][0].mag_ratio[0], phy->calib.rpt_tx_iq_cal[chan_index][0].phg_error[0], &fiiq_real, &fiiq_imag);
                gc080x_tx_qec_fiiq_reg_set(phy->dev_handle, chan_index ,fiiq_real,fiiq_imag);
                gc080x_tx_qec_gain_reg_set(phy->dev_handle, chan_index ,256*1    );

            }
            else if(phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena == CALIB_USE_PRESET_VAL )
            {
                uint16_t fiiq_real;
                uint16_t fiiq_imag;
                gc080x_tx_qec_fiiq_iqerr_to_word(phy->calib.rpt_tx_iq_cal[chan_index][0].mag_ratio[0], phy->calib.rpt_tx_iq_cal[chan_index][0].phg_error[0], &fiiq_real, &fiiq_imag);
                gc080x_tx_qec_fiiq_reg_set(phy->dev_handle, chan_index ,fiiq_real,fiiq_imag);
                gc080x_tx_qec_gain_reg_set(phy->dev_handle, chan_index ,256*1    );
            }

        }
    }

    FUNC_QUIT();
    return 0;
}

int8_t proc_rx_imb_cal(gc080x_phy_t * phy,  uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t        ret        = 0;
    trx_chn_e     chan_index ;
    ena_e         chan_ena[2];

    chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);

    if(bw_index==0)
    {
        for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
        {
            if(chan_ena[chan_index]==ENA_ON )
            {
                if(phy->config.cfg_calib.cfg_rx_imb_cal.calib_ena == CALIB_ENABLE ||
                        phy->config.cfg_calib.cfg_rx_imb_cal.calib_ena == CALIB_USE_DEFAULT_VAL )
                {
                    phy->calib.rpt_rx_imb_cal[chan_index].hg_imb = 0xBC;
                    phy->calib.rpt_rx_imb_cal[chan_index].lg_imb = 0x1A;
                }
                gc080x_rx_imb_set( phy->dev_handle,chan_index , &phy->calib.rpt_rx_imb_cal[chan_index]);
            }
        }
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_rx_bw_cal(gc080x_phy_t * phy,  uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t        ret        = 0;
    trx_chn_e     chan_index ;
    ena_e         chan_ena[2];
    ena_e         sxrx_ena[2];

    //chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
    mode_to_rx_enable(phy->config.cfg_basic.mode,chan_ena);
    mode_to_sxrx_enable  (phy->config.cfg_basic.mode,phy->config.cfg_advance.lo_hybrid_mode,sxrx_ena);

    uint8_t hbf_rx_num;
    uint8_t hbf_tx_num;
    hbf_rx_num = fn_cal_hbf_num (phy->status.sts_bw[bw_index].rx_osr, ENA_ON);
    hbf_tx_num = fn_cal_hbf_num (phy->status.sts_bw[bw_index].tx_osr, ENA_ON);
    gc080x_adc_clk_div_reg_set     (phy->dev_handle, phy->status.sts_bw[bw_index].adc_div_ratio);
    gc080x_dac_clk_div_reg_set     (phy->dev_handle, phy->status.sts_bw[bw_index].dac_div_ratio);
    gc080x_dif_clock_set           (phy->dev_handle, phy->status.sts_bw[bw_index].rx_osr       , LVDS_1R1T_DP_FDD_DDR);

    if(bw_index>0)
    {
        gc080x_sx_lo_init(phy->dev_handle,2);
    }
    ret = proc_calib_freq_change  (phy, RX_DIR , SX_RX , phy->config.cfg_basic.rx_flo_hz);
    CHECK_RETURN(ret," ");

    ret = proc_calib_freq_change  (phy, TX_DIR , SX_TX , phy->config.cfg_basic.rx_flo_hz);
    CHECK_RETURN(ret," ");

    for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
    {
        if(chan_ena[chan_index]==ENA_ON )
        {
            uint8_t regs_val[15];
#if RX_BW_CAL_USE_V23_TX_BW == 1
            ret = fn_caculate_tx_bandwidth_regs_val(phy->config.cfg_basic.mode,phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz, regs_val);
            CHECK_RETURN(ret," ");
            gc080x_tx_bw_reg_set    (phy->dev_handle,chan_index,regs_val);
            gc080x_tx_bw_cal_reg_set(phy->dev_handle,chan_index,&phy->calib.rpt_tx_bw_cal[chan_index][bw_index]);
#else
            ret = fn_caculate_tx_bandwidth_regs_val(
                phy->config.cfg_basic.mode,
                (phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate >= MAX_TX_ANA_BANDWIDTH) ?
                            MAX_TX_ANA_BANDWIDTH : phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate,
                regs_val
            );
            CHECK_RETURN(ret," ");
            gc080x_tx_bw_reg_set    (
                phy->dev_handle           ,
                chan_index                ,
                regs_val
            );
#endif

            gc080x_dflt_rx_hbf_ena_set     (phy->dev_handle, chan_index     , hbf_rx_num);
            gc080x_dflt_tx_hbf_ena_reg_set (phy->dev_handle, chan_index     , hbf_tx_num);

            if(phy->config.cfg_calib.cfg_rx_bw_cal.calib_ena==CALIB_ENABLE)
            {
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_OFF,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_OFF,0);

                inn_rx_bw_cal_t inn;
                out_rx_bw_cal_t out;

                inn.chn            = chan_index                                             ;
                inn.chip_ver       = phy->status.chip_ver                                   ;
                inn.chip_mode      = phy->config.cfg_basic.mode                             ;
                inn.temper         = phy->status.temper                                     ;
                inn.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min             ;
                inn.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min             ;
                inn.rx_port        = phy->config.cfg_basic.rx_port[chan_index]              ;
                inn.bandwidth_hz   = phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz    ;
                inn.dev_freq       = phy->config.cfg_basic.dev_freq                         ;
                inn.ref_freq       = phy->status.ref_freq                                     ;
                inn.rx_fvco_min    = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]             ;
                inn.rx_flo         = phy->config.cfg_basic.rx_flo_hz                        ;
                inn.bb_sample_rate = phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate  ;

                ret = gc080x_rx_bw_cal(phy->dev_handle, &inn, &out);
                CHECK_RETURN(ret," ");

                memcpy(&phy->calib.rpt_rx_bw_cal[chan_index][bw_index],&out.rpt,sizeof(rpt_rx_bw_cal_t));
            }
            else if(phy->config.cfg_calib.cfg_rx_bw_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
            {
                uint8_t val[13];
                fn_caculate_rx_bandwidth_regs_val(phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz ,val);
                if(gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) < 0)
                    ret = gc080x_rx_bw_reg_set           (phy->dev_handle,chan_index , NB_FREQ_1MHZ);
                else
                    ret = gc080x_rx_bw_reg_set           (phy->dev_handle,chan_index ,phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz);
                CHECK_RETURN(ret," ");
                phy->calib.rpt_rx_bw_cal[chan_index][bw_index].bbf_c_tune= ((uint16_t)val[11]<<8)|((uint16_t)val[12]);
            }
            else
            {
                if(gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) < 0)
                    ret = gc080x_rx_bw_reg_set           (phy->dev_handle,chan_index ,NB_FREQ_1MHZ);
                else
                    ret = gc080x_rx_bw_reg_set           (phy->dev_handle,chan_index ,phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz);
                CHECK_RETURN(ret," ");
                gc080x_rx_bbf_ctune_reg_set    (phy->dev_handle,chan_index  ,phy->calib.rpt_rx_bw_cal[chan_index][bw_index].bbf_c_tune);
            }
        }

        CHECK_RETURN(ret,"rx_bw_cal failed\n");
    }

    if(sxrx_ena[0]==ENA_OFF && sxrx_ena[1]==ENA_OFF)
    {
        gc080x_sx_lo_init(phy->dev_handle,1);
        ret = proc_calib_freq_change  (phy, RX_DIR , SX_TX , phy->config.cfg_basic.rx_flo_hz);
        CHECK_RETURN(ret," ");
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_rx_dc_cal(gc080x_phy_t * phy,uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t        ret        = 0;
    trx_chn_e     chan_index ;
    ena_e         chan_ena[2];

    //chan_status_calib_get (phy->config.cfg_basic.mode,chan_ena);
    mode_to_rx_enable(phy->config.cfg_basic.mode,chan_ena);

    for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
    {
        if(chan_ena[chan_index]==ENA_ON )
        {
            if(phy->config.cfg_calib.cfg_rx_dc_cal.calib_ena==CALIB_ENABLE)
            {
                inn_rx_dc_cal_t inn;
                out_rx_dc_cal_t out;
                inn.chn                   = chan_index;
                inn.rx_port               = phy->config.cfg_basic.rx_port[chan_index];
                inn.tia_cal_th_G0_0p1     = 35;
                inn.tia_cal_th_G1_0p1     = 25;
                inn.tia_cal_th_G2_0p1     = 25;
                inn.tia_cal_use_lpf_index = 0 ;
                inn.bq_cal_th_0p1         = 25;
                inn.bandwidth             = phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz;
                inn.rf_flo                = phy->config.cfg_basic.rx_flo_hz;
                inn.seg_num               = 1;
                inn.write_to_lut          = 0;
                inn.bandwidth = (gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) == 0)?inn.bandwidth:NB_FREQ_1MHZ;
                ret = gc080x_rx_dc_cal(phy->dev_handle,&inn,&out);
                memcpy(&phy->calib.rpt_rx_dc_cal[chan_index][bw_index],&out.rpt,sizeof(rpt_rx_dc_cal_t));

                CHECK_RETURN(ret,"rx_dc_cal failed\n");
            }
            else if(phy->config.cfg_calib.cfg_rx_dc_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
            {
                uint8_t lmt_index;
                uint8_t lpf_index;
                for(lmt_index=0;lmt_index<=5;lmt_index++)
                {
                    phy->calib.rpt_rx_dc_cal[chan_index][bw_index].tia_i[lmt_index] = 0x80;
                    phy->calib.rpt_rx_dc_cal[chan_index][bw_index].tia_q[lmt_index] = 0x80;
                }
                for(lmt_index=0;lmt_index<=5;lmt_index++)
                {
                    for(lpf_index=0;lpf_index<=12;lpf_index++)
                    {
                        phy->calib.rpt_rx_dc_cal[chan_index][bw_index].bq_i[lmt_index][lpf_index] = 0x80;
                        phy->calib.rpt_rx_dc_cal[chan_index][bw_index].bq_q[lmt_index][lpf_index] = 0x80;
                    }
                }
            }
            gc080x_rx_fe_gain_port_set   (phy->dev_handle,chan_index,phy->config.cfg_basic.rx_port[chan_index],RFFE_G0);
            gc080x_rx_bbf_gain_reg_set   (phy->dev_handle,chan_index,BBF_G0);

            gc080x_rx_tia_ofst_i_reg_set (phy->dev_handle,chan_index,phy->calib.rpt_rx_dc_cal[chan_index][bw_index].tia_i[5]);
            gc080x_rx_tia_ofst_q_reg_set (phy->dev_handle,chan_index,phy->calib.rpt_rx_dc_cal[chan_index][bw_index].tia_q[5]);
            gc080x_rx_bq_ofst_i_reg_set  (phy->dev_handle,chan_index,phy->calib.rpt_rx_dc_cal[chan_index][bw_index].bq_i [5][12]);
            gc080x_rx_bq_ofst_q_reg_set  (phy->dev_handle,chan_index,phy->calib.rpt_rx_dc_cal[chan_index][bw_index].bq_q [5][12]);

        }
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_rx_iq_cal(gc080x_phy_t * phy, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t          ret= 0;
    trx_chn_e       chan_index;
    ena_e           chan_ena[2];

    inn_rx_iq_cal_t inn;
    out_rx_iq_cal_t out;

    //chan_status_calib_get(phy->config.cfg_basic.mode,chan_ena);
    mode_to_rx_enable(phy->config.cfg_basic.mode,chan_ena);

    for(chan_index=TRX_CHN1;chan_index<=TRX_CHN2;chan_index++)
    {
        if(chan_ena[chan_index]==ENA_ON )
        {
            if(phy->config.cfg_calib.cfg_rx_iq_cal.calib_ena==CALIB_ENABLE)
            {
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_OFF,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_OFF,0);

                inn.bandwidth      = phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz  ;
                inn.bb_sample_rate = phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate;
                inn.chip_mode      = phy->config.cfg_basic.mode                           ;
                inn.lo_hybrid_mode = phy->config.cfg_advance.lo_hybrid_mode               ;
                inn.chip_ver       = phy->status.chip_ver                                 ;
                inn.tx_fvco_min    = phy->calib.rpt_sx_range_cal.vco_min[SX_TX]           ;
                inn.rx_fvco_min    = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]           ;
                inn.rx_port        = phy->config.cfg_basic.rx_port[chan_index]            ;
                inn.rx_flo         = phy->config.cfg_basic.rx_flo_hz                      ;
                inn.temper         = phy->status.temper                                   ;
                inn.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min           ;
                inn.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min           ;
                inn.dev_freq       = phy->config.cfg_basic.dev_freq                       ;
                inn.ref_freq       = phy->status.ref_freq                                   ;
                inn.chn            = chan_index                                           ;

                ret = gc080x_rx_iq_cal(phy->dev_handle,&inn,&out);
                CHECK_RETURN(ret," ");

                memcpy(&phy->calib.rpt_rx_iq_cal[chan_index][bw_index],&out.rpt,sizeof(rpt_rx_iq_cal_t));

                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_I,ENA_ON,0);
                gc080x_dac_dc_force_en(phy->dev_handle,chan_index,SEL_Q,ENA_ON,0);

            }
            else if(phy->config.cfg_calib.cfg_rx_iq_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
            {
                gc080x_rx_qec_rpt_init(&phy->calib.rpt_rx_iq_cal[chan_index][bw_index]);
                gc080x_rx_qec_fiiq_reg_set(
                    phy->dev_handle,
                    chan_index,
                    0x4000,
                    0x0000
                    );
                int16_t fdiq_coeff[32];
                memset(fdiq_coeff,0,sizeof(int16_t)*32);
                fdiq_coeff[16] = 0x4000;
                gc080x_rx_qec_fdiq_reg_set(phy->dev_handle,chan_index,fdiq_coeff);
            }
            else if(phy->config.cfg_calib.cfg_rx_iq_cal.calib_ena==CALIB_USE_PRESET_VAL)
            {
                rx_iq_cal_word_t cal_word;
                fn_rx_qec_fiiq_iqerr_to_word(phy->calib.rpt_rx_iq_cal[chan_index][bw_index].mag_ratio[0],phy->calib.rpt_rx_iq_cal[chan_index][bw_index].phg_error[0]  ,&cal_word.fiiq_real  ,&cal_word.fiiq_imag);
                fn_rx_qec_fdiq_iqerr_to_word(phy->calib.rpt_rx_iq_cal[chan_index][bw_index].mag_ratio   ,phy->calib.rpt_rx_iq_cal[chan_index][bw_index].phg_error     ,cal_word.fdiq_coeff);

                gc080x_rx_qec_fiiq_reg_set  (phy->dev_handle, chan_index ,cal_word.fiiq_real, cal_word.fiiq_imag);
                gc080x_rx_qec_fdiq_reg_set  (phy->dev_handle, chan_index ,cal_word.fdiq_coeff );
            }
        }
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_sx_range_cal(gc080x_phy_t *phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    if(phy->config.cfg_calib.cfg_sx_range_cal.calib_ena==CALIB_ENABLE)
    {
        inn_sx_range_cal_t inn;
        out_sx_range_cal_t out;
        inn.chip_ver  = phy->status.chip_ver;
        inn.dev_freq  = phy->config.cfg_basic.dev_freq;
        ret = gc080x_sx_range_cal(phy->dev_handle, &inn, &out);
        CHECK_RETURN(ret," ");
        phy->calib.rpt_sx_range_cal.vco_min[SX_TX] = out.vco_opt[SX_TX];
        phy->calib.rpt_sx_range_cal.vco_min[SX_RX] = out.vco_opt[SX_RX];
        phy->calib.rpt_sx_range_cal.fvco_index_min = out.fvco_index_min;
        phy->calib.rpt_sx_range_cal.fvco_iptat_min = out.fvco_iptat_min;
    }
    else if(phy->config.cfg_calib.cfg_sx_range_cal.calib_ena== CALIB_USE_DEFAULT_VAL)
    {
        phy->calib.rpt_sx_range_cal.vco_min[SX_RX] = 6300000000ULL;
        phy->calib.rpt_sx_range_cal.vco_min[SX_TX] = 6300000000ULL;
        phy->calib.rpt_sx_range_cal.fvco_index_min = 127;
        phy->calib.rpt_sx_range_cal.fvco_iptat_min = 0xFF;
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_calib (gc080x_phy_t * phy, ena_e only_1bw)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t       bw_index   ;
    int8_t        ret        ;

    // sx range cal
    {
        START_TIME("proc_sx_range_cal");
        // set mode to FDD mode
        gc080x_sx_lo_init     (phy->dev_handle, 2                          );
        // sx_range_cal
        ret = proc_sx_range_cal(phy);
        CHECK_RETURN(ret," ");
        END_TIME(" ");

        // get curr temperature
        gc080x_auxadc_rst(phy->dev_handle, AUXADC1);
        gc080x_auxadc_rst(phy->dev_handle, AUXADC2);
        gc080x_efuse_chip_temper_coef_read(phy->dev_handle,&phy->status.temper_coe);
        phy->status.temper = gc080x_testmux_temp_get(phy->dev_handle,phy->status.chip_ver,phy->status.temper_coe);
        gc080x_print("  T is %d oC\n",phy->status.temper);
    }

    // tx_dac_cal
    {
        START_TIME("proc_tx_dac_cal");
        if(phy->config.cfg_calib.cfg_tx_dac_cal.calib_ena==CALIB_ENABLE)
        {
            ret = proc_dac_cal    (phy);
            CHECK_RETURN(ret," ");
        }
        END_TIME(" ");
    }

    uint8_t start_index;
    uint8_t end_index  ;
    if(only_1bw==ENA_ON)
    {
        start_index = phy->status.bw_index;
        end_index   = phy->status.bw_index;
    }
    else
    {
        start_index = 0;
        end_index   = phy->config.cfg_basic.bw_num-1;
    }

    for(bw_index=start_index;bw_index<=end_index;bw_index++)
    {
        DUMP_RPT_TAG_BW_INDEX();

        // tx_bw_cal
        {
            START_TIME("proc_tx_bw_cal");
            ret = proc_tx_bw_cal  (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"rx_bw_cal error");
        }

        // tx_dc_cal
        {
            START_TIME("proc_tx_dc_cal");
            ret = proc_tx_dc_cal  (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"tx_dc_cal error");
        }

        {
            // tx_iq_cal
            START_TIME("proc_tx_iq_cal");
            ret = proc_tx_iq_cal  (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"tx_iq_cal error");
        }

        {
            // tx_lol_cal
            START_TIME("proc_tx_lol_cal");
            ret = proc_tx_lol_cal (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"tx_lol_cal error");
        }

    }

    for(bw_index=0;bw_index<phy->config.cfg_basic.bw_num;bw_index++)
    {
        {
            // rx_imb_cal
            START_TIME("proc_rx_imb_cal");
            ret = proc_rx_imb_cal  (phy,bw_index);
            CHECK_RETURN(ret," ");
            END_TIME(" ");
        }

        {
            // rx_bw_cal
            START_TIME("proc_rx_bw_cal");
            ret = proc_rx_bw_cal  (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"rx_bw_cal error");
        }

        {
            // rx_dc_cal
            START_TIME("proc_rx_dc_cal");
            ret = proc_rx_dc_cal  (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"rx_dc_cal error");
        }

        {
            // rx_iq_cal
            START_TIME("proc_rx_iq_cal");
            ret = proc_rx_iq_cal  (phy,bw_index);
            END_TIME(" ");
            CHECK_RETURN(ret,"rx_iq_cal error");
        }
    }

    FUNC_QUIT();
    return 0 ;
}

void fn_calc_sx_fast_lock_cfg_regs(sx_lock_fsm_cfg_t * cfg  , sts_sx_t * sts )
{
    uint64_t              rf_flo         = cfg->target_flo ;
    sx_fxo_twin_e         fxo_twin       = cfg->fxo_twin   ;
    uint8_t               lo_div         ;
    uint64_t              fvco_freq      ;
    uint8_t               fvco_index     ;
    ena_e                 frac_mmd       ;

    /* calc lo_div */
    lo_div     = fn_calc_lo_div(cfg->fvco_min, rf_flo);

    /* calc fvco freq */
    fvco_freq  = rf_flo << ((uint64_t)lo_div);

    /* calc mmd */
    frac_mmd = fn_sx_mmd_calc        (cfg->ref_freq, fvco_freq , sts->mmd_set);

    /* calc tcnt target */
    fn_sx_fcal_tcnt_calc  (rf_flo   , cfg->dev_freq, FCAL_DIV_4, fxo_twin     ,lo_div      ,sts->fcal_tcnt);

    /* calc fvco config index and sx_config [10] val */
    fvco_index = fn_sx_band_index_calc (  fvco_freq   );
    if(cfg->sx_fsm_mode==FAST_LOCK)
    {
        fn_sx_band_reg_calc(cfg->ref_freq , fvco_index,sts->sx_config);
    }

    /* update result to sts */
    sts->vco_freq   = fvco_freq      ;
    sts->lo_freq    = cfg->target_flo;
    sts->scap       = 0              ;
    sts->twin       = cfg->fxo_twin  ;
    sts->tsu        = cfg->fxo_tsu   ;
    sts->frac_mmd   = frac_mmd       ;
    sts->flag_use_sw_cal  =  0       ;
    sts->fc_ena     = ENA_OFF        ;
    sts->lo_div     = lo_div         ;
    sts->fvco_index = fvco_index     ;

}

int8_t proc_fastlock_sx_prepare(gc080x_phy_t * phy , sx_lock_fsm_cfg_t * cfg ,sts_sx_t * sts)
{
    FUNC_ENTER();
    FUNC_PRINT();
    fn_calc_sx_fast_lock_cfg_regs(cfg, sts);
    sts->sx_config[6] = fn_fvco_iptat_calc(sts->fvco_index,cfg->fvco_index_min,cfg->fvco_iptat_min,cfg->temper);
    /* actually reg set happen*/
    gc080x_sx_fast_lock_regs_set(phy->dev_handle , cfg->sx_sel , sts , &phy->status.sts_sx[cfg->sx_sel]);
    //gc080x_sx_fast_lock_regs_set(phy , cfg->sx_sel , sts , NULL);
    FUNC_QUIT();
    return 0;
}

void fn_calc_rx_fast_lock_cfg_regs(uint8_t lo_div, rx_fast_lock_cfg_regs * rx_regs)
{
    FUNC_ENTER();
    FUNC_PRINT();
    rx_regs->rx_band_reg[0] = lo_div-1;
    rx_regs->rx_band_reg[1] = 0x0C;
    rx_regs->rx_band_reg[2] = 0x20;
    FUNC_QUIT();
}

void proc_fastlock_rx_prepare(gc080x_phy_t * phy ,  sts_sx_t * new_sts_sx)
{
    FUNC_ENTER();
    FUNC_PRINT();
    rx_fast_lock_cfg_regs new_regs    ;
    sx_sel_e              sx_sel      ;
    uint8_t               lo_div_old  ;
    uint8_t               lo_div_new  ;
    uint8_t               lut_val[4]  ;
    uint16_t              lut_addr    ;

    uint8_t lo_num = get_lo_number(phy->config.cfg_basic.mode,phy->config.cfg_advance.lo_hybrid_mode);
    sx_sel = (lo_num==2)?SX_RX:SX_TX;

    lo_div_old = phy->status.sts_sx[sx_sel].lo_div;
    lo_div_new = new_sts_sx->lo_div;

    if(lo_div_new!=lo_div_old)
    {
        fn_calc_rx_fast_lock_cfg_regs(lo_div_new,&new_regs);
        lut_addr = 12; // BAND_INDEX = 0
        lut_val[0] = new_regs.rx_band_reg[0];
        lut_val[1] = new_regs.rx_band_reg[1];
        lut_val[2] = new_regs.rx_band_reg[2];
        lut_val[3] = new_regs.rx_band_reg[0];
        gc080x_lut_word_set(phy->dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    }
    FUNC_QUIT();
}

void fn_calc_tx_fast_lock_cfg_regs(uint64_t tx_lo, uint64_t tx_fvco_min, uint8_t lo_div, tx_fast_lock_cfg_regs * tx_regs)
{
    FUNC_ENTER();
    FUNC_PRINT();
    fn_calc_tx_band_regs(tx_lo,tx_fvco_min,&tx_regs->tx_band_reg[2]);
    tx_regs->tx_band_reg[0] = (lo_div>=2)?0x7:0x4;
    tx_regs->tx_band_reg[1] = (lo_div-1);
    FUNC_QUIT();
}

void proc_fastlock_tx_prepare(gc080x_phy_t * phy ,  sts_sx_t * new_sts_sx)
{
    FUNC_ENTER();
    FUNC_PRINT();
    ena_e tx_ena[2];
    tx_fast_lock_cfg_regs old_regs;
    tx_fast_lock_cfg_regs new_regs;

    mode_to_tx_enable(phy->config.cfg_basic.mode,tx_ena);
    fn_calc_tx_fast_lock_cfg_regs(phy->status.sts_sx[SX_TX].lo_freq,phy->calib.rpt_sx_range_cal.vco_min[SX_TX],phy->status.sts_sx[SX_TX].lo_div,&old_regs);
    fn_calc_tx_fast_lock_cfg_regs(              new_sts_sx->lo_freq,phy->calib.rpt_sx_range_cal.vco_min[SX_TX],              new_sts_sx->lo_div,&new_regs);

    //gc080x_print("old lo_div is %d\n",phy->status.sts_sx[SX_TX].lo_div);
    //gc080x_print("new lo_div is %d\n",              new_sts_sx->lo_div);

    uint16_t lut_cnt = 0;
    uint16_t lut_addr;
    uint8_t  lut_val_new[4];
    uint8_t  lut_val_old[4];
    for(lut_cnt=0;lut_cnt<6;lut_cnt++)
    {
        lut_val_new[0] = new_regs.tx_band_reg[lut_cnt*4+0];
        lut_val_new[1] = new_regs.tx_band_reg[lut_cnt*4+1];
        lut_val_new[2] = new_regs.tx_band_reg[lut_cnt*4+2];
        lut_val_new[3] = new_regs.tx_band_reg[lut_cnt*4+3];

        lut_val_old[0] = old_regs.tx_band_reg[lut_cnt*4+0];
        lut_val_old[1] = old_regs.tx_band_reg[lut_cnt*4+1];
        lut_val_old[2] = old_regs.tx_band_reg[lut_cnt*4+2];
        lut_val_old[3] = old_regs.tx_band_reg[lut_cnt*4+3];

        if(
                lut_val_new[0]!=lut_val_old[0] ||
                lut_val_new[1]!=lut_val_old[1] ||
                lut_val_new[2]!=lut_val_old[2] ||
                lut_val_new[3]!=lut_val_old[3]
          )
        {

            if(tx_ena[TRX_CHN1]==ENA_ON)
            {
                lut_addr = lut_cnt;
                gc080x_lut_word_set(phy->dev_handle,TRX_BAND_LUT,lut_addr,lut_val_new);
                gc080x_print("write 0x%03x : 0x%02x 0x%02x 0x%02x 0x%02x\n",lut_addr,lut_val_new[0],lut_val_new[1],lut_val_new[2],lut_val_new[3]);
            }
            if(tx_ena[TRX_CHN2]==ENA_ON)
            {
                lut_addr = lut_cnt + 6;
                gc080x_lut_word_set(phy->dev_handle,TRX_BAND_LUT,lut_addr,lut_val_new);
            }
        }
    }
    FUNC_QUIT();
}

int8_t proc_fastlock_2lo_config(gc080x_phy_t * phy, sx_fsm_mode_e sx_fsm_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(sx_fsm_mode==FAST_LOCK)
    {
        gc080x_sx_band_reg_get(phy->dev_handle,SX_RX,phy->status.sts_sx[SX_RX].sx_config);
        gc080x_sx_band_reg_get(phy->dev_handle,SX_TX,phy->status.sts_sx[SX_TX].sx_config);
    }
    else
    {
        gc080x_sx_scap_sel        (phy->dev_handle, SX_RX  , FROM_HW_FCAL);
        gc080x_sx_scap_sel        (phy->dev_handle, SX_TX  , FROM_HW_FCAL);
    }
    gc080x_ensm_state_cfg         (phy->dev_handle, sx_fsm_mode);

    /* main lut */
    cfg_mainlut_t cfg_mainlut;
    cfg_mainlut.chip_mode           =  phy->config.cfg_basic.mode;
    cfg_mainlut.lo_hybrid_mode      =  phy->config.cfg_advance.lo_hybrid_mode;
    cfg_mainlut.sx_sw_fcal          =  (sx_fsm_mode==FAST_LOCK) ? ENA_ON : ENA_OFF;
    cfg_mainlut.sx_fc_on            =  (ena_e)((phy->status.sts_sx[SX_RX].fc_ena==ENA_ON) || (phy->status.sts_sx[SX_TX].fc_ena==ENA_ON));
    cfg_mainlut.tx_port  [TRX_CHN1] =  phy->config.cfg_basic.tx_port[TRX_CHN1];
    cfg_mainlut.tx_port  [TRX_CHN2] =  phy->config.cfg_basic.tx_port[TRX_CHN2];
    gc080x_lut_mainlut_quick_set  (phy->dev_handle , &cfg_mainlut);

    // update config
    phy->config.cfg_advance.sx_fsm_fcal_mode = sx_fsm_mode;

    FUNC_QUIT();
    return 0;
}

int8_t proc_fastlock_1lo_config(gc080x_phy_t * phy, sx_fsm_mode_e sx_fsm_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(sx_fsm_mode==FAST_LOCK)
    {
        gc080x_sx_band_reg_get(phy->dev_handle,SX_TX,phy->status.sts_sx[SX_TX].sx_config);
    }
    gc080x_ensm_state_cfg         (phy->dev_handle, sx_fsm_mode);

    /* main lut */
    cfg_mainlut_t cfg_mainlut;
    cfg_mainlut.chip_mode           =  phy->config.cfg_basic.mode;
    cfg_mainlut.lo_hybrid_mode      =  phy->config.cfg_advance.lo_hybrid_mode;
    cfg_mainlut.sx_sw_fcal          =  (sx_fsm_mode==FAST_LOCK) ? ENA_ON : ENA_OFF;
    cfg_mainlut.sx_fc_on            =  (ena_e)((phy->status.sts_sx[SX_RX].fc_ena==ENA_ON) || (phy->status.sts_sx[SX_TX].fc_ena==ENA_ON));
    cfg_mainlut.tx_port[TRX_CHN1]   = phy->config.cfg_basic.tx_port[TRX_CHN1];
    cfg_mainlut.tx_port[TRX_CHN2]   = phy->config.cfg_basic.tx_port[TRX_CHN2];
    gc080x_lut_mainlut_quick_set  (phy->dev_handle , &cfg_mainlut);

    // update config
    phy->config.cfg_advance.sx_fsm_fcal_mode = sx_fsm_mode;

    FUNC_QUIT();
    return 0;
}

int8_t proc_fastlock_2lo_prepare(gc080x_phy_t * phy, uint64_t rx_lo, uint64_t tx_lo)
{
    FUNC_ENTER();
    FUNC_PRINT();
    sx_lock_fsm_cfg_t  cfg_sxtx;
    sx_lock_fsm_cfg_t  cfg_sxrx;
    sts_sx_t           sts_sxtx;
    sts_sx_t           sts_sxrx;
    int8_t             ret = 0;

    memcpy(&sts_sxtx,&phy->status.sts_sx[SX_TX],sizeof(sts_sx_t));
    memcpy(&sts_sxrx,&phy->status.sts_sx[SX_RX],sizeof(sts_sx_t));

    cfg_sxtx.chip_ver       = phy->status.chip_ver                                      ;
    cfg_sxtx.dev_freq       = phy->config.cfg_basic.dev_freq                            ;
    cfg_sxtx.ref_freq       = phy->status.ref_freq                                      ;
    cfg_sxtx.fvco_min       = phy->calib.rpt_sx_range_cal.vco_min[SX_TX]                ;
    cfg_sxtx.fxo_tsu        = (sx_fxo_tsu_e) FXO_TSU_SET                                ;
    cfg_sxtx.fxo_twin       = (sx_fxo_twin_e) FXO_TWIN_SET                              ;
    cfg_sxtx.scap_known     = 0                                                         ;
    cfg_sxtx.sx_fsm_mode    = phy->config.cfg_advance.sx_fsm_fcal_mode                  ;
    cfg_sxtx.sx_sel         = SX_TX                                                     ;
    cfg_sxtx.target_flo     = tx_lo                                                     ;
    cfg_sxtx.temper         = phy->status.temper                                        ;
    cfg_sxtx.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min                ;
    cfg_sxtx.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min                ;
    cfg_sxrx.chip_ver       = phy->status.chip_ver                                      ;
    cfg_sxrx.dev_freq       = phy->config.cfg_basic.dev_freq                            ;
    cfg_sxrx.ref_freq       = phy->status.ref_freq                                      ;
    cfg_sxrx.fvco_min       = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]                ;
    cfg_sxrx.fxo_tsu        = (sx_fxo_tsu_e) FXO_TSU_SET                                ;
    cfg_sxrx.fxo_twin       = (sx_fxo_twin_e) FXO_TWIN_SET                              ;
    cfg_sxrx.scap_known     = 0                                                         ;
    cfg_sxrx.sx_fsm_mode    = phy->config.cfg_advance.sx_fsm_fcal_mode                  ;
    cfg_sxrx.sx_sel         = SX_RX                                                     ;
    cfg_sxrx.target_flo     = rx_lo                                                     ;
    cfg_sxrx.temper         = phy->status.temper                                        ;
    cfg_sxrx.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min                ;
    cfg_sxrx.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min                ;
    proc_fastlock_sx_prepare(phy,&cfg_sxtx,&sts_sxtx)                                   ;
    proc_fastlock_sx_prepare(phy,&cfg_sxrx,&sts_sxrx)                                   ;
    proc_fastlock_rx_prepare(phy,&sts_sxrx)                                             ;
    proc_fastlock_tx_prepare(phy,&sts_sxtx)                                             ;

    memcpy(&phy->status.sts_sx[SX_TX],&sts_sxtx,sizeof(sts_sx_t))                       ;
    memcpy(&phy->status.sts_sx[SX_RX],&sts_sxrx,sizeof(sts_sx_t))                       ;
    phy->status.sts_sx[SX_TX].manual_ena = ENA_OFF                                      ;
    phy->status.sts_sx[SX_TX].trx_sel    = TX_DIR                                       ;
    phy->status.sts_sx[SX_TX].scap_sel   = FROM_SPI                                     ;

    phy->status.sts_sx[SX_RX].manual_ena = ENA_OFF                                      ;
    phy->status.sts_sx[SX_RX].trx_sel    = RX_DIR                                       ;
    phy->status.sts_sx[SX_RX].scap_sel   = FROM_SPI                                     ;

    FUNC_QUIT();
    return ret;
}

int8_t proc_fastlock_1lo_prepare(gc080x_phy_t * phy,uint64_t rf_lo)
{
    FUNC_ENTER();
    FUNC_PRINT();
    sx_lock_fsm_cfg_t  cfg_sxtx;
    sts_sx_t           sts_sxtx;
    int8_t             ret = 0 ;

    memcpy(&sts_sxtx,&phy->status.sts_sx[SX_TX],sizeof(sts_sx_t));

    cfg_sxtx.chip_ver       = phy->status.chip_ver                      ;
    cfg_sxtx.dev_freq       = phy->config.cfg_basic.dev_freq            ;
    cfg_sxtx.ref_freq       = phy->status.ref_freq                      ;
    cfg_sxtx.fvco_min       = phy->calib.rpt_sx_range_cal.vco_min[SX_TX];
    cfg_sxtx.fxo_tsu        = (sx_fxo_tsu_e ) FXO_TSU_SET               ;
    cfg_sxtx.fxo_twin       = (sx_fxo_twin_e) FXO_TWIN_SET              ;
    cfg_sxtx.scap_known     = 0                                         ;
    cfg_sxtx.sx_fsm_mode    = phy->config.cfg_advance.sx_fsm_fcal_mode  ;
    cfg_sxtx.sx_sel         = SX_TX                                     ;
    cfg_sxtx.target_flo     = rf_lo                                     ;
    cfg_sxtx.temper         = phy->status.temper                        ;
    cfg_sxtx.fvco_index_min = phy->calib.rpt_sx_range_cal.fvco_index_min;
    cfg_sxtx.fvco_iptat_min = phy->calib.rpt_sx_range_cal.fvco_iptat_min;

    proc_fastlock_sx_prepare(phy,&cfg_sxtx,&sts_sxtx)                   ;
    proc_fastlock_tx_prepare(phy,&sts_sxtx)                             ;

    memcpy(&phy->status.sts_sx[SX_TX],&sts_sxtx,sizeof(sts_sx_t))       ;

    phy->status.sts_sx[SX_TX].manual_ena = ENA_OFF                      ;
    phy->status.sts_sx[SX_TX].trx_sel    = TX_DIR                       ;
    phy->status.sts_sx[SX_TX].scap_sel   = FROM_SPI                     ;

    FUNC_QUIT();
    return ret;
}

int8_t proc_fastlock_2lo_active(gc080x_phy_t * phy, ena_e sx_rx_act, ena_e sx_tx_act)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_handle_t dev_handle = phy->dev_handle;
    // RX LO
    if(phy->config.cfg_advance.sx_fsm_fcal_mode==FAST_LOCK)
    {
        if(sx_rx_act==ENA_ON)
        {
            gc080x_spi_set(dev_handle,0x634,0x04);
            gc080x_spi_set(dev_handle,0x620,0x3F);
            gc080x_spi_set(dev_handle,0x00E,0xDE);
            gc080x_spi_set(dev_handle,0x61F,0x1F);
            gc080x_spi_set(dev_handle,0x61E,0x12);
            gc080x_spi_set(dev_handle,0x61E,0x16);

            gc080x_us_delay(100);
            gc080x_spi_set(dev_handle,0x61E,0x12);
            gc080x_spi_set(dev_handle,0x61F,0x9F);

            gc080x_us_delay(500);
            gc080x_spi_set(dev_handle,0x00E,0xCE);
            gc080x_spi_set(dev_handle,0x634,0x00);
        }

        // TX LO
        if(sx_tx_act==ENA_ON)
        {
            gc080x_spi_set(dev_handle,0x64D,0x04);
            gc080x_spi_set(dev_handle,0x019,0xDE);
            gc080x_spi_set(dev_handle,0x638,0x1F);
            gc080x_spi_set(dev_handle,0x637,0x12);
            gc080x_spi_set(dev_handle,0x637,0x16);

            gc080x_us_delay(100);
            gc080x_spi_set(dev_handle,0x637,0x12);
            gc080x_spi_set(dev_handle,0x638,0x9F);

            gc080x_us_delay(500);
            gc080x_spi_set(dev_handle,0x019,0xCE);
            gc080x_spi_set(dev_handle,0x64D,0x00);
        }
    }

    FUNC_QUIT();
    return 0;
}

int8_t proc_fastlock_1lo_active(gc080x_phy_t * phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_handle_t dev_handle = phy->dev_handle;

    gc080x_spi_set(dev_handle,0x64D,0x04);
    gc080x_spi_set(dev_handle,0x019,0xDE);
    gc080x_spi_set(dev_handle,0x638,0x1F);
    gc080x_spi_set(dev_handle,0x637,0x12);
    gc080x_spi_set(dev_handle,0x637,0x16);

    gc080x_us_delay(100);
    gc080x_spi_set(dev_handle,0x637,0x12);
    gc080x_spi_set(dev_handle,0x638,0x9F);

    gc080x_us_delay(500);
    gc080x_spi_set(dev_handle,0x019,0xCE);
    gc080x_spi_set(dev_handle,0x64D,0x00);
    FUNC_QUIT();
    return 0;
}

int8_t proc_band_switch_sx_config( gc080x_phy_t *phy  , ena_e force_rg_align)
{
    FUNC_ENTER();
    FUNC_PRINT();    

    sx_lock_fsm_cfg_t  sx_fsm_cfg;
    sx_lock_man_cfg_t  sx_man_cfg;
    uint8_t            lo_num    ;
    int8_t             ret = 0   ;

    lo_num = get_lo_number(phy->config.cfg_basic.mode, phy->config.cfg_advance.lo_hybrid_mode );
    gc080x_sx_lo_init(phy->dev_handle,lo_num);

    // update ivco_pat based on temperature

    // detemin sx_fc_on need open or not
    ena_e sx_fc_en;
    if(phy->config.cfg_advance.sx_fc_mode==SX_FC_MODE_AUTO)
    {
        sx_fc_en = fn_sx_fc_on_calc(phy->config.cfg_basic.tx_flo_hz,phy->calib.rpt_sx_range_cal.vco_min[SX_TX]);
        if(lo_num==2 && sx_fc_en==ENA_OFF)
        {
            sx_fc_en  |= fn_sx_fc_on_calc(phy->config.cfg_basic.rx_flo_hz,phy->calib.rpt_sx_range_cal.vco_min[SX_RX]);
        }
    }
    else if (phy->config.cfg_advance.sx_fc_mode == SX_FC_MODE_FORCE_ON)
    {
        sx_fc_en = ENA_ON;
    }
    else
    {
        sx_fc_en = ENA_OFF;
    }

    gc080x_print("sx_fc_en = %d\n",sx_fc_en);
    if(sx_fc_en==ENA_OFF)
    {
        gc080x_cm_vio_bypass_set      (phy->dev_handle, ENA_OFF       );
        gc080x_sx_vco_vb_0p8V_set     (phy->dev_handle, 2             );
        //gc080x_sx_ivco_fc_reg_en      (phy->dev_handle, SX_TX,ENA_OFF );   //ivco fc should be on all the time // re-open @ 260330
        //gc080x_sx_ivco_fc_reg_en      (phy->dev_handle, SX_RX,ENA_OFF );   //ivco fc should be on all the time // re-open @ 260330
        gc080x_sx_vco_bias_fc_reg_ena (phy->dev_handle, ENA_OFF       );

        gc080x_sx_ivco_fc_lut_en      (phy->dev_handle, SX_TX,ENA_OFF );
        gc080x_sx_ivco_fc_lut_en      (phy->dev_handle, SX_RX,ENA_OFF );
        gc080x_sx_vco_bias_fc_lut_ena (phy->dev_handle, ENA_OFF       );

        phy->status.sts_sx[SX_RX].fc_ena = ENA_OFF;
        phy->status.sts_sx[SX_TX].fc_ena = ENA_OFF;
    }
    else
    {
        gc080x_cm_vio_bypass_set      (phy->dev_handle, ENA_ON        );
        gc080x_sx_vco_vb_0p8V_set     (phy->dev_handle, 3             );
        //gc080x_sx_ivco_fc_reg_en      (phy->dev_handle, SX_TX,ENA_ON  );     //ivco fc should be on all the time
        //gc080x_sx_ivco_fc_reg_en      (phy->dev_handle, SX_RX,ENA_ON  );     //ivco fc should be on all the time
        gc080x_sx_vco_bias_fc_reg_ena (phy->dev_handle, ENA_ON        );

        gc080x_sx_ivco_fc_lut_en      (phy->dev_handle, SX_TX,ENA_ON  );
        gc080x_sx_ivco_fc_lut_en      (phy->dev_handle, SX_RX,ENA_ON  );
        gc080x_sx_vco_bias_fc_lut_ena (phy->dev_handle, ENA_ON        );

        phy->status.sts_sx[SX_RX].fc_ena = ENA_ON;
        phy->status.sts_sx[SX_TX].fc_ena = ENA_ON;
    }

    ena_e sx_man_lock_ena;
    sx_man_lock_ena = (force_rg_align==ENA_ON || phy->config.cfg_advance.sx_fsm_fcal_mode == FAST_LOCK)? ENA_ON:ENA_OFF;

    gc080x_efuse_chip_temper_coef_read(phy->dev_handle,&phy->status.temper_coe);
    phy->status.temper = gc080x_testmux_temp_get(phy->dev_handle,phy->status.chip_ver,phy->status.temper_coe);
    gc080x_print("temper is %d\n",phy->status.temper);

    if(sx_man_lock_ena==ENA_ON)
    {
        sx_man_cfg.chip_ver                    = phy->status.chip_ver                          ;
        sx_man_cfg.ref_freq                    = phy->status.ref_freq                          ;
        sx_man_cfg.dev_freq                    = phy->config.cfg_basic.dev_freq                ;
        sx_man_cfg.fcal_type                   = FCAL_HW_SW                                    ;
        sx_man_cfg.fcal_sw_cfg.scap_cnt        = 33                                            ;
        sx_man_cfg.fcal_sw_cfg.scap_max        = 2048                                          ;
        sx_man_cfg.fcal_sw_cfg.scap_min        = 0                                             ;
        sx_man_cfg.lock_check                  = ENA_ON                                        ;
        sx_man_cfg.lock_det_cfg.vol_high_limit = 750                                           ;
        sx_man_cfg.lock_det_cfg.vol_low_limit  = 250                                           ;
        sx_man_cfg.temper                      = phy->status.temper                            ;
        sx_man_cfg.fvco_index_min              = phy->calib.rpt_sx_range_cal.fvco_index_min    ;
        sx_man_cfg.fvco_iptat_min              = phy->calib.rpt_sx_range_cal.fvco_iptat_min    ;
    }

    sx_fsm_cfg.chip_ver         = phy->status.chip_ver                                         ;
    sx_fsm_cfg.dev_freq         = phy->config.cfg_basic.dev_freq                               ;
    sx_fsm_cfg.ref_freq         = phy->status.ref_freq                                         ;
    sx_fsm_cfg.sx_fsm_mode      = phy->config.cfg_advance.sx_fsm_fcal_mode                     ;
    sx_fsm_cfg.temper           = phy->status.temper                                           ;
    sx_fsm_cfg.fvco_index_min   = phy->calib.rpt_sx_range_cal.fvco_index_min                   ;
    sx_fsm_cfg.fvco_iptat_min   = phy->calib.rpt_sx_range_cal.fvco_iptat_min                   ;

    if(lo_num==2)
    {
        if(sx_man_lock_ena==ENA_ON)
        {
#if CHIP_CFG_USE_V23 == 1
            if(phy->config.cfg_advance.sx_fsm_fcal_mode == FAST_LOCK)
            {
                //sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                         ;
                sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                           ;
                sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                             ;
            }
            else
            {
                 sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                          ;
                 sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                            ;
            }
#else
            sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                               ;
            sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                                 ;
#endif
            sx_man_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_TX]                 ;
            sx_man_cfg.target_flo = phy->config.cfg_basic.tx_flo_hz                            ;
            sx_man_cfg.sx_sel     = SX_TX                                                      ;

            // modify @V0.0.10, because sxtx will unlock at last lock.
            // add this relock code will solve this problem .
            // infact need further debug
            int8_t try_cnt;
            for(try_cnt=0;try_cnt<2;try_cnt++)
            {
                ret = gc080x_sx_lock(phy->dev_handle,&sx_man_cfg,&phy->status.sts_sx[SX_TX]);
                //gc080x_print("sxtx scap is %d\n",phy->status.sts_sx[SX_TX].scap);
            }
            CHECK_RETURN(ret," ");
        }

        sx_fsm_cfg.fxo_twin   = sx_man_cfg.fxo_twin;
        sx_fsm_cfg.fxo_tsu    = sx_man_cfg.fxo_tsu ;
        sx_fsm_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_TX];
        sx_fsm_cfg.target_flo = phy->config.cfg_basic.tx_flo_hz;
        sx_fsm_cfg.sx_sel     = SX_TX;
        gc080x_sx_lock_ensm_cfg(phy->dev_handle,&sx_fsm_cfg,&phy->status.sts_sx[SX_TX]);

        if(sx_man_lock_ena==ENA_ON)
        {
#if CHIP_CFG_USE_V23 == 1
            if(phy->config.cfg_advance.sx_fsm_fcal_mode == FAST_LOCK)
            {
                //sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                   ;
                sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                  ;
                sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                   ;
            }
            else
            {
                sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                  ;
                sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                   ;
            }
#else
            sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                   ;
            sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                    ;
#endif
            sx_man_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_RX]        ;
            sx_man_cfg.target_flo = phy->config.cfg_basic.rx_flo_hz;
            sx_man_cfg.sx_sel     = SX_RX;

            int8_t try_cnt;
            for(try_cnt=0;try_cnt<2;try_cnt++)
            {
                gc080x_sx_lock(phy->dev_handle,&sx_man_cfg,&phy->status.sts_sx[SX_RX]);
                //gc080x_print("SCAP is %d\n",phy->status.sts_sx[SX_RX].scap);
            }

        }

        sx_fsm_cfg.fxo_twin   = sx_man_cfg.fxo_twin;
        sx_fsm_cfg.fxo_tsu    = sx_man_cfg.fxo_tsu ;
        sx_fsm_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_RX];
        sx_fsm_cfg.target_flo = phy->config.cfg_basic.rx_flo_hz;
        sx_fsm_cfg.sx_sel     = SX_RX;
        gc080x_sx_lock_ensm_cfg(phy->dev_handle,&sx_fsm_cfg,&phy->status.sts_sx[SX_RX]);
    }
    else
    {
        if(sx_man_lock_ena==ENA_ON)
        {
            sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                   ;
            sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                    ;
            sx_man_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_TX]        ;
            sx_man_cfg.target_flo = phy->config.cfg_basic.tx_flo_hz;
            sx_man_cfg.sx_sel     = SX_TX;
        }
        else
        {
            sx_man_cfg.fxo_twin   = (sx_fxo_twin_e) FXO_TWIN_SET                   ;
            sx_man_cfg.fxo_tsu    = (sx_fxo_tsu_e) FXO_TSU_SET                    ;
            sx_man_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_TX]        ;
            sx_man_cfg.target_flo = phy->config.cfg_basic.tx_flo_hz;
            sx_man_cfg.sx_sel     = SX_TX;
        }

        // modify @V0.0.10, liw because sxtx may unlock at last lock.
        // add this relock code will solve this problem .
        // infact need further debug

        int8_t try_cnt;
        for(try_cnt=0;try_cnt<10;try_cnt++)
        {
            ret = gc080x_sx_lock(phy->dev_handle,&sx_man_cfg,&phy->status.sts_sx[SX_TX]);
            //gc080x_print("scap is %d\n",phy->status.sts_sx[SX_TX].scap);
            if(ret==0)
            {
                break;
            }
        }
        CHECK_RETURN(ret," ");

        //gc080x_print("manual set scap = 80\n");
        //phy->status.sts_sx[SX_TX].scap = 80;

        sx_fsm_cfg.fxo_twin   = sx_man_cfg.fxo_twin;
        sx_fsm_cfg.fxo_tsu    = sx_man_cfg.fxo_tsu ;
        sx_fsm_cfg.fvco_min   = phy->calib.rpt_sx_range_cal.vco_min[SX_TX];
        sx_fsm_cfg.target_flo = phy->config.cfg_basic.tx_flo_hz;
        sx_fsm_cfg.sx_sel     = SX_TX;
        gc080x_sx_lock_ensm_cfg(phy->dev_handle,&sx_fsm_cfg,&phy->status.sts_sx[SX_TX]);
    }

    FUNC_QUIT();

    return ret;
}

int8_t proc_band_switch_rx_config( gc080x_phy_t *phy , ena_e force_rg_align)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t    ret       = 0;
    trx_chn_e chn         ;
    uint8_t   bw_index    ;
    ena_e     rx_ena[2]   ;
    uint8_t   lut_bw_index;

    mode_to_rx_enable ( phy->config.cfg_basic.mode,rx_ena);

    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        if(rx_ena[chn]==ENA_ON)
        {
            // rx band
            gc080x_rx_band_lut_set(phy->dev_handle,chn,BAND_TYPE_0);

            // rx port set
            gc080x_rx_fe_port_fsm_set (phy->dev_handle, chn,  phy->config.cfg_basic.rx_port[chn] , rx_ena[chn]);

            // rx gain set
            gc080x_rx_gctrl_cfg_set   (phy->dev_handle, chn, &phy->config.cfg_basic.rx_gctrl_cfg);
            if(force_rg_align==ENA_ON)
            {
                uint8_t lmt_index;
                uint8_t lpf_index;
                if(phy->config.cfg_basic.rx_gctrl_cfg.basic.cfg_gain_table_mode == RX_GCTRL_FULL_TABLE)
                {
                    if(phy->config.cfg_basic.rx_gctrl_cfg.gain_full.content!=NULL)
                    {
                        uint8_t table_val = phy->config.cfg_basic.rx_gctrl_cfg.gain_full.content[phy->config.cfg_basic.rx_gctrl_cfg.gain_full.init_index];
                        lmt_index = (table_val >> 4)&0x7;
                          lpf_index = (table_val     )&0xF;
                    }
                    else
                    {
                          lmt_index = phy->config.cfg_basic.rx_gctrl_cfg.gain_full.init_index /6;
                          if(lmt_index>5)
                                lmt_index = 5;
                          lpf_index = phy->config.cfg_basic.rx_gctrl_cfg.gain_full.init_index - 6*lmt_index;
                    }
                }
                else
                {
                    lmt_index = 5-(uint8_t)phy->config.cfg_basic.rx_gctrl_cfg.gain_split.cfg_split_init_lmt_index;
                    lpf_index = 12-(uint8_t)phy->config.cfg_basic.rx_gctrl_cfg.gain_split.cfg_split_init_lpf_index;
                }
                gc080x_rx_fe_gain_port_set(phy->dev_handle, chn, phy->config.cfg_basic.rx_port[chn], (rxfe_gain_e)lmt_index);
                gc080x_rx_bbf_gain_reg_set(phy->dev_handle, chn, (bbf_gain_e)lpf_index);
            }
        }

        for(bw_index=0;bw_index<phy->config.cfg_basic.bw_num;bw_index++)
        {
            lut_bw_index = g_bw_list[bw_index];
            if(((rx_ena[TRX_CHN1]==ENA_ON || rx_ena[TRX_CHN2]==ENA_ON))&&chn==TRX_CHN1)
            {
                gc080x_adc_clk_div_lut_set(phy->dev_handle,(uint8_t)lut_bw_index, phy->status.sts_bw[bw_index].adc_div_ratio);
            }

            if(gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) < 0)
            {
                ret = gc080x_rx_bw_lut_set(
                         phy->dev_handle                                                ,
                         chn                                                            ,
                         (uint8_t)lut_bw_index                                        ,
                         NB_FREQ_1MHZ,
                         &(phy->calib.rpt_rx_bw_cal[chn][bw_index])
                     );
            }
            else
            {
                ret = gc080x_rx_bw_lut_set(
                    phy->dev_handle                                                     ,
                    chn                                                                 ,
                    (uint8_t)lut_bw_index                                            ,
                    phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz,
                    &(phy->calib.rpt_rx_bw_cal[chn][bw_index])
                );
            }
            CHECK_RETURN(ret," ");

            gc080x_rx_dc_cal_lut_set(
                phy->dev_handle                                                ,
                chn                                                            ,
                phy->config.cfg_basic.rx_port[chn]                             ,
                &(phy->calib.rpt_rx_dc_cal[chn][bw_index])
            );

            //if(phy->config.cfg_basic.bw_cfg[bw_index].rx1_fir_coeff!=NULL)
            //{
            //    memcpy(fir_coeff,phy->config.cfg_basic.bw_cfg[bw_index].rx1_fir_coeff,64*sizeof(int16_t));
            //}

            if(phy->config.cfg_basic.bw_cfg[bw_index].rx_fir_coeff[chn]!=NULL)
            {
                gc080x_dflt_fir_coeff_lut_set(
                    phy->dev_handle                                                ,
                    chn                                                            ,
                    RX_DIR                                                         ,
                    (uint8_t)lut_bw_index                                       ,
                    phy->config.cfg_basic.bw_cfg[bw_index].rx_fir_coeff[chn]       ,
                    phy->config.cfg_basic.bw_cfg[bw_index].rx_fir_tap_n
                );
            }
            int16_t fdiq_imag[32];
            fn_rx_qec_fdiq_iqerr_to_word(
                        phy->calib.rpt_rx_iq_cal[chn][bw_index].mag_ratio,
                        phy->calib.rpt_rx_iq_cal[chn][bw_index].phg_error,
                        fdiq_imag
            );
            gc080x_rx_qec_fdiq_lut_set(
                phy->dev_handle,
                chn,
                (uint8_t)lut_bw_index,
                fdiq_imag
            );
        }
    }
    FUNC_QUIT();

    return ret;
}

int8_t proc_band_switch_tx_config( gc080x_phy_t *phy , ena_e force_rg_align)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t    ret = 0      ;
    trx_chn_e chn          ;
    ena_e     tx_ena[2]    ;
    uint8_t   bw_index     ;
    uint8_t   lut_bw_index ;
    uint8_t   index        ;

    mode_to_tx_enable ( phy->config.cfg_basic.mode,tx_ena);

    gc080x_tx_pa_index_set(phy->dev_handle,phy->config.cfg_basic.tx_gctrl_cfg.init_pa_index);
    gc080x_tx_bb_index_set(phy->dev_handle,phy->config.cfg_basic.tx_gctrl_cfg.init_bb_index);

    gc080x_dac_dc_force_en(phy->dev_handle,TRX_CHN1,SEL_I,ENA_OFF,0);
    gc080x_dac_dc_force_en(phy->dev_handle,TRX_CHN1,SEL_Q,ENA_OFF,0);
    gc080x_dac_dc_force_en(phy->dev_handle,TRX_CHN2,SEL_I,ENA_OFF,0);
    gc080x_dac_dc_force_en(phy->dev_handle,TRX_CHN2,SEL_Q,ENA_OFF,0);

    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        if(tx_ena[chn]==ENA_ON)
        {
            // tx port set
            gc080x_tx_port_lut_set(phy->dev_handle, chn , phy->config.cfg_basic.tx_port[chn], ENA_ON);
            // tx band register
            if(force_rg_align==ENA_ON)
            {
                gc080x_tx_band_reg_set(phy->dev_handle,chn,phy->config.cfg_basic.tx_flo_hz,phy->calib.rpt_sx_range_cal.vco_min[SX_TX]);
            }

            gc080x_tx_band_lut_set(phy->dev_handle,chn,BAND_TYPE_0,phy->config.cfg_basic.tx_flo_hz,phy->calib.rpt_sx_range_cal.vco_min[SX_TX]);

            uint8_t pa_index_list[9] ;
            for(index=0;index<9;index++)
            {
                pa_index_list[index] = index;
            }
            gc080x_tx_pa_gain_lut_set(phy->dev_handle,chn, BAND_TYPE_0,9,pa_index_list);

            uint8_t bb_index_list[25] ;
            for(index=0;index<25;index++)
            {
                bb_index_list[index] = index;
            }
            gc080x_tx_bb_gain_lut_set(phy->dev_handle,chn, BW_TYPE_0 , 25 , bb_index_list);
            gc080x_tx_bb_gain_lut_set(phy->dev_handle,chn, BW_TYPE_1 , 25 , bb_index_list);

            if(force_rg_align==ENA_ON)
            {
                gc080x_tx_pa_gain_reg_set(phy->dev_handle,chn,phy->config.cfg_basic.tx_gctrl_cfg.init_pa_index);
                gc080x_tx_bb_gain_reg_set(phy->dev_handle,chn,phy->config.cfg_basic.tx_gctrl_cfg.init_bb_index);
            }
            uint8_t bb_index;
            for(bb_index=0;bb_index<25;bb_index++)
            {
                gc080x_tx_dc_ofst_lut_set(
                    phy->dev_handle ,
                    chn             ,
                    BW_TYPE_0       ,
                    &phy->calib.rpt_tx_dc_cal[chn]
                );

                gc080x_tx_dc_ofst_lut_set(
                    phy->dev_handle ,
                    chn          ,
                    BW_TYPE_1    ,
                    &phy->calib.rpt_tx_dc_cal[chn]
                );
            }
        }

        for(bw_index=0;bw_index<phy->config.cfg_basic.bw_num;bw_index++)
        {
            lut_bw_index = g_bw_list[bw_index];
            if((tx_ena[TRX_CHN1]==ENA_ON || tx_ena[TRX_CHN2]==ENA_ON) && chn==TRX_CHN1)
            {
                gc080x_dac_clk_div_lut_set(phy->dev_handle,(uint8_t)lut_bw_index, phy->status.sts_bw[bw_index].dac_div_ratio);
            }

            if(tx_ena[chn]==ENA_ON)
            {
                uint8_t   tx_hbf_num    ;
                int16_t   fdiq_coeff[32];

                tx_hbf_num = fn_cal_hbf_num(phy->status.sts_bw[bw_index].tx_osr,ENA_ON);

                memset(fdiq_coeff,0,32*sizeof(int16_t));
                fdiq_coeff[16] = tx_qec_gain_calc(
                            chn==TRX_CHN1?
                                (phy->config.cfg_basic.tx_gctrl_cfg.init_dig_index_0):
                                (phy->config.cfg_basic.tx_gctrl_cfg.init_dig_index_1));

                gc080x_tx_qec_fdiq_lut_set(phy->dev_handle,chn,bw_index,fdiq_coeff);
                gc080x_tx_qec_gain_reg_set ( phy->dev_handle, chn,
                                                 chn==TRX_CHN1?
                                                 phy->config.cfg_basic.tx_gctrl_cfg.init_dig_index_0 :
                                                 phy->config.cfg_basic.tx_gctrl_cfg.init_dig_index_1 );

                gc080x_tx_qec_gain_lut_set ( phy->dev_handle, chn, bw_index,
                                                chn==TRX_CHN1?
                                                phy->config.cfg_basic.tx_gctrl_cfg.init_dig_index_0 :
                                                phy->config.cfg_basic.tx_gctrl_cfg.init_dig_index_1 );
                uint8_t  regs_val[15];

                ret = fn_caculate_tx_bandwidth_regs_val( phy->config.cfg_basic.mode , phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz  , regs_val);
                CHECK_RETURN(ret," ");
                regs_val[0] = phy->calib.rpt_tx_bw_cal[chn][bw_index].cbq  ;
                regs_val[1] = phy->calib.rpt_tx_bw_cal[chn][bw_index].cc1  ;
                regs_val[2] = phy->calib.rpt_tx_bw_cal[chn][bw_index].cc2  ;

                gc080x_tx_bw_lut_set(
                    phy->dev_handle            ,
                    chn                        ,
                    (uint8_t)lut_bw_index   ,
                    regs_val
                );

                if(phy->config.cfg_basic.bw_cfg[bw_index].tx_fir_coeff[chn]!=NULL)
                {
                    gc080x_dflt_fir_coeff_lut_set(
                        phy->dev_handle            ,
                        chn                        ,
                        TX_DIR                     ,
                        (uint8_t)lut_bw_index   ,
                        phy->config.cfg_basic.bw_cfg[bw_index].tx_fir_coeff[chn]  ,
                        phy->config.cfg_basic.bw_cfg[bw_index].tx_fir_tap_n);
                }
                ret = gc080x_dflt_tx_hbf_ena_lut_set(phy->dev_handle,chn,(uint8_t)lut_bw_index,tx_hbf_num);
                CHECK_RETURN(ret," ");
            }
        }
    }

    FUNC_QUIT();
    return ret;
}

int8_t proc_band_switch_dig_config(gc080x_phy_t *phy)
{
    FUNC_ENTER();
    FUNC_PRINT();

    cfg_mainlut_t cfg_mainlut      ;
    uint8_t       sx_config_val[10];
    ena_e         rx_ena       [ 2];
    ena_e         tx_ena       [ 2];
    uint8_t       fvco_index       ;
    uint8_t       fvco_iptat       ;
    void        * dev_handle       ;
    dev_handle = phy->dev_handle;

    gc080x_ensm_state_cfg         (dev_handle , phy->config.cfg_advance.sx_fsm_fcal_mode);
    gc080x_ensm_filter_auto_reset (dev_handle , ENA_OFF);
    gc080x_ensm_ctrl_mode_set     (dev_handle , phy->config.cfg_basic.ensm_ctrl_mode    );
    gc080x_ensm_tdd_mode_set      (dev_handle , mode_to_tdd_sel(phy->config.cfg_basic.mode));

    cfg_mainlut.chip_mode           =  phy->config.cfg_basic.mode;
    cfg_mainlut.lo_hybrid_mode      =  phy->config.cfg_advance.lo_hybrid_mode;
    cfg_mainlut.sx_sw_fcal          =  (phy->config.cfg_advance.sx_fsm_fcal_mode==FAST_LOCK) ? ENA_ON : ENA_OFF;
    cfg_mainlut.sx_fc_on            =  (ena_e)((phy->status.sts_sx[SX_RX].fc_ena==ENA_ON) || (phy->status.sts_sx[SX_TX].fc_ena==ENA_ON));
    cfg_mainlut.tx_port[TRX_CHN1]   = phy->config.cfg_basic.tx_port[TRX_CHN1];
    cfg_mainlut.tx_port[TRX_CHN2]   = phy->config.cfg_basic.tx_port[TRX_CHN2];
    gc080x_lut_mainlut_quick_set  (dev_handle , &cfg_mainlut);

    gc080x_rx_ip2_lut_set         (dev_handle );// rx ip2
    // get curr temperature
    gc080x_auxadc_rst(dev_handle, AUXADC1);
    gc080x_auxadc_rst(dev_handle, AUXADC2);
    gc080x_efuse_chip_temper_coef_read(dev_handle,&phy->status.temper_coe);
    phy->status.temper = gc080x_testmux_temp_get(dev_handle,phy->status.chip_ver,phy->status.temper_coe);
    gc080x_print("temerature of chip is %d\n",phy->status.temper);

    for(fvco_index=0;fvco_index<71;fvco_index++)
    {
        fn_sx_band_reg_calc(phy->status.ref_freq, fvco_index, sx_config_val);
        fvco_iptat = fn_fvco_iptat_calc(
                    fvco_index,
                    phy->calib.rpt_sx_range_cal.fvco_index_min,
                    phy->calib.rpt_sx_range_cal.fvco_iptat_min,
                    phy->status.temper);
        sx_config_val[6] = fvco_iptat;
        //gc080x_sx_ivco_ptat_lut_set(phy->dev_handle,SX_CFG_LUT_FREF_SMALL,fvco_index,fvco_iptat);
        gc080x_sx_band_lut_set(dev_handle, fvco_index, sx_config_val);
        //gc080x_print("fvco_index = %2d temper = %d, fvco_iptat = 0x%02x\n",fvco_index,phy->status.temper,fvco_iptat);
    }

    gc080x_dif_rst (dev_handle);
    gc080x_dif_init(
        dev_handle                    ,
        phy->config.cfg_basic.dig_if  ,
        phy->config.cfg_basic.mode
    );

    mode_to_tx_enable ( phy->config.cfg_basic.mode,tx_ena);
    mode_to_rx_enable ( phy->config.cfg_basic.mode,rx_ena);

    gc080x_ensm_chn_ena(dev_handle, RX_DIR, TRX_CHN1, rx_ena[0]);
    gc080x_ensm_chn_ena(dev_handle, RX_DIR, TRX_CHN2, rx_ena[1]);
    gc080x_ensm_chn_ena(dev_handle, TX_DIR, TRX_CHN1, tx_ena[0]);
    gc080x_ensm_chn_ena(dev_handle, TX_DIR, TRX_CHN2, tx_ena[1]);

    FUNC_QUIT();
    return 0;
}

int8_t proc_band_switch( gc080x_phy_t *phy , ena_e force_rg_align)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    // digital must set first , because main_lut maybe changed in the next actions.
    {
        //START_TIME("band dig setting");
        ret = proc_band_switch_dig_config  (phy);
        CHECK_RETURN(ret," ");
        //END_TIME("band dig setting");
    }

    {
        //START_TIME("band sx setting");
        ret = proc_band_switch_sx_config   (phy,force_rg_align);
        CHECK_RETURN(ret," ");
        //END_TIME("band sx setting");
    }

    {
        //START_TIME("band rx setting");
        ret = proc_band_switch_rx_config   (phy,force_rg_align);
        CHECK_RETURN(ret," ");
        //END_TIME("band rx setting");
    }

    {
        //START_TIME("band tx setting");
        ret = proc_band_switch_tx_config   (phy,force_rg_align);
        CHECK_RETURN(ret," ");
        //END_TIME("band tx setting");
    }

    FUNC_QUIT();

    return 0;
}

int8_t proc_bw_switch  (gc080x_phy_t * phy, uint8_t bw_index , ena_e force_rg_align)
{
    FUNC_ENTER();
    FUNC_PRINT();

    trx_chn_e chn             ;
    int8_t    ret = 0         ;
    uint8_t   trgt_bw_index   ;
    uint8_t   trgt_rx_osr     ;
    ena_e     rx_ena[2]       ;
    ena_e     tx_ena[2]       ;
    uint8_t   lut_bw_index    ;

    mode_to_rx_enable ( phy->config.cfg_basic.mode,rx_ena);
    mode_to_tx_enable ( phy->config.cfg_basic.mode,tx_ena);
    lut_bw_index    = g_bw_list[bw_index];
    trgt_bw_index   = bw_index  ;
    trgt_rx_osr     = phy->status.sts_bw[trgt_bw_index].rx_osr;

    /* blow is necessary */
    dig_if_e targ_dif        ;
    targ_dif = phy->config.cfg_basic.dig_if;
    gc080x_dif_clock_set      (phy->dev_handle, trgt_rx_osr , targ_dif);

    uint8_t   hbf_num         ;
    hbf_num = fn_cal_hbf_num(trgt_rx_osr, ENA_ON);

    //gc080x_print("bw_index    = %d\n",bw_index);
    //gc080x_print("trgt_rx_osr = %d\n",trgt_rx_osr);
    //gc080x_print("hbf_num     = %d\n",hbf_num);

#if GC080X_USE_HW_PLATFORM == 1
    extdev_digif_cfg(phy->dev_handle, phy->config.cfg_basic.dig_if,phy->config.cfg_basic.bw_cfg[bw_index].bb_sample_rate);
#endif

    // calibration result set
    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        if(rx_ena[chn]==ENA_ON)
        {
            gc080x_dflt_rx_hbf_ena_set  (phy->dev_handle,chn,hbf_num );
            gc080x_rx_dc_cal_lut_set(
                phy->dev_handle,
                chn,
                phy->config.cfg_basic.rx_port[chn],
                &phy->calib.rpt_rx_dc_cal[chn][bw_index]
            );
            uint16_t fiiq_real;
            uint16_t fiiq_imag;

            fn_rx_qec_fiiq_iqerr_to_word(
                phy->calib.rpt_rx_iq_cal[chn][bw_index].mag_ratio[0],
                phy->calib.rpt_rx_iq_cal[chn][bw_index].phg_error[0],
                &fiiq_real,&fiiq_imag
            );
            //FPRINTF_CC("fiiq %d %d \n",phy->calib.rpt_rx_iq_cal[chn][bw_index].mag_ratio[0],phy->calib.rpt_rx_iq_cal[chn][bw_index].phg_error[0]);
            gc080x_rx_qec_fiiq_reg_set(
                phy->dev_handle,
                chn,
                fiiq_real,
                fiiq_imag
            );
        }

        if(tx_ena[chn]==ENA_ON)
        {
            uint8_t bb_index;
            uint8_t bb_index_set;
            uint16_t fiiq_real;
            uint16_t fiiq_imag;

            for(bb_index=0;bb_index<25;bb_index++)
            {
                bb_index_set = bb_index<MAX_TX_BB_INDEX_USED_NUM?bb_index:(MAX_TX_BB_INDEX_USED_NUM-1);
                gc080x_tx_lol_lut_set(
                    phy->dev_handle,
                    chn,
                    BAND_TYPE_0,
                    lut_bw_index>=2?BW_TYPE_1 : BW_TYPE_0,
                    bb_index,
                    phy->calib.rpt_tx_lol_cal[chn][bw_index].dc_i[bb_index_set],
                    phy->calib.rpt_tx_lol_cal[chn][bw_index].dc_q[bb_index_set]
                );

                gc080x_tx_qec_fiiq_iqerr_to_word(
                    phy->calib.rpt_tx_iq_cal[chn][bw_index].mag_ratio[bb_index_set],
                    phy->calib.rpt_tx_iq_cal[chn][bw_index].phg_error[bb_index_set],
                    &fiiq_real,
                    &fiiq_imag
                );
                gc080x_tx_qec_fiiq_lut_set(
                    phy->dev_handle,
                    chn,
                    BAND_TYPE_0,
                    lut_bw_index>=2?BW_TYPE_1 : BW_TYPE_0,
                    bb_index,
                    fiiq_real,
                    fiiq_imag
                );
            }

        }
    }

    //
    if(force_rg_align==ENA_ON)
    {
        for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
        {
            if(tx_ena[chn]==ENA_ON)
            {
                uint8_t reg_vals[15];

                ret = fn_caculate_tx_bandwidth_regs_val(phy->config.cfg_basic.mode, phy->config.cfg_basic.bw_cfg[bw_index].tx_ana_bw_hz, reg_vals);
                CHECK_RETURN(ret," ");

                gc080x_tx_bw_reg_set        (phy->dev_handle,chn,reg_vals);
                gc080x_tx_bw_cal_reg_set    (phy->dev_handle,chn,&phy->calib.rpt_tx_bw_cal[chn][bw_index]);
            }
            if(rx_ena[chn]==ENA_ON)
            {
                if(gc080x_efuse_verify_info_get(phy->dev_handle, EFUSE_VERIFY_TRX_BW_TYPE) < 0)
                    ret = gc080x_rx_bw_reg_set        (phy->dev_handle,chn, NB_FREQ_1MHZ);
                else
                    ret = gc080x_rx_bw_reg_set        (phy->dev_handle,chn,phy->config.cfg_basic.bw_cfg[bw_index].rx_ana_bw_hz);
                CHECK_RETURN(ret," ");
                gc080x_rx_bbf_ctune_reg_set (phy->dev_handle,chn,phy->calib.rpt_rx_bw_cal[chn][bw_index].bbf_c_tune);
            }
        }
    }

    // change bw_index
    gc080x_ensm_bw_index_set( phy->dev_handle,lut_bw_index);
    phy->status.bw_index = bw_index;

    FUNC_QUIT();
    return ret;
}

int8_t proc_fsm_prepare  (gc080x_phy_t * phy,  uint8_t bw_index ,ena_e force_rg_lut_align)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t   ret = 0;
    START_TIME("fsm_prepare");

    ret = proc_band_switch              (phy , force_rg_lut_align          );
    CHECK_RETURN(ret,"proc_band_switch error");

    ret = proc_bw_switch                (phy , bw_index , force_rg_lut_align);
    CHECK_RETURN(ret,"proc_band_switchwidth error");

    gc080x_spi_set                      (phy->dev_handle,0x0d7,0xAB);

    gc080x_ensm_wait_para_act           (phy->dev_handle       );

    gc080x_chip_manual_ena              (phy->dev_handle , ENA_OFF         );

    gc080x_ensm_ctrl_mode_set           (phy->dev_handle , phy->config.cfg_basic.ensm_ctrl_mode       );

    gc080x_ensm_tdd_mode_set            (phy->dev_handle,mode_to_tdd_sel(phy->config.cfg_basic.mode));

    // ensm state config must set during WAIT
    if(phy->config.cfg_basic.ensm_ctrl_mode==ENSM_SWITCH_VIA_SPI || phy->config.cfg_basic.ensm_ctrl_mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_ensm_state_spi_set(phy->dev_handle,ALERT);
    }
    else
    {
        gc080x_ensm_wait2alert_pulse_pin_act(phy->dev_handle);
    }
    gc080x_us_delay(100);

    if(phy->config.cfg_basic.ensm_ctrl_mode==ENSM_SWITCH_VIA_SPI)
    {
        ret = gc080x_ensm_state_spi_set(phy->dev_handle,phy->config.cfg_basic.init_state);
    }
    else
    {
        ret = gc080x_ensm_state_pin_set(phy->dev_handle,phy->config.cfg_basic.ensm_ctrl_mode,phy->config.cfg_basic.init_state);
    }
    CHECK_RETURN(ret," ");

    DUMP_REG_FILE_ENSM_PREPARE();
    DUMP_LUT_FILE_ENSM_PREPARE();
    DUMP_LUT_FILE_ENSM_CURRENT();

    gc080x_us_delay( 50000);
    END_TIME("fsm_prepare");
    FUNC_QUIT();

    return ret;
}

int8_t proc_setup (gc080x_phy_t *phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;

    // step1 reset chip by pin NRST.
    {
        START_TIME("chip por");
        ret = gc080x_chip_por       (phy->dev_handle,10);
        if(ret<0)
        {
            FUNC_QUIT();
            return (GC080X_ERR_POR|ret);
        }
        DUMP_REG_FILE_POR();
        END_TIME("chip por");
    }

    // step2 manual enable
    {
        START_TIME("gc080x_chip_manual_ena");
        gc080x_chip_manual_ena      (phy->dev_handle,ENA_ON);
        END_TIME("gc080x_chip_manual_ena");
    }

    // step3 ldo init
    {
        START_TIME("gc080x_ldo_init");
        gc080x_ldo_init             (phy->dev_handle,phy->config.cfg_basic.mode);
        END_TIME("gc080x_ldo_init");
    }

    // step4 check config.
    {
        START_TIME("gc080x_chip_cfg_chk");
        ret = gc080x_chip_cfg_chk   (phy);
        if(ret<0)
        {
            FUNC_QUIT();
            return (GC080X_ERR_CONFIG|ret);
        }
        END_TIME("gc080x_chip_cfg_chk");
    }

    // step5 refclk setup
    {
        START_TIME("gc080x_chip_refclk_init");
        gc080x_chip_refclk_init      (phy->dev_handle,   phy->status.chip_ver, XTAL , phy->config.cfg_advance.xo_mul_num,phy->config.cfg_basic.dev_freq);
        END_TIME("gc080x_chip_refclk_init");
    }
    
    // step6 r cal
    {
        START_TIME("gc080x_cm_r_cal");
        if(phy->config.cfg_calib.cfg_r_cal.calib_ena==CALIB_ENABLE)
        {
            inn_r_cal_t inn;
            out_r_cal_t out;
            memcpy(&inn.cfg,&phy->config.cfg_calib.cfg_r_cal,sizeof(cfg_r_cal_t));
            ret = gc080x_cm_r_cal        (phy->dev_handle,  &inn, &out);
            memcpy(&phy->calib.rpt_r_cal,&out.rpt,sizeof(rpt_r_cal_t));
            if(ret<0)
            {
                FUNC_QUIT();
                gc080x_print("r_cal error\n");
                return (ret|GC080X_ERR_R_CAL);
            }
        }
        else if(phy->config.cfg_calib.cfg_r_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
        {
            phy->calib.rpt_r_cal.reg_val = 0x26;
            gc080x_cm_cal_set(phy->dev_handle,phy->calib.rpt_r_cal.reg_val);
        }
        else if(phy->config.cfg_calib.cfg_r_cal.calib_ena==CALIB_USE_PRESET_VAL)
        {
            gc080x_cm_cal_set(phy->dev_handle,phy->calib.rpt_r_cal.reg_val);
        }
        END_TIME("gc080x_cm_r_cal");
    }

    // step7 syspll lock
    {
        START_TIME("gc080x_syspll_lock");
        ret = gc080x_syspll_lock     (phy->dev_handle, phy->config.cfg_basic.dev_freq, phy->status.sys_vco);
        if(ret<0)
        {
            FUNC_QUIT();
            gc080x_print("syspll cal error\n");
            return (ret|GC080X_ERR_SYSPLL_CAL);
        }
        END_TIME("gc080x_syspll_lock");
    }

    // step9 ldo cal
    {
        START_TIME("gc080x_ldo_cal");
        inn_ldo_cal_t inn;
        out_ldo_cal_t out;
        out.rpt.tx_sx_ldo_out    = 0xd;
        out.rpt.rx_sx_ldo_out    = 0xe;
        out.rpt.tx_fe_ldo_out    = 0x7;
        out.rpt.rx_fe_ldo_out    = 0xE;
        out.rpt.tx_dac_ldo_out   = 0x4;
        out.rpt.rx_adc_ldo_out   = 0x8;
        out.rpt.tx_abb_ldo_out   = 0xE;
        out.rpt.syspll_ldo_out   = 0x3;
        out.rpt.sx_lf_ldo_out    = 0xF;
        out.rpt.sx_vco_ldo_out   = 0x8;
        out.rpt.mdig_ldo_out     = 0x2;
        if(phy->config.cfg_calib.cfg_ldo_cal.calib_ena==CALIB_ENABLE)
        {
            if(phy->config.cfg_basic.vdd_if==VDD_INTERFACE_1P8V)
            {
                gc080x_ldo_cal_set(phy->dev_handle,&out.rpt);
                memcpy(&phy->calib.rpt_ldo_cal,&out.rpt,sizeof(rpt_ldo_cal_t));
            }
            else
            {
                inn.target_sxlf   = phy->config.cfg_calib.cfg_ldo_cal.target_sxlf   ;
                inn.target_syspll = phy->config.cfg_calib.cfg_ldo_cal.target_syspll ;
                inn.target_txabb  = phy->config.cfg_calib.cfg_ldo_cal.target_txabb  ;
                inn.target_txdac  = phy->config.cfg_calib.cfg_ldo_cal.target_txdac  ;
                inn.target_txfe   = phy->config.cfg_calib.cfg_ldo_cal.target_txfe   ;
                inn.target_txsx   = phy->config.cfg_calib.cfg_ldo_cal.target_txsx   ;
                inn.target_rxfe   = phy->config.cfg_calib.cfg_ldo_cal.target_rxfe   ;
                inn.target_rxsx   = phy->config.cfg_calib.cfg_ldo_cal.target_rxsx   ;
                inn.target_mdig   = phy->config.cfg_calib.cfg_ldo_cal.target_mdig   ;
                ret = gc080x_ldo_cal         (phy->dev_handle,&inn,&out);
                memcpy(&phy->calib.rpt_ldo_cal,&out.rpt,sizeof(rpt_ldo_cal_t));
                if(ret<0)
                {
                    gc080x_print("ldo cal error\n");
                    FUNC_QUIT();
                    return(ret|GC080X_ERR_LDO_CAL);
                }

            }
        }
        else if(phy->config.cfg_calib.cfg_ldo_cal.calib_ena==CALIB_USE_PRESET_VAL)
        {
            gc080x_ldo_cal_set(phy->dev_handle,&phy->calib.rpt_ldo_cal);
        }
        else if(phy->config.cfg_calib.cfg_ldo_cal.calib_ena==CALIB_USE_DEFAULT_VAL)
        {
            gc080x_ldo_cal_set(phy->dev_handle,&out.rpt);
            memcpy(&phy->calib.rpt_ldo_cal,&out.rpt,sizeof(rpt_ldo_cal_t));
        }
        END_TIME("gc080x_ldo_cal");
    }

    {
        START_TIME("gc080x_syspll_lock");
        ret = gc080x_syspll_lock     (phy->dev_handle, phy->config.cfg_basic.dev_freq  , phy->status.sys_vco);
        CHECK_RETURN(ret,"syspll cal error\n");
        END_TIME("gc080x_syspll_lock");
    }

    {
        START_TIME("gc080x_chip_afe_setup");
        gc080x_chip_afe_setup        (phy->dev_handle, phy->config.cfg_basic.mode, phy->config.cfg_basic.dig_if  , phy->config.cfg_advance.sx_fc_mode);
        END_TIME("gc080x_chip_afe_setup");
    }
    
    {
        START_TIME("gc080x_chip_dfe_setup");
        gc080x_chip_dfe_setup        (phy->dev_handle, phy->config.cfg_basic.mode, phy->config.cfg_basic.dig_if);
        END_TIME("gc080x_chip_dfe_setup");
    }

    FUNC_QUIT();
    return ret;
}

