/***************************************************************************//**
 *   @file   gc080x_api.c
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

#include "./gc080x_api.h"

/**
 * @brief Initialize the gc080x_phy_t structure with default values.
 *
 * This function must be called immediately after declaring the gc080x_phy_t
 * structure. It pre-sets all configurations, calibration results, and chip
 * status with default values.
 *
 * @warning IMPORTANT: Do NOT access any members of the phy structure before
 * calling this function. Any values set prior to initialization will be
 * overwritten by this function.
 *
 * @note This function only fills in default values to the structure. It does
 * NOT perform any actual SPI operations or hardware accesses.
 *
 * @param[in,out] phy  Pointer to the chip operation handle structure.
 *                     Must be declared by the caller before calling this
 *                     function.
 *
 * @warning Failure to call this function before operating on the phy structure
 * may result in initialization failures or other issues due to uninitialized
 * configuration parameters. This is especially critical when the driver code
 * is updated, as default values may change.
 */
void         gc080x_api_phy_init            (gc080x_phy_t * phy     )
{
    FUNC_ENTER();
    FUNC_PRINT();

    trx_chn_e chn;
    uint8_t   bw_index;

    // config init
    rf_chip_cfg_init(&phy->config);

    // preset calibration data init
    phy->calib.rpt_r_cal.flag                                   = 0                   ;
    phy->calib.rpt_r_cal.reg_val                                = 0x25                ;
    phy->calib.rpt_ldo_cal.tx_sx_ldo_out                        = 0xC                 ;
    phy->calib.rpt_ldo_cal.tx_fe_ldo_out                        = 0x9                 ;
    phy->calib.rpt_ldo_cal.tx_dac_ldo_out                       = 0x5                 ;
    phy->calib.rpt_ldo_cal.tx_abb_ldo_out                       = 0xA                 ;
    phy->calib.rpt_ldo_cal.syspll_ldo_out                       = 0x3                 ;
    phy->calib.rpt_ldo_cal.rx_sx_ldo_out                        = 0xA                 ;
    phy->calib.rpt_ldo_cal.sx_lf_ldo_out                        = 0xB                 ;
    phy->calib.rpt_ldo_cal.sx_vco_ldo_out                       = 0x8                 ;
    phy->calib.rpt_ldo_cal.rx_fe_ldo_out                        = 0xF                 ;
    phy->calib.rpt_ldo_cal.rx_adc_ldo_out                       = 0x8                 ;
    phy->calib.rpt_ldo_cal.mdig_ldo_out                         = 0x8                 ;
    phy->calib.rpt_rx_imb_cal[0].hg_imb                         = 0xbc                ;
    phy->calib.rpt_rx_imb_cal[0].lg_imb                         = 0x1a                ;
    phy->calib.rpt_rx_imb_cal[1].hg_imb                         = 0xbc                ;
    phy->calib.rpt_rx_imb_cal[1].lg_imb                         = 0x1a                ;
    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        gc080x_tx_dc_cal_rpt_init ( & phy->calib.rpt_tx_dc_cal[chn]  );
        for(bw_index=0; bw_index< MAX_BW_NUM ; bw_index++)
        {
            gc080x_tx_qec_rpt_init    ( & phy->calib.rpt_tx_iq_cal [chn][bw_index] );
            gc080x_tx_lol_rpt_init    ( & phy->calib.rpt_tx_lol_cal[chn][bw_index] );

            gc080x_rx_dc_cal_rpt_init ( & phy->calib.rpt_rx_dc_cal[chn][bw_index]  );
            gc080x_rx_qec_rpt_init    ( & phy->calib.rpt_rx_iq_cal[chn][bw_index]  );
        }
    }
    rf_chip_sts_init(&phy->status);
    FUNC_QUIT();
}

/**
 * @brief Execute full chip initialization after power-on.
 *
 * This function performs the complete initialization process for the chip,
 * including calibration, configuration, and state machine startup.
 *
 * @param[in,out] phy  Pointer to chip operation handle. The configuration
 *                     parameters (phy->config) must be filled with valid
 *                     configuration before calling this function.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note
 *   - User interface layer functions must be correctly implemented.
 *   - phy->config must be filled with valid configuration.
 *   - After initialization, the chip enters the working state specified
 *     by cfg_basic.init_state.
 */
int8_t       gc080x_api_chip_init               (gc080x_phy_t * phy     )
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = proc_chip_init(phy);
    FUNC_QUIT();
    return ret;
}

/**
 * @brief Get the current ENSM state machine status.
 *
 * This function retrieves the current Enable State Machine (ENSM) state
 * of the chip.
 *
 * @param[in] phy  Pointer to chip operation handle.
 *
 * @return Current ENSM state as ensm_state_e enumeration:
 *         - WAIT   (0): Wait state, initial period or deep sleep
 *         - ALERT  (1): Alert state, transitional state
 *         - FDD    (2): FDD working state
 *         - TDD_RX (3): TDD receive state
 *         - TDD_TX (4): TDD transmit state
 *         - FLUSH  (5): Flush state
 *
 * @note None.
 */
ensm_state_e gc080x_api_ensm_state_get     (gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    ensm_state_e state;
    state = gc080x_ensm_state_get(dev_handle);
    FUNC_QUIT();
    return state;
}

/**
 * @brief Set chip ENSM state via SPI interface.
 *
 * This function sets the chip's Enable State Machine (ENSM) state
 * through the SPI interface.
 *
 * @param[in] phy    Pointer to chip operation handle.
 * @param[in] state  Target ENSM state to set.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note Chip must have completed initialization before calling this function.
 */
int8_t         gc080x_api_ensm_state_spi_set (gc080x_handle_t dev_handle ,  ensm_state_e state)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_ensm_state_spi_set(dev_handle,state);

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Set chip ENSM state via GPIO pins (wire control).
 *
 * This function sets the chip's Enable State Machine (ENSM) state
 * through GPIO pin control (wire control mode).
 *
 * @param[in] phy    Pointer to chip operation handle.
 * @param[in] mode   Control mode:
 *                   - ENSM_SWITCH_VIA_SPI (0): SPI control (wire control not used)
 *                   - ENSM_SWITCH_VIA_WIRE_LEVEL (1): Wire control level mode
 *                   - ENSM_SWITCH_VIA_WIRE_PULSE (2): Wire control pulse mode
 * @param[in] state  Target ENSM state to set.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note
 *   - Chip must have completed initialization.
 *   - ENABLE/TXNRX pins must be correctly connected.
 *   - ensm_ctrl_mode must be configured as wire control mode.
 */
int8_t       gc080x_api_ensm_state_pin_set (gc080x_handle_t dev_handle    , ensm_ctrl_mode_e mode ,ensm_state_e state)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode!=ENSM_SWITCH_VIA_SPI)
    {
        gc080x_ensm_state_pin_set(dev_handle,mode,state);
    }
    FUNC_QUIT();
    return 0;
}

/**
 * @brief Switch to a pre-configured bandwidth index.
 *
 * This function switches the chip to use a pre-configured bandwidth
 * setting identified by the bandwidth index.
 *
 * @param[in] phy       Pointer to chip operation handle.
 * @param[in] bw_index  Bandwidth index (0 to MAX_BW_NUM-1).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note Target bandwidth index must be configured during initialization phase.
 */
int8_t       gc080x_api_bw_index_switch       (gc080x_phy_t * phy    , uint8_t bw_index  )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret;
    ret = proc_bw_switch  (phy,bw_index,ENA_OFF);
    FUNC_QUIT();
    return ret;
}

/**
 * @brief Switch TX/RX frequency and port configuration.
 *
 * This function changes the TX/RX local oscillator frequencies and
 * port configurations with optional recalibration.
 *
 * @param[in] phy        Pointer to chip operation handle.
 * @param[in] rx_flo_hz  RX local oscillator frequency in Hz.
 * @param[in] tx_flo_hz  TX local oscillator frequency in Hz.
 * @param[in] rx_port    RX port configuration array [CHN1, CHN2].
 * @param[in] tx_port    TX port configuration array [CHN1, CHN2].
 * @param[in] re_calib   Whether to perform recalibration (ENA_ON/ENA_OFF).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t       gc080x_api_band_switch           (gc080x_phy_t * phy , uint64_t rx_flo_hz, uint64_t tx_flo_hz, rx_port_e rx_port[2], tx_port_e tx_port[2], ena_e re_calib )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    gc080x_handle_t dev_handle  = phy->dev_handle ;
    // STEP1 Validate the config.
    ret = gc080x_chip_cfg_chk   (phy);
    CHECK_RETURN(ret," ");

    phy->config.cfg_calib.cfg_ldo_cal.calib_ena      = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_r_cal.calib_ena        = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_sx_range_cal.calib_ena = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_bw_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_iq_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_imb_cal.calib_ena   = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_dc_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena   = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;

    phy->config.cfg_basic.rx_flo_hz                  = rx_flo_hz ;
    phy->config.cfg_basic.tx_flo_hz                  = tx_flo_hz ;
    phy->config.cfg_basic.rx_port[TRX_CHN1]          = rx_port[0];
    phy->config.cfg_basic.rx_port[TRX_CHN2]          = rx_port[1];
    phy->config.cfg_basic.tx_port[TRX_CHN1]          = tx_port[0];
    phy->config.cfg_basic.tx_port[TRX_CHN2]          = tx_port[1];

    // STEP2 GOES TO WAIT STATUS
    ensm_state_e curr_state;
    curr_state = gc080x_ensm_state_get(dev_handle);
    phy->config.cfg_basic.init_state = curr_state;

    ret = gc080x_ensm_state_spi_set(dev_handle,WAIT);
    CHECK_RETURN(ret," ");

    gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN1);
    gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN2);

    // STEP3 Set Proper RG registers
    gc080x_chip_manual_ena       (dev_handle,ENA_ON);
    gc080x_chip_afe_setup        (dev_handle,phy->config.cfg_basic.mode,phy->config.cfg_basic.dig_if,phy->config.cfg_advance.sx_fc_mode);
    gc080x_chip_dfe_setup        (dev_handle,phy->config.cfg_basic.mode,phy->config.cfg_basic.dig_if);

    // STEP4 CALIBRATION
    if(re_calib==ENA_ON)
    {
        ret = proc_calib       (phy,ENA_OFF);
        CHECK_RETURN(ret," ");
    }

    // STEP5 ENTER INTO FSM to ALERT
    {
        ret = proc_fsm_prepare (phy,phy->config.cfg_basic.init_bw_index,ENA_ON);
        CHECK_RETURN(ret," ");
    }

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Switch RX analog bandwidth without changing sample rate.
 *
 * This function changes the RX analog bandwidth while keeping the
 * sample rate unchanged.
 *
 * @param[in] phy       Pointer to chip operation handle.
 * @param[in] rx_bw_hz  Target RX bandwidth in Hz.
 * @param[in] re_calib  Whether to perform recalibration (ENA_ON/ENA_OFF).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t       gc080x_api_rx_ana_bw_switch           (gc080x_phy_t * phy    , uint32_t rx_bw_hz, ena_e re_calib )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    gc080x_handle_t dev_handle = phy->dev_handle;

    // STEP1 Validate the config.
    ret = gc080x_chip_cfg_chk   (phy);
    CHECK_RETURN(ret," ");

    phy->config.cfg_calib.cfg_ldo_cal.calib_ena      = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_r_cal.calib_ena        = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_sx_range_cal.calib_ena = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_bw_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_iq_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_imb_cal.calib_ena   = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_dc_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena   = CALIB_USE_PRESET_VAL;
    phy->config.cfg_basic.bw_cfg[phy->status.bw_index].rx_ana_bw_hz = rx_bw_hz;

    ensm_state_e curr_state;
    curr_state = gc080x_ensm_state_get(dev_handle);
    phy->config.cfg_basic.init_state = curr_state;

    // STEP2 GOES TO WAIT STATUS
    gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN1);
    gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN2);

    ret = gc080x_ensm_state_spi_set(dev_handle,WAIT);
    CHECK_RETURN(ret," ");

    // STEP3 Set Proper RG registers
    gc080x_chip_manual_ena       (dev_handle,ENA_ON);
    gc080x_chip_afe_setup        (dev_handle,phy->config.cfg_basic.mode,phy->config.cfg_basic.dig_if,phy->config.cfg_advance.sx_fc_mode);
    gc080x_chip_dfe_setup        (dev_handle,phy->config.cfg_basic.mode,phy->config.cfg_basic.dig_if);

    // STEP4 CALIBRATION
    if(re_calib==ENA_ON)
    {
        ret = proc_calib       (phy,ENA_ON);
        CHECK_RETURN(ret," ");
    }

    // STEP5 ENTER INTO FSM to ALERT
    {
        ret = proc_fsm_prepare (phy ,phy->config.cfg_basic.init_bw_index,ENA_ON);
        CHECK_RETURN(ret," ");
    }

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Switch TX analog bandwidth without changing sample rate.
 *
 * This function changes the TX analog bandwidth while keeping the
 * sample rate unchanged.
 *
 * @param[in] phy       Pointer to chip operation handle.
 * @param[in] tx_bw_hz  Target TX bandwidth in Hz.
 * @param[in] re_calib  Whether to perform recalibration (ENA_ON/ENA_OFF).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t       gc080x_api_tx_ana_bw_switch           (gc080x_phy_t * phy    , uint32_t tx_bw_hz, ena_e re_calib )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    gc080x_handle_t dev_handle = phy->dev_handle;

    // STEP1 Validate the config.
    ret = gc080x_chip_cfg_chk   (phy);
    CHECK_RETURN(ret," ");

    phy->config.cfg_calib.cfg_ldo_cal.calib_ena      = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_r_cal.calib_ena        = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_sx_range_cal.calib_ena = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_bw_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_iq_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_imb_cal.calib_ena   = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_rx_dc_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_dc_cal.calib_ena    = CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_bw_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_iq_cal.calib_ena    = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_calib.cfg_tx_lol_cal.calib_ena   = (re_calib==ENA_ON)? CALIB_ENABLE:CALIB_USE_PRESET_VAL;
    phy->config.cfg_basic.bw_cfg[phy->status.bw_index].tx_ana_bw_hz = tx_bw_hz;

    // STEP2 GOES TO WAIT STATUS
    ensm_state_e curr_state;
    curr_state = gc080x_ensm_state_get(dev_handle);
    phy->config.cfg_basic.init_state = curr_state;
    gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN1);
    gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN2);

    ret = gc080x_ensm_state_spi_set(phy->dev_handle,WAIT);
    CHECK_RETURN(ret," ");

    // STEP3 Set Proper RG registers
    gc080x_chip_manual_ena       (dev_handle,ENA_ON);
    gc080x_chip_afe_setup        (dev_handle,phy->config.cfg_basic.mode,phy->config.cfg_basic.dig_if,phy->config.cfg_advance.sx_fc_mode);
    gc080x_chip_dfe_setup        (dev_handle,phy->config.cfg_basic.mode,phy->config.cfg_basic.dig_if);

    // STEP4 CALIBRATION
    if(re_calib==ENA_ON)
    {
        ret = proc_calib       (phy,ENA_ON);
        CHECK_RETURN(ret," ");
    }

    // STEP5 ENTER INTO FSM to ALERT
    {
        ret = proc_fsm_prepare (phy ,phy->config.cfg_basic.init_bw_index,ENA_ON);
        CHECK_RETURN(ret," ");
    }

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Fast switch RX and TX dual local oscillator frequencies.
 *
 * This function performs a fast frequency switch for both RX and TX
 * local oscillators simultaneously.
 *
 * @param[in] phy          Pointer to chip operation handle.
 * @param[in] rx_flo        RX local oscillator frequency in Hz.
 * @param[in] tx_flo        TX local oscillator frequency in Hz.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note State machine must be in FDD/TDD_RX/TDD_TX state.
 */
int8_t  gc080x_api_fastlock_2lo_switch   (gc080x_phy_t * phy ,  uint64_t rx_flo, uint64_t tx_flo)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret ;
    if(phy->config.cfg_advance.sx_fsm_fcal_mode==NORMAL_LOCK)
    {
        ret = proc_fastlock_2lo_config(phy,FAST_LOCK);
        phy->config.cfg_advance.sx_fsm_fcal_mode = FAST_LOCK;
        CHECK_RETURN(ret," ");
    }

    ret = proc_fastlock_2lo_prepare(phy, rx_flo, tx_flo);
    CHECK_RETURN(ret," ");

    ret = proc_fastlock_2lo_active(phy, ENA_ON, ENA_ON);
    CHECK_RETURN(ret," ");

    ensm_state_e state;
    state = gc080x_ensm_state_get(phy->dev_handle);

    if(state==WAIT||state==ALERT)
    {
        ret = -1;
        CHECK_RETURN(ret,"gc080x_api_fastlock_2lo_switch only valid during FDD/TDD-TX/TDD-RX");
    }

    if(phy->config.cfg_basic.ensm_ctrl_mode==ENSM_SWITCH_VIA_SPI)
    {
        gc080x_api_ensm_state_spi_set(phy->dev_handle,ALERT);
        gc080x_api_ensm_state_spi_set(phy->dev_handle,state);
    }
    else
    {
        gc080x_api_ensm_state_pin_set(phy->dev_handle,phy->config.cfg_basic.ensm_ctrl_mode,ALERT);
        gc080x_api_ensm_state_pin_set(phy->dev_handle,phy->config.cfg_basic.ensm_ctrl_mode,state);
    }
    FUNC_QUIT();
    return ret;
}

/**
 * @brief Prepare dual local oscillator frequencies for fast lock.
 *
 * This function prepares the RX and TX LO frequencies for fast lock switching.
 *
 * @param[in] phy    Pointer to chip operation handle.
 * @param[in] rx_flo  RX local oscillator frequency in Hz.
 * @param[in] tx_flo  TX local oscillator frequency in Hz.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t gc080x_api_fastlock_2lo_prepare (gc080x_phy_t * phy, uint64_t rx_flo, uint64_t tx_flo)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret ;
    ret = proc_fastlock_2lo_prepare(phy, rx_flo, tx_flo);

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Activate dual local oscillator fast lock.
 *
 * This function activates the fast lock for RX and/or TX local oscillators.
 *
 * @param[in] phy       Pointer to chip operation handle.
 * @param[in] sxrx_ena  Enable SX RX fast lock (ENA_ON/ENA_OFF).
 * @param[in] sxtx_ena  Enable SX TX fast lock (ENA_ON/ENA_OFF).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t gc080x_api_fastlock_2lo_active(gc080x_phy_t * phy, ena_e sxrx_ena, ena_e sxtx_ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret ;
    ret = proc_fastlock_2lo_active(phy, sxrx_ena, sxtx_ena);
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_api_fastlock_2lo_mode_set(gc080x_phy_t * phy, sx_fsm_mode_e sx_fsm_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret;
    ret = proc_fastlock_2lo_config(phy, sx_fsm_mode);
    FUNC_QUIT();
    return ret;
}

/**
 * @brief Prepare single local oscillator frequency for fast lock.
 *
 * This function prepares the RF LO frequency for fast lock switching (TDD mode).
 *
 * @param[in] phy    Pointer to chip operation handle.
 * @param[in] rf_flo  RF local oscillator frequency in Hz.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t gc080x_api_fastlock_1lo_prepare(gc080x_phy_t * phy, uint64_t rf_flo)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret ;
    ret = proc_fastlock_1lo_prepare(phy,  rf_flo);

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Activate single local oscillator fast lock.
 *
 * This function activates the fast lock for single local oscillator (TDD mode).
 *
 * @param[in] phy  Pointer to chip operation handle.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t gc080x_api_fastlock_1lo_active(gc080x_phy_t * phy)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret ;
    ret = proc_fastlock_1lo_active(phy);
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_api_fastlock_1lo_mode_set(gc080x_phy_t * phy, sx_fsm_mode_e sx_fsm_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret;
    ret = proc_fastlock_1lo_config(phy, sx_fsm_mode);
    FUNC_QUIT();
    return ret;
}

/**
 * @brief Fast switch single local oscillator frequency (TDD mode).
 *
 * This function performs a fast frequency switch for a single local
 * oscillator, typically used in TDD mode.
 *
 * @param[in] phy          Pointer to chip operation handle.
 * @param[in] rf_flo       RF local oscillator frequency in Hz.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note State machine must be in FDD/TDD_RX/TDD_TX state.
 */
int8_t  gc080x_api_fastlock_1lo_switch   (gc080x_phy_t * phy , uint64_t rf_flo)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret ;
    gc080x_handle_t dev_handle = phy->dev_handle;

    if(phy->config.cfg_advance.sx_fsm_fcal_mode==NORMAL_LOCK)
    {
        ret = proc_fastlock_1lo_config(phy,FAST_LOCK);
        phy->config.cfg_advance.sx_fsm_fcal_mode=FAST_LOCK;
        CHECK_RETURN(ret," ");
    }

    ret = proc_fastlock_1lo_prepare(phy, rf_flo);
    CHECK_RETURN(ret," ");

    ret = proc_fastlock_1lo_active (phy);
    CHECK_RETURN(ret," ");

    ensm_state_e state;
    state = gc080x_ensm_state_get(dev_handle);

    if(state==WAIT||state==ALERT)
    {
        ret = -1;
        CHECK_RETURN(ret,"gc080x_api_fastlock_1lo_switch only valid during FDD/TDD-TX/TDD-RX");
    }

    if(phy->config.cfg_basic.ensm_ctrl_mode==ENSM_SWITCH_VIA_SPI)
    {
        gc080x_api_ensm_state_spi_set(dev_handle,ALERT);
        gc080x_api_ensm_state_spi_set(dev_handle,state);
    }
    else
    {
        gc080x_api_ensm_state_pin_set(dev_handle,phy->config.cfg_basic.ensm_ctrl_mode,ALERT);
        gc080x_api_ensm_state_pin_set(dev_handle,phy->config.cfg_basic.ensm_ctrl_mode,state);
    }

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Detect SX (frequency synthesizer) lock status.
 *
 * This function checks whether the specified frequency synthesizer (SX)
 * is locked.
 *
 * @param[in] phy     Pointer to chip operation handle.
 * @param[in] sx_sel  SX selection:
 *                    - 0: SX_RX (RX frequency synthesizer)
 *                    - 1: SX_TX (TX frequency synthesizer)
 *
 * @return 0 if locked, non-zero if unlocked.
 *
 * @note None.
 */
int8_t      gc080x_api_sx_lock_det        (gc080x_handle_t dev_handle    , sx_sel_e         sx_sel )
{
    FUNC_ENTER();
    FUNC_PRINT();
    tmux_status_e status_tmux;
    if(sx_sel==SX_RX)
    {
        status_tmux = gc080x_testmux_status_get(dev_handle,AUXADC1);
    }
    else
    {
        status_tmux = gc080x_testmux_status_get(dev_handle,AUXADC2);
    }

    if(status_tmux==TMUX_RX_PDT)
    {
        gc080x_rx_gctrl_pdt_pause(dev_handle,sx_sel==SX_RX?TRX_CHN1:TRX_CHN2);
    }
    else if(status_tmux!=TMUX_IDLE)
    {
        gc080x_print("[error]      status_tmux should be TMUX_IDLE or TMUX_RX_PDT\n");
    }

    lock_det_cfg_t cfg;
    cfg.vol_high_limit = 750;
    cfg.vol_low_limit  = 250;
    lock_det_rpt_t rpt;
    gc080x_sx_lock_chk(dev_handle,sx_sel,&cfg,&rpt);

    if(status_tmux==TMUX_RX_PDT)
    {
        gc080x_rx_gctrl_pdt_conti(dev_handle,sx_sel==SX_RX?TRX_CHN1:TRX_CHN2);
    }

    FUNC_QUIT();
    if(rpt.flg_lock==0)
    {
        return GC080X_ERR_UNDEFINED;
    }
    else
    {
        return 0;
    }
}

/**
 * @brief Detect SYSPLL (system phase-locked loop) lock status.
 *
 * This function checks whether the system PLL is locked.
 *
 * @param[in] phy  Pointer to chip operation handle.
 *
 * @return 0 if locked, non-zero if unlocked.
 *
 * @note None.
 */
int8_t      gc080x_api_syspll_lock_det        (gc080x_handle_t dev_handle     )
{
    FUNC_ENTER();
    FUNC_PRINT();
    tmux_status_e status_tmux;
    status_tmux = gc080x_testmux_status_get(dev_handle,AUXADC1);

    if(status_tmux==TMUX_RX_PDT)
    {
        gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN1);
    }
    else if(status_tmux!=TMUX_IDLE)
    {
        gc080x_print("[error]      status_tmux should be TMUX_IDLE or TMUX_RX_PDT\n");
    }

    lock_det_cfg_t cfg;
    cfg.vol_high_limit = 750;
    cfg.vol_low_limit  = 250;
    lock_det_rpt_t rpt;
    gc080x_syspll_lock_chk(dev_handle,&cfg,&rpt);

    if(status_tmux==TMUX_RX_PDT)
    {
        gc080x_rx_gctrl_pdt_conti(dev_handle,TRX_CHN1);
    }

    FUNC_QUIT();
    if(rpt.flg_lock==0)
    {
        return GC080X_ERR_UNDEFINED;
    }
    else
    {
        return 0;
    }
}

/**
 * @brief Read the current chip temperature.
 *
 * This function reads and returns the current temperature of the chip.
 *
 * @param[in] phy  Pointer to chip operation handle.
 *
 * @return Chip temperature value in degrees Celsius (°C).
 *
 * @note None.
 */
int8_t         gc080x_api_temper_get(gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t          temperature  ;
    uint8_t         temper_coe   ;
    tmux_status_e   status_tmux  ;
    status_tmux = gc080x_testmux_status_get(dev_handle,AUXADC1);

    if(status_tmux==TMUX_RX_PDT)
    {
        gc080x_rx_gctrl_pdt_pause(dev_handle,TRX_CHN1);
    }
    else if(status_tmux!=TMUX_IDLE)
    {
        gc080x_print("[error]      status_tmux should be TMUX_IDLE or TMUX_RX_PDT\n");
    }
    gc080x_efuse_chip_temper_coef_read(dev_handle,&temper_coe);
    temperature = gc080x_testmux_temp_get(dev_handle,CHIP_VERSION_F2,temper_coe);

    if(status_tmux==TMUX_RX_PDT)
    {
        gc080x_rx_gctrl_pdt_conti(dev_handle,TRX_CHN1);
    }

    FUNC_QUIT();
    return temperature;
}

/**
 * @brief Set FIR filter coefficients via LUT (Look-Up Table).
 *
 * This function configures the FIR filter coefficients through the LUT method.
 * The changes take effect after entering/exiting the state machine.
 *
 * @param[in] phy       Pointer to chip operation handle.
 * @param[in] chn       Channel selection (TRX_CHN1 or TRX_CHN2).
 * @param[in] dir       Direction selection:
 *                      - 0: RX
 *                      - 1: TX
 * @param[in] bw_index  Bandwidth index for the FIR configuration.
 * @param[in] tap_val   Pointer to FIR coefficient array.
 * @param[in] tap_num   Number of FIR taps (supported: 32, 48, 64, 96, 128).
 *                      Coefficients use symmetric storage; only the first half
 *                      needs to be provided (e.g., 64 coefficients for 128 taps).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_fir_coef_lut_set    (gc080x_handle_t dev_handle, trx_chn_e chn, trx_sel_e dir, uint8_t bw_index, const int16_t * tap_val, uint8_t tap_num)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_dflt_fir_coeff_lut_set(dev_handle,chn,dir,bw_index,tap_val,tap_num);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set FIR filter coefficients via register (immediate effect).
 *
 * This function configures the FIR filter coefficients through direct
 * register access. The changes take effect immediately.
 *
 * @param[in] phy      Pointer to chip operation handle.
 * @param[in] chn      Channel selection (TRX_CHN1 or TRX_CHN2).
 * @param[in] dir      Direction selection:
 *                     - 0: RX
 *                     - 1: TX
 * @param[in] tap_val  Pointer to FIR coefficient array.
 * @param[in] tap_num  Number of FIR taps (supported: 32, 48, 64, 96, 128).
 *                     Coefficients use symmetric storage; only the first half
 *                     needs to be provided (e.g., 64 coefficients for 128 taps).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_fir_coef_reg_set    (gc080x_handle_t dev_handle, trx_chn_e chn, trx_sel_e dir,  const int16_t * tap_val, uint8_t tap_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret;
    ret = gc080x_dflt_fir_coeff_reg_set(dev_handle,chn,dir,tap_val,tap_num);
    CHECK_RETURN(ret," ");
    ret = gc080x_dflt_fir_tap_num_set  (dev_handle,chn,dir,tap_num);
    CHECK_RETURN(ret," ");
    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set TX attenuation using FULL TABLE mode.
 *
 * This function sets the TX gain using a full gain table lookup.
 *
 * @param[in] phy         Pointer to chip operation handle.
 * @param[in] table       Pointer to TX full atten table. If NULL, the default
 *                        table is used.
 * @param[in] full_index  Gain table index.
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t       gc080x_api_tx_full_atten_set   (gc080x_handle_t dev_handle, const tx_full_atten_table_t * table  , uint8_t full_index )
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_tx_full_atten_set(dev_handle,table,full_index);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set TX PA (Power Amplifier) attenuation.
 *
 * This function sets the TX PA attenuation value. The attenuation takes
 * effect immediately through register access.
 *
 * @param[in] dev_handle  SPI interface handle.
 * @param[in] pa_index    PA attenuation index (0~8), 3dB per step.
 *                      Total attenuation = pa_index * 3dB.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_tx_pa_atten_set          (gc080x_handle_t dev_handle , uint8_t pa_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_tx_pa_index_set (dev_handle, pa_index);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set TX BB (Baseband) attenuation.
 *
 * This function sets the TX baseband attenuation value. The attenuation
 * takes effect immediately through register access.
 *
 * @param[in] dev_handle  SPI interface handle.
 * @param[in] bb_index    BB attenuation index (0~24), 1dB per step.
 *                      Total attenuation = bb_index * 1dB.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_tx_bb_atten_set          (gc080x_handle_t dev_handle , uint8_t bb_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_tx_bb_index_set(dev_handle,bb_index);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set TX digital attenuation.
 *
 * This function sets the TX digital attenuation value for the specified
 * bandwidth index. The attenuation is applied to the TX QEC gain.
 *
 * @param[in] dev_handle  SPI interface handle.
 * @param[in] bw_index    Bandwidth index (0 to MAX_BW_NUM-1).
 * @param[in] dig_att_8b  Digital attenuation value in 8-bit fixed-point format.
 *                      Unit: 1/256 dB (1 LSB = 0.00390625 dB).
 *                      Range: 0~255 (0~0.996 dB).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_tx_dig_atten_set          (gc080x_handle_t dev_handle , trx_chn_e chn , uint16_t dig_att_8b)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_tx_qec_gain_reg_set(dev_handle,chn,         dig_att_8b);

    uint8_t bw_index;
    bw_index = gc080x_ensm_bw_index_get(dev_handle);
    gc080x_tx_qec_gain_lut_set(dev_handle,chn,bw_index,dig_att_8b);

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set RX gain in MGC mode using FULL TABLE.
 *
 * This function sets the RX gain in Manual Gain Control (MGC) mode
 * using a full gain table lookup.
 *
 * @param[in] phy    Pointer to chip operation handle.
 * @param[in] chn    Channel selection:
 *                   - 0: CHN1
 *                   - 1: CHN2
 * @param[in] index  Gain table index.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_rx_mgc_full_gain_set   (gc080x_handle_t dev_handle , trx_chn_e chn, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_rx_gctrl_mgc_full_gain_set(dev_handle,chn,index);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set RX gain in MGC mode using SPLIT TABLE (separate LMT and LPF gain).
 *
 * This function sets the RX gain in Manual Gain Control (MGC) mode
 * by separately configuring LMT (RFFE) and LPF (BBF) gain values.
 *
 * @param[in] phy        Pointer to chip operation handle.
 * @param[in] chn        Channel selection:
 *                       - 0: CHN1
 *                       - 1: CHN2
 * @param[in] lmt_index  LMT (RFFE) gain index (0~5, 6dB per step).
 * @param[in] lpf_index  LPF (BBF) gain index (0~12, 1dB per step).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_rx_mgc_split_gain_set   (gc080x_handle_t dev_handle , trx_chn_e chn, uint8_t lmt_index, uint8_t lpf_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    gctrl_split_gain_t split_gain;
    split_gain.lna_index = 0;
    split_gain.lmt_index = lmt_index;
    split_gain.lpf_index = lpf_index;
    ret = gc080x_rx_gctrl_mgc_split_gain_set(dev_handle, chn, &split_gain);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set RX gain in AGC mode using FULL TABLE.
 *
 * This function sets the RX gain in Automatic Gain Control (AGC) mode
 * using a full gain table lookup.
 *
 * @param[in] phy    Pointer to chip operation handle.
 * @param[in] chn    Channel selection:
 *                   - 0: CHN1
 *                   - 1: CHN2
 * @param[in] index  Gain table index.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_rx_agc_full_gain_set   (gc080x_handle_t dev_handle , trx_chn_e chn, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    ret = gc080x_rx_gctrl_agc_full_gain_set(dev_handle,chn,index);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Get RX full gain index.
 *
 * This function retrieves the current RX full gain table index for
 * the specified channel.
 *
 * @param[in]  phy         Pointer to chip operation handle.
 * @param[in]  chn         Channel selection (TRX_CHN1 or TRX_CHN2).
 * @param[out] full_index  Pointer to store the retrieved full gain index.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t       gc080x_api_rx_full_gain_get        (gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t  *  full_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_rx_gctrl_full_gain_get(dev_handle,chn,full_index);

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Get RX split gain values.
 *
 * This function retrieves the current RX split gain values (LNA, LMT, LPF)
 * for the specified channel.
 *
 * @param[in]  phy         Pointer to chip operation handle.
 * @param[in]  chn         Channel selection (TRX_CHN1 or TRX_CHN2).
 * @param[out] split_gain  Pointer to structure to store the retrieved
 *                         split gain values.
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t       gc080x_api_rx_split_gain_get       (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * split_gain)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_rx_gctrl_split_gain_get(dev_handle,chn,split_gain);

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set RX gain in AGC mode using SPLIT TABLE (separate LMT and LPF gain).
 *
 * This function sets the RX gain in Automatic Gain Control (AGC) mode
 * by separately configuring LMT (RFFE) and LPF (BBF) gain values.
 *
 * @param[in] phy        Pointer to chip operation handle.
 * @param[in] chn        Channel selection:
 *                       - 0: CHN1
 *                       - 1: CHN2
 * @param[in] lmt_index  LMT (RFFE) gain index (0~5, 6dB per step).
 * @param[in] lpf_index  LPF (BBF) gain index (0~12, 1dB per step).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t        gc080x_api_rx_agc_split_gain_set   (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t lmt_index, uint8_t lpf_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t ret;
    gctrl_split_gain_t split_gain;
    split_gain.lna_index = 0;
    split_gain.lmt_index = lmt_index;
    split_gain.lpf_index = lpf_index;
    ret = gc080x_rx_gctrl_agc_split_gain_set( dev_handle, chn, &split_gain);
    CHECK_RETURN(ret," ");

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Read RX link received signal strength indicator (RSSI).
 *
 * This function measures and returns the RSSI value for the specified
 * RX channel.
 *
 * @param[in]  phy          Pointer to chip operation handle.
 * @param[in]  chn          Channel selection (TRX_CHN1 or TRX_CHN2).
 * @param[in]  meas_num     Number of measurement samples (recommended: 4~15).
 * @param[out] rssi_p125dB  Pointer to store the RSSI value (unit: 0.125 dBfs).
 *
 * @return 0 on success, non-zero error code on failure.
 *
 * @note None.
 */
int8_t gc080x_api_rx_rssi_get (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t meas_num , int16_t * rssi_p125dB      )
{
    FUNC_ENTER();
    FUNC_PRINT();

    int8_t  ret          ;
    int16_t symbol_p125dB;

    // step1 set parameter
    rssi_1seg_cfg_t  cfg ;
    cfg.delay_time    = 0;
    cfg.triger_mode   = SPI_MANUAL;
    cfg.meas_duration = meas_num;
    gc080x_rssi_1seg_cfg (dev_handle, chn,&cfg);

    // step2 set enable
    gc080x_rssi_ena      (dev_handle,chn,ENA_ON);

    // step3 wait
    uint16_t max_wait_time = 64;
    uint16_t wait_cnt=0;
    uint16_t unit_wait_time;
    unit_wait_time = ((1<<(uint16_t)meas_num))>>4;
    unit_wait_time = (unit_wait_time==0)?1:unit_wait_time;

    while(wait_cnt<max_wait_time)
    {
        gc080x_us_delay(unit_wait_time);
        gc080x_rssi_symbol_get ( dev_handle, chn, &symbol_p125dB);
        if(symbol_p125dB!=-698)
        {
            break;
        }
        wait_cnt ++;
    }

    // step4 get report.
    if(wait_cnt==max_wait_time)
    {
        ret = -1;
        *rssi_p125dB = -698;
    }
    else
    {
        gc080x_rssi_symbol_get ( dev_handle, chn, &symbol_p125dB);
        *rssi_p125dB = symbol_p125dB;
    }

    // step5 close rssi
    gc080x_rssi_ena      (dev_handle,chn,ENA_OFF);

    FUNC_QUIT();
    return ret;
}

/**
 * @brief Get DFT magnitude from the chip's internal DFT module.
 *
 * This function retrieves the magnitude of a specified frequency bin using
 * the chip's built-in DFT module. Each call triggers a new DFT extraction
 * on the target frequency point.
 *
 * @param[in]  dev_handle   Device handle.
 * @param[in]  chn          RF channel selection (TRX_CHN_A or TRX_CHN_B).
 * @param[in]  freq_div64   Frequency bin index, unit is 1/64 of the baseband
 *                          IQ sample rate.
 *                          For example, if Fs = 30.72 MHz, freq_div64 = 1
 *                          corresponds to 480 kHz frequency offset.
 * @param[out] dbfs_f16b    Pointer to store the returned magnitude value.
 *                          Unit is 1/2^16 dBFs (Q16.16 fixed-point format).
 *
 * @note
 * - Each call to this function performs a fresh DFT measurement.
 * - Ensure the RX path is active before calling this function.
 */
void gc080x_api_rx_dft_mag_get(gc080x_handle_t dev_handle, trx_chn_e chn, int8_t freq_div64, int32_t* dbfs_f16b)
{
    gc080x_dft_iq_mag_get(dev_handle , chn ,GC_DFT_LEN_2048,GC_DFT_NUM_8,freq_div64, dbfs_f16b);
    return ;
}

/**
 * @brief Enable/disable the chip's internal TX tone generator.
 *
 * This function controls the built-in single-tone generator which replaces
 * the TX LVDS data path. When enabled, the chip transmits a single tone
 * at the specified frequency offset instead of normal baseband data.
 *
 * @param[in]  dev_handle   Device handle.
 * @param[in]  chn          RF channel selection (TRX_CHN_A or TRX_CHN_B).
 * @param[in]  ena          Enable/disable flag (@ref ena_e).
 *                          - ENA_ON:  Enable tone generator
 *                          - ENA_OFF: Disable tone generator
 * @param[in]  freq_div64   Tone frequency setting, unit is 1/64 of the
 *                          baseband IQ sample rate.
 *                          For example, if Fs = 30.72 MHz:
 *                          - freq_div64 = 1  -> TX_LO + 480 kHz
 *                          - freq_div64 = 2  -> TX_LO + 960 kHz
 *
 * @return 0 on success, negative error code on failure.
 *
 * @note
 * - When enabled, this function replaces the normal TX LVDS data path.
 * - Two-tone mode is not supported by this API (use gc080x_tone_ena directly).
 */
int8_t gc080x_api_tx_tone_ena(gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena, int8_t freq_div64)
{
    tone_cfg_t cfg;
    int8_t     ret;
    cfg.ena         = ena;
    cfg.two_tone    = ENA_OFF;
    cfg.tone_freq_0 = freq_div64;
    cfg.tone_freq_1 = 0;
    ret = gc080x_tone_ena(dev_handle,chn,&cfg);
    return ret;
}

/**
 * @brief Enable/disable TX to RX RF loopback mode.
 *
 * This function controls the RF loopback path from TX to RX. The loopback
 * pairing is fixed: TX1 loops back to RX1, TX2 loops back to RX2.
 *
 * The RX port can be selected from three available ports: A, B, or C.
 *
 * @param[in]  dev_handle   Device handle.
 * @param[in]  chn          RF channel selection (TRX_CHN1 or TRX_CHN2).
 *                          - TRX_CHN1: TX1 loops back to RX1
 *                          - TRX_CHN2: TX2 loops back to RX2
 * @param[in]  rx_port      RX port selection (@ref rx_port_e):
 *                          - Port A: MIXAP_SE, MIXAN_SE, MIXA_DIFF
 *                          - Port B: MIXBP_SE, MIXBN_SE, MIXB_DIFF
 *                          - Port C: MIXCP_SE, MIXCN_SE, MIXC_DIFF
 * @param[in]  ena          Enable/disable control (@ref ena_e):
 *                          - ENA_ON:  Enable RF loopback on specified channel/port
 *                          - ENA_OFF: Disable all RF loopback paths
 *
 * @note
 * - When enabling (ena=ENA_ON), only the specified channel and RX port
 *   is configured. Other loopback settings remain unchanged.
 * - When disabling (ena=ENA_OFF), all RF loopback paths on both channels
 *   are closed, regardless of the chn and rx_port parameters.
 * - Ensure proper TX power level to avoid RX saturation during loopback.
 */
void gc080x_api_lpbk_rf_ena(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e rx_port, ena_e ena)
{
    if(ena==ENA_ON)
    {
        gc080x_lpbk_rf_open(dev_handle,chn,rx_port,ENA_OFF);
    }
    else
    {
        gc080x_lpbk_rf_close(dev_handle);
    }
}

/**
 * @brief Adjust RX differential data clock delay relative to parallel data.
 *
 * This function fine-tunes the phase relationship between the dataclk
 * and P0/P1 parallel data outputs in the RX direction. Used to optimize
 * LVDS/CMOS interface timing margins for reliable data capture by the host device.
 *
 * @param[in]  dev_handle   Device handle.
 * @param[in]  delay        Delay value, range 0 to 15.
 *                          - 0:  Minimum delay
 *                          - 15: Maximum delay
 *                          Values greater than 15 are clamped to 15.
 *
 * @note
 * - This adjustment affects the RX dataclk to P0/P1 data output timing.
 * - Adjust this parameter if LVDS data eye diagram margins are insufficient.
 * - Typical use case: match PCB trace length variations between devices.
 */
void gc080x_api_dif_dataclk_delay_set(gc080x_handle_t dev_handle, uint8_t delay)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(delay>15)
        delay = 15;
    gc080x_dif_dataclk_delay_set(dev_handle,delay);
    FUNC_QUIT();
    return;
}

/**
 * @brief Adjust TX feedback clock delay relative to parallel data.
 *
 * This function fine-tunes the phase relationship between the fbclk
 * and P0/P1 parallel data inputs in the TX direction. Used to optimize
 * LVDS/CMOS interface timing margins for reliable data sampling from the host device.
 *
 * @param[in]  dev_handle   Device handle.
 * @param[in]  delay        Delay value, range 0 to 15.
 *                          - 0:  Minimum delay
 *                          - 15: Maximum delay
 *                          Values greater than 15 are clamped to 15.
 *
 * @note
 * - This adjustment affects the TX fbclk to P0/P1 data input timing.
 * - Adjust this parameter if LVDS data eye diagram margins are insufficient.
 * - Typical use case: match PCB trace length variations between devices.
 */
void gc080x_api_dif_fbclk_delay_set(gc080x_handle_t dev_handle, uint8_t delay)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(delay>15)
        delay = 15;
    gc080x_dif_fbclk_delay_set(dev_handle,delay);

    FUNC_QUIT();
    return;
}

/**
 * @brief Control debug output for calibration modules.
 *
 * This function enables or disables debug information output for specific
 * calibration modules during chip initialization.
 *
 * @param[in] module  Debug module selection:
 *                    - GC080X_DBG_R_CAL       : R calibration
 *                    - GC080X_DBG_LDO_CAL     : LDO calibration
 *                    - GC080X_DBG_SX_RANGE_CAL: SX range calibration
 *                    - GC080X_DBG_SX_LOCK_CAL : SX lock calibration
 *                    - GC080X_DBG_TX_BW_CAL   : TX bandwidth calibration
 *                    - GC080X_DBG_TX_DC_CAL   : TX DC calibration
 *                    - GC080X_DBG_TX_IQ_CAL   : TX IQ calibration
 *                    - GC080X_DBG_tx_floL_CAL  : TX LOL calibration
 *                    - GC080X_DBG_RX_BW_CAL   : RX bandwidth calibration
 *                    - GC080X_DBG_RX_DC_CAL   : RX DC calibration
 *                    - GC080X_DBG_RX_IQ_CAL   : RX IQ calibration
 * @param[in] ena     Enable/disable control:
 *                    - ENA_ON : Enable  debug output
 *                    - ENA_OFF: Disable debug output
 *
 * @return None.
 *
 * @note
 *   - Call this function before gc080x_api_chip_init() to capture complete
 *     initialization debug information.
 *   - Debug output depends on gc080x_print and other debug macros in gc080x_intf.c.
 *   - Enabling debug output increases initialization time.
 */
void gc080x_api_debug_set (debug_module_e module , ena_e ena)
{
    uint32_t bit_mask = 1UL << ((uint32_t)module );
    if (ena == ENA_ON)
    {
        g_sw_debug_ena |= bit_mask;
    }
    else
    {
        g_sw_debug_ena &= ~bit_mask;
    }
    return;
}

