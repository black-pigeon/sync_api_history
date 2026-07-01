/***************************************************************************//**
 *   @file   gc080x_intf.h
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

#ifndef GC080X_INTF_H_
#define GC080X_INTF_H_

#define MAX_BW_NUM                             (  9       )

#define R_CAL_DEBUG                            (  1       )
#define LDO_CAL_DEBUG                          (  1       )
#define SX_RANGE_CAL_DEBUG                     (  1       )
#define SX_LOCK_DEBUG                          (  1       )
#define TX_BW_CAL_DEBUG                        (  1       )
#define TX_DC_CAL_DEBUG                        (  1       )
#define TX_IQ_CAL_DEBUG                        (  1       )
#define TX_LOL_CAL_DEBUG                       (  1       )
#define RX_BW_CAL_DEBUG                        (  1       )
#define RX_DC_CAL_DEBUG                        (  1       )
#define RX_IQ_CAL_DEBUG                        (  1       )

#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
typedef void * gc080x_handle_t;

typedef enum GC080X_PIN_E {
    GC080X_PIN_RESET       = 0,
    GC080X_PIN_ENABLE      = 1,
    GC080X_PIN_TXNRX       ,
    GC080X_PIN_CTRL_IN_0   ,
    GC080X_PIN_CTRL_IN_1   ,
    GC080X_PIN_CTRL_IN_2   ,
    GC080X_PIN_CTRL_IN_3
} gc080x_pin_e;

typedef enum GC080X_PIN_LVL_E {
    GC080X_PIN_LOW     = 0 ,
    GC080X_PIN_HIGH        ,
} gc080x_pin_lvl_e;

void    gc080x_spi_set    (gc080x_handle_t dev_handle, uint16_t reg_addr, uint8_t value);
uint8_t gc080x_spi_get    (gc080x_handle_t dev_handle, uint16_t reg_addr);
void    gc080x_io_set     (gc080x_handle_t dev_handle, gc080x_pin_e pin, gc080x_pin_lvl_e lvl);

void    gc080x_us_delay   (uint32_t delay_us); 
void    gc080x_print      (const char *fmt, ...);


#endif /* GC080X_INTF_H_ */
