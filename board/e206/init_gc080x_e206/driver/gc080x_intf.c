/***************************************************************************//**
 *   @file   gc080x_intf.c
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

#include "./gc080x_intf.h"
#include "../platform/gc080x_linux_platform.h"

#include <stdio.h>
#include <unistd.h>

static gc080x_linux_ctx_t *gc080x_ctx_from_handle(gc080x_handle_t dev_handle)
{
    return (gc080x_linux_ctx_t *)dev_handle;
}

static void gc080x_wire_ctrl_update(gc080x_linux_ctx_t *ctx, gc080x_pin_e pin, gc080x_pin_lvl_e lvl)
{
    uint8_t mask = 0u;

    switch (pin) {
    case GC080X_PIN_ENABLE:
        mask = (uint8_t)GC080X_WIRE_CTRL_ENABLE_MASK;
        break;
    case GC080X_PIN_TXNRX:
        mask = (uint8_t)GC080X_WIRE_CTRL_TXNRX_MASK;
        break;
    case GC080X_PIN_CTRL_IN_0:
        mask = (1u << 0);
        break;
    case GC080X_PIN_CTRL_IN_1:
        mask = (1u << 1);
        break;
    case GC080X_PIN_CTRL_IN_2:
        mask = (1u << 2);
        break;
    case GC080X_PIN_CTRL_IN_3:
        mask = (1u << 3);
        break;
    default:
        return;
    }

    if (lvl == GC080X_PIN_HIGH) {
        ctx->wire_ctrl_shadow = (uint8_t)(ctx->wire_ctrl_shadow | mask);
    } else {
        ctx->wire_ctrl_shadow = (uint8_t)(ctx->wire_ctrl_shadow & (uint8_t)(~mask));
    }

    if (gc080x_linux_axi_write(ctx, GC080X_AXI_REG_WIRE_CTRL, ctx->wire_ctrl_shadow) != 0) {
        gc080x_print("gc080x_io_set wire control failed, pin=%d lvl=%d\n", pin, lvl);
    }
}

void gc080x_spi_set(gc080x_handle_t dev_handle, uint16_t reg_addr, uint8_t value)
{
    gc080x_linux_ctx_t *ctx = gc080x_ctx_from_handle(dev_handle);

    if (ctx == NULL || gc080x_linux_spi_write(ctx, reg_addr, value) != 0) {
        gc080x_print("gc080x_spi_set failed, reg=0x%03x value=0x%02x\n", reg_addr, value);
    }
}

uint8_t gc080x_spi_get(gc080x_handle_t dev_handle, uint16_t reg_addr)
{
    gc080x_linux_ctx_t *ctx = gc080x_ctx_from_handle(dev_handle);
    uint8_t value = 0u;

    if (ctx == NULL || gc080x_linux_spi_read(ctx, reg_addr, &value) != 0) {
        gc080x_print("gc080x_spi_get failed, reg=0x%03x\n", reg_addr);
        return 0u;
    }

    return value;
}

void gc080x_io_set(gc080x_handle_t dev_handle, gc080x_pin_e pin, gc080x_pin_lvl_e lvl)
{
    gc080x_linux_ctx_t *ctx = gc080x_ctx_from_handle(dev_handle);

    if (ctx == NULL) {
        gc080x_print("gc080x_io_set failed, handle is NULL\n");
        return;
    }

    if (pin == GC080X_PIN_RESET) {
        if (gc080x_linux_axi_write(ctx, GC080X_AXI_REG_CAT_RESET_B, (lvl == GC080X_PIN_HIGH) ? 1u : 0u) != 0) {
            gc080x_print("gc080x_io_set reset failed, lvl=%d\n", lvl);
        }
        return;
    }

    gc080x_wire_ctrl_update(ctx, pin, lvl);
}

void    gc080x_us_delay (uint32_t delay_us)
{
    usleep(delay_us);
}

/**
 * @brief Debug log output function (to be adapted by user for target platform)
 * 
 * This function is used to output driver debug information. The user should 
 * implement this function according to the target platform, such as redirecting 
 * to UART, USB, storage devices, etc.
 * 
 * @param fmt Format string, compatible with printf style
 * @param ... Variable argument list
 */
void gc080x_print(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    vprintf(fmt, args);

    va_end(args);
}

