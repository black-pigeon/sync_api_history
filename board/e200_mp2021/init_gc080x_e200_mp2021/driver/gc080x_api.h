/***************************************************************************//**
 *   @file   gc080x_api.h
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

#ifndef GC080X_API_H_
#define GC080X_API_H_
#include "./gc080x_proc.h"      

#ifdef __cplusplus
extern "C" {
#endif

void         gc080x_api_phy_init                   (gc080x_phy_t * phy                              );
int8_t       gc080x_api_chip_init                  (gc080x_phy_t * phy                              );
int8_t       gc080x_api_bw_index_switch            (gc080x_phy_t * phy , uint8_t       bw_index     );
int8_t       gc080x_api_band_switch                (gc080x_phy_t * phy , uint64_t      rx_flo       , uint64_t tx_flo   , rx_port_e rx_port[2], tx_port_e tx_port[2], ena_e re_calib );
int8_t       gc080x_api_rx_ana_bw_switch           (gc080x_phy_t * phy , uint32_t      rx_bw_hz     , ena_e    re_calib );
int8_t       gc080x_api_tx_ana_bw_switch           (gc080x_phy_t * phy , uint32_t      tx_bw_hz     , ena_e    re_calib );
int8_t       gc080x_api_fastlock_2lo_prepare       (gc080x_phy_t * phy , uint64_t      rx_flo       , uint64_t tx_flo   );
int8_t       gc080x_api_fastlock_2lo_active        (gc080x_phy_t * phy , ena_e         sxrx_ena     , ena_e    sxtx_ena );
int8_t       gc080x_api_fastlock_2lo_switch        (gc080x_phy_t * phy , uint64_t      rx_flo       , uint64_t tx_flo);
int8_t       gc080x_api_fastlock_2lo_mode_set      (gc080x_phy_t * phy , sx_fsm_mode_e sx_fsm_mode);
int8_t       gc080x_api_fastlock_1lo_prepare       (gc080x_phy_t * phy , uint64_t      rx_flo       );
int8_t       gc080x_api_fastlock_1lo_active        (gc080x_phy_t * phy );
int8_t       gc080x_api_fastlock_1lo_switch        (gc080x_phy_t * phy , uint64_t rx_flo   );
int8_t       gc080x_api_fastlock_1lo_mode_set      (gc080x_phy_t * phy , sx_fsm_mode_e sx_fsm_mode);

ensm_state_e gc080x_api_ensm_state_get             (gc080x_handle_t dev_handle   );
int8_t       gc080x_api_ensm_state_spi_set         (gc080x_handle_t dev_handle   , ensm_state_e     state    );
int8_t       gc080x_api_ensm_state_pin_set         (gc080x_handle_t dev_handle   , ensm_ctrl_mode_e mode      ,ensm_state_e           state       );
//int8_t       gc080x_chip_ensm_ctrl_mode_set();

int8_t       gc080x_api_sx_lock_det                (gc080x_handle_t dev_handle   , sx_sel_e  sx_sel );
int8_t       gc080x_api_syspll_lock_det            (gc080x_handle_t dev_handle   );

int8_t       gc080x_api_fir_coef_lut_set           (gc080x_handle_t dev_handle   , trx_chn_e chn    , trx_sel_e  dir       , uint8_t         bw_index , const int16_t * tap_val_t, uint8_t tap_num);
int8_t       gc080x_api_fir_coef_reg_set           (gc080x_handle_t dev_handle   , trx_chn_e chn    , trx_sel_e  dir       , const int16_t *   tap_val_t,       uint8_t tap_num);

int8_t       gc080x_api_rx_mgc_full_gain_set       (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint8_t index);
int8_t       gc080x_api_rx_mgc_split_gain_set      (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint8_t lmt_index, uint8_t lpf_index);
int8_t       gc080x_api_rx_agc_full_gain_set       (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint8_t index);
int8_t       gc080x_api_rx_agc_split_gain_set      (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint8_t lmt_index, uint8_t lpf_index);
int8_t       gc080x_api_rx_full_gain_get           (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint8_t            *  full_index);
int8_t       gc080x_api_rx_split_gain_get          (gc080x_handle_t dev_handle   , trx_chn_e chn    , gctrl_split_gain_t * split_gain);
int8_t       gc080x_api_rx_rssi_get                (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint8_t meas_num , int16_t * rssi_p125dB      );
void         gc080x_api_rx_dft_mag_get             (gc080x_handle_t dev_handle   , trx_chn_e chn    , int8_t freq_div64, int32_t*dbfs_f16b);
int8_t       gc080x_api_tx_full_atten_set          (gc080x_handle_t dev_handle   , const tx_full_atten_table_t * table  , uint8_t full_index);
int8_t       gc080x_api_tx_pa_atten_set            (gc080x_handle_t dev_handle   , uint8_t pa_index);
int8_t       gc080x_api_tx_bb_atten_set            (gc080x_handle_t dev_handle   , uint8_t bb_index);
int8_t       gc080x_api_tx_dig_atten_set           (gc080x_handle_t dev_handle   , trx_chn_e chn    , uint16_t dig_att_8b);
int8_t       gc080x_api_tx_tone_ena                (gc080x_handle_t dev_handle   , trx_chn_e chn    , ena_e ena , int8_t freq_div64);
void         gc080x_api_lpbk_rf_ena                (gc080x_handle_t dev_handle   , trx_chn_e chn    , rx_port_e rx_port ,ena_e ena);
int8_t       gc080x_api_temper_get                 (gc080x_handle_t dev_handle   );
void         gc080x_api_debug_set                  (debug_module_e module , ena_e ena);
void         gc080x_api_dif_dataclk_delay_set      (gc080x_handle_t dev_handle   , uint8_t delay);
void         gc080x_api_dif_fbclk_delay_set        (gc080x_handle_t dev_handle   , uint8_t delay);

#ifdef __cplusplus
}
#endif

// end                          

#endif /* GC080X_API_H_ */
