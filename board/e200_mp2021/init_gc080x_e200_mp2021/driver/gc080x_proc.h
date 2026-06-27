/***************************************************************************//**
 *   @file   gc080x_proc.h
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

#ifndef GC080X_PROC_H_
#define GC080X_PROC_H_
#include "./gc080x_task.h"      

#ifdef __cplusplus
extern "C" {
#endif
int8_t proc_chip_init     (gc080x_phy_t * phy     );
void   rf_chip_cfg_init   (chip_config_t * config  );
void   rf_chip_sts_init   (chip_status_t * status  );

#ifdef __cplusplus
}
#endif

#if EN_DUMP_ALL_CALIBRATION_RESULT==1
#define DUMP_RPT_TAG_BW_INDEX() \
    do{\
        if(fp_calib!=NULL)\
        {\
            fprintf(fp_calib,"--------- BWINDEX %d ------------\n",bw_index);\
        }\
    }while(0)
#else
    #define DUMP_RPT_TAG_BW_INDEX() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t proc_calib (gc080x_phy_t *phy , ena_e only_1bw);

#ifdef __cplusplus
}
#endif

typedef struct FAST_LOCK_2LO_REGS_T
{
    sts_sx_t              sts_sx_tx ;
    sts_sx_t              sts_sx_rx ;
    sx_fast_lock_cfg_regs sx_rx_regs;
    sx_fast_lock_cfg_regs sx_tx_regs;
    tx_fast_lock_cfg_regs tx_regs   ;
    rx_fast_lock_cfg_regs rx_regs   ;
}fast_lock_2lo_regs_t;

typedef struct FAST_LOCK_1LO_REGS_T
{
    sx_fast_lock_cfg_regs sx_tx_regs;
    tx_fast_lock_cfg_regs tx_regs   ;
    rx_fast_lock_cfg_regs rx_regs   ;
}fast_lock_1lo_regs_t;

#ifdef __cplusplus
extern "C" {
#endif

int8_t proc_fastlock_2lo_config   (gc080x_phy_t * phy, sx_fsm_mode_e sx_fsm_mode);
int8_t proc_fastlock_2lo_prepare  (gc080x_phy_t * phy, uint64_t tx_lo, uint64_t rx_lo);
int8_t proc_fastlock_2lo_active   (gc080x_phy_t * phy, ena_e sx_rx_act, ena_e sx_tx_act);

int8_t proc_fastlock_1lo_config   (gc080x_phy_t * phy, sx_fsm_mode_e sx_fsm_mode);
int8_t proc_fastlock_1lo_prepare  (gc080x_phy_t * phy, uint64_t rf_lo);
int8_t proc_fastlock_1lo_active   (gc080x_phy_t * phy);

#ifdef __cplusplus
}
#endif

#if EN_DUMP_REG_FILE_POR==1
    #define DUMP_REG_FILE_POR() \
    do\
    {\
        gc080x_chip_reg_to_file_dump(phy,"v25_reg_por.txt");\
    }while(0)
#else
    #define DUMP_REG_FILE_POR() {}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int8_t proc_setup (gc080x_phy_t *phy);

#ifdef __cplusplus
}
#endif

int8_t proc_fsm_prepare  (gc080x_phy_t * phy, uint8_t bw_index , ena_e force_rg_lut_align);
int8_t proc_bw_switch    (gc080x_phy_t * phy, uint8_t bw_index , ena_e force_rg_align);

#if EN_DUMP_REG_FILE_ENSM_PREPARE==1
    #define DUMP_REG_FILE_ENSM_PREPARE() \
    do\
    {\
        gc080x_chip_reg_to_file_dump(phy,"./v25_reg_ensm_prepare.txt");\
    }while(0)
#else
    #define DUMP_REG_FILE_ENSM_PREPARE() {}
#endif

#if EN_DUMP_LUT_FILE_ENSM_PREPARE==1
    #define DUMP_LUT_FILE_ENSM_PREPARE() \
    do\
    {\
        gc080x_chip_lut_to_file_dump(phy,"./v25_lut_ensm_prepare.txt");\
    }while(0)
#else
    #define DUMP_LUT_FILE_ENSM_PREPARE() {}
#endif

#if EN_DUMP_LUT_FILE_ENSM_CURRENT ==1
    #define DUMP_LUT_FILE_ENSM_CURRENT() \
    do{\
        gc080x_chip_lut_file_dump  (                                  \
            phy                                                     ,  \
            "./v25_lut_all_new.txt"                                 ,  \
            phy->config.cfg_basic.mode                              ,  \
            phy->config.cfg_advance.lo_hybrid_mode                  ,  \
            ENA_OFF                                                 ,  \
            phy->config.cfg_basic.rx_port                           ,  \
            (uint8_t)g_bw_list[bw_index]                            ,  \
            BAND_TYPE_0                                             ,  \
            6                                                       ,  \
            6                                                          \
        );\
    }while(0)
#else
    #define DUMP_LUT_FILE_ENSM_CURRENT()
#endif


#endif /* GC080X_PROC_H_ */
