/***************************************************************************//**
 *   @file   gc080x_hal.c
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

#include "./gc080x_hal.h"

void gc080x_adc_init(gc080x_handle_t dev_handle,ena_e chn_ena[2])
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_spi_set(dev_handle, 0x6b5, 0x00);
    gc080x_spi_set(dev_handle, 0x6b4, 0x00);
    gc080x_spi_set(dev_handle, 0x6b4, 0x30);
    gc080x_spi_set(dev_handle, 0x6b5, 0xee);

    // set adc weight
    if(chn_ena[0]==1)
    {
        gc080x_spi_set(dev_handle, 0x699, 0x14);
        gc080x_spi_set(dev_handle, 0x69A, 0x03);
        gc080x_spi_set(dev_handle, 0x69B, 0xFA);
        gc080x_spi_set(dev_handle, 0x699, 0xB4);
        gc080x_spi_set(dev_handle, 0x699, 0x15);
        gc080x_spi_set(dev_handle, 0x69A, 0xFC);
        gc080x_spi_set(dev_handle, 0x69B, 0x06);
        gc080x_spi_set(dev_handle, 0x699, 0xB5);
        gc080x_spi_set(dev_handle, 0x699, 0x00);
        gc080x_spi_set(dev_handle, 0x69C, 0x14);
        gc080x_spi_set(dev_handle, 0x69D, 0x03);
        gc080x_spi_set(dev_handle, 0x69E, 0xFA);
        gc080x_spi_set(dev_handle, 0x69C, 0xB4);
        gc080x_spi_set(dev_handle, 0x69C, 0x15);
        gc080x_spi_set(dev_handle, 0x69D, 0xFC);
        gc080x_spi_set(dev_handle, 0x69E, 0x06);
        gc080x_spi_set(dev_handle, 0x69C, 0xB5);
        gc080x_spi_set(dev_handle, 0x69C, 0x00);
        gc080x_spi_set(dev_handle, 0x699, 0x14);
        gc080x_spi_set(dev_handle, 0x69A, 0x03);
        gc080x_spi_set(dev_handle, 0x69B, 0xFA);
        gc080x_spi_set(dev_handle, 0x699, 0x74);
        gc080x_spi_set(dev_handle, 0x699, 0x15);
        gc080x_spi_set(dev_handle, 0x69A, 0xFC);
        gc080x_spi_set(dev_handle, 0x69B, 0x06);
        gc080x_spi_set(dev_handle, 0x699, 0x75);
        gc080x_spi_set(dev_handle, 0x699, 0x00);
        gc080x_spi_set(dev_handle, 0x69C, 0x14);
        gc080x_spi_set(dev_handle, 0x69D, 0x03);
        gc080x_spi_set(dev_handle, 0x69E, 0xFA);
        gc080x_spi_set(dev_handle, 0x69C, 0x74);
        gc080x_spi_set(dev_handle, 0x69C, 0x15);
        gc080x_spi_set(dev_handle, 0x69D, 0xFC);
        gc080x_spi_set(dev_handle, 0x69E, 0x06);
        gc080x_spi_set(dev_handle, 0x69C, 0x75);
        gc080x_spi_set(dev_handle, 0x69C, 0x00);
    }
    
    if(chn_ena[1]==1)
    {
        gc080x_spi_set(dev_handle, 0x6B7, 0x14);
        gc080x_spi_set(dev_handle, 0x6B8, 0x03);
        gc080x_spi_set(dev_handle, 0x6B9, 0xFA);
        gc080x_spi_set(dev_handle, 0x6B7, 0xB4);
        gc080x_spi_set(dev_handle, 0x6B7, 0x15);
        gc080x_spi_set(dev_handle, 0x6B8, 0xFC);
        gc080x_spi_set(dev_handle, 0x6B9, 0x06);
        gc080x_spi_set(dev_handle, 0x6B7, 0xB5);
        gc080x_spi_set(dev_handle, 0x6B7, 0x00);
        gc080x_spi_set(dev_handle, 0x6BA, 0x14);
        gc080x_spi_set(dev_handle, 0x6BB, 0x03);
        gc080x_spi_set(dev_handle, 0x6BC, 0xFA);
        gc080x_spi_set(dev_handle, 0x6BA, 0xB4);
        gc080x_spi_set(dev_handle, 0x6BA, 0x15);
        gc080x_spi_set(dev_handle, 0x6BB, 0xFC);
        gc080x_spi_set(dev_handle, 0x6BC, 0x06);
        gc080x_spi_set(dev_handle, 0x6BA, 0xB5);
        gc080x_spi_set(dev_handle, 0x6BA, 0x00);
        gc080x_spi_set(dev_handle, 0x6B7, 0x14);
        gc080x_spi_set(dev_handle, 0x6B8, 0x03);
        gc080x_spi_set(dev_handle, 0x6B9, 0xFA);
        gc080x_spi_set(dev_handle, 0x6B7, 0x74);
        gc080x_spi_set(dev_handle, 0x6B7, 0x15);
        gc080x_spi_set(dev_handle, 0x6B8, 0xFC);
        gc080x_spi_set(dev_handle, 0x6B9, 0x06);
        gc080x_spi_set(dev_handle, 0x6B7, 0x75);
        gc080x_spi_set(dev_handle, 0x6B7, 0x00);
        gc080x_spi_set(dev_handle, 0x6BA, 0x14);
        gc080x_spi_set(dev_handle, 0x6BB, 0x03);
        gc080x_spi_set(dev_handle, 0x6BC, 0xFA);
        gc080x_spi_set(dev_handle, 0x6BA, 0x74);
        gc080x_spi_set(dev_handle, 0x6BA, 0x15);
        gc080x_spi_set(dev_handle, 0x6BB, 0xFC);
        gc080x_spi_set(dev_handle, 0x6BC, 0x06);
        gc080x_spi_set(dev_handle, 0x6BA, 0x75);
        gc080x_spi_set(dev_handle, 0x6BA, 0x00);
    }
    
    FUNC_QUIT();        
    return;
}

void gc080x_adc_clk_div_reg_set(gc080x_handle_t dev_handle , uint16_t div_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  div_reg; 
    const uint16_t addr = 0x6F0;
    fn_cal_adc_dac_ratio  (div_num, &div_reg);
    gc080x_spi_set(dev_handle,addr,div_reg);
    FUNC_QUIT();
}

void gc080x_adc_clk_div_lut_set(gc080x_handle_t dev_handle, uint8_t bw_index,  uint16_t div_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr = 657+  ((uint16_t)bw_index)*87+6;    
    uint8_t  lut_val[4];
    uint8_t  div_reg; 
    
    fn_cal_adc_dac_ratio  (div_num, &div_reg);
    gc080x_lut_word_get                (dev_handle,TRX_BW_LUT,addr,lut_val);
    lut_val[2] = div_reg;
    gc080x_lut_word_set                (dev_handle,TRX_BW_LUT,addr,lut_val);
    FUNC_QUIT();
}

uint8_t gc080x_adc_clk_div_lut_get(gc080x_handle_t dev_handle, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint16_t addr = 657+  ((uint16_t)bw_index)*87+6;
    uint8_t  lut_val[4];
    gc080x_lut_word_get                (dev_handle,TRX_BW_LUT,addr,lut_val);

    FUNC_QUIT();
    return lut_val[2];
}

void gc080x_adc_data_get(gc080x_handle_t dev_handle,trx_chn_e chn, uint8_t pos_sel, uint16_t num, int16_t * adc_i, int16_t * adc_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_ctrl_list[2] = {0x0F8,0x0F9};
    const uint8_t  reg_pos_list  [2] = {5,2};

    uint8_t   val_h;
    uint8_t   val_l;
    uint32_t  val_u;
    int32_t   val_s;
    int16_t * adc_sel;
    uint8_t   val_save;
    iq_sel_e  iq_sel;

    uint16_t  ctrl_addr = addr_ctrl_list[chn];
    uint8_t   reg_pos   = reg_pos_list[pos_sel]; // 0 : adc | 1 : fir

    if(num>1024||num==0)
    {
        num = 1024;
    }

    val_save = gc080x_spi_get(dev_handle,ctrl_addr);
    gc080x_spi_set(dev_handle,ctrl_addr,0x10);
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x0);
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x4);
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x0);

    // adc reset
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x8);
    gc080x_us_delay(1);
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x0);

    // wait .
    gc080x_us_delay(200);
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x4);
    gc080x_spi_set(dev_handle,ctrl_addr,(reg_pos<<4)|0x0);

    // read i
    uint16_t i;
    uint16_t addr_ofst;

    for(iq_sel=SEL_I;iq_sel<=SEL_Q;iq_sel++)
    {
        addr_ofst = (iq_sel==SEL_I)?     0:  1024;
        adc_sel   = (iq_sel==SEL_I)? adc_i: adc_q;
        for(i=0;i<num;i++)
        {
            gc080x_spi_set(dev_handle,ctrl_addr     ,(reg_pos<<4)|0x04);
            gc080x_spi_set(dev_handle,0x0B6         ,(uint8_t)((addr_ofst+i)>>8  ));
            gc080x_spi_set(dev_handle,0x0B7         ,(uint8_t)((addr_ofst+i)&0xFF));
            gc080x_spi_set(dev_handle,ctrl_addr     ,(reg_pos<<4)|0x0C);

            val_h = gc080x_spi_get(dev_handle,0x0BE);
            val_l = gc080x_spi_get(dev_handle,0x0BF);
            val_u = (((uint32_t)val_h)<<8) | (uint32_t)val_l;

            if(val_u>(1<<15))
            {
                val_s = (int32_t)val_u - (1<<16);
            }
            else
            {
                val_s = (int32_t)val_u;
            }
            adc_sel[i] = (int16_t)val_s;
            gc080x_spi_set(dev_handle,ctrl_addr     ,(reg_pos<<4)|0x04);
        }
    }

    gc080x_spi_set(dev_handle,ctrl_addr,val_save);
    FUNC_QUIT();
}

int8_t gc080x_auxadc_init(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    uint8_t tmp;

    tmp = gc080x_spi_get(dev_handle, 0x6F1);
    tmp = tmp & 0xF0;
    tmp = tmp | 0x0B;
    gc080x_spi_set(dev_handle, 0x6F1, tmp);

    FUNC_QUIT();
    return rslt;
}

// DMA
int8_t gc080x_auxadc_rst(gc080x_handle_t dev_handle, auxadc_sel_e index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;

    if (index)
    {
        gc080x_spi_set(dev_handle, 0x86A, 0x30);
        gc080x_spi_set(dev_handle, 0x86A, 0x00);
        gc080x_spi_set(dev_handle, 0x86A, 0x00);
        gc080x_spi_set(dev_handle, 0x86A, 0x00);
        gc080x_spi_set(dev_handle, 0x86A, 0x30);
        gc080x_spi_set(dev_handle, 0x86A, 0x31);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x861, 0x30);
        gc080x_spi_set(dev_handle, 0x861, 0x00);
        gc080x_spi_set(dev_handle, 0x861, 0x00);
        gc080x_spi_set(dev_handle, 0x861, 0x00);
        gc080x_spi_set(dev_handle, 0x861, 0x30);
        gc080x_spi_set(dev_handle, 0x861, 0x31);
    }
    FUNC_QUIT();
    return rslt;
}

/*
./GC080X_CMD REG_S 0xD2E 0x4F
7    RG_RX1ADC_WORKMODE_CTRL        RW 0   0: the source selection of RX1ADC input is determined by workmode of ADC,
                                              normal operation or calibration mode.
                                           1: the source selection of RX1ADC input is determined by RG_RX1ADC_WORKMODE_SEL<1:0>
6    RG_AUXADC1_CLKINBUFF_HL_SEL    RW 1   0: AUXADC1 CLK is DC coupled input; 1: AUXADC1 CLK is AC coupled input
5    RG_AUXADC1_DIV2_INSWAP_EN      RW 0   1: AUXADC1 Input config is swapped
4    RG_AUXADC1_INPUT_DIV2_EN       RW 0   1: AUXADC1 Input DIV2 enable
3    RG_RX2ADC_WORKMODE_CTRL        RW 1   0: the source selection of RX2ADC input is determined by workmode of ADC, normal operation or calibration mode.
                                           1: the source selection of RX2ADC input is determined by RG_RX2ADC_WORKMODE_SEL<1:0>
2    RG_AUXADC2_CLKINBUFF_HL_SEL    RW 1   0: AUXADC2 CLK is DC coupled input; 1: AUXADC1 CLK is AC coupled input
1    RG_AUXADC2_DIV2_INSWAP_EN      RW 1   1: AUXADC2 Input config is swapped
0    RG_AUXADC2_INPUT_DIV2_EN       RW 1   1: AUXADC2 Input DIV2 enable
*/
void gc080x_auxadc_input_div2_ena(gc080x_handle_t dev_handle, auxadc_sel_e index, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    const reg_bit_e auxadc_div2_bits[2] = {BIT4, BIT0};
    const uint16_t  addr = 0xD2E;

    val = gc080x_spi_get(dev_handle, addr);
    val = BITS_SET((uint8_t)ena,val,auxadc_div2_bits[index],auxadc_div2_bits[index]);
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return;
}

void gc080x_auxadc_mode_set (gc080x_handle_t dev_handle,auxadc_sel_e index, auxadc_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_swap[2] = {0x860,0x869};
    const uint16_t addr_gnd [2] = {0x861,0x86A};

    // swap mode
    gc080x_spi_set(dev_handle,addr_swap[index], (mode&0x1)? 0x80 : 0x00);

    // dc to ground
    if(mode<=AUXADC_MODE_DC_SWAP) // DC
    {
        if(mode==AUXADC_MODE_DC)
        {
            gc080x_spi_set(dev_handle,addr_gnd [index], 0x71); // 0x71 N to ground
        }
        else
        {
            gc080x_spi_set(dev_handle,addr_gnd [index], 0xB1);
        }
    }
    else
    {
        gc080x_spi_set(dev_handle,addr_gnd [index], 0x31);
    }
    FUNC_QUIT();
}

void gc080x_auxadc_mode_clr (gc080x_handle_t dev_handle,auxadc_sel_e index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_swap[2] = {0x860,0x869};
    const uint16_t addr_gnd [2] = {0x861,0x86A};

    // swap mode
    gc080x_spi_set(dev_handle,addr_swap[index], 0x00);
    gc080x_spi_set(dev_handle,addr_gnd [index], 0x31);

    FUNC_QUIT();
}

int16_t gc080x_auxadc_val_get(gc080x_handle_t dev_handle, auxadc_sel_e index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_0[2] = {0x865,0x86E};
    const uint16_t addr_1[2] = {0x866,0x86F};
    uint8_t  val_h;
    uint8_t  val_l;
    int16_t  auxadc_val;

    gc080x_spi_set(dev_handle,addr_0[index],0x80);
    gc080x_us_delay(1);
    val_h = gc080x_spi_get(dev_handle, addr_0[index]) & 0x3;
    val_l = gc080x_spi_get(dev_handle, addr_1[index]);
    gc080x_spi_set(dev_handle,addr_0[index],0x00);

    auxadc_val = (((int16_t)val_h)<<8) + ((int16_t)val_l);
    if((val_h>>1)==0x1)
    {
        auxadc_val = auxadc_val-1024;
    }

    FUNC_QUIT();
    return auxadc_val;
}

int8_t gc080x_auxadc_dc_read(gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t read_cnt , int32_t *value)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i;
    int16_t read_num;
    int16_t *auxadc_buffer;
    int32_t sum_nswap ;
    int32_t sum_swap  ;

    read_num = ((int16_t)read_cnt);

    auxadc_buffer = (int16_t *) malloc (read_num  * sizeof(int16_t));
    if (auxadc_buffer == NULL)
    {
        ERROR_HANDLE("malloc error");
        FUNC_QUIT();
        return GC080X_ERR_NUL_PTR;
    }

    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_DC);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }

    gc080x_us_delay(10);
    //printf("AUXADC MODE DC : \n");
    //for(i=0;i<read_num;i++)
    //{
    //    printf("%5d",auxadc_buffer[i]);
    //    if(i%8==7)
    //    {
    //        printf("\n");
    //    }
    //}
    //printf("\n");

    sum_nswap = 0;
    for (i = 0; i < read_num; i++)
    {
        sum_nswap = sum_nswap + (int32_t)auxadc_buffer[i];
    }

    sum_swap = 0;
    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_DC_SWAP);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }
    //printf("AUXADC MODE DC SWAP: \n");
    //for(i=0;i<read_num;i++)
    //{
    //    printf("%5d",auxadc_buffer[i]);
    //    if(i%8==7)
    //    {
    //        printf("\n");
    //    }
    //}
    //printf("\n");

    for (i = 0; i < read_num; i++)
    {
        sum_swap = sum_swap + (int32_t)auxadc_buffer[i];
    }

    *value = (sum_nswap - sum_swap);

    //printf("nswap: %d | swap : %d | result %d\n",
    //       sum_nswap/ (read_num*3/4 - read_num/4),
    //       sum_swap / (read_num*3/4 - read_num/4),
    //       *value);

    free(auxadc_buffer);

    FUNC_QUIT();
    return GC080X_OK;
}

int8_t gc080x_auxadc_ac_read(gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t read_cnt , int32_t *value)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i;
    int16_t read_num;
    int16_t *auxadc_buffer;
    int32_t sum_nswap ;
    int32_t sum_swap  ;

    read_num = ((int16_t)read_cnt) ;

    auxadc_buffer = (int16_t *) malloc (read_num  * sizeof(int16_t));
    if (auxadc_buffer == NULL)
    {
        ERROR_HANDLE("malloc error");
        FUNC_QUIT();
        return GC080X_ERR_NUL_PTR;
    }

    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_AC);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }

    sum_nswap = 0;
    for (i = 0; i < read_num; i++)
    {
        sum_nswap = sum_nswap + (int32_t)auxadc_buffer[i];
    }

    sum_swap = 0;
    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_AC_SWAP);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }

    for (i = 0; i < read_num; i++)
    {
        sum_swap = sum_swap + (int32_t)auxadc_buffer[i];
    }

    *value = (sum_nswap - sum_swap);

    //printf("nswap: %d | swap : %d | mean %d\n",
    //       sum_nswap ,
    //       sum_swap ,
    //       *value);

    free(auxadc_buffer);

    FUNC_QUIT();
    return GC080X_OK;
}

/*
int8_t gc080x_auxadc_dc_read(gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t read_cnt , int32_t *value)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i;
    int16_t read_num;
    int16_t *auxadc_buffer;
    int32_t sum_nswap ;
    int32_t sum_swap  ;

    read_num = ((int16_t)read_cnt) * 2;

    auxadc_buffer = (int16_t *) malloc (read_num  * sizeof(int16_t));
    if (auxadc_buffer == NULL)
    {
        ERROR_HANDLE("malloc error");
        FUNC_QUIT();
        ;
    }

    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_DC);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }
    //printf("AUXADC MODE DC : \n");
    //for(i=0;i<read_num;i++)
    //{
    //    printf("%5d",auxadc_buffer[i]);
    //    if(i%8==0)
    //    {
    //        printf("\n");
    //    }
    //}
    //printf("\n");
    simple_sort(read_num, auxadc_buffer);

    sum_nswap = 0;
    for (i = read_num/4; i < read_num*3/4; i++)
    {
        sum_nswap = sum_nswap + (int32_t)auxadc_buffer[i];
    }

    sum_swap = 0;
    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_DC_SWAP);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }
    //printf("AUXADC MODE DC SWAP: \n");
    //for(i=0;i<read_num;i++)
    //{
    //    printf("%5d",auxadc_buffer[i]);
    //    if(i%8==0)
    //    {
    //        printf("\n");
    //    }
    //}
    //printf("\n");
    simple_sort(read_num, auxadc_buffer);

    for (i = read_num/4; i < read_num*3/4; i++)
    {
        sum_swap = sum_swap + (int32_t)auxadc_buffer[i];
    }

    *value = (sum_nswap - sum_swap);

    //printf("nswap: %d | swap : %d | result %d\n",
    //       sum_nswap/ (read_num*3/4 - read_num/4),
    //       sum_swap / (read_num*3/4 - read_num/4),
    //       *value);

    free(auxadc_buffer);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_auxadc_ac_read(gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t read_cnt , int32_t *value)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i;
    int16_t read_num;
    int16_t *auxadc_buffer;
    int32_t sum_nswap ;
    int32_t sum_swap  ;

    read_num = ((int16_t)read_cnt) * 2;

    auxadc_buffer = (int16_t *) malloc (read_num * 2 * sizeof(int16_t));
    if (auxadc_buffer == NULL)
    {
        ERROR_HANDLE("malloc error");
        FUNC_QUIT();
        ;
    }

    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_AC);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }
    simple_sort(read_num, auxadc_buffer);

    sum_nswap = 0;
    for (i = read_num/4; i < read_num*3/4; i++)
    {
        sum_nswap = sum_nswap + (int32_t)auxadc_buffer[i];
    }

    sum_swap = 0;
    gc080x_auxadc_mode_set ( dev_handle, index, AUXADC_MODE_AC_SWAP);
    for (i = 0; i < read_num; i++)
    {
        auxadc_buffer[i] = gc080x_auxadc_val_get(dev_handle,index);
    }
    simple_sort(read_num, auxadc_buffer);

    for (i = read_num/4; i < read_num*3/4; i++)
    {
        sum_swap = sum_swap + (int32_t)auxadc_buffer[i];
    }

    *value = (sum_nswap - sum_swap);

    //printf("nswap: %d | swap : %d | mean %d\n",
    //       sum_nswap ,
    //       sum_swap ,
    //       *value);

    free(auxadc_buffer);

    FUNC_QUIT();
    return 0;
}
*/

#if 0

uint16_t gc080x_auxadc_get(gc080x_handle_t dev_handle, auxadc_sel_e index, uint8_t non_swap)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t auxadc_val;
    uint8_t auxadc_val_h, auxadc_val_l;

    if (index==AUXADC2)
    {
        if (non_swap)
        {
            gc080x_spi_set(dev_handle, 0x869, 0x00);
            gc080x_spi_set(dev_handle, 0x86A, 0x71);
        }
        else
        {
            gc080x_spi_set(dev_handle, 0x869, 0x80);
            gc080x_spi_set(dev_handle, 0x86A, 0xB1);
        }
        gc080x_spi_set(dev_handle, 0x86E, 0x00);
        gc080x_spi_set(dev_handle, 0x86E, 0x80);
        auxadc_val_h = gc080x_spi_get(dev_handle, 0x86E);
        auxadc_val_l = gc080x_spi_get(dev_handle, 0x86F);
        gc080x_spi_set(dev_handle, 0x86E, 0x00);
    }
    else
    {
        if (non_swap)
        {
            gc080x_spi_set(dev_handle, 0x860, 0x00);
            gc080x_spi_set(dev_handle, 0x861, 0x71);
        }
        else
        {
            gc080x_spi_set(dev_handle, 0x860, 0x80);
            gc080x_spi_set(dev_handle, 0x861, 0xB1);
        }
        gc080x_spi_set(dev_handle, 0x865, 0x00);
        gc080x_spi_set(dev_handle, 0x865, 0x80);
        auxadc_val_h = gc080x_spi_get(dev_handle, 0x865);
        auxadc_val_l = gc080x_spi_get(dev_handle, 0x866);
        gc080x_spi_set(dev_handle, 0x865, 0x00);
    }

    auxadc_val = (auxadc_val_h << 8) | auxadc_val_l;
    FUNC_QUIT();
    return auxadc_val;
}

int32_t gc080x_auxadc_rpt(gc080x_handle_t dev_handle, auxadc_sel_e index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t auxadc_nonswap_val_h, auxadc_nonswap_val_l;
    uint8_t auxadc_swap_val_h, auxadc_swap_val_l;
    uint8_t sign_nswap_bit, sign_swap_bit;
    uint16_t auxadc_nonswap_val, auxadc_swap_val;
    int32_t nonswap_val, swap_val, value;
    uint16_t tmp;

    //read non swap
    tmp = gc080x_auxadc_get(dev_handle, index, 1);
    auxadc_nonswap_val_h = (tmp >> 8) & 0xFF;
    auxadc_nonswap_val_l = tmp & 0xFF;
    sign_nswap_bit = (auxadc_nonswap_val_h >> 1) & 0x1;
    auxadc_nonswap_val_h = auxadc_nonswap_val_h & 0x3;
    auxadc_nonswap_val = (auxadc_nonswap_val_h << 8) | auxadc_nonswap_val_l;
    if (sign_nswap_bit)
    {
        nonswap_val = auxadc_nonswap_val - 1024;
    }
    else
    {
        nonswap_val = auxadc_nonswap_val;
    }
    nonswap_val = nonswap_val * 2;

    //read swap
    tmp = gc080x_auxadc_get(dev_handle, index, 0);
    auxadc_swap_val_h = (tmp >> 8) & 0xFF;
    auxadc_swap_val_l = tmp & 0xFF;
    sign_swap_bit = (auxadc_swap_val_h >> 1) & 0x1;
    auxadc_swap_val_h = auxadc_swap_val_h & 0x3;
    auxadc_swap_val = (auxadc_swap_val_h << 8) | auxadc_swap_val_l;
    if (sign_swap_bit)
    {
        swap_val = auxadc_swap_val - 1024;
    }
    else
    {
        swap_val = auxadc_swap_val;
    }
    swap_val = swap_val * 2;

    value = (nonswap_val - swap_val) / 2;

    //printf("nswap: %d | swap : %d | mean %d\n",nonswap_val/2,swap_val/2,value);
    FUNC_QUIT();
    return value;
}

int8_t gc080x_auxadc_read(gc080x_handle_t dev_handle, auxadc_sel_e index, int32_t read_cnt, int32_t *value)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    int32_t i, *a, calc;

    if (read_cnt <= 0)
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    a = (int32_t *) malloc (read_cnt * sizeof(int32_t));
    if (a == NULL)
    {
        FUNC_QUIT();
        return GC080X_ERR_NUL_PTR;
    }

    for (i = 1; i <= read_cnt; i++)
    {
        calc = gc080x_auxadc_rpt(dev_handle, index);
        a[i - 1] = calc;
        //printf("%d\n",a[i-1]);
    }
    //printf("sum is %d\n",calc);
    calc = 0;
    simple_sort(read_cnt, a);
    for (i = 1; i <= read_cnt; i++)
    {
        calc = calc + a[i - 1];
    }
    calc = calc / read_cnt;
    *value = calc;
    //printf("value is %d\n",calc);
    free(a);
    FUNC_QUIT();
    return rslt;
}

#endif

// 0x05C<7:0>   Used to read out register of 0x900
// 0x05D<7:0>   Used to read out register of 0x901
// 0x05E<7:0>   Used to read out register of 0x902
// 0x05F<7:0>   Used to read out register of 0x903
// 0x060<7:0>   Used to read out register of 0x904

int8_t gc080x_cm_init(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret;
    uint8_t val_0;
    uint8_t val_1;

    /*
    ./GC080X_CMD REG_S 0x900 0x07
    7    RESERVED             RO 0
    6    RESERVED             RO 0
    5    RESERVED             RO 0
    4    RESERVED             RO 0
    3    RG_CM_IVREF_COMP_EN  RW 0 1：IVREF Comparator Enable. 0：IVREF Comparator Disable.
    2    RG_CM_MDIG_LDO_EN    RW 1 1：MDIG LDO Enable. 0：MDIG LDO Disable.
    1    RG_CM_IVREF_EN       RW 1 1：IVREF Enable. 0：IVREF Disable.
    0    RG_CM_VIO_LDO_EN     RW 1 1：VIOLDO Enable. 0：VIOLDO Disable.
    */
    gc080x_spi_set(dev_handle, 0x900, 0x07);

    /*
    ./GC080X_CMD REG_S 0x904 0xA4
    7    RG_CM_MDIG_LDO_SIZE[3] RW 1 904 <7:6> MDIG LDO PM SIZE Selection.
    6    RG_CM_MDIG_LDO_SIZE[2] RW 0
    5    RG_CM_MDIG_LDO_SIZE[1] RW 1 904 <5:4> Used for IVREF R Selection.
    4    RG_CM_MDIG_LDO_SIZE[0] RW 0 00-> ~122K (default), 01 -> ~118K,  10 -> ~114K, 11-> ~110K.
    3    RG_CM_MDIG_LDO_OUT[3]  RW 0 MDIG LDO Output Voltage Selection.
    2    RG_CM_MDIG_LDO_OUT[2]  RW 1 <3:0>: 0100 -> ~1.1V.
    1    RG_CM_MDIG_LDO_OUT[1]  RW 0  gc080x_LDOCAL will generate this value.
    0    RG_CM_MDIG_LDO_OUT[0]  RW 0
    */
    gc080x_spi_set(dev_handle, 0x904, 0xA4);

    gc080x_us_delay(1000);
    // check output
    val_0 = gc080x_spi_get(dev_handle,0x05C);
    val_1 = gc080x_spi_get(dev_handle,0x060);

    if(val_0 == 0x07 && val_1 == 0xA4)
    {
        ret = GC080X_OK;
    }
    else
    {
        gc080x_print("gc080x_cm_init readback mismatch: reg[0x05C]=0x%02x reg[0x060]=0x%02x\n", val_0, val_1);
        ret = GC080X_ERR_SPI;
    }

    FUNC_QUIT();
    return ret;
}

uint8_t gc080x_cm_comp_get(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle, 0x850);
    val = val & 0x1;
    FUNC_QUIT();
    return val;
}

void gc080x_cm_ibg_set(gc080x_handle_t dev_handle,uint8_t rcal_reg)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint16_t addr;
    uint8_t  val;
    addr = 0x902;
    val  = rcal_reg;
    /*
    ./GC080X_CMD REG_S 0x902 REG
    7    RESERVED                 RO *
    6    RESERVED                 RO *
    5    RG_CM_IVREF_IBG[5]       RW * IVREF IBG code. Default: 902 <5:0> 100000 (When 904 <5:4> = 00)
    4    RG_CM_IVREF_IBG[4]       RW *
    3    RG_CM_IVREF_IBG[3]       RW * gc080x_RCAL will generate this value.
    2    RG_CM_IVREF_IBG[2]       RW * Results can be read at DIG_TOP 0x05E.
    1    RG_CM_IVREF_IBG[1]       RW *
    0    RG_CM_IVREF_IBG[0]       RW *
    */
    gc080x_spi_set(dev_handle, addr, val);
    FUNC_QUIT();
    return;
}

void gc080x_cm_iptat_set(gc080x_handle_t dev_handle,uint8_t rcal_reg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    /*
    ./GC080X_CMD REG_S 0x903 0x00
    7    RESERVED                 RO *
    6    RESERVED                 RO *
    5    RG_CM_IVREF_IPTAT[5]     RW * IVREF IPT code. Should be same as 902 <5:0>.
    4    RG_CM_IVREF_IPTAT[4]     RW * gc080x_RCAL will generate this value.
    3    RG_CM_IVREF_IPTAT[3]     RW * Results can be read at DIG_TOP 0x05F.
    2    RG_CM_IVREF_IPTAT[2]     RW *
    1    RG_CM_IVREF_IPTAT[1]     RW *
    0    RG_CM_IVREF_IPTAT[0]     RW *
    */
    gc080x_spi_set(dev_handle, 0x903, rcal_reg);
    FUNC_QUIT();
    return;
}

void gc080x_cm_cal_set(gc080x_handle_t dev_handle, uint8_t rcal_reg)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_cm_ibg_set  (dev_handle,rcal_reg);
    gc080x_cm_iptat_set(dev_handle,rcal_reg);

    FUNC_QUIT();
    return;
}

void gc080x_cm_cal_ena(gc080x_handle_t dev_handle, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint16_t addr;
    uint8_t  val;

    addr = 0x05C;
    val = gc080x_spi_get(dev_handle, addr);
    val = (val & 0x7) | (ena<<3);

    addr = 0x900;
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return;
}

void gc080x_cm_vio_rsel_set(gc080x_handle_t dev_handle, uint8_t rsel )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle, 0x05D);//read 0x5d for 0x901
    val = BITS_SET(rsel,val,7,6);
    gc080x_spi_set(dev_handle,0x901,val);

    FUNC_QUIT();
    return ;
}

void gc080x_cm_fc_ena(gc080x_handle_t dev_handle , ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint8_t set_val;
    val    = gc080x_spi_get(dev_handle, 0x05D);//read 0x5d for 0x901
    set_val = (ena==ENA_ON)? 0x3:0x0;
    val = BITS_SET(set_val,val,3,2);

    /*
    ./GC080X_CMD REG_S 0x901 0x00
    7    RG_CM_VIO_RSEL[1]        RW   VIOLDO output voltage selection. 00-> ~1.7V, 01-> ~1.8V, 10-> ~1.9V, 11-> ~2.1V.
    6    RG_CM_VIO_RSEL[0]        RW
    5    RG_CM_MDIG_LDO_BYPASS_EN RW   1：MDIG LDO Bypass Enable. 0：MDIG LDO Bypass Disable.
    4    RG_CM_VIO_LDO_BYPASS     RW   1：VIO LDO Bypass Enable. 0：VIO LDO Bypass Disable.
    3    RG_CM_MDIG_LDO_FC_EN     RW * 1：MDIG LDO Fast Charge Enable. 0：MDIG LDO Fast Charge Disable.
    2    RG_CM_IVREF_FC_EN        RW * 1：IVREF Fast Charge Enable. 0：IVREF Fast Charge Disable.
    1    RG_CM_MDIG_LDO_LD_EN     RW   Floating.
    0    RG_CM_VIO_LDO_LD_EN      RW   1：VIOLDO LD Enable. 0：VIOLDO LD Enable.
    */
    gc080x_spi_set(dev_handle,0x901,val);
    FUNC_QUIT();
    return ;
}

void gc080x_cm_vio_bypass_set(gc080x_handle_t dev_handle, ena_e bypass_en )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,0x05D);
    val = BITS_SET(bypass_en , val, 4, 4);
    gc080x_spi_set(dev_handle, 0x901,val);
    FUNC_QUIT();
}

void gc080x_cm_vio_ldo_ld_en(gc080x_handle_t dev_handle, ena_e ena )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,0x05D);
    val = BITS_SET(ena , val, 0, 0);
    gc080x_spi_set(dev_handle, 0x901,val);

    FUNC_QUIT();
}

void gc080x_cm_mdig_ld_en(gc080x_handle_t dev_handle, ena_e ena )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,0x05D);
    val = BITS_SET(ena , val, 1, 1);
    gc080x_spi_set(dev_handle, 0x901,val);

    FUNC_QUIT();
}

void gc080x_dac_manual_ena(gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr = (TRX_CHN1 == chn) ? 0x790:0x7A3;
    hal_spi_bits_set(dev_handle,addr,(ena==ENA_ON)? 1:0,BIT0,BIT0);
    FUNC_QUIT();
    return ;
}

void gc080x_dac_ena(gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint16_t addr = (TRX_CHN1 == chn) ? 0x791:0x7A4;
    gc080x_spi_set(dev_handle,addr,ena==ENA_ON?0x7F:0x00);
    FUNC_QUIT();
    return ;
}

void gc080x_dac_init(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();        

    gc080x_dac_ena(dev_handle, TRX_CHN1, ENA_ON);
    gc080x_dac_ena(dev_handle, TRX_CHN2, ENA_ON);

    FUNC_QUIT();            
    return ;
}
/*
./GC080X_CMD REG_S 0x604 0x00
7    DA_SYSPLL_DIV16_FORDAC_EN8 RW 0 Divided by 16 enable in the 8th stage of DAC clock post-divider
6    DA_SYSPLL_DIV4_FORDAC_EN7  RW 0 Divided by 4  enable in the 7th stage of DAC clock post-divider
5    DA_SYSPLL_DIV5_FORDAC_EN6  RW 0 Divided by 5  enable in the 6th stage of DAC clock post-divider
4    DA_SYSPLL_DIV3_FORDAC_EN5  RW 0 Divided by 3  enable in the 5th stage of DAC clock post-divider
3    DA_SYSPLL_DIV2_FORDAC_EN4  RW 0 Divided by 2  enable in the 4th stage of DAC clock post-divider
2    DA_SYSPLL_DIV5_FORDAC_EN3  RW 0 Divided by 5  enable in the 3rd stage of DAC clock post-divider
1    DA_SYSPLL_DIV3_FORDAC_EN2  RW 0 Divided by 3  enable in the 2nd stage of DAC clock post-divider
0    DA_SYSPLL_DIV2_FORDAC_EN1  RW 0 Divided by 2  enable in the 1st stage of DAC clock post-divider
*/

void gc080x_dac_clk_div_reg_set(gc080x_handle_t dev_handle , uint16_t div_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  div_reg; 
    const uint16_t addr = 0x604;
    fn_cal_adc_dac_ratio  (div_num, &div_reg);
    gc080x_spi_set(dev_handle,addr,div_reg);
    FUNC_QUIT();
}

void gc080x_dac_clk_div_lut_set(gc080x_handle_t dev_handle, uint8_t bw_index,  uint16_t div_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr = bw_index*73+8;
    uint8_t  lut_val[4];
    uint8_t  div_reg; 

    fn_cal_adc_dac_ratio  (div_num, &div_reg);
    gc080x_lut_word_get                (dev_handle,TRX_BW_LUT,addr,lut_val);
    lut_val[2] = div_reg;
    gc080x_lut_word_set                (dev_handle,TRX_BW_LUT,addr,lut_val);
    FUNC_QUIT();
}

uint8_t gc080x_dac_clk_div_lut_get(gc080x_handle_t dev_handle, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  lut_val[4];

    addr = bw_index*73+8;
    gc080x_lut_word_get                (dev_handle,TRX_BW_LUT,addr,lut_val);

    FUNC_QUIT();
    return lut_val[2];
}

uint16_t gc080x_dac_clk_div_reg_get(gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t   val    ;
    uint16_t  div_num;

    const uint16_t addr = 0x604;

    val = gc080x_spi_get(dev_handle,addr);
    div_num = fn_cal_adc_dac_div_n(val);
    FUNC_QUIT();
    return div_num;

}

void gc080x_dac_dc_force_en(gc080x_handle_t dev_handle, trx_chn_e chn, iq_sel_e iq_sel, ena_e en , int16_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr ;
    addr = 0x7C5 + ((chn==TRX_CHN1)?0:0x10) - ((iq_sel==SEL_Q)?0x2:0x0);

    if(val>(1<<13))
    {
        val = (1<<13)-1;
    }
    else if(val<-1*(1<<13))
    {
        val = -1*((1<<13)-1);
    }
    if(en==ENA_ON)
    {
        gc080x_spi_set(dev_handle,addr,(uint8_t)(val&0xFF));
        addr--;
        gc080x_spi_set(dev_handle,addr,(uint8_t)((val>>8)&0x3F) | 0x80);
    }
    else
    {
        addr--;
        gc080x_spi_set(dev_handle,addr,0x00);
    }
    FUNC_QUIT();
}

/*
7    RG_TX1DAC_CSX1           RW 0 Not used
6    RG_TX1DAC_SW_FSM_EN      RW 0 Not used, remain default value 0
5    RESERVED                 RO 0
4    RESERVED                 RO 0
3    MANUAL_TX1_HB_EN         RW 0
2    RG_TX1DACQ_CAL_EN        RW X TX1DAC channel Q calibration enable
1    RG_TX1DACI_CAL_EN        RW X TX1DAC channel I calibration enable
0    MANUAL_TX1DAC_EN         RW 0 TX1DAC manual enable
*/
void gc080x_dac_cal_en_set(gc080x_handle_t dev_handle, trx_chn_e chn , iq_sel_e iq_sel, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t bit_pos;
    bit_pos = (iq_sel==SEL_I) ? 1:2;
    const uint16_t addr[2] = {0x790,0x7A3};
    hal_spi_bits_set(dev_handle,addr[chn],ena,bit_pos,bit_pos);
    FUNC_QUIT();
}

/*
7    AD_TX1DACQ_LSB_CAL_DONE  RO X TX1DAC channel Q LSB current source calibration done
6    AD_TX1DACQ_MSB_CAL_DONE  RO X TX1DAC channel Q MSB current source calibration done
5    AD_TX1DACQ_RD_EMPTY      RO X TX1DAC channel Q FIFO write full flag
4    AD_TX1DACQ_REG_WR_FULL   RO X TX1DAC channel Q FIFO read empty flag
3    AD_TX1DACI_LSB_CAL_DONE  RO X TX1DAC channel I LSB current source calibration done
2    AD_TX1DACI_MSB_CAL_DONE  RO X TX1DAC channel I MSB current source calibration done
1    AD_TX1DACI_RD_EMPTY      RO X TX1DAC channel I FIFO write full flag
0    AD_TX1DACI_REG_WR_FULL   RO X TX1DAC channel I FIFO read empty flag
*/
uint8_t gc080x_dac_cal_done_get(gc080x_handle_t dev_handle, trx_chn_e chn , iq_sel_e iq_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr[2] = {0x7C7,0x7D7};
    uint8_t  hbp[2]  = {3,7};
    uint8_t  lbp[2]  = {2,6};
    uint8_t  val;
    val = hal_spi_bits_get(dev_handle,addr[chn],hbp[iq_sel],lbp[iq_sel]);
    val = (val==0x3)? 1:0;

    FUNC_QUIT();
    return val;
}

static uint32_t _gc080x_tx_dac_val_cat(uint8_t h_val, uint8_t l_val)
{
    uint32_t count, i;
    uint32_t ret, tmp, tmp1, tmp2;
    count = 0;
    ret   = 0;
    tmp1 = (((uint32_t)h_val) & 0x03) << 5;
    tmp2 = (((uint32_t)l_val) & 0xF8) >> 3;
    tmp = tmp1 | tmp2;
    tmp2 = l_val & 0x7;
    for (i=0; i<=6; i++)
    {
        if ((tmp >> i) & 0x1)
            count++;
        else
            break;
    }
    ret = tmp2 | (count << 3);

    return ret;

}

/*
./GC080X_CMD REG_S 0x7A2 0x00
7    RG_TX1DACQ_REG_CLR_LV    RW 0 TX1DAC channel Q data storage reset command,
                                   calibration registers are reset to default value when RG_TX1DACQ_REG_CLR_LV = 1 and RG_TX1DACQ_REG_RSEL_LV = 0
                                   ram contents are reset to 0                      when RG_TX1DACQ_REG_CLR_LV = 1 and RG_TX1DACQ_REG_RSEL_LV = 1
6    RG_TX1DACQ_REG_RSEL_LV   RW 0 TX1DAC channel Q data storage select. 0: calibration registers; 1:ram
5    RG_TX1DACI_REG_CLR_LV    RW 0 TX1DAC channel I data storage reset command,
                                   calibration registers are reset to default value when RG_TX1DACI_REG_CLR_LV = 1 and RG_TX1DACI_REG_RSEL_LV = 0
                                   ram contents are reset to 0                      when RG_TX1DACI_REG_CLR_LV = 1 and RG_TX1DACI_REG_RSEL_LV = 1
4    RG_TX1DACI_REG_RSEL_LV   RW 0 TX1DAC channel I data storage select. 0: calibration registers; 1:ram
3    RESERVED                 RO 0
2    RG_TX1DACQ_REG_CS_LV     RW 0 TX1ADC channel Q registers select
1    RG_TX1DACI_REG_CS_LV     RW 0 TX1ADC channel I registers select
0    RG_TX1DAC_REG_WR_LV      RW 0 write/read command. 0: read; 1: write

./GC080X_CMD REG_S 0x798 0x00
7    RG_TX1DAC_REG_ADDR_LV[7] RW 0 TX1DAC register adress
6    RG_TX1DAC_REG_ADDR_LV[6] RW 0
5    RG_TX1DAC_REG_ADDR_LV[5] RW 0
4    RG_TX1DAC_REG_ADDR_LV[4] RW 0
3    RG_TX1DAC_REG_ADDR_LV[3] RW 0
2    RG_TX1DAC_REG_ADDR_LV[2] RW 0
1    RG_TX1DAC_REG_ADDR_LV[1] RW 0
0    RG_TX1DAC_REG_ADDR_LV[0] RW 0

./GC080X_CMD REG_S 0x794 0x00
7    RESERVED                 RO 0
6    RESERVED                 RO 0
5    AD_TX1DACI_REG_RDATA[13] RO 0 TX1DAC channel I read-out data
4    AD_TX1DACI_REG_RDATA[12] RO 0
3    AD_TX1DACI_REG_RDATA[11] RO 0
2    AD_TX1DACI_REG_RDATA[10] RO 0
1    AD_TX1DACI_REG_RDATA[9]  RO 0
0    AD_TX1DACI_REG_RDATA[8]  RO 0

./GC080X_CMD REG_S 0x795 0x00
7    AD_TX1DACI_REG_RDATA[7]  RO 0
6    AD_TX1DACI_REG_RDATA[6]  RO 0
5    AD_TX1DACI_REG_RDATA[5]  RO 0
4    AD_TX1DACI_REG_RDATA[4]  RO 0
3    AD_TX1DACI_REG_RDATA[3]  RO 0
2    AD_TX1DACI_REG_RDATA[2]  RO 0
1    AD_TX1DACI_REG_RDATA[1]  RO 0
0    AD_TX1DACI_REG_RDATA[0]  RO 0

*/

uint32_t gc080x_dac_cal_rslt_get(gc080x_handle_t dev_handle, trx_chn_e chn , iq_sel_e iq_sel , uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_0[2]   = {0x7A2,0x7B5};
    const uint16_t addr_1[2]   = {0x798,0x7AB};
    const uint16_t addr_2_i[2] = {0x794,0x7A7};
    const uint16_t addr_2_q[2] = {0x792,0x7A5};
    const uint16_t addr_3_i[2] = {0x795,0x7A8};
    const uint16_t addr_3_q[2] = {0x793,0x7A6};
    uint8_t val_h;
    uint8_t val_l;
    uint32_t val;

    gc080x_spi_set(dev_handle,addr_0[chn],0x00);
    gc080x_spi_set(dev_handle,addr_1[chn],index);
    gc080x_spi_set(dev_handle,addr_0[chn],iq_sel==SEL_I?0x02:0x04);

    val_h = gc080x_spi_get(dev_handle,(iq_sel==SEL_I)?addr_2_i[chn]:addr_2_q[chn]);
    val_l = gc080x_spi_get(dev_handle,(iq_sel==SEL_I)?addr_3_i[chn]:addr_3_q[chn]);
    if(index==64)
    {
        val = (((uint32_t)val_h)<<8)|((uint32_t)val_l);
    }
    else
    {
        val = _gc080x_tx_dac_val_cat(val_h,val_l);
    }
    FUNC_QUIT();
    return val;
}

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
void gc080x_dac_cal_print(gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t i;
    for(i=0;  i<=64; i++)
    {
        gc080x_print("[0x%02x,0x%02x]",
                  gc080x_dac_cal_rslt_get(dev_handle, chn, SEL_I , i ),
                  gc080x_dac_cal_rslt_get(dev_handle, chn, SEL_Q , i )
        );
        if(i%4==3)
            gc080x_print("\n");
    }
    gc080x_print("\n");

    FUNC_QUIT();
    return ;
}
#endif

/*
Filter Module take control of these register
    0x001 <7:0>
    0x002 <7:0>
    0x003 <7:0>
    0x005 <7:0>
    0x006 <7:0>
    0x008 <7:0>
    0x009 <7:0>
    0x00A <7:0>
    0x00B <7:0>
    0x00C <7:0>
    0x00D <7:0>
    0x7B2 <7:0>
    0x79F <7:0>
    0x790 <3:3> (*)
    0x7A3 <3:3> (*)
*/

//const int16_t default_fir_coef_128[64] =
//    { 1, -7, 5, 5, -4, -7, 4, 11, -3, -15, 1, 20, 3, -25, -9, 29, 18, -33, -30, 34, 44, -31,
//    -60, 24, 78, -12, -96, -8, 113, 35,  -126, -69, 133, 111, -130, -160, 116, 213, -88, -269,
//    41, 323, 25, -371, -115, 409, 229, -430, -370, 426, 541, -387, -749, 300, 1005, -139,
//    -1337, -146, 1820, 689, -2707, -2061, 5627, 13943
//};
const int16_t default_fir_coef_128[64] = {
-74 ,-147,82  ,16  ,-30 ,-44 ,45  ,46  ,
-49 ,-52 ,55  ,58  ,-62 ,-66 ,69  ,73  ,
-77 ,-81 ,86  ,90  ,-95 ,-100,106 ,111 ,
-117,-123,129 ,136 ,-143,-150,158 ,166 ,
-175,-184,194 ,204 ,-215,-227,240 ,253 ,
-268,-283,300 ,319 ,-339,-362,386 ,414 ,
-444,-479,519 ,564 ,-618,-681,757 ,850 ,
-968,-1121,1330,1630,-2100,-2945,4914,14750
};
static uint8_t _fn_cal_hbf_num(uint8_t osr);

static uint8_t _fn_cal_hbf_num(uint8_t osr)
{
    int8_t i;
    for(i=7;i>=0;i--)
    {
        if((osr>>((uint8_t)i))==0x1)
        {
            break;
        }
    }
    return (uint8_t)(i);
}

uint8_t fn_cal_hbf_num(uint8_t osr, ena_e fir_en)
{
    uint8_t num_hbf_ena;
    num_hbf_ena = (fir_en==ENA_OFF)? _fn_cal_hbf_num(osr) : _fn_cal_hbf_num(osr>>1);
    return num_hbf_ena;
}

void    gc080x_dflt_fir_ena_set(gc080x_handle_t dev_handle , trx_chn_e chn, trx_sel_e dir ,uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint16_t addr;
    uint8_t  val;

    if(dir==RX_DIR)
    {
        addr = (chn==TRX_CHN1)?0x003:0x006;
    }
    else
    {
        addr = (chn==TRX_CHN1)?0x001:0x002;
    }
#ifdef _USE_LOCAL_REG_
    uint8_t  *reg_pt;
    if(dir==RX_DIR)
    {
        reg_pt = (chn==TRX_CHN1) &(dev_handle->chip_reg->reg_0x003):&(dev_handle->chip->reg_0x006);
    }
    else
    {
        reg_pt = (chn==TRX_CHN1) &(dev_handle->chip_reg->reg_0x001):&(dev_handle->chip->reg_0x002);
    }

#endif

#ifdef _USE_LOCAL_REG_
    val = *reg_pt;
#else
    val = gc080x_spi_get(dev_handle,addr);
#endif
    val = (ena<<((dir==RX_DIR)?4:6))| (ena&0xEF);
#ifdef _USE_LOCAL_REG_
    if(val != *reg_pt)
    {
        gc080x_spi_set(dev_handle,addr,val);
        *reg_pt = val;
    }
#else
    gc080x_spi_set(dev_handle,addr,val);
#endif
    FUNC_QUIT();
    return ;
}

/*
    The function will affect the values at the following register addresses.
    1.003 RX1_FLT_CTRL_0
        <3:0> RX1_FIR_ORDER
    2.006 RX2_FLT_CTRL_1
        <3:0> RX2_FIR_ORDER
    3.001 TX1_FLT_CTRL_0
        <3:0> TX1_FIR_ORDER
    4.002 TX2_FLT_CTRL_0
        <3:0> TX2_FIR_ORDER

*/
int8_t gc080x_dflt_fir_tap_num_set (gc080x_handle_t dev_handle, trx_chn_e chn,trx_sel_e dir,uint8_t tap_num)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint32_t addr;
    uint8_t  value;
    uint32_t addr_select[2][2] = {{0x003,0x001},{0x006,0x002}};
    uint8_t  fir_order;
    if((tap_num>128)||(tap_num<8) || (tap_num%8!=0))
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    addr = addr_select[chn][dir];

    fir_order = 16 - (tap_num/8);
#ifdef _USE_LOCAL_REG_
    uint8_t * reg_pt[2][2] = {
        {&dev_handle->chip_reg->reg_0x003,&dev_handle->chip_reg->reg_0x006},
        {&dev_handle->chip_reg->reg_0x001,&dev_handle->chip_reg->reg_0x002}
    };
    value = *(reg_pt[chn][dir]);
#else
    value = gc080x_spi_get(dev_handle,addr);
#endif

    value = fir_order|(value&0xF0);
#ifdef _USE_LOCAL_REG_
    if(*(reg_pt[chn][dir])!=value)
    {
        *(reg_pt[chn][dir]) = value;
        gc080x_spi_set(dev_handle,addr,value);
    }
#else
    gc080x_spi_set(dev_handle,addr,value);
#endif
    FUNC_QUIT();
    return GC080X_OK;
}

ena_e  gc080x_dflt_fir_ena_get(gc080x_handle_t dev_handle , trx_chn_e chn, trx_sel_e dir)
{
    FUNC_ENTER();
    FUNC_PRINT();
    ena_e    ena;
    uint16_t addr;
    uint8_t  val;

    if(dir==RX_DIR)
    {
        addr = (chn==TRX_CHN1)?0x003:0x006;
    }
    else
    {
        addr = (chn==TRX_CHN1)?0x001:0x002;
    }

#ifdef _USE_LOCAL_REG_
    uint8_t  *reg_pt;
    reg_pt = (chn==TRX_CHN1) &(dev_handle->chip_reg->reg_0x003):&(dev_handle->chip->reg_0x006);
#endif

#ifdef _USE_LOCAL_REG_
    val = *reg_pt;
#else
    val = gc080x_spi_get(dev_handle,addr);
#endif
    if(dir==RX_DIR)
    {
        ena = (ena_e)((val>>4)&0x1);
    }
    else
    {
        ena = (ena_e)((val>>6)&0x1);
    }
    FUNC_QUIT();
    return ena;
}

uint8_t gc080x_dflt_fir_tap_num_get (gc080x_handle_t dev_handle, trx_chn_e chn,trx_sel_e dir)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t addr;
    uint8_t  value;
    uint32_t addr_select[2][2] = {{0x003,0x001},{0x006,0x002}};
    uint8_t  fir_order;
    uint8_t  tap_num;
    
    addr = addr_select[chn][dir];

#ifdef _USE_LOCAL_REG_
    uint8_t * reg_pt[2][2] = {
        {&dev_handle->chip_reg->reg_0x003,&dev_handle->chip_reg->reg_0x006},
        {&dev_handle->chip_reg->reg_0x001,&dev_handle->chip_reg->reg_0x002}
    };
    value = *(reg_pt[chn][dir]);
#else
    value = gc080x_spi_get(dev_handle,addr);
#endif
    fir_order = value & 0xF;
    fir_order = 128 - fir_order*8;
    tap_num   = fir_order;
    FUNC_QUIT();
    return tap_num ;
}

uint8_t gc080x_dflt_fir_coeff_sel_get (gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t  value;
    uint8_t  from_reg;
#ifdef _USE_LOCAL_REG_
    value = dev_handle->chip_reg->reg_0x00A;
#else
    value = gc080x_spi_get(dev_handle,0x00A);
#endif
    from_reg = (value>>7)&0x1;

    FUNC_QUIT();
    return from_reg;
}

void gc080x_dflt_fir_coeff_lut_get(gc080x_handle_t dev_handle, trx_chn_e chn, trx_sel_e dir, uint8_t bw_index, int16_t * tap_val, uint8_t tap_num)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint16_t addr, offset, addr_via_bw;
    uint8_t val[4];
    uint8_t i, n;

    addr        = (dir) ? 9 : 664;
    offset      = (chn) ? 32 : 0;
    addr_via_bw = ((dir) ? 73 : 87) * bw_index;
    addr        = addr + offset + addr_via_bw;

    n = tap_num / 4;
    for (i = 0; i < n; i++)
    {
        gc080x_lut_word_get(dev_handle, TRX_BW_LUT, addr + i, val);
        tap_val[i * 2    ] = (val[0] & 0xff) | (val[1] << 8);
        tap_val[i * 2 + 1] = (val[2] & 0xff) | (val[3] << 8);
    }
    FUNC_QUIT();
    return;
}

uint8_t gc080x_dflt_rx_hbf_ena_get(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena[5] )
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t  val_0;
    uint8_t  val_1;
    uint32_t addr_0;
    uint32_t addr_1;
    uint8_t  i;
    uint8_t  ena_num;
    
    addr_0 = (chn==TRX_CHN1)? 0x003:0x006;
    addr_1 = 0x009;
#ifdef     _USE_LOCAL_REG_
    uint8_t * p_reg_0 = (chn==TRX_CHN1)? &(dev_handle->chip_reg->reg_0x003) : &(dev_handle->chip_reg->reg_0x006);
    uint8_t * p_reg_1 = &(dev_handle->chip_reg->reg_0x009);
    val_0  = * p_reg_0;
    val_1  = * p_reg_1;
#else
    val_0  = gc080x_spi_get(dev_handle,addr_0);
    val_1  = gc080x_spi_get(dev_handle,addr_1);
#endif
    ena[0] = (val_0>>5)&0x1;
    ena[1] = (val_0>>6)&0x1;
    ena[2] = (val_0>>7)&0x1;
    if(chn==TRX_CHN1)
    {
        ena[3] = (val_1>>0)&0x1;
        ena[4] = (val_1>>1)&0x1;
    }
    else
    {
        ena[3] = (val_1>>2)&0x1;
        ena[4] = (val_1>>3)&0x1;
    }

    ena_num = 0;
    for(i=0;i<5;i++)
    {
        ena_num  += ena[i];
    }
    FUNC_QUIT();
    return ena_num;
}

uint8_t gc080x_dflt_tx_hbf_ena_sel_get(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint32_t addr     ;
    uint8_t  value    ;
    uint8_t  manual_on;
    
    addr  = (chn==TRX_CHN1)? 0x790:0x7A3;
#ifdef     _USE_LOCAL_REG_
    uint8_t * p_reg_0;
    p_reg_0    = (chn==TRX_CHN1)? &(dev_handle->chip_reg->reg_0x790) : &(dev_handle->chip_reg->reg_0x7A3);
    value = *p_reg_0;
#else
    value = gc080x_spi_get(dev_handle,addr);
#endif
    manual_on = (value>>3)&0x1;
    FUNC_QUIT();
    return manual_on;
}

uint8_t  gc080x_dflt_tx_hbf_ena_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena[5])
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint32_t addr;
    uint8_t  value;
    uint8_t  i;
    uint8_t  en_num;
    
    addr = (chn==TRX_CHN1)?0x79F:0x7B2;
#ifdef     _USE_LOCAL_REG_
    uint8_t * p_reg_0;
    p_reg_0    = (chn==TRX_CHN1)? &(dev_handle->chip_reg->reg_0x79F) : &(dev_handle->chip_reg->reg_0x7B2);
    value = *p_reg_0;
#else
    value = gc080x_spi_get(dev_handle,addr);
#endif
    en_num = 0;
    for(i=0;i<5;i++)
    {
        ena[i] = (value>>i)&0x1;
        en_num += ena[i];
    }
    FUNC_QUIT();
    return en_num;
}

uint8_t gc080x_dflt_tx_hbf_ena_lut_get(gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t bw_index, uint8_t ena[5])
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint16_t addr, offset, addr_via_bw;
    uint8_t  val[4];
    uint8_t  i;
    uint8_t  en_num;
    addr        =  9 ;
    offset      = (chn) ? 32 : 0;
    addr_via_bw = 87 * bw_index;
    addr        = addr + offset + addr_via_bw;
    gc080x_lut_word_get(dev_handle, TRX_BW_LUT, addr, val);
    en_num = 0;
    for(i=0;i<5;i++)
    {
        ena[i] = (val[3]>>i)&0x1;
        en_num += ena[i];
    }

    FUNC_QUIT();
    return en_num;
}

void gc080x_dflt_rpt_get (gc080x_handle_t dev_handle, trx_chn_e chn, trx_sel_e dir , uint8_t bw_index ,dflt_rpt_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val;
    uint16_t addr;
    uint8_t  num_hbf;

    rpt->fir_ena       = gc080x_dflt_fir_ena_get       (dev_handle,chn,dir);
    rpt->fir_tap_num   = gc080x_dflt_fir_tap_num_get   (dev_handle,chn,dir);
    rpt->fir_coeff_sel = gc080x_dflt_fir_coeff_sel_get (dev_handle);
    if(rpt->fir_coeff_sel==0)
    {
        gc080x_dflt_fir_coeff_lut_get(dev_handle,chn,dir,bw_index,rpt->fir_coeff,rpt->fir_tap_num);
    }
    else
    {
        memset(rpt->fir_coeff,0,sizeof(int16_t)*64);
    }
    if(dir ==RX_DIR)
    {
        num_hbf = gc080x_dflt_rx_hbf_ena_get(dev_handle,chn,rpt->hbf_ena);
        rpt->hbf_ena_sel = 1;
    }
    else
    {
        rpt->hbf_ena_sel = gc080x_dflt_tx_hbf_ena_sel_get(dev_handle,chn);
        if(rpt->hbf_ena_sel==1)
        {
            num_hbf = gc080x_dflt_tx_hbf_ena_lut_get(dev_handle,chn,bw_index,rpt->hbf_ena);
        }
        else
        {
            num_hbf = gc080x_dflt_tx_hbf_ena_reg_get(dev_handle,chn,rpt->hbf_ena);
        }
    }
    addr = (chn==TRX_CHN1)?0x005:0x008;
    val = gc080x_spi_get(dev_handle,addr);
    rpt->filter_gain = (int8_t)((val>>4) &0x3);
    rpt->filter_gain = rpt->filter_gain - 2;
    rpt->osr = rpt->fir_ena + num_hbf;
    rpt->osr = (1<<rpt->osr);
    FUNC_QUIT();
    return;
}

/*
    The function will affect the values at the following register addresses.
    1.003 RX1_FLT_CTRL_0
        <3:0> RX1_FIR_ORDER
    2.006 RX2_FLT_CTRL_1
        <3:0> RX2_FIR_ORDER
    3.001 TX1_FLT_CTRL_0
        <3:0> TX1_FIR_ORDER
    4.002 TX2_FLT_CTRL_0
        <3:0> TX2_FIR_ORDER

*/
//int8_t gc080x_dflt_fir_tap_num_get (gc080x_handle_t dev_handle, trx_chn_e chn,trx_sel_e dir,uint8_t * tap_num)
//{
//    uint32_t addr;
//    uint8_t  value;
//    uint32_t addr_select[2][2] = {{0x003,0x001},{0x006,0x002}};
//    uint8_t  fir_order;
//
//    addr = addr_select[chn][dir];
//    value = gc080x_spi_get(dev_handle,addr);
//
//#ifdef _USE_LOCAL_REG_
//    uint8_t * reg_pt[2][2] = {
//        {&dev_handle->chip_reg->reg_0x003,&dev_handle->chip_reg->reg_0x006},
//        {&dev_handle->chip_reg->reg_0x001,&dev_handle->chip_reg->reg_0x002}
//    };
//    *(reg_pt[chn][dir]) = value;
//#endif
//    *tap_num =
//    return 0;
//}

/*
    The function will affect the values at the following register addresses.
    1. 00A FIR_COEF_CTRL_0
        <7:7> USE_REG_COEF
*/
void gc080x_dflt_fir_coeff_sel_set(gc080x_handle_t dev_handle, uint8_t manual_on)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t  value;
    uint32_t addr = 0x00A;

#ifdef _USE_LOCAL_REG_
    value = dev_handle->chip_reg->reg_0x00A;
#else
    value = gc080x_spi_get(dev_handle,addr);
#endif

    if (manual_on==1)
    {
        value = value | 0x80;
    }
    else
    {
        value = value & 0x7F;
    }
#ifdef _USE_LOCAL_REG
    if(value!=dev_handle->chip_reg->reg_0x00A)
    {
        gc080x_spi_set(dev_handle,addr, value);
        dev_handle->chip_reg->reg_0x00A = value;
    }
#else
    gc080x_spi_set(dev_handle,addr, value);

#endif

    FUNC_QUIT();
    return ;
}

/*
    1. 00A FIR_COEF_CTRL_0
    2. 00C FIR_COEF 15:8
    3. 00D FIR_COEF  7:0
*/
int8_t gc080x_dflt_fir_coeff_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, trx_sel_e dir, const int16_t * tap_val, uint8_t tap_num)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t  fir_cs[2][2] = { {0x09, 0x11}, {0x03, 0x05} };
    uint8_t  value;
    uint8_t  i;
    uint8_t  reg_0x00A;
    uint8_t  use_reg_coef;
    uint16_t fir_value;

#ifdef _USE_LOCAL_REG_
    reg_0x00A = dev_handle->chip_reg->reg_0x00A;
#else
    reg_0x00A = gc080x_spi_get(dev_handle,0x00A);
#endif
    if((reg_0x00A>>8)==1)
    {
        use_reg_coef = 0x80;
    }
    else
    {
        use_reg_coef = 0x80;
    }

    for (i = 0; i < tap_num / 2; i++)
    {
        value = use_reg_coef | 0x1;
#ifdef _USE_LOCAL_REG
        if(dev_handle->chip_reg->reg_0x00A!=value)
        {
            gc080x_spi_set(dev_handle,0x00A, value);
            dev_handle->chip_reg->reg_0x00A = value;
        }
#else
        gc080x_spi_set(dev_handle,0x00A, value);
#endif

        value = i;
#ifdef _USE_LOCAL_REG_
        if(value!=dev_handle->chip_reg->reg_0x00B)
        {
            gc080x_spi_set(dev_handle,0x00B, value);
            dev_handle->chip_reg->reg_0x00B = value;
        }
#else
        gc080x_spi_set(dev_handle,0x00B, value);
#endif
        fir_value = tap_val[i];
        if (tap_val[i] < 0)
        {
            fir_value = (uint16_t)(tap_val[i] + (1 << 16));
        }
        value = (uint8_t)((fir_value >> 8) & 0xff);
#ifdef _USE_LOCAL_REG_
        if(value!=dev_handle->chip_reg->reg_0x00C)
        {
            gc080x_spi_set(dev_handle,0x00C, value);
            dev_handle->chip_reg->reg_0x00C = value;
        }
#else
        gc080x_spi_set(dev_handle,0x00C, value);
#endif

        value = (uint8_t)((fir_value) & 0xff);
#ifdef _USE_LOCAL_REG_
        if(value!=dev_handle->chip_reg->reg_0x00D)
        {
            gc080x_spi_set(dev_handle,0x00D, value);
            dev_handle->chip_reg->reg_0x00D = value;
        }
#else
        gc080x_spi_set(dev_handle,0x00D, value);
#endif

        value = use_reg_coef | fir_cs[dir][chn];
#ifdef _USE_LOCAL_REG_
        if(value!=dev_handle->chip_reg->reg_0x00A)
        {
            gc080x_spi_set(dev_handle,0x00A, value);
            dev_handle->chip_reg->reg_0x00A = value;
        }
#else
        gc080x_spi_set(dev_handle,0x00A, value);
#endif
        //gc080x_us_delay(100); // attention
    }

    if(tap_num<=120)
    {
        gc080x_spi_set(dev_handle,0x00C, 0x00);
        gc080x_spi_set(dev_handle,0x00D, 0x00);
        for (i = (128-tap_num)/2; i < 64; i++)
        {
            value = use_reg_coef | 0x1;
            gc080x_spi_set(dev_handle,0x00A, value);
            value = i;
            gc080x_spi_set(dev_handle,0x00B, value);
            value = use_reg_coef | fir_cs[dir][chn];
            gc080x_spi_set(dev_handle,0x00A, value);
            //gc080x_us_delay(100); // attention
        }
    }
    value = use_reg_coef | 0x1;
    gc080x_spi_set(dev_handle,0x00A,value);
#ifdef _USE_LOCAL_REG_
    gc080x_spi_set(dev_handle,0x00A,use_reg_coef);
    dev_handle->chip_reg->reg_0x00A = use_reg_coef;
#else
    gc080x_spi_set(dev_handle,0x00A,use_reg_coef);
#endif
    FUNC_QUIT();
    return GC080X_OK;
}

int8_t gc080x_dflt_fir_coeff_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, trx_sel_e dir, uint8_t bw_index, const int16_t * tap_val_t, uint8_t tap_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const int16_t * tap_val;
    tap_val = (tap_val_t==NULL)? default_fir_coef_128:tap_val_t;

    int8_t   ret = 0;
    uint8_t  n;
    uint8_t  val[4];
    uint8_t  i;
    uint16_t addr, offset, addr_via_bw;

    n           = tap_num / 4;
    addr        = (dir==TX_DIR   ) ? 9 : 664;
    offset      = (chn==TRX_CHN2 ) ? 32 : 0;
    addr_via_bw = ((dir==TX_DIR  ) ? 73 : 87) * (uint16_t)bw_index;
    addr        = addr + offset + addr_via_bw;

    for (i = 0; i < n; i++)
    {
        val[0] = (uint8_t)((tap_val[i*2  ]     ) & 0xff);
        val[1] = (uint8_t)((tap_val[i*2  ] >> 8) & 0xff);
        val[2] = (uint8_t)((tap_val[i*2+1]     ) & 0xff);
        val[3] = (uint8_t)((tap_val[i*2+1] >> 8) & 0xff);
        gc080x_lut_word_set(dev_handle, TRX_BW_LUT, (uint16_t)addr + (uint16_t)i, val);
    }
    FUNC_QUIT();
    return ret;
}

/*
    The function will affect the values at the following register addresses.
    1. 003 RX1_FLT_CTRL_0
        <7:7> RX1_HB3_EN
        <6:6> RX1_HB2_EN
        <5:5> RX1_HB1_EN
    2. 006 RX2_FLT_CTRL_0
        <7:7> RX2_HB3_EN
        <6:6> RX2_HB2_EN
        <5:5> RX2_HB1_EN
    3. 009 RX_FLT_CTRL_0
        <3:3> RX2_HB5_EN
        <2:2> RX2_HB4_EN
        <1:1> RX1_HB5_EN
        <0:0> RX1_HB4_EN
    Attention :
        Due to the absence of a LUT register for the RX HBF enable,
        once a change is made, it becomes a permanent change.
        Additionally, when switching bandwidth, it needs to be reset.
        These points are different from the TX HBF.
*/

int8_t gc080x_dflt_rx_hbf_ena_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t num_hbf_enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val_0;
    uint8_t val_1;
    uint32_t addr_0;
    uint32_t addr_1;
    uint8_t  num_hbf_enable_res;
    addr_0 = (chn==TRX_CHN1)? 0x003:0x006;
    addr_1 = 0x009;
#ifdef     _USE_LOCAL_REG_
    uint8_t * p_reg_0 = (chn==TRX_CHN1)? &(dev_handle->chip_reg->reg_0x003) : &(dev_handle->chip_reg->reg_0x006);
    uint8_t * p_reg_1 = &(dev_handle->chip_reg->reg_0x009);
    val_0  = * p_reg_0;
    val_1  = * p_reg_1;
#else
    val_0  = gc080x_spi_get(dev_handle,addr_0);
    val_1  = gc080x_spi_get(dev_handle,addr_1);
#endif
    if(num_hbf_enable>5)
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    else
    {
        if(num_hbf_enable==5 || num_hbf_enable==4 )
        {
            if(chn==TRX_CHN1)
            {
                val_1 = (0x11<<0)|(val_1&0xFC);
            }
            else
            {
                val_1 = (0x11<<2)|(val_1&0xF3);
            }
#ifdef _USE_LOCAL_REG_
            if(val_1!=*p_reg_1)
            {
                gc080x_spi_set(dev_handle,addr_1,val_1);
                *p_reg_1 = val_1;
            }
#else
            gc080x_spi_set(dev_handle,addr_1,val_1);
#endif
            num_hbf_enable_res = num_hbf_enable - 2;
            val_0 = (((1<<num_hbf_enable_res)-1)<<5) | (val_0&0x1F);
#ifdef _USE_LOCAL_REG_
            if(val_0!=* p_reg_0)
            {
                gc080x_spi_set(dev_handle,addr_0,val_0);
                * p_reg_0 = val_0;
            }
#else
            gc080x_spi_set(dev_handle,addr_0,val_0);
#endif

        }
        else
        {
            if(chn==TRX_CHN1)
            {
                val_1 = (val_1&0xFC);
            }
            else
            {
                val_1 = (val_1&0xF3);
            }
#ifdef _USE_LOCAL_REG_
            if(val_1!=*p_reg_1)
            {
                gc080x_spi_set(dev_handle,addr_1,val_1);
                *p_reg_1 = val_1;
            }
#else
            gc080x_spi_set(dev_handle,addr_1,val_1);
#endif
            if(num_hbf_enable==0)
            {
                val_0 = ((0)<<5) | (val_0&0x1F);
            }
            else
            {
                val_0 = (((1<<num_hbf_enable)-1)<<5) | (val_0&0x1F);
            }

#ifdef _USE_LOCAL_REG_
            if(val_0!=* p_reg_0)
            {
                gc080x_spi_set(dev_handle,addr_0,val_0);
                * p_reg_0 = val_0;
            }
#else
            gc080x_spi_set(dev_handle,addr_0,val_0);
#endif
        }
    }
    FUNC_QUIT();
    return 0;
}

/*
    The function will affect the values at the following register addresses.
    1. 79F DA_TX1DAC_15
        <4:4> DA_TX1DAC_HB5_EN_LV
        <3:3> DA_TX1DAC_HB4_EN_LV
        <2:2> DA_TX1DAC_HB3_EN_LV
        <1:1> DA_TX1DAC_HB2_EN_LV
        <0:0> DA_TX1DAC_HB1_EN_LV
    2. 7B2 DA_TX2DAC_15
        <4:4> DA_TX2DAC_HB5_EN_LV
        <3:3> DA_TX2DAC_HB4_EN_LV
        <2:2> DA_TX2DAC_HB3_EN_LV
        <1:1> DA_TX2DAC_HB2_EN_LV
        <0:0> DA_TX2DAC_HB1_EN_LV
*/
int8_t gc080x_dflt_tx_hbf_ena_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t num_hbf_enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t addr;
    uint8_t value;
    if(num_hbf_enable>5)
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    addr = (chn==TRX_CHN1)?0x79F:0x7B2;
#ifdef     _USE_LOCAL_REG_
    uint8_t * p_reg_0;
    p_reg_0    = (chn==TRX_CHN1)? &(dev_handle->chip_reg->reg_0x79F) : &(dev_handle->chip_reg->reg_0x7B2);
#endif

    if(num_hbf_enable==0)
    {
        value = 0;
    }
    else
    {
        value = ((0x1<<num_hbf_enable)-1);
    }
#ifdef _USE_LOCAL_REG_
    if(value!=*p_reg_0)
    {
        gc080x_spi_set(dev_handle,addr,value);
        *p_reg_0 = value;
    }
#else
    gc080x_spi_set(dev_handle,addr,value);
#endif
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_dflt_tx_hbf_ena_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn , uint8_t bw_index , uint8_t num_hbf_enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_val[4];
    uint8_t  reg_val;
    
    //printf("gc080x_dflt_tx_hbf_ena_lut_set chn %d bw_index %d num_hbf_enable %d\n", chn, bw_index , num_hbf_enable);
    
    if(num_hbf_enable>=6)
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    if(num_hbf_enable==0)
    {
        reg_val = 0;
    }
    else
    {
        reg_val = ((0x1<<num_hbf_enable)-1);
    }
    
    if(chn==TRX_CHN1)
    {
        // 0x79F
        lut_addr = ((uint16_t)bw_index)*73+3;
        gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,lut_val);
        lut_val[3] = reg_val;
        //printf("reg_val 0x%x\n",reg_val);
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr,lut_val);
    }
    else
    {
        // 0x7B2
        lut_addr = ((uint16_t)bw_index)*73+8;
        gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,lut_val);
        lut_val[0] = reg_val;
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr,lut_val);
    }

    FUNC_QUIT();
    return 0;    
}

void gc080x_dflt_tx_hbf_reset(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_val;
    uint16_t addr[2] = {0x791,0x7A4};
    reg_val = gc080x_spi_get(dev_handle, addr[chn]);
    reg_val = (reg_val & 0xEF );
    gc080x_spi_set(dev_handle,addr[chn],reg_val);
    reg_val = (reg_val | 0x10 );
    gc080x_spi_set(dev_handle,addr[chn],reg_val);
    FUNC_QUIT();

}

/*
    The function will affect the values at the following register addresses.
    1. 790 DA_TX1DAC_0
        <3:3> MANUAL_TX1_HB_EN
    2. 7A3 DA_TX2DAC_0
        <3:3> MANUAL_TX2_HB_EN
*/
int8_t gc080x_dflt_tx_hbf_ena_sel_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t manual_on)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint32_t addr;
    uint8_t  value;
    addr  = (chn==TRX_CHN1)? 0x790:0x7A3;
#ifdef     _USE_LOCAL_REG_
    uint8_t * p_reg_0;
    p_reg_0    = (chn==TRX_CHN1)? &(dev_handle->chip_reg->reg_0x790) : &(dev_handle->chip_reg->reg_0x7A3);
    value = *p_reg_0;
#else
    value = gc080x_spi_get(dev_handle,addr);
#endif

    value = (((manual_on==1)?1:0)<<3) |(value & 0xF7);
#ifdef _USE_LOCAL_REG_
    if(value!=*p_reg_0)
    {
        gc080x_spi_set(dev_handle,addr,value);
        *p_reg_0 = value;
    }
#else
    gc080x_spi_set(dev_handle,addr,value);
#endif
    FUNC_QUIT();
    return 0;
}

/*
    passband           : 0.44*PI
    passband ripple    : 0.01dB
    stopband           : 0.49*PI
    stopband rejection : 55dB
    That means take LTE20M for example, singleside-passband will be 30.72*2*0.44/2 = 13.5168M
*/

void gc080x_dflt_init(gc080x_handle_t dev_handle, ena_e ena[2], uint8_t rx_osr, uint8_t tx_osr)
{
    FUNC_ENTER();
    FUNC_PRINT();
    trx_chn_e chn;
    uint8_t   rx_num_hbf_enable;
    uint8_t   tx_num_hbf_enable;
    uint8_t   i,j;
    uint8_t   value;
    uint8_t   fir_cs[2][2] = {{0x09, 0x11}, {0x03, 0x05}};
    uint16_t  fir_val;

    // set 0x00A/0x00B/0x00C/0x00D , set large bw fir coeff, all channel, trx use same coeff.
    for (i = 0; i < 64; i++)
    {

        value = i;
        gc080x_spi_set(dev_handle,0x00B, value); // fir addr

        if (default_fir_coef_128[i] < 0)
        {
            fir_val = (uint16_t)(default_fir_coef_128[i] + (1 << 16));
        }
        else
        {
            fir_val = (uint16_t)(default_fir_coef_128[i]);
        }
        value = (uint8_t)((fir_val >> 8) & 0xff);
        gc080x_spi_set(dev_handle,0x00C, value); // fir value low bits

        value = (uint8_t)((fir_val     ) & 0xff);
        gc080x_spi_set(dev_handle,0x00D, value); // fir value high bits

        for(j=0;j<4;j++)
        {
            gc080x_spi_set(dev_handle,0x00A, fir_cs[j/2][j%2]);
            gc080x_spi_set(dev_handle,0x00A, 0x01);
        }
    }
    gc080x_spi_set(dev_handle,0x00A,0x80);

    const uint16_t addr_0[2] = {0x001,0x002};
    const uint16_t addr_1[2] = {0x003,0x006};
    const uint16_t addr_2[2] = {0x005,0x008};
    rx_num_hbf_enable = fn_cal_hbf_num(rx_osr,ENA_ON);
    tx_num_hbf_enable = fn_cal_hbf_num(tx_osr,ENA_ON);
    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        if(ena[chn]==ENA_ON)
        {
            // set 0x001|0x002 TX1_FIR_EN = 1, TX1_CIC_EN = 0, TX1_FIR_ORDDER = 0
            gc080x_spi_set(dev_handle,addr_0[chn],0x40);

            // set 0x003 and 006 rx hbf enable and RF1_FIR_EN =1 fir order = 128
            if(rx_num_hbf_enable>3)
            {
                gc080x_spi_set(dev_handle,addr_1[chn],(((1<<(rx_num_hbf_enable-2))-1)<<5) | 0x10);
            }
            else if(rx_num_hbf_enable>0)
            {
                gc080x_spi_set(dev_handle,addr_1[chn],(((1<<(rx_num_hbf_enable  ))-1)<<5) | 0x10);
            }
            else
            {
                gc080x_spi_set(dev_handle,addr_1[chn],(( 0  )<<5) | 0x10);
            }

            // set 005 and 008 RX_IIR_EN =0 , RX_FIL_GAIN_OPT = 2
            gc080x_spi_set(dev_handle,addr_2[chn],0x10);

            // set 009 rx1/rx2 hb4/hb5 enable
            if(rx_num_hbf_enable>3)
            {
                hal_spi_bits_set(dev_handle,0x009,3,chn==TRX_CHN1?1:3,chn==TRX_CHN1?0:2);
            }
            else
            {
                hal_spi_bits_set(dev_handle,0x009,0,chn==TRX_CHN1?1:3,chn==TRX_CHN1?0:2);
            }

            // set 0x79F and 0x7A0
            gc080x_dflt_tx_hbf_ena_reg_set(dev_handle, chn, tx_num_hbf_enable);
        }
    }

    FUNC_QUIT();
    return ;
}

void gc080x_dflt_ovf_clr  (void     * dev_handle ,trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    const uint16_t addr[2] = {0x005,0x008};
    val = gc080x_spi_get(dev_handle,addr[chn]);
    if((val>>2)==1)
    {
        val = BITS_SET(0,val,3,2);
        gc080x_spi_set(dev_handle,addr[chn],val);
    }
    val = BITS_SET(1,val,3,2);
    gc080x_spi_set(dev_handle,addr[chn],val);
    val = BITS_SET(0,val,3,2);
    gc080x_spi_set(dev_handle,addr[chn],val);
    FUNC_QUIT();
}

// ------------------- task ----------------------- //
int8_t gc080x_dflt_fir_cfg(
    void     * dev_handle          ,
    trx_chn_e           chn          ,
    trx_sel_e           dir          ,
    uint8_t          bw_index     ,
    uint8_t             manual_on    ,
    uint8_t             update_lut   ,
    uint8_t             fir_tap_n    ,
    int16_t           * fir_tap_coeff
)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_dflt_fir_tap_num_set(dev_handle,chn,dir,fir_tap_n);
    if(manual_on==1)
    {
        gc080x_dflt_fir_coeff_reg_set(dev_handle, chn, dir, fir_tap_coeff, fir_tap_n);
        if(update_lut==1)
        {
            gc080x_dflt_fir_coeff_lut_set(dev_handle, chn, dir, bw_index, fir_tap_coeff, fir_tap_n);
        }
        gc080x_dflt_fir_coeff_sel_set(dev_handle,1);
    }
    else
    {
        gc080x_dflt_fir_coeff_lut_set(dev_handle, chn, dir, bw_index, fir_tap_coeff, fir_tap_n);
        gc080x_dflt_fir_coeff_sel_set(dev_handle,0);
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_dft_rpt_to_dbfs( dft_num_e dft_len,dft_coh_e coh_num,dft_rpt_t * dft_val, int32_t *dbfs_f16b)
{
    uint8_t shift_bits = 0;
    int64_t a = ((int64_t) dft_val->dft_0_i) - ((int64_t) dft_val->dft_1_q);
    int64_t b = ((int64_t) dft_val->dft_0_q) + ((int64_t) dft_val->dft_1_i);
    int64_t c = a * a + b * b;
    int32_t d;
    while (llabs(c) > (1ll << 28ll))
    {
        c = c >> 1ll;
        shift_bits++;
    }
    shift_bits = shift_bits + dft_val->dft_shift*2;
    d = cal_linear_dec_to_log((int32_t)c, 0, 16, 1);
    int32_t dft_power  = 10*d - (20*((8+(int32_t)coh_num)<<16)) - 20*(((int32_t)dft_len)<<16) + 10*(((int32_t)shift_bits)<<16);
    dft_power  = (int32_t)((((int64_t)dft_power)<<16ll) / 217706ll); // log2(x) /log2(10) = log10(x)
    dft_power = dft_power -9862021;
    *dbfs_f16b = dft_power;

    return 0;
}

int8_t gc080x_dft_rpt_to_iqerr(
    dft_rpt_t * dft_val       ,
    int32_t   * mag_ratio     ,
    int32_t   * phg_error
)
{
    int32_t ph_error_deg = 0;
    uint32_t amp_i;
    uint32_t amp_q;

    int32_t ph_i_nco;
    int32_t ph_q_nco;

    int32_t comparator_0;
    int32_t comparator_1;
    int32_t comparator_2;

    cal_atan_amp(dft_val->dft_0_i, dft_val->dft_0_q, &amp_i, &ph_i_nco);
    cal_atan_amp(dft_val->dft_1_i, dft_val->dft_1_q, &amp_q, &ph_q_nco);

    comparator_0 = ph_q_nco - ph_i_nco + (1 << (CORDIC_BW_PHASE - 3));
    comparator_1 = comparator_0 + (1 << (CORDIC_BW_PHASE - 1));
    comparator_2 = comparator_0 - (1 << (CORDIC_BW_PHASE - 1));

    ph_error_deg = (abs(comparator_0) > abs(comparator_1)) ? comparator_1 : comparator_0;
    ph_error_deg = (abs(ph_error_deg) > abs(comparator_2)) ? comparator_2 : ph_error_deg;

    *phg_error = ph_error_deg;
    *mag_ratio = (int32_t) ((((((int64_t) amp_q) << 24ll)) / ((int64_t) amp_i)));

    return 0;
    //return ph_error_deg;
}

void gc080x_dft_cfg( gc080x_handle_t dev_handle, trx_chn_e chn, dft_cfg_t *cfg )
{
    FUNC_ENTER();
    FUNC_PRINT();
    // Set dft pattern : 0 -> G0 on I, G1 on Q
    uint8_t  data          ;
    uint8_t  print_flag = 0;
    uint8_t  dft_idx       ;
    uint8_t  iq_sel        ;
    uint8_t  byte_idx      ;
    uint16_t addr          ;
    int32_t  set_val       ;

    /* Step1  Set dft iq select */
    uint8_t dft_pattern;
    if(cfg->dft_iq_sel[0]==SEL_I && cfg->dft_iq_sel[1]==SEL_I)
    {
        dft_pattern = 1;
    }
    else if(cfg->dft_iq_sel[0]==SEL_Q && cfg->dft_iq_sel[1]==SEL_Q)
    {
        dft_pattern = 2;
    }
    else if(cfg->dft_iq_sel[0]==SEL_Q && cfg->dft_iq_sel[1]==SEL_I)
    {
        dft_pattern = 3;
    }
    else
    {
        dft_pattern = 0;
    }
    addr = (chn==TRX_CHN1)?0x201:0xA01;
    data = gc080x_spi_get(dev_handle,addr);
    data = (data & 0xcf ) | (dft_pattern<<4);
    gc080x_spi_set(dev_handle,addr,data);
    if(print_flag==1) {printf("./ad9361 w 0x%x 0x%x\n",addr,data);}

    /* Step2  Set dft length */
    addr = (chn==TRX_CHN1)?0x20C:0xA0C;
    data = (1<<((uint16_t)cfg->dft_num+8)) / 8 - 1;
    gc080x_spi_set(dev_handle,addr,data);
    if(print_flag==1) {printf("./ad9361 w 0x%x 0x%x\n",addr,data);}

    /* Step3 Set dft accu length */
    addr = (chn==TRX_CHN1)?0x20D:0xA0D;  // REG_RX2_GOER_ACC - (1-chn)*2048;
    data = (1<<((uint8_t)cfg->coh_num)) - 1;
    gc080x_spi_set(dev_handle,addr,data);
    if(print_flag==1) {printf("./ad9361 w 0x%x 0x%x\n",addr,data);}

    /* Step4 Set dft Freq */
    for(dft_idx = 0;dft_idx<2;dft_idx++)
    {
        for(iq_sel =0;iq_sel<2;iq_sel++)
        {
            set_val = (iq_sel==0)? cfg->cos_value[dft_idx]:cfg->sin_value[dft_idx];
            for(byte_idx=0;byte_idx<4;byte_idx++)
            {
                data = (uint8_t)(( set_val >> ((int32_t)(byte_idx*8)))&0xFF);
                addr = 0x210 + ((uint16_t)byte_idx) + 4*((uint16_t)iq_sel) + 8*((uint16_t)dft_idx) + 2048*((uint16_t)chn);
                gc080x_spi_set(dev_handle,addr,data);
                if(print_flag==1) {printf("./ad9361 w 0x%x 0x%x\n",addr,data);}
            }
        }
    }
    FUNC_QUIT();
}

int8_t gc080x_dft_get(gc080x_handle_t dev_handle,trx_chn_e chn, dft_rpt_t *rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  dft_idx  ;
    uint8_t  iq_sel   ;
    uint8_t  byte_idx ;
    uint8_t  data     ;
    uint8_t  r_flag   ;
    uint8_t  print_flag = 0;

    uint16_t addr     ;
    uint16_t r_cnt    ;

    int64_t value_s64[2][2]    = {{0,0},{0,0}};
    int64_t data_max_abs    = 0;
    int64_t data_shift_val  = 0;
    int64_t data_abs        = 0;
    int64_t i;

    uint16_t dft_value_addr[20] = {
        0x228,0x229,0x22A,0x22B,0x204, //Addr of I result of DFT0 @ RX1
        0x22C,0x22D,0x22E,0x22F,0x205, //Addr of Q result of DFT0 @ RX1
        0x230,0x231,0x232,0x233,0x206, //Addr of I result of DFT1 @ RX1
        0x234,0x235,0x236,0x237,0x207  //Addr of Q result of DFT1 @ RX1
    };
    uint16_t dft_shift_addr[2] = {
        0x239, // Addr of IQ shift value of DFT0 @ RX1
        0x23A  // Addr of IQ shift value of DFT1 @ RX1
    };

    /* Step1 : Set dft Start! goertzl_start->1>0 */
    addr = (chn==TRX_CHN1)?0x200:0xA00;
    data = gc080x_spi_get(dev_handle,addr);
    data = (data & 0xfe ) | 0x01;
    gc080x_spi_set(dev_handle,addr,data);
    if(print_flag==1) {printf("./ad9361 w 0x%x 0x%x\n",addr,data);}
    data = (data & 0xfe );
    gc080x_spi_set(dev_handle,addr,data);
    if(print_flag==1) {printf("./ad9361 w 0x%x 0x%x\n",addr,data);}

    /* Step2 :  Wait until dft done */
    r_cnt = 0;
    addr  = (chn==TRX_CHN1)?0x238:0xA38;
    do
    {
        r_cnt++;
        gc080x_us_delay(100);
        data = gc080x_spi_get(dev_handle,addr);
        if(print_flag==1) {printf("./ad9361 r 0x%x = 0x%x\n",addr,data);}
        r_flag = (data >> 0x0) & 0x1;
        if (r_cnt > 2000)
        {
            break;
        }
    }
    while(r_flag == 0);

    /* Step3 : Read Value */
    for(dft_idx=0;dft_idx<2;dft_idx++)
    {
        for(iq_sel=0;iq_sel<2;iq_sel++)
        {
            for(byte_idx=0;byte_idx<5;byte_idx++)
            {
                addr = dft_value_addr[(byte_idx) + (iq_sel)*5 + (dft_idx)*10] + ((uint16_t)chn)*2048;
                data = gc080x_spi_get(dev_handle,addr);
                if(print_flag==1) {printf("./ad9361 r 0x%x = 0x%x\n",addr,data);}
                value_s64[dft_idx][iq_sel] += ((int64_t)data<<(8*byte_idx));
            }
            if(value_s64[dft_idx][iq_sel]>=(1ll<<39ll))
            {
                value_s64[dft_idx][iq_sel] = value_s64[dft_idx][iq_sel] - (1ll<<40ll);
            }
        }
    }

    /* Step4 : Get Scale Value and Scale */
    for(dft_idx=0;dft_idx<2;dft_idx++)
    {
        addr = dft_shift_addr[dft_idx] + ((uint16_t)chn)*2048;
        data = gc080x_spi_get(dev_handle,addr);
        value_s64[dft_idx][0] =  value_s64[dft_idx][0] << ((int64_t)(data>>3));
        value_s64[dft_idx][1] =  value_s64[dft_idx][1] << ((int64_t)(data&0x7));
    }

    /* Step5 : 64bit is two larg, rescale to 28bit+exp format */
    data_max_abs   = 0;
    data_shift_val = 0;
    data_abs       = 0;
    for(dft_idx=0;dft_idx<2;dft_idx++)
    {
        for(iq_sel=0;iq_sel<2;iq_sel++)
        {
            data_abs = llabs(value_s64[dft_idx][iq_sel]);
            data_max_abs = (data_max_abs < data_abs) ? data_abs : data_max_abs;
        }
    }

    if(print_flag==1) {printf("data_max_abs %" PRId64 "\n",data_max_abs);}

    data_shift_val = 28ll;
    for (i = 63; i >= 28; i--)
    {
        if (((data_max_abs >> i) & ((int64_t)0x1)) == (int64_t)0x1)
        {
            data_shift_val = i;
            break;
        }
    }
    if(print_flag==1) {printf("data_i_0_s64 %" PRId64  "\n",value_s64[0][0] );}
    if(print_flag==1) {printf("data_i_1_s64 %" PRId64  "\n",value_s64[0][1] );}
    if(print_flag==1) {printf("data_q_0_s64 %" PRId64 "\n",value_s64[1][0] );}
    if(print_flag==1) {printf("data_q_1_s64 %" PRId64   "\n",value_s64[1][1] );}
    if(print_flag==1) {printf("data_shift_val %" PRId64  "\n",data_shift_val );}

    for(dft_idx=0;dft_idx<2;dft_idx++)
    {
        for(iq_sel=0;iq_sel<2;iq_sel++)
        {
            value_s64[dft_idx][iq_sel] = value_s64[dft_idx][iq_sel] >>(data_shift_val-28ll) ;
        }
    }

    /* Step6 : Final output */
    rpt->dft_shift = (int32_t )(data_shift_val-28ll);
    rpt->dft_0_i   = (int32_t )value_s64[0][0];
    rpt->dft_0_q   = (int32_t )value_s64[0][1];
    rpt->dft_1_i   = (int32_t )value_s64[1][0];
    rpt->dft_1_q   = (int32_t )value_s64[1][1];

    if(print_flag==1) {printf("dft_shift %d\n",rpt->dft_shift  );}
    if(print_flag==1) {printf("dft_0_i   %d\n",rpt->dft_0_i    );}
    if(print_flag==1) {printf("dft_0_q   %d\n",rpt->dft_0_q    );}
    if(print_flag==1) {printf("dft_1_i   %d\n",rpt->dft_1_i    );}
    if(print_flag==1) {printf("dft_1_q   %d\n",rpt->dft_1_q    );}

    FUNC_QUIT();
    return 0;
}

/*
matlab script to generate cos/sin coefficience
    for(i=0:63)
        a = round(cos(2*pi*i/64)*2^24);
        b = round(sin(2*pi*i/64)*2^24);
        if(abs(a)>=2^24)
            a = sign(a)*(2^24-1);
        end
        if(abs(b)>=2^24)
            b = sign(b)*(2^24-1);
        end
        fprintf('%2d,%s,%s\n',i,dec2hex(round(b),8),dec2hex(round(a),8));
    end

    for(i=0:15)
        a = round(sin(2*pi*i/64)*2^24);
        fprintf('0x%s',dec2hex((a),8));
        if i==15
            fprintf('\n');
        elseif mod(i,4)==3
            fprintf(',\n');
        else
            fprintf(',');
        end
    end

*/
static int32_t SIN_VAL_25B[16] = {
    0x00000000 , 0x001917A7, 0x0031F170, 0x004A5019,
    0x0061F78B , 0x0078AD75, 0x008E39DA, 0x00A26799,
    0x00B504F3 , 0x00C5E403, 0x00D4DB31, 0x00E1C598,
    0x00EC835E , 0x00F4FA0B, 0x00FB14BE, 0x00FEC46D
};

void get_freq_div64_cos_sin(int32_t freq_div_64,uint32_t *cos_val,uint32_t *sin_val)
{
    int32_t freq_div_64_norm = (int32_t)freq_div_64;
    while(freq_div_64_norm<0)
    {
        freq_div_64_norm += 64;
    }
    while(freq_div_64_norm>64)
    {
        freq_div_64_norm -= 64;
    }

    if(freq_div_64_norm<16)
    {
        *sin_val  = (uint32_t)   (   SIN_VAL_25B    [   freq_div_64_norm%16]);
        *cos_val  = (uint32_t)   (   SIN_VAL_25B    [16-freq_div_64_norm%16]);
    }
    else if(freq_div_64_norm<32)
    {
        *sin_val  = (uint32_t)   (   SIN_VAL_25B    [16-freq_div_64_norm%16]);
        *cos_val  = (uint32_t)   (-1*SIN_VAL_25B    [   freq_div_64_norm%16]);

    }
    else if(freq_div_64_norm<48)
    {
        *sin_val  = (uint32_t)   (-1*SIN_VAL_25B    [   freq_div_64_norm%16]);
        *cos_val  = (uint32_t)   (-1*SIN_VAL_25B    [16-freq_div_64_norm%16]);
    }
    else
    {
        *sin_val  = (uint32_t)   (-1*SIN_VAL_25B    [16-freq_div_64_norm%16]);
        *cos_val  = (uint32_t)   (   SIN_VAL_25B    [   freq_div_64_norm%16]);
    }
    if(freq_div_64_norm==0)
    {
        *cos_val  = 0x00FFFFFF;
    }
    else if(freq_div_64_norm==16)
    {
        *sin_val = 0x00FFFFFF;
    }
    else if(freq_div_64_norm==32)
    {
        *cos_val = 0xFF000001;
    }
    else if(freq_div_64_norm==48)
    {
        *sin_val = 0xFF000001;
    }
    return ;
}

void gc080x_dft_iq_mag_get(gc080x_handle_t dev_handle , trx_chn_e chn, dft_num_e dft_num, dft_coh_e coh_num,int8_t freq_div_64, int32_t *dbfs_f16b)
{
    FUNC_ENTER();
    FUNC_PRINT();
    dft_cfg_t cfg;
    dft_rpt_t rpt;
    uint32_t   cos_val;
    uint32_t   sin_val;

    cfg.dft_iq_sel[0] = SEL_I;
    cfg.dft_iq_sel[1] = SEL_Q;

    get_freq_div64_cos_sin(freq_div_64,&cos_val,&sin_val);
    cfg.cos_value[0]  = cos_val;
    cfg.sin_value[0]  = sin_val;
    cfg.cos_value[1]  = cfg.cos_value[0];
    cfg.sin_value[1]  = cfg.sin_value[0];
    cfg.dft_num       = dft_num;
    cfg.coh_num       = coh_num;

    gc080x_dft_cfg( dev_handle,chn,&cfg);
    gc080x_dft_get( dev_handle,chn,&rpt);
    gc080x_dft_rpt_to_dbfs(dft_num,coh_num,&rpt,dbfs_f16b);
    FUNC_QUIT();
    return ;
}

void gc080x_dft_iq_err_get(gc080x_handle_t dev_handle , trx_chn_e chn, dft_num_e dft_num, dft_coh_e coh_num,int8_t freq_div_64,int32_t *mag_ratio, int32_t *phg_error)
{
    FUNC_ENTER();
    FUNC_PRINT();
    dft_cfg_t cfg;
    dft_rpt_t rpt;
    uint32_t   cos_val;
    uint32_t   sin_val;

    cfg.dft_iq_sel[0] = SEL_I;
    cfg.dft_iq_sel[1] = SEL_Q;

    get_freq_div64_cos_sin(freq_div_64,&cos_val,&sin_val);
    cfg.cos_value[0]  = cos_val;
    cfg.sin_value[0]  = sin_val;
    cfg.cos_value[1]  = cfg.cos_value[0];
    cfg.sin_value[1]  = cfg.sin_value[0];
    cfg.dft_num       = dft_num;
    cfg.coh_num       = coh_num;

    gc080x_dft_cfg(    dev_handle,chn,&cfg);
    gc080x_dft_get( dev_handle,chn,&rpt);
    gc080x_dft_rpt_to_iqerr(&rpt,mag_ratio,phg_error);
    FUNC_QUIT();
    return ;
}

void gc080x_dft_iq_info_get(gc080x_handle_t dev_handle , trx_chn_e chn, dft_num_e dft_num, dft_coh_e coh_num,int8_t freq_div_64, int32_t *dbfs_f16b , int32_t *mag_ratio, int32_t *phg_error)
{
    FUNC_ENTER();
    FUNC_PRINT();
    dft_cfg_t cfg;
    dft_rpt_t rpt;
    uint32_t  cos_val;
    uint32_t  sin_val;

    cfg.dft_iq_sel[0] = SEL_I;
    cfg.dft_iq_sel[1] = SEL_Q;

    get_freq_div64_cos_sin(freq_div_64,&cos_val,&sin_val);
    cfg.cos_value[0]  = cos_val;
    cfg.sin_value[0]  = sin_val;
    cfg.cos_value[1]  = cfg.cos_value[0];
    cfg.sin_value[1]  = cfg.sin_value[0];
    cfg.dft_num       = dft_num;
    cfg.coh_num       = coh_num;

    gc080x_dft_cfg(    dev_handle,chn,&cfg);
    gc080x_dft_get( dev_handle,chn,&rpt);
    gc080x_dft_rpt_to_dbfs(dft_num,coh_num,&rpt,dbfs_f16b);
    gc080x_dft_rpt_to_iqerr(&rpt,mag_ratio,phg_error);
    FUNC_QUIT();
    return ;
}

uint8_t get_lvds_from_dif_cfg(dig_if_e dig_if)
{
    if(dig_if==LVDS_2R2T_DP_FDD_DDR || dig_if==LVDS_1R1T_DP_FDD_DDR||dig_if==LVDS_2R2T_DP_TDD_DDR || dig_if==LVDS_1R1T_DP_TDD_DDR)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

uint8_t get_dp_from_dif_cfg(dig_if_e dig_if)
{
    if((dig_if<=LVDS_2R2T_DP_TDD_DDR && dig_if>=CMOS_2R2T_DP_FDD_SDR) || (dig_if<=LVDS_1R1T_DP_TDD_DDR && dig_if>=CMOS_1R1T_DP_FDD_SDR))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

uint8_t get_ddr_from_dif_cfg(dig_if_e dig_if)
{
    if(
        (dig_if==CMOS_2R2T_SP_FDD_DDR)||
        (dig_if==CMOS_2R2T_SP_TDD_DDR)||
        (dig_if==CMOS_2R2T_DP_FDD_DDR)||
        (dig_if==CMOS_2R2T_DP_TDD_DDR)||
        (dig_if==LVDS_2R2T_DP_FDD_DDR)||
        (dig_if==CMOS_1R1T_SP_FDD_DDR)||
        (dig_if==CMOS_1R1T_SP_TDD_DDR)||
        (dig_if==CMOS_1R1T_DP_FDD_DDR)||
        (dig_if==CMOS_1R1T_DP_TDD_DDR)||
        (dig_if==LVDS_1R1T_DP_FDD_DDR)||
        (dig_if==LVDS_1R1T_DP_TDD_DDR)||
        (dig_if==LVDS_2R2T_DP_TDD_DDR)
    )
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

uint8_t get_2r2t_from_dif_cfg(dig_if_e dig_if)
{
    if(dig_if<=LVDS_2R2T_DP_TDD_DDR)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

uint8_t get_full_dplx_from_dif_cfg(dig_if_e dig_if)
{
    if(
        (dig_if == CMOS_2R2T_SP_FDD_SDR )||
        (dig_if == CMOS_2R2T_SP_FDD_DDR )||
        (dig_if == CMOS_2R2T_DP_FDD_SDR )||
        (dig_if == CMOS_2R2T_DP_FDD_DDR )||
        (dig_if == LVDS_2R2T_DP_FDD_DDR )||
        (dig_if == CMOS_1R1T_SP_FDD_SDR )||
        (dig_if == CMOS_1R1T_SP_FDD_DDR )||
        (dig_if == CMOS_1R1T_DP_FDD_SDR )||
        (dig_if == CMOS_1R1T_DP_FDD_DDR )||
        (dig_if == LVDS_1R1T_DP_FDD_DDR )
    )
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int8_t gc080x_dif_init(
    gc080x_handle_t dev_handle  ,
    dig_if_e        dif  ,
    chip_mode_e     mode
)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    uint8_t reg_val;
    uint8_t lvds_sel = get_lvds_from_dif_cfg(dif);
    uint8_t ddr_sel  = get_ddr_from_dif_cfg (dif);
    uint8_t dp_sel   = get_dp_from_dif_cfg  (dif);

    gc080x_spi_set(dev_handle, 0x061, 0x08);
    gc080x_spi_set(dev_handle, 0x062, 0x00);
    gc080x_spi_set(dev_handle, 0x064, 0x04);
    gc080x_spi_set(dev_handle, 0x065, 0x04);

    if (lvds_sel == 1)
    {
        gc080x_spi_set(dev_handle, 0x880, 0x90);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x880, 0x92);
    }

    reg_val = gc080x_spi_get(dev_handle, 0x063);
    reg_val = BITS_SET((2                                     )    ,reg_val, BIT1,BIT0);
    reg_val = BITS_SET((dp_sel==1                             )?0:1,reg_val, BIT2,BIT2);
    reg_val = BITS_SET((mode <= CH1_CH2_FDD                   )?0:1,reg_val, BIT3,BIT3);
    reg_val = BITS_SET((ddr_sel==0)?1:0                            ,reg_val, BIT5,BIT5);
    reg_val = BITS_SET((lvds_sel==1)?1:0                           ,reg_val, BIT4,BIT4);
    reg_val = BITS_SET((lvds_sel==1)?0:1                           ,reg_val, BIT6,BIT6);
    gc080x_spi_set(dev_handle, 0x063, reg_val);

    if (lvds_sel==1)
    {
        gc080x_spi_set(dev_handle, 0x06C, 0xA0);
        gc080x_spi_set(dev_handle, 0x06D, 0xA0);
        gc080x_spi_set(dev_handle, 0x068, 0x04);
        if ( mode <= CH1_CH2_FDD)
        {
            gc080x_spi_set(dev_handle, 0x069, 0xC2);
        }
        else
        {
            gc080x_spi_set(dev_handle, 0x069, 0xC3);
        }
    }
    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_dif_clock_set(gc080x_handle_t dev_handle, int8_t rx_osr, dig_if_e dif)
{
    FUNC_ENTER();
    FUNC_PRINT();    

    uint8_t data_div;
    int16_t osr_format = 1 << (13 - 2);

    uint8_t sel_2r2t      = get_2r2t_from_dif_cfg     (dif);
    uint8_t sel_full_dplx = get_full_dplx_from_dif_cfg(dif);
    uint8_t sel_lvds      = get_lvds_from_dif_cfg     (dif);
    uint8_t sel_ddr       = get_ddr_from_dif_cfg      (dif);
    uint8_t sel_dp        = get_dp_from_dif_cfg       (dif);

    osr_format = (sel_2r2t     ==1) ? osr_format : (osr_format * 2);
    osr_format = (sel_dp       ==1) ? osr_format : (osr_format / 2);
    osr_format = (sel_full_dplx==1) ? osr_format : (osr_format * 2);
    osr_format = (sel_lvds     ==1) ? osr_format : (osr_format * 2);
    osr_format = (sel_ddr      ==1) ? osr_format : (osr_format / 2);
    osr_format = osr_format >> 10;

    //printf("dif          == %d\n",dif          );
    //printf("rx_osr       == %d\n",rx_osr       );
    //printf("sel_2r2t     == %d\n",sel_2r2t     );
    //printf("sel_dp       == %d\n",sel_dp       );
    //printf("sel_full_dplx== %d\n",sel_full_dplx);
    //printf("sel_lvds     == %d\n",sel_lvds     );
    //printf("sel_ddr      == %d\n",sel_ddr      );

    data_div = rx_osr * osr_format / 8;
    //printf("data_div is %d\n",data_div         );

    if (data_div == 0 || data_div > 64)
    {
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    gc080x_spi_set(dev_handle, 0x0DE, data_div);
    FUNC_QUIT();
    return osr_format;
}

int8_t gc080x_dif_dataclk_delay_set(gc080x_handle_t dev_handle, uint8_t delay)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    uint8_t val;

    val = gc080x_spi_get(dev_handle, 0x06A);
    val &= 0x0F;
    gc080x_spi_set(dev_handle, 0x06A, val | (delay << 4));

    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_dif_fbclk_delay_set(gc080x_handle_t dev_handle, uint8_t delay)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    uint8_t val;

    val = gc080x_spi_get(dev_handle, 0x06B);
    val &= 0x0F;
    gc080x_spi_set(dev_handle, 0x06B, val | (delay << 4));

    FUNC_QUIT();
    return rslt;
}

/* 
 0x0F7 bit1 bb_intf_sw_rstn  : reset interface 
 0x0F5 bit1 bb_intf_rstn_en  : close auto-reset function 
*/
int8_t gc080x_dif_rst(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr = 0x0F7;
    uint8_t  val ;
    val = gc080x_spi_get(dev_handle,addr);
    val = val | 0x02;
    gc080x_spi_set(dev_handle,addr,val);
    val = val & 0xFD;
    gc080x_spi_set(dev_handle,addr,val);
    val = val | 0x02;
    gc080x_spi_set(dev_handle,addr,val);
    FUNC_QUIT();
    return 0;
}

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
typedef struct pad_delay_cfg {
    pad_e pad;
    uint16_t set_reg;
    uint8_t mask;
    uint8_t shift;
} pad_delay_cfg_t;

static pad_delay_cfg_t g_pad_delay_cfg[] = {
    {TX_FRAME, 0x881, 0x0F, 4},
    {RX_FRAME, 0x881, 0xF0, 0},
    {P0_D0,    0x882, 0x0F, 4},
    {P0_D1,    0x882, 0xF0, 0},
    {P0_D2,    0x883, 0x0F, 4},
    {P0_D3,    0x883, 0xF0, 0},
    {P0_D4,    0x884, 0x0F, 4},
    {P0_D5,    0x884, 0xF0, 0},
    {P0_D6,    0x885, 0x0F, 4},
    {P0_D7,    0x885, 0xF0, 0},
    {P0_D8,    0x886, 0x0F, 4},
    {P0_D9,    0x886, 0xF0, 0},
    {P0_D10,   0x887, 0x0F, 4},
    {P0_D11,   0x887, 0xF0, 0},
    {P1_D0,    0x888, 0x0F, 4},
    {P1_D1,    0x888, 0xF0, 0},
    {P1_D2,    0x889, 0x0F, 4},
    {P1_D3,    0x889, 0xF0, 0},
    {P1_D4,    0x88A, 0x0F, 4},
    {P1_D5,    0x88A, 0xF0, 0},
    {P1_D6,    0x88B, 0x0F, 4},
    {P1_D7,    0x88B, 0xF0, 0},
    {P1_D8,    0x88C, 0x0F, 4},
    {P1_D9,    0x88C, 0xF0, 0},
    {P1_D10,   0x88D, 0x0F, 4},
    {P1_D11,   0x88D, 0xF0, 0}
};

int8_t gc080x_dif_pad_delay_set(gc080x_handle_t dev_handle, pad_e pad, uint8_t delay)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t i, rslt = GC080X_OK;
    uint8_t reg_val, len;

    len = sizeof(g_pad_delay_cfg) / sizeof(pad_delay_cfg_t);
    for (i = 0; i < len; i++)
    {
        if (g_pad_delay_cfg[i].pad == pad)
        {
            reg_val = gc080x_spi_get(dev_handle, g_pad_delay_cfg[i].set_reg);
            reg_val = reg_val & g_pad_delay_cfg[i].mask;
            reg_val = reg_val | (delay << g_pad_delay_cfg[i].shift);
            gc080x_spi_set(dev_handle, g_pad_delay_cfg[i].set_reg, reg_val);
            rslt = GC080X_OK;
            break;
        }
        else
        {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

#endif

/************************************************************************/
static void gc080x_efuse_chip_ctrl(gc080x_handle_t dev_handle, xtal_en_index_e xtal_index, int8_t isRead)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_ctrl = 0x80;
    if(isRead)
    {
        gc080x_spi_set(dev_handle, reg_efuse_burn_ctrl, (1 << (xtal_index + 5)) | 0x01);
    }
    else
    {
        gc080x_spi_set(dev_handle, reg_efuse_burn_ctrl, (1 << (xtal_index + 5)) | 0x02);
    }
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_id_read(gc080x_handle_t dev_handle, uint8_t *id)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_120_127 = 0xA0;
    *id = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_120_127);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_year_read(gc080x_handle_t dev_handle, uint8_t *year)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_112_129 = 0x9F;
    *year = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_112_129);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_week_read(gc080x_handle_t dev_handle, uint8_t *week)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_104_111 = 0x9E;
    *week = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_104_111);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_lotID_read(gc080x_handle_t dev_handle, uint8_t *lotID)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_98_103 = 0x9D;
    uint8_t i, rd;

    for(i = 0; i < 4; i++)
    {
        rd = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_98_103 - i);
        lotID[i] = rd;
    }
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_waferId_read(gc080x_handle_t dev_handle, uint8_t *waferId)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_64_71 = 0x99;
    *waferId = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_64_71);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_dieX_read(gc080x_handle_t dev_handle, uint8_t *dieX)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_dout_56_63 = 0x98;
    *dieX = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_56_63);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_dieY_read(gc080x_handle_t dev_handle, uint8_t *dieY)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_48_55 = 0x97;
    *dieY = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_48_55);

    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_temperature_read(gc080x_handle_t dev_handle, uint16_t *temperature, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_16_47 = 0x096;
    *temperature = (gc080x_spi_get(dev_handle, reg_efuse_burn_dout_16_47 - index*2) << 8) | (gc080x_spi_get(dev_handle, reg_efuse_burn_dout_16_47 - index*2 - 1) & 0xFF);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_reserverd1_read(gc080x_handle_t dev_handle, uint8_t *reserverd1)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_8_16 = 0x092;
    *reserverd1 = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_8_16);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_reserverd2_read(gc080x_handle_t dev_handle, uint8_t *reserverd2)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg_efuse_burn_dout_0_7 = 0x091;
    *reserverd2 = gc080x_spi_get(dev_handle, reg_efuse_burn_dout_0_7);
    FUNC_QUIT();
    return;
}

void gc080x_efuse_chip_temper_coef_read(gc080x_handle_t dev_handle, uint8_t *data)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t rd;
    rd = gc080x_spi_get(dev_handle,0x095);
    *data = rd;
    FUNC_QUIT();
    return ;
}

void gc080x_efuse_all_info_get(gc080x_handle_t dev_handle, efuse_info_t* all_info)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t i, lotID[4];

    gc080x_efuse_chip_ctrl(dev_handle, XTAL_EN_INDEX_M30_EN, 1);
    gc080x_us_delay(2000); // need this delay , otherwise cannot read out.

    gc080x_efuse_chip_id_read(dev_handle, &all_info->id);

    gc080x_efuse_chip_year_read(dev_handle, &all_info->year);

    gc080x_efuse_chip_week_read(dev_handle, &all_info->week);

    gc080x_efuse_chip_lotID_read(dev_handle, lotID);
    for(i = 0; i < 4; i++)
        all_info->lotId[i] = lotID[i];

    gc080x_efuse_chip_waferId_read        (dev_handle, &all_info->waferId);

    gc080x_efuse_chip_dieX_read           (dev_handle, &all_info->dieX);

    gc080x_efuse_chip_dieY_read           (dev_handle, &all_info->dieY);

    gc080x_efuse_chip_temperature_read    (dev_handle, &all_info->temperature1t1r, 0);

    gc080x_efuse_chip_temperature_read    (dev_handle, &all_info->temperature2t2r, 1);

    gc080x_efuse_chip_reserverd1_read     (dev_handle, &all_info->reserved1);

    gc080x_efuse_chip_reserverd2_read     (dev_handle, &all_info->reserved2);

    gc080x_efuse_chip_temper_coef_read    (dev_handle,&all_info->temper_coe);

    FUNC_QUIT();
    return;
}

#ifdef GC080X_CODE_LEVEL_FULL
static xtal_en_index_e gc080x_efuse_xtal_index_get(gc080x_handle_t dev_handle, uint32_t xtal_hz)
{
    if(xtal_hz <= 34000000)
        return XTAL_EN_INDEX_M30_EN;
    else if(xtal_hz <= 39000000)
        return XTAL_EN_INDEX_M38_EN;
    else
        return XTAL_EN_INDEX_M40_EN;
}

static int32_t gc080x_efuse_chip_id_get(gc080x_handle_t dev_handle, uint32_t xtal_hz, chip_info_t *chipIdInfo)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    int32_t ret;
    xtal_en_index_e xtal_index;

    xtal_index = gc080x_efuse_xtal_index_get(dev_handle, xtal_hz);

    gc080x_efuse_chip_ctrl(dev_handle, xtal_index, 1);

    gc080x_efuse_chip_id_read(dev_handle, &val);

    gc080x_efuse_chip_version_get(dev_handle, val, chipIdInfo);

    ret = gc080x_efuse_chip_type_get(dev_handle, val , chipIdInfo);

    //gc080x_efuse_chip_info_print(dev_handle, val, chipIdInfo);
    FUNC_QUIT();
    return ret;
}

chip_ver_e gc080x_efuse_chip_version_get(gc080x_handle_t dev_handle, uint32_t xtal_hz)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    xtal_en_index_e xtal_index;
    chip_info_t chip_id_info, *chipIdInfo = &chip_id_info;

    xtal_index = gc080x_efuse_xtal_index_get(dev_handle, xtal_hz);

    gc080x_efuse_chip_ctrl(dev_handle, xtal_index, 1);

    gc080x_efuse_chip_id_read(dev_handle, &val);

    gc080x_efuse_id_to_ver_trans(dev_handle, val, chipIdInfo);

    FUNC_QUIT();
    return (chip_ver_e)chip_id_info.chip_ver;
}

static void gc080x_efuse_chip_id_write(gc080x_handle_t dev_handle, uint8_t id)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_120_127 = 0x90;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_120_127, id);

    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_reserverd2_write(gc080x_handle_t dev_handle, uint8_t reserverd2)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_0_7 = 0x81;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_0_7, reserverd2);

    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_reserverd1_write(gc080x_handle_t dev_handle, uint8_t reserverd1)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_8_16 = 0x82;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_8_16, reserverd1);

    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_info_print(gc080x_handle_t dev_handle, uint8_t reg_val, chip_info_t *chipIdInfo)
{
    FUNC_ENTER();
    FUNC_PRINT();

    printf("Val = 0x%02X.\n", reg_val);
    printf("chipIdInfo->low_freq = %lld MHz.\n", chipIdInfo->low_freq);
    printf("chipIdInfo->high_freq = %lld MHz.\n", chipIdInfo->high_freq);
    printf("chipIdInfo->low_bandwidth = %d KHz.\n", chipIdInfo->low_bandwidth);
    printf("chipIdInfo->high_bandwidth = %d KHz.\n", chipIdInfo->high_bandwidth);
    printf("chipIdInfo->tx_num = %d.\n", chipIdInfo->tx_num);
    printf("chipIdInfo->rx_num = %d.\n", chipIdInfo->rx_num);
    printf("chipIdInfo->chip_ver = %d.\n", chipIdInfo->chip_ver);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_waferId_write(gc080x_handle_t dev_handle, uint8_t waferId)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_64_71 = 0x89;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_64_71, waferId);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_lotID_write(gc080x_handle_t dev_handle, uint8_t *lotID)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i, reg_efuse_burn_din_98_103 = 0x8D;

    for(i = 0; i < 4; i++)
        gc080x_spi_set(dev_handle, reg_efuse_burn_din_98_103 - i, lotID[i]);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_year_write(gc080x_handle_t dev_handle, uint8_t year)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_112_129 = 0x8F;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_112_129, year);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_week_write(gc080x_handle_t dev_handle, uint8_t week)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_104_111 = 0x8E;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_104_111, week);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_dieX_write(gc080x_handle_t dev_handle, uint8_t dieX)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_56_63 = 0x88;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_56_63, dieX);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_dieY_write(gc080x_handle_t dev_handle, uint8_t dieY)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_48_55 = 0x87;
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_48_55, dieY);
    FUNC_QUIT();
    return;
}

static void gc080x_efuse_chip_temperature_write(gc080x_handle_t dev_handle, uint16_t temperature, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg_efuse_burn_din_16_47 = 0x86;

    gc080x_spi_set(dev_handle, reg_efuse_burn_din_16_47 - index * 2, (temperature >> 8) & 0xFF);
    gc080x_spi_set(dev_handle, reg_efuse_burn_din_16_47 - index * 2 - 1, temperature & 0xFF);

    FUNC_QUIT();
    return;
}
void gc080x_efuse_chip_all_info_write(gc080x_handle_t dev_handle,efuse_info_t all_info)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_efuse_chip_id_write(dev_handle, all_info.id);

    gc080x_efuse_chip_year_write(dev_handle, all_info.year);

    gc080x_efuse_chip_week_write(dev_handle, all_info.week);

    gc080x_efuse_chip_lotID_write(dev_handle, all_info.lotId);

    gc080x_efuse_chip_waferId_write(dev_handle, all_info.waferId);

    gc080x_efuse_chip_dieX_write(dev_handle, all_info.dieX);

    gc080x_efuse_chip_dieY_write(dev_handle, all_info.dieY);

    gc080x_efuse_chip_temperature_write(dev_handle, all_info.temperature1t1r, 0);

    gc080x_efuse_chip_temperature_write(dev_handle, all_info.temperature2t2r, 1);

    gc080x_efuse_chip_reserverd1_write(dev_handle, all_info.reserved1);

    gc080x_efuse_chip_reserverd2_write(dev_handle, all_info.reserved2);

    //gc080x_efuse_chip_ctrl(dev_handle, XTAL_EN_INDEX_M30_EN, 0);

    FUNC_QUIT();
    return;
}

#endif
/************************************************************************/

static const uint32_t alert_wait_us = 500;
static const uint16_t addr_ensm_ctrl_reg = 0xCC;

int8_t gc080x_ensm_init(gc080x_handle_t dev_handle, chip_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;

    gc080x_spi_set(dev_handle, 0x0D7, 0xAB);
    gc080x_spi_set(dev_handle, 0x0CD, 0x1F);
    gc080x_spi_set(dev_handle, 0x0CE, 0xFF);
    gc080x_spi_set(dev_handle, 0x0CF, 0xFF);
    gc080x_spi_set(dev_handle, 0x0D0, 0x00);
    gc080x_spi_set(dev_handle, 0x0D1, 0x00);
    gc080x_spi_set(dev_handle, 0x0D2, 0x00);
    gc080x_spi_set(dev_handle, 0x0D3, 0x00);
    gc080x_spi_set(dev_handle, 0x0D4, 0x00);
    gc080x_spi_set(dev_handle, 0x0D5, 0x00);
    gc080x_spi_set(dev_handle, 0x0D6, 0x00);
    gc080x_spi_set(dev_handle, 0x0D8, 0x00);
    gc080x_spi_set(dev_handle, 0x0D9, 0x00);

    // must first set to wait, then reset.
    if (mode <= CH1_CH2_FDD)
    {
        gc080x_spi_set(dev_handle, 0x0CC, 0x28);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x0CC, 0x20);
    }

    gc080x_spi_set(dev_handle, 0x0F7, 0x00);
    gc080x_spi_set(dev_handle, 0x0F7, 0x07);

    gc080x_ensm_chn_ena    (dev_handle, TX_DIR, TRX_CHN1,ENA_ON);
    gc080x_ensm_chn_ena    (dev_handle, TX_DIR, TRX_CHN2,ENA_OFF);
    gc080x_ensm_chn_ena    (dev_handle, RX_DIR, TRX_CHN1,ENA_ON);
    gc080x_ensm_chn_ena    (dev_handle, RX_DIR, TRX_CHN2,ENA_OFF);
    gc080x_ensm_trx_clk_ena(dev_handle, TX_DIR, ENA_ON);
    gc080x_ensm_trx_clk_ena(dev_handle, RX_DIR, ENA_ON);

    FUNC_QUIT();
    return rslt;
}

/*
./GC080X_CMD REG_S 0x0CC 0x4A
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW X wait->alert  pulse valid
5    TO_ALERT                 RW X 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW X 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW X 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW X 1:alert->rx  pulse valid
1    FORCE_TX                 RW X 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_ctrl_mode_set(gc080x_handle_t dev_handle, ensm_ctrl_mode_e ctrl_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t val;
    val = gc080x_spi_get(dev_handle, addr_ensm_ctrl_reg);

    if(ctrl_mode==ENSM_SWITCH_VIA_SPI)
    {
        val = val & 0x6F;
    }
    else if(ctrl_mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        val = (val & 0x6F) | 0x90;
    }
    else if(ctrl_mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        val = (val & 0x6f) | 0x80;
    }
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg,val);
    FUNC_QUIT();
}

void gc080x_ensm_tdd_mode_set(gc080x_handle_t dev_handle, ena_e tdd_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t val;
    val = gc080x_spi_get(dev_handle,addr_ensm_ctrl_reg);
    val = BITS_SET(tdd_mode==ENA_ON?0:1,val,BIT3,BIT3);
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg,val);
    FUNC_QUIT();
}

int8_t gc080x_ensm_chn_ena(gc080x_handle_t dev_handle, trx_sel_e trx_sel, trx_chn_e chn, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t  rslt = GC080X_OK;
    uint8_t val  = 0;
    reg_bit_e dig_chn_config[2][2] = {{BIT2, BIT3}, {BIT0, BIT1}};

    val = gc080x_spi_get(dev_handle, 0x0DC);
    val = BITS_SET(ena,val,dig_chn_config[trx_sel][chn],dig_chn_config[trx_sel][chn]);
    gc080x_spi_set(dev_handle,0x0DC,val);

    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_ensm_trx_clk_ena(gc080x_handle_t dev_handle, trx_sel_e trx_sel, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    int8_t rslt = GC080X_OK;
    reg_bit_e dig_trx_clk_cfg[2] = {BIT1, BIT0};

    val = gc080x_spi_get(dev_handle, 0x0DD);
    val = BITS_SET(ena,val,dig_trx_clk_cfg[trx_sel],dig_trx_clk_cfg[trx_sel]);
    gc080x_spi_set(dev_handle,0x0DD,val);

    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_ensm_man_ena(gc080x_handle_t dev_handle, ena_e man_ena, ensm_manual_state_e state)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    uint8_t reg_val;
    reg_val = gc080x_spi_get(dev_handle, 0x0DC);

    if (man_ena==ENA_ON)
    {
        reg_val = reg_val & 0x8F;
        reg_val = reg_val | ((state & 0x3) << 5);
        gc080x_spi_set(dev_handle, 0x0DC, reg_val);
        reg_val = reg_val | (0x1 << 4); // manual on need ->0 -> 1
    }
    else
    {
        reg_val = BITS_SET(0,reg_val,BIT4,BIT4);
    }
    gc080x_spi_set(dev_handle, 0x0DC, reg_val);
    FUNC_QUIT();
    return rslt;
}

typedef struct state_cnt_cfg {
    ensm_sub_state_e sub_state;
    uint16_t ctr_reg;
    uint8_t mask;
    uint8_t shift;
} state_cnt_cfg_t;

int8_t gc080x_ensm_state_interval_set(gc080x_handle_t dev_handle, ensm_sub_state_e sub_state, uint8_t interval)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t i, rslt = GC080X_OK;
    uint8_t reg_val;
    state_cnt_cfg_t cfg[25] = {
        {STATE21,   0x0D7, 0xFC, 0},
        {STATE20,   0x0D6, 0xFC, 0},
        {STATE19,   0x0D6, 0xF3, 2},
        {STATE18,   0x0D6, 0xCF, 4},
        {STATE17,   0x0D6, 0x3F, 6},
        {STATE16,   0x0D5, 0xFC, 0},
        {STATE15_3, 0x0D5, 0xF3, 2},
        {STATE15_2, 0x0D5, 0xCF, 4},
        {STATE15_1, 0x0D5, 0x3F, 6},
        {STATE14_3, 0x0D4, 0xFC, 0},
        {STATE14_2, 0x0D4, 0xF3, 2},
        {STATE14_1, 0x0D4, 0xCF, 4},
        {STATE13,   0x0D4, 0x3F, 6},
        {STATE12,   0x0D3, 0xFC, 0},
        {STATE11,   0x0D3, 0xF3, 2},
        {STATE10,   0x0D3, 0xCF, 4},
        {STATE9,    0x0D3, 0x3F, 6},
        {STATE8,    0x0D2, 0xFC, 0},
        {STATE7,    0x0D2, 0xF3, 2},
        {STATE6,    0x0D2, 0xCF, 4},
        {STATE5,    0x0D2, 0x3F, 6},
        {STATE4,    0x0D1, 0xFC, 0},
        {STATE3,    0x0D1, 0xF3, 2},
        {STATE2,    0x0D1, 0xCF, 4},
        {STATE1,    0x0D1, 0x3F, 6}
    };

    for (i = 0; i < 25; i++) {
        if (cfg[i].sub_state == sub_state) {
            reg_val = gc080x_spi_get(dev_handle, cfg[i].ctr_reg);
            reg_val = reg_val & cfg[i].mask;
            reg_val = reg_val | (interval << cfg[i].shift);
            gc080x_spi_set(dev_handle, cfg[i].ctr_reg, reg_val);
            rslt = GC080X_OK;
            break;
        } else {
            rslt = GC080X_ERR_PARA;
        }
    }

    FUNC_QUIT();
    return rslt;
}

#if 0
int8_t gc080x_ensm_state_bypass(gc080x_handle_t dev_handle, ensm_sub_state_e sub_state, uint8_t bypass_ena)
{
    int8_t i, rslt = GC080X_OK;
    state_bypass_cfg_t cfg[21] = {
        {STATE0,     0x0CF, BIT0},
        {STATE1,     0x0CF, BIT1},
        {STATE2,     0x0CF, BIT2},
        {STATE3,     0x0CF, BIT3},
        {STATE4,     0x0CF, BIT4},
        {STATE5,     0x0CF, BIT5},
        {STATE6,     0x0CF, BIT6},
        {STATE7,     0x0CF, BIT7},
        {STATE8,     0x0CE, BIT0},
        {STATE9,     0x0CE, BIT1},
        {STATE10,    0x0CE, BIT2},
        {STATE11,    0x0CE, BIT3},
        {STATE12,    0x0CE, BIT4},
        {STATE13,    0x0CE, BIT5},
        {STATE14_1,  0x0CE, BIT6},
        {STATE14_2,  0x0CE, BIT7},
        {STATE14_3,  0x0CD, BIT0},
        {STATE15_1,  0x0CD, BIT1},
        {STATE15_2,  0x0CD, BIT2},
        {STATE15_3,  0x0CD, BIT3},
        {RXTX_FLUSH, 0x0CD, BIT4}
    };

    for (i = 0; i < 21; i++) {
        if (cfg[i].sub_state == sub_state) {
            if (bypass_ena)
                HAL_REG_SET_BIT(dev_handle, cfg[i].ctr_reg, cfg[i].ctr_bit);
            else
                HAL_REG_CLR_BIT(dev_handle, cfg[i].ctr_reg, cfg[i].ctr_bit);
            rslt = GC080X_OK;
            break;
        } else {
            rslt = TRANSV_E_CFG_FAIL;
        }
    }

    return rslt;
}
#endif

typedef struct state_bypass_cfg {
    ensm_sub_state_e sub_state;
    uint16_t ctr_reg;
    reg_bit_e ctr_bit;
} state_bypass_cfg_t;

int8_t gc080x_ensm_s0s15_bypass(gc080x_handle_t dev_handle, ensm_sub_state_e start_state, ensm_sub_state_e end_state  , ena_e bypass_ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    int8_t i, rslt = GC080X_OK;
    int8_t start_index=-1, end_index=-1;
    state_bypass_cfg_t cfg[20] = {
        {STATE0,     0x0CF, BIT0},
        {STATE1,     0x0CF, BIT1},
        {STATE2,     0x0CF, BIT2},
        {STATE3,     0x0CF, BIT3},
        {STATE4,     0x0CF, BIT4},
        {STATE5,     0x0CF, BIT5},
        {STATE6,     0x0CF, BIT6},
        {STATE7,     0x0CF, BIT7},
        {STATE8,     0x0CE, BIT0},
        {STATE9,     0x0CE, BIT1},
        {STATE10,    0x0CE, BIT2},
        {STATE11,    0x0CE, BIT3},
        {STATE12,    0x0CE, BIT4},
        {STATE13,    0x0CE, BIT5},
        {STATE14_1,  0x0CE, BIT6},
        {STATE14_2,  0x0CE, BIT7},
        {STATE14_3,  0x0CD, BIT0},
        {STATE15_1,  0x0CD, BIT1},
        {STATE15_2,  0x0CD, BIT2},
        {STATE15_3,  0x0CD, BIT3}
    };

    for (i = 0; i < 20; i++)
    {
        if (cfg[i].sub_state == start_state)
        {
            start_index = i;
            break;
        }
    }
    for (i = 0; i < 20; i++)
    {
        if (cfg[i].sub_state == end_state)
        {
            end_index = i;
            break;
        }
    }

    for (i = start_index; i<= end_index; i++)
    {
        val = gc080x_spi_get(dev_handle,cfg[i].ctr_reg);
        val = BITS_SET(bypass_ena ,val, cfg[i].ctr_bit, cfg[i].ctr_bit);
        gc080x_spi_set(dev_handle,cfg[i].ctr_reg,val);
    }
    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_ensm_flush_bypass(gc080x_handle_t dev_handle, ena_e bypass_ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t  rslt = GC080X_OK;
    uint8_t val;
    val = gc080x_spi_get(dev_handle,0x0CD);
    val = BITS_SET(bypass_ena,val,BIT4,BIT4);
    gc080x_spi_set(dev_handle,0x0CD,val);

    FUNC_QUIT();
    return rslt;
}

uint8_t gc080x_ensm_sub_state_get(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_val;
    reg_val = gc080x_spi_get(dev_handle, 0x0DB);
    FUNC_QUIT();
    return reg_val;
}

ensm_state_e gc080x_ensm_state_get(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_val;
    ensm_state_e ret;

    reg_val = gc080x_spi_get(dev_handle, 0x0DA);
    switch (reg_val) {
    case 0:
        ret = WAIT;
        break;
    case 1:
        ret = ALERT;
        break;
    case 2:
        ret = TDD_TX;
        break;
    case 3:
        ret = TDD_RX;
        break;
    case 6:
        ret = FDD;
        break;
    case 7:
        ret = FLUSH;
        break;
    default:
        ret = WAIT;
        break;
    }

    FUNC_QUIT();
    return ret;
}

/*
./GC080X_CMD REG_S 0x0CC 0x08
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 1 wait->alert  pulse valid
5    TO_ALERT                 RW 0 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 0 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/

void gc080x_ensm_wait2alert_spi_act(gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle, addr_ensm_ctrl_reg);
    val = BITS_SET(0x1,val,BIT6,BIT6);
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, val);
    gc080x_us_delay(alert_wait_us);
    val = BITS_SET(0,val,BIT6,BIT6);
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, val);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x08
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 1 wait->alert  pulse valid
5    TO_ALERT                 RW 0 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 1 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 1 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_alert2fdd_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x4A);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x04
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 1 wait->alert  pulse valid
5    TO_ALERT                 RW 0 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 0 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 1 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_alert2tddrx_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x44);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x08
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 0 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 0 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 1 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_alert2tddtx_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x42);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x00
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 1 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 1 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_fdd2wait_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    // first set TO_ALERT = 0 , and keep FDD_MODE = 1 and FORCE_TX = 1
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x0A);
    // then set FORCE_TX = 0 and FDD_MODE = 1 then now is wait
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x08);
    // keep TO_ALERT = 1 to avoid pin control is failed.
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x28);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x00
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 1 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 1 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_tddrx2wait_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    // first set TO_ALERT = 0 , and keep FDD_MODE = 0 and FORCE_RX = 1
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x04);
    // then set FORCE_RX = 0, then now is wait
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x00);
    // keep TO_ALERT = 1, to avoid pin control is failed.
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x20);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x00
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 1 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 1 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_tddtx2wait_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    // first set TO_ALERT = 0 , and keep FDD_MODE = 0 and FORCE_TX = 1
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x02);
    // then set FORCE_RX = 0, then now is wait
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x00);
    // keep TO_ALERT = 1, to avoid pin control is failed.
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x20);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x20
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 1 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 0 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_fdd2alert_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    // then set FORCE_TX = 0, then now is alert
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x28);
    gc080x_us_delay(alert_wait_us);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x20
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 1 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 0 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 0 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_tddrx2alert_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    // then set FORCE_TX = 0, then now is alert
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x20);
    gc080x_us_delay(alert_wait_us);
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x0CC 0x20
7    ENSM_GC080X_PIN_CTRL            RW 0 1: pin control 0:spi control
6    FORCE_ALERT              RW 0 wait->alert  pulse valid
5    TO_ALERT                 RW 1 1:flush auto to alert  0:flush to wairt
4    LEVEL_MODE               RW 0 1:voltage level mode  0:voltage pulse mode
3    FDD_MODE                 RW 0 1:fdd mode 0:tdd mode
2    FORCE_RX                 RW 0 1:alert->rx  pulse valid
1    FORCE_TX                 RW 1 1:alert->tx  pulse valid
0    LDO_FC_LOAD              RW 0 1:lut init value set  pulse valid
*/
void gc080x_ensm_tddtx2alert_spi_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    // then set FORCE_TX = 0, then now is alert
    gc080x_spi_set(dev_handle, addr_ensm_ctrl_reg, 0x20);
    gc080x_us_delay(alert_wait_us);
    FUNC_QUIT();
}

int8_t gc080x_ensm_state_spi_set(gc080x_handle_t dev_handle, ensm_state_e target_state)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    ensm_state_e state;
    state = gc080x_ensm_state_get(dev_handle);
    //gc080x_print("current state %d to target_state %d\n",state,target_state);
    switch(state)
    {
        case(WAIT):
        {
            switch(target_state)
            {
                case(WAIT):
                {
                    break;
                }
                case(ALERT):
                {
                    gc080x_ensm_wait2alert_spi_act(dev_handle);
                    break;
                }
                case(FDD):
                {
                    gc080x_ensm_wait2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2fdd_spi_act(dev_handle);
                    break;
                }
                case(TDD_RX):
                {
                    gc080x_ensm_wait2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2tddrx_spi_act(dev_handle);
                    break;
                }
                case(TDD_TX):
                {
                    gc080x_ensm_wait2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2tddtx_spi_act(dev_handle);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(ALERT):
        {
            switch(target_state)
            {
                case(WAIT):
                {
                    gc080x_ensm_alert2tddrx_spi_act(dev_handle);
                    gc080x_ensm_tddrx2wait_spi_act(dev_handle);
                    break;
                }
                case(ALERT):
                {
                    break;
                }
                case(FDD):
                {
                    gc080x_ensm_alert2fdd_spi_act(dev_handle);
                    break;
                }
                case(TDD_RX):
                {
#if GC080X_USE_HW_PLATFORM == 1
                    gc080x_io_set(dev_handle,GC080X_PIN_TXNRX,GC080X_PIN_LOW);
#endif
                    gc080x_ensm_alert2tddrx_spi_act(dev_handle);
                    break;
                }
                case(TDD_TX):
                {
#if GC080X_USE_HW_PLATFORM == 1
                    gc080x_io_set(dev_handle,GC080X_PIN_TXNRX,GC080X_PIN_HIGH);
#endif
                    gc080x_ensm_alert2tddtx_spi_act(dev_handle);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(FDD):
        {
            switch(target_state)
            {
                case(WAIT):
                {
                    gc080x_ensm_fdd2wait_spi_act(dev_handle);
                    break;
                }
                case(ALERT):
                {
                    gc080x_ensm_fdd2alert_spi_act(dev_handle);
                    break;
                }
                case(FDD):
                {
                    break;
                }
                case(TDD_RX):
                {
                    gc080x_ensm_fdd2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2tddrx_spi_act(dev_handle);
                    break;
                }
                case(TDD_TX):
                {
                    gc080x_ensm_fdd2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2tddtx_spi_act(dev_handle);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(TDD_RX):
        {
            switch(target_state)
            {
                case(WAIT):
                {
                    gc080x_ensm_tddrx2wait_spi_act(dev_handle);
                    break;
                }
                case(ALERT):
                {
                    gc080x_ensm_tddrx2alert_spi_act(dev_handle);
                    break;
                }
                case(FDD):
                {
                    gc080x_ensm_tddrx2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2fdd_spi_act  (dev_handle);
                    break;
                }
                case(TDD_RX):
                {
                    break;
                }
                case(TDD_TX):
                {
                    gc080x_ensm_tddrx2alert_spi_act(dev_handle);
#if GC080X_USE_HW_PLATFORM == 1
                    gc080x_io_set(dev_handle,GC080X_PIN_TXNRX,GC080X_PIN_HIGH);
#endif
                    gc080x_ensm_alert2tddtx_spi_act(dev_handle);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(TDD_TX):
        {
            switch(target_state)
            {
                case(WAIT):
                {
                    gc080x_ensm_tddtx2wait_spi_act(dev_handle);
                    break;
                }
                case(ALERT):
                {
                    gc080x_ensm_tddtx2alert_spi_act(dev_handle);
                    break;
                }
                case(FDD):
                {
                    gc080x_ensm_tddtx2alert_spi_act(dev_handle);
                    gc080x_ensm_alert2fdd_spi_act(dev_handle);
                    break;
                }
                case(TDD_RX):
                {
                    gc080x_ensm_tddtx2alert_spi_act(dev_handle);
#if GC080X_USE_HW_PLATFORM == 1
                    gc080x_io_set(dev_handle,GC080X_PIN_TXNRX,GC080X_PIN_LOW);
#endif
                    gc080x_ensm_alert2tddrx_spi_act(dev_handle);
                    break;
                }
                case(TDD_TX):
                {
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        default:
        {
            break;
        }
    }

    FUNC_QUIT();

    return ret;
}

int8_t gc080x_ensm_tddrx2alert_pin_act(gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    if(mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else if(mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else
    {
        ERROR_HANDLE("only valid for WIRE ensm switch mode");
        ret = -1;
    }
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_ensm_tddtx2alert_pin_act(gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else if(mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else
    {
        ERROR_HANDLE("only valid for WIRE ensm switch mode");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_ensm_fdd2alert_pin_act(gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else if(mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else
    {
        ERROR_HANDLE("Error\nonly valid for WIRE ensm switch mode");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_ensm_alert2fdd_pin_act(gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
    }
    else if(mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else
    {
        ERROR_HANDLE("only valid for WIRE ensm switch mode");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_ensm_alert2tddrx_pin_act(gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_io_set(dev_handle,GC080X_PIN_TXNRX ,GC080X_PIN_LOW);
    if(mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
    }
    else if(mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_us_delay(100);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
        gc080x_us_delay(100);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    }
    else
    {
        ERROR_HANDLE("only valid for WIRE ensm switch mode");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }
    FUNC_QUIT();
    return 0;

}

int8_t gc080x_ensm_alert2tddtx_pin_act(gc080x_handle_t dev_handle,ensm_ctrl_mode_e mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_io_set(dev_handle,GC080X_PIN_TXNRX ,GC080X_PIN_HIGH);
    if(mode==ENSM_SWITCH_VIA_WIRE_LEVEL)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
    }
    else if(mode==ENSM_SWITCH_VIA_WIRE_PULSE)
    {
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_us_delay(10);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
        gc080x_us_delay(10);
        gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
        gc080x_us_delay(10);
    }
    else
    {
        ERROR_HANDLE("only valid for WIRE ensm switch mode");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }
    FUNC_QUIT();
    return 0;
}

void gc080x_ensm_wait2alert_pulse_pin_act(gc080x_handle_t dev_handle)
{
    gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    gc080x_us_delay(10);
    gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_HIGH);
    gc080x_us_delay(10);
    gc080x_io_set(dev_handle,GC080X_PIN_ENABLE,GC080X_PIN_LOW);
    gc080x_us_delay(10);
}

int8_t gc080x_ensm_state_pin_set(gc080x_handle_t dev_handle , ensm_ctrl_mode_e mode ,ensm_state_e target_state)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;

    ensm_state_e state;
    state = gc080x_ensm_state_get(dev_handle);

    if(mode==ENSM_SWITCH_VIA_SPI)
    {
        ERROR_HANDLE("NOW still at SPI mode\n");
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
    }

    switch(state)
    {
        case(WAIT):
        {
            if(mode == ENSM_SWITCH_VIA_WIRE_PULSE)
            {
                switch(target_state)
                {
                    case(ALERT):
                    {
                        gc080x_ensm_wait2alert_pulse_pin_act(dev_handle);

                        break;
                    }
                    case(FDD):
                    {
                        gc080x_ensm_wait2alert_pulse_pin_act(dev_handle);
                        ret = gc080x_ensm_alert2fdd_pin_act  (dev_handle,mode);
                        CHECK_RETURN(ret," ");
                        break;
                    }
                    case(TDD_RX):
                    {
                        gc080x_ensm_wait2alert_pulse_pin_act(dev_handle);
                        ret = gc080x_ensm_alert2tddrx_pin_act(dev_handle,mode);
                        CHECK_RETURN(ret," ");
                        break;
                    }
                    case(TDD_TX):
                    {
                        gc080x_ensm_wait2alert_pulse_pin_act(dev_handle);
                        ret = gc080x_ensm_alert2tddtx_pin_act(dev_handle,mode);
                        CHECK_RETURN(ret," ");
                        break;
                    }
                    default:
                    {
                        break;
                    }
                }
            }
            else
            {
                ERROR_HANDLE("pin control cannot performed at WAIT\n");
                FUNC_QUIT();
                return GC080X_ERR_UNDEFINED;
            }

            FUNC_QUIT();
            break;
        }
        case(ALERT):
        {
            switch(target_state)
            {
                case(ALERT):
                {
                    break;
                }
                case(FDD):
                {
                    ret = gc080x_ensm_alert2fdd_pin_act(dev_handle,mode);
                    break;
                }
                case(TDD_RX):
                {
                    ret = gc080x_ensm_alert2tddrx_pin_act(dev_handle,mode);
                    break;
                }
                case(TDD_TX):
                {
                    ret = gc080x_ensm_alert2tddtx_pin_act(dev_handle,mode);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(FDD):
        {
            switch(target_state)
            {
                case(ALERT):
                {
                    ret = gc080x_ensm_fdd2alert_pin_act  (dev_handle,mode);
                    gc080x_us_delay(100);
                    break;
                }
                case(FDD):
                {
                    break;
                }
                case(TDD_RX):
                {
                    ret = gc080x_ensm_fdd2alert_pin_act  (dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    ret = gc080x_ensm_alert2tddrx_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    break;
                }
                case(TDD_TX):
                {
                    ret = gc080x_ensm_fdd2alert_pin_act  (dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    ret = gc080x_ensm_alert2tddtx_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(TDD_RX):
        {
            switch(target_state)
            {
                case(ALERT):
                {
                    ret = gc080x_ensm_tddrx2alert_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    break;
                }
                case(FDD):
                {
                    ret = gc080x_ensm_tddrx2alert_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    gc080x_ensm_alert2fdd_pin_act  (dev_handle,mode);
                    break;
                }
                case(TDD_RX):
                {
                    break;
                }
                case(TDD_TX):
                {
                    ret = gc080x_ensm_tddrx2alert_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    gc080x_ensm_alert2tddtx_pin_act(dev_handle,mode);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case(TDD_TX):
        {
            switch(target_state)
            {
                case(ALERT):
                {
                    ret = gc080x_ensm_tddtx2alert_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    break;
                }
                case(FDD):
                {
                    ret = gc080x_ensm_tddtx2alert_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(100);
                    ret = gc080x_ensm_alert2fdd_pin_act  (dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    break;
                }
                case(TDD_RX):
                {
                    ret = gc080x_ensm_tddtx2alert_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    gc080x_us_delay(200);
                    ret = gc080x_ensm_alert2tddrx_pin_act(dev_handle,mode);
                    CHECK_RETURN(ret," ");
                    break;
                }
                case(TDD_TX):
                {
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        default:
        {
            break;
        }
    }
    FUNC_QUIT();
    return 0;
}

void gc080x_ensm_bw_index_set(gc080x_handle_t dev_handle,uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    gc080x_spi_set(dev_handle,0x0c0,(bw_index<<4)|(bw_index));
    val = gc080x_spi_get(dev_handle,0x0CB);
    if(bw_index==0||bw_index==1)
    {
        val = BITS_SET(1,val,BIT7,BIT7);
    }
    else
    {
        val = BITS_SET(0,val,BIT7,BIT7);
    }
    gc080x_spi_set(dev_handle,0x0CB,val);

    FUNC_QUIT ();
    return;
}

uint8_t gc080x_ensm_bw_index_get(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val = gc080x_spi_get(dev_handle,0x0c0);
    val = val&0xF;

    FUNC_QUIT ();
    return (uint8_t)val;
}

void gc080x_ensm_filter_auto_reset(gc080x_handle_t dev_handle, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    const uint16_t addr = 0x0D7;
    val = gc080x_spi_get(dev_handle,addr);
    val = BITS_SET(ena,val,6,6);
    gc080x_spi_set(dev_handle,addr,val);
    FUNC_QUIT();
    return;
}

/*
Function Description :
The ENSM LUT holds values of multiple registers in the WAIT state. When the manual enable option of all modules is disabled, the modules will use the LUT - stored parameter values.
Note that parameters in the WAIT state don't take effect right after being written to the LUT RAM. Manual activation via the following API is required.
Timing of the API call is crucial: If you disable the manual enable of each module before calling the API, the modules may use unknown values for a while.
These values differ from those in the LUT, which can lead to unexpected issues. Thus, during initialization, keep each module in the manual enable state and then call this API.
These API will change this register
0x0CC
|----7 ENSM_GC080X_PIN_CTRL
|----6 FORCE_ALERT
|----5 TO_ALERT
|----4 LEVEL_MODE
|----3 FDD_MODE
|----2 FORCE_RX
|----1 FORCE_TX
|----0 LDO_FC_LOAD      *

*/
int8_t gc080x_ensm_wait_para_act(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val;

    addr = 0xCC;
    val = gc080x_spi_get(dev_handle,addr);

    val = val & 0xFE;
    gc080x_spi_set(dev_handle,addr,val);

    val = val | 0x01;
    gc080x_spi_set(dev_handle,addr,val);

    val = val & 0xFE;
    gc080x_spi_set(dev_handle,addr,val);
    FUNC_QUIT();
    return 0;
}

void  gc080x_ldo_init(gc080x_handle_t dev_handle, chip_mode_e chip_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();

    ena_e chan_en[2];
    mode_to_chn_enable(chip_mode,chan_en);

    /* enable all modules ldo */
    /*
    ./GC080X_CMD REG_S 0x801 0xEF
    7    DA_RVDD18_RX2_EN         RW 1 RVDD18 for RX2 enable
    6    DA_RVDD18_RX1_EN         RW 1 RVDD18 for RX1 enable
    5    DA_RVDD18_SXVCO_EN       RW 1 RVDD18 for SX MBIAS enable
    4    RESERVED                 RO 0
    3    DA_RVDD18_SXTX_EN        RW 1 RVDD18 for SXTX enable
    2    DA_RVDD18_SXRX_EN        RW 1 RVDD18 for SXRX enable
    1    DA_RVDD18_TX2_EN         RW 1 RVDD18 for TX1  enable
    0    DA_RVDD18_TX1_EN         RW 1 RVDD18 for TX2  enable
    */
    gc080x_spi_set(dev_handle, 0x801, 0xEF);
    /*
    ./GC080X_CMD REG_S 0x802 0xB9
    7    RG_LDO_SYSPLL_EN         RW 1 SYSPLL LDO Erramp enable
    6    RESERVED                 RO 0
    5    RG_LDO_SYSPLL_LF_EN      RW 1 SYSPLL PFD/CP/MMD LDO Pass Mos enable
    4    RG_LDO_SYSPLL_HF_EN      RW 1 SYSPLL VCO LDO Pass MOS enable
    3    RG_LDO_SXLF_EN           RW 1 XO/DOUB/SXRX PCM/SXTX PCM LDO ErrAmp enable
    2    RG_LDO_SX_VCO_EN         RW 0 SXTX and SXRX MBIAS LDO ErrAmp and Pass MOS enable
    1    RG_LDO_SX_DOUB_EN        RW 0 DOUB LDO Pass MOS enable
    0    RG_LDO_SX_XO_EN          RW 1 XO LDO Pass MOS enable
    */
    gc080x_spi_set(dev_handle, 0x802, 0xB9);

    /*
    ./GC080X_CMD REG_S 0x803 0x0F
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    RESERVED                 RO 0
    4    RESERVED                 RO 0
    3    RG_LDO_SXRX_PCM_EN       RW 1 SXRX PCM (PFD/CP/MMD) LDO Pass MOS enable
    2    RG_LDO_RXSX_LO_EN        RW 1 RX LO LDO ErrAmp enable
    1    RG_LDO_RXFE_EN           RW 1 RX front-end LDO ErrAmp enable
    0    RG_LDO_RXADC_EN          RW 1 RX ADC LDO ErrAmp enable
    */
    gc080x_spi_set(dev_handle, 0x803, 0x0F);

    /*
    ./GC080X_CMD REG_S 0x804 0x1F
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    RESERVED                 RO 0
    4    RG_LDO_SXTX_PCM_EN       RW 1 SXTX PCM (PFD/CP/MMD) LDO Pass MOS enable
    3    RG_LDO_TXSX_LO_EN        RW 1 TX LO LDO ErrAmp enable
    2    RG_LDO_TXPA_EN           RW 1 TX PA LDO ErrAmp enable
    1    RG_LDO_TXDAC_EN          RW 1 TX DAC LDO ErrAmp enable
    0    RG_LDO_TXABB_EN          RW 1 TX ABB LDO ErrAmp enable
    */
    gc080x_spi_set(dev_handle, 0x804, 0x1F);

    /*
    ./GC080X_CMD REG_S 0x805 0x3F
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    RG_LDO_RX2ADC_EN         RW 1 RX2 ADC LDO PASS MOS enable
    4    RG_LDO_RX2SX_LO_EN       RW 1 RX2 LO LDO PASS MOS Enable
    3    RG_LDO_RX2FE_EN          RW 1 RX2 front-end LDO Pass MOS enable
    2    RG_LDO_RX1ADC_EN         RW 1 RX1 ADC LDO PASS MOS enable
    1    RG_LDO_RX1SX_LO_EN       RW 1 RX1 LO LDO PASS MOS Enable
    0    RG_LDO_RX1FE_EN          RW 1 RX1 front-end LDO Pass MOS enable
    */

    //if(chan_en[0]==1&&chan_en[1]==1)
    //{
    //    gc080x_spi_set(dev_handle, 0x805, 0x3F);
    //}
    //else if(chan_en[0]==1&&chan_en[1]==0)
    //{
    //    gc080x_spi_set(dev_handle, 0x805, 0x07);
    //}
    gc080x_spi_set(dev_handle, 0x805, 0x3F);

    /*
    ./GC080X_CMD REG_S 0x806 0xFF
    7    RG_LDO_TX2PA_EN          RW 1 TX2 PA LDO PASS MOS enable
    6    RG_LDO_TX2IQM_EN         RW 1 TX2 IQM LDO PASS MOS Enable
    5    RG_LDO_TX2DAC_EN         RW 1 TX2 DAC LDO Pass MOS enable
    4    RG_LDO_TX2ABB_EN         RW 1 TX2 ABB LDO PASS MOS enable
    3    RG_LDO_TX1PA_EN          RW 1 TX1 PA LDO PASS MOS enable
    2    RG_LDO_TX1IQM_EN         RW 1 TX1 IQM LDO PASS MOS Enable
    1    RG_LDO_TX1DAC_EN         RW 1 TX1 DAC LDO Pass MOS enable
    0    RG_LDO_TX1ABB_EN         RW 1 TX1 ABB LDO PASS MOS enable
    */
    if(chan_en[0]==1&&chan_en[1]==1)
    {
        gc080x_spi_set(dev_handle, 0x806, 0xFF);
    }
    else if(chan_en[0]==1&&chan_en[1]==0)
    {
        gc080x_spi_set(dev_handle, 0x806, 0x0F);
    }
    else if(chan_en[0]==0&&chan_en[1]==1)
    {
        gc080x_spi_set(dev_handle, 0x806, 0xF0);
    }
    gc080x_spi_set(dev_handle,0x806,0xFF);
    // fast charge setting
    /*
    ./GC080X_CMD REG_S 0x807 0x0F
    7    DA_LDO_SYSPLL_HF_FC_EN   RW 0 SYSPLL VCO LDO Pass MOS fast charge
    6    DA_LDO_SYSPLL_LF_FC_EN   RW 0 SYSPLL PFD/CP/MMD LDO Pass Mos fast charge
    5    RESERVED                 RO 0 AuxADC LDO fast charge
    4    DA_LDO_SYSPLL_FC_EN      RW 0 SYSPLL LDO Erramp fast charge
    3    DA_LDO_SXTX_PCM_FC_EN    RW 1 SXTX PCM (PFD/CP/MMD) LDO Pass MOS fast charge
    2    DA_LDO_SXRX_PCM_FC_EN    RW 1 SXRX PCM (PFD/CP/MMD) LDO Pass MOS fast charge
    1    DA_LDO_SXLF_FC_EN        RW 1 XO/DOUB/SXRX PCM/SXTX PCM LDO ErrAmp fast charge
    0    DA_LDO_SX_VCO_FC_EN      RW 1 SXTX and SXRX MBIAS LDO ErrAmp and Pass MOS fast charge
    */
    gc080x_spi_set(dev_handle, 0x807, 0x0F);

    // size selection
    /*
    ./GC080X_CMD REG_S 0x80B 0xFA
    7    RG_LDO_TX2PA_OUT_SIZE[3] RW 1 TX2 PA LDO PASS MOS size selection
    6    RG_LDO_TX2PA_OUT_SIZE[2] RW 1
    5    RG_LDO_TX2PA_OUT_SIZE[1] RW 1
    4    RG_LDO_TX2PA_OUT_SIZE[0] RW 1
    3    RG_LDO_TX2IQM_OUT_SIZE[3] RW 1 TX2 IQM LDO PASS MOS size selection
    2    RG_LDO_TX2IQM_OUT_SIZE[2] RW 0
    1    RG_LDO_TX2IQM_OUT_SIZE[1] RW 1
    0    RG_LDO_TX2IQM_OUT_SIZE[0] RW 0
    */
    gc080x_spi_set(dev_handle, 0x80B, 0xFA);

    /*
    ./GC080X_CMD REG_S 0x80C 0x47
    7    RG_LDO_TX2DAC_OUTD_SIZE[3] RW 0 TX2 DAC Digital LDO PASS MOS size selection
    6    RG_LDO_TX2DAC_OUTD_SIZE[2] RW 1
    5    RG_LDO_TX2DAC_OUTD_SIZE[1] RW 0
    4    RG_LDO_TX2DAC_OUTD_SIZE[0] RW 0
    3    RG_LDO_TX2DAC_OUTA_SIZE[3] RW 0 TX2 DAC Analogl LDO PASS MOS size selection
    2    RG_LDO_TX2DAC_OUTA_SIZE[2] RW 1
    1    RG_LDO_TX2DAC_OUTA_SIZE[1] RW 1
    0    RG_LDO_TX2DAC_OUTA_SIZE[0] RW 1
    */
    gc080x_spi_set(dev_handle, 0x80C, 0x47);

    /*
    ./GC080X_CMD REG_S 0x80D 0xFF
    7    RG_LDO_TX2ABB_OUT_SIZE[3] RW 1 TX2 ABB LDO PASS MOS size selection
    6    RG_LDO_TX2ABB_OUT_SIZE[2] RW 1
    5    RG_LDO_TX2ABB_OUT_SIZE[1] RW 1
    4    RG_LDO_TX2ABB_OUT_SIZE[0] RW 1
    3    RG_LDO_TX1PA_OUT_SIZE[3] RW 1 TX1 PA LDO PASS MOS size selection
    2    RG_LDO_TX1PA_OUT_SIZE[2] RW 1
    1    RG_LDO_TX1PA_OUT_SIZE[1] RW 1
    0    RG_LDO_TX1PA_OUT_SIZE[0] RW 1
    */
    gc080x_spi_set(dev_handle, 0x80D, 0xFF);

    /*
    ./GC080X_CMD REG_S 0x80E 0xAF
    7    RG_LDO_TX1IQM_OUT_SIZE[3] RW 1 TX1 IQM LDO PASS MOS size selection
    6    RG_LDO_TX1IQM_OUT_SIZE[2] RW 0
    5    RG_LDO_TX1IQM_OUT_SIZE[1] RW 1
    4    RG_LDO_TX1IQM_OUT_SIZE[0] RW 0
    3    RG_LDO_TX1ABB_OUT_SIZE[3] RW 1 TX1 ABB LDO PASS MOS size selection
    2    RG_LDO_TX1ABB_OUT_SIZE[2] RW 1
    1    RG_LDO_TX1ABB_OUT_SIZE[1] RW 1
    0    RG_LDO_TX1ABB_OUT_SIZE[0] RW 1
    */
    gc080x_spi_set(dev_handle, 0x80E, 0xAF);

    /*
    ./GC080X_CMD REG_S 0x80F 0x47
    7    RG_LDO_TX1DAC_OUTD_SIZE[3] RW 0 TX1 DAC Digital LDO PASS MOS size selection
    6    RG_LDO_TX1DAC_OUTD_SIZE[2] RW 1
    5    RG_LDO_TX1DAC_OUTD_SIZE[1] RW 0
    4    RG_LDO_TX1DAC_OUTD_SIZE[0] RW 0
    3    RG_LDO_TX1DAC_OUTA_SIZE[3] RW 0 TX1 DAC Analogl LDO PASS MOS size selection
    2    RG_LDO_TX1DAC_OUTA_SIZE[2] RW 1
    1    RG_LDO_TX1DAC_OUTA_SIZE[1] RW 1
    0    RG_LDO_TX1DAC_OUTA_SIZE[0] RW 1
    */
    gc080x_spi_set(dev_handle, 0x80F, 0x47);

    /*
    ./GC080X_CMD REG_S 0x810 0xF4
    7    RG_LDO_SYSPLL_HF_OUTA_SIZE[3] RW 1 SYSPLL VCO LDO Pass MOS size selection
    6    RG_LDO_SYSPLL_HF_OUTA_SIZE[2] RW 1
    5    RG_LDO_SYSPLL_HF_OUTA_SIZE[1] RW 1
    4    RG_LDO_SYSPLL_HF_OUTA_SIZE[0] RW 1
    3    RG_LDO_SYSPLL_LF_OUTA_SIZE[3] RW 0 SYSPLL PFD/CP/MMD LDO Pass Mos size selection
    2    RG_LDO_SYSPLL_LF_OUTA_SIZE[2] RW 1
    1    RG_LDO_SYSPLL_LF_OUTA_SIZE[1] RW 0
    0    RG_LDO_SYSPLL_LF_OUTA_SIZE[0] RW 0
    */
    gc080x_spi_set(dev_handle, 0x810, 0xF4);

    /*
    ./GC080X_CMD REG_S 0x811 0x88
    7    RG_LDO_SXTX_PCM_SIZE[3]  RW 1 SXTX PCM (PFD/CP/MMD) LDO Pass MOS size selection
    6    RG_LDO_SXTX_PCM_SIZE[2]  RW 0
    5    RG_LDO_SXTX_PCM_SIZE[1]  RW 0
    4    RG_LDO_SXTX_PCM_SIZE[0]  RW 0
    3    RG_LDO_SXRX_PCM_SIZE[3]  RW 1 SXRX PCM (PFD/CP/MMD) LDO Pass MOS size selection
    2    RG_LDO_SXRX_PCM_SIZE[2]  RW 0
    1    RG_LDO_SXRX_PCM_SIZE[1]  RW 0
    0    RG_LDO_SXRX_PCM_SIZE[0]  RW 0
    */
    gc080x_spi_set(dev_handle, 0x811, 0x88);

    /*
    ./GC080X_CMD REG_S 0x813 0x43
    7    RESERVED                 RO 0
    6    RG_LDO_RX2SX_LO_SIZE[2]  RW 1 RX2 LO LDO PASS MOS size selection
    5    RG_LDO_RX2SX_LO_SIZE[1]  RW 0
    4    RG_LDO_RX2SX_LO_SIZE[0]  RW 0
    3    RESERVED                 RO 0
    2    RG_LDO_RX2FE_SIZE[2]     RW 0 RX2 front-end LDO Pass MOS size selection
    1    RG_LDO_RX2FE_SIZE[1]     RW 1
    0    RG_LDO_RX2FE_SIZE[0]     RW 1
    */
    gc080x_spi_set(dev_handle, 0x813, 0x43);

    /*
    ./GC080X_CMD REG_S 0x814 0x44
    7    RESERVED                 RO 0
    6    RG_LDO_RX2ADC_SIZE[2]    RW 1 RX2 ADC LDO PASS MOS size selection
    5    RG_LDO_RX2ADC_SIZE[1]    RW 0
    4    RG_LDO_RX2ADC_SIZE[0]    RW 0
    3    RESERVED                 RO 0
    2    RG_LDO_RX1ADC_SIZE[2]    RW 1 RX1 ADC LDO PASS MOS size selection
    1    RG_LDO_RX1ADC_SIZE[1]    RW 0
    0    RG_LDO_RX1ADC_SIZE[0]    RW 0
    */
    gc080x_spi_set(dev_handle, 0x814, 0x44);

    /*
    ./GC080X_CMD REG_S 0x815 0x43
    7    RESERVED                 RO 0
    6    RG_LDO_RX1SX_LO_SIZE[2]  RW 1 RX1 LO LDO PASS MOS size selection
    5    RG_LDO_RX1SX_LO_SIZE[1]  RW 0
    4    RG_LDO_RX1SX_LO_SIZE[0]  RW 0
    3    RESERVED                 RO 0
    2    RG_LDO_RX1FE_SIZE[2]     RW 0 RX1 front-end LDO Pass MOS size selection
    1    RG_LDO_RX1FE_SIZE[1]     RW 1
    0    RG_LDO_RX1FE_SIZE[0]     RW 1
    */
    gc080x_spi_set(dev_handle, 0x815, 0x43);

    // set default voltage output
    /*
    ./GC080X_CMD REG_S 0x817 0x88
    7    RG_LDO_TXSX_LO_OUT[3]    RW 1 TX LO LDO Output Voltage Selection
    6    RG_LDO_TXSX_LO_OUT[2]    RW 0
    5    RG_LDO_TXSX_LO_OUT[1]    RW 0
    4    RG_LDO_TXSX_LO_OUT[0]    RW 0
    3    RG_LDO_TXFE_OUT[3]       RW 1 TXFE LDO Output Voltage Selection
    2    RG_LDO_TXFE_OUT[2]       RW 0
    1    RG_LDO_TXFE_OUT[1]       RW 0
    0    RG_LDO_TXFE_OUT[0]       RW 0
    */
    gc080x_spi_set(dev_handle, 0x817, 0x88);

    /*
    ./GC080X_CMD REG_S 0x818 0x48
    7    RG_LDO_TXDAC_OUT[3]      RW 0 TX DAC LDO Output Voltage Selection
    6    RG_LDO_TXDAC_OUT[2]      RW 1
    5    RG_LDO_TXDAC_OUT[1]      RW 0
    4    RG_LDO_TXDAC_OUT[0]      RW 0
    3    RG_LDO_TXABB_OUT[3]      RW 1 TX ABB LDO  Output Voltage Selection
    2    RG_LDO_TXABB_OUT[2]      RW 0
    1    RG_LDO_TXABB_OUT[1]      RW 0
    0    RG_LDO_TXABB_OUT[0]      RW 0
    */
    gc080x_spi_set(dev_handle, 0x818, 0x48);

    /*
    ./GC080X_CMD REG_S 0x819 0x48
    7    RG_LDO_SYSPLL_OUT[3]     RW 0 SYSPLL LDO Output Voltage Selection
    6    RG_LDO_SYSPLL_OUT[2]     RW 1
    5    RG_LDO_SYSPLL_OUT[1]     RW 0
    4    RG_LDO_SYSPLL_OUT[0]     RW 0
    3    RG_LDO_RXSX_LO_OUT[3]    RW 1 RX LO LDO Output Voltage Selection
    2    RG_LDO_RXSX_LO_OUT[2]    RW 0
    1    RG_LDO_RXSX_LO_OUT[1]    RW 0
    0    RG_LDO_RXSX_LO_OUT[0]    RW 0
    */
    gc080x_spi_set(dev_handle, 0x819, 0x48);

    /*
    ./GC080X_CMD REG_S 0x81A 0x88
    7    RG_LDO_SXLF_OUT[3]       RW 1 XO/DOUB/SXRX PCM/SXTX PCM LDO Output Voltage Selection
    6    RG_LDO_SXLF_OUT[2]       RW 0
    5    RG_LDO_SXLF_OUT[1]       RW 0
    4    RG_LDO_SXLF_OUT[0]       RW 0
    3    RG_LDO_SX_VCO_OUT[3]     RW 1 SXTX and SXRX MBIAS LDO Output Voltage Selection
    2    RG_LDO_SX_VCO_OUT[2]     RW 0
    1    RG_LDO_SX_VCO_OUT[1]     RW 0
    0    RG_LDO_SX_VCO_OUT[0]     RW 0
    */
    gc080x_spi_set(dev_handle, 0x81A, 0x88);

    /*
    ./GC080X_CMD REG_S 0x81B 0xA8
    7    RG_LDO_RXFE_OUT[3]       RW 1 RX front-end LDO Output Voltage Selection
    6    RG_LDO_RXFE_OUT[2]       RW 0
    5    RG_LDO_RXFE_OUT[1]       RW 1
    4    RG_LDO_RXFE_OUT[0]       RW 0
    3    RG_LDO_RXADC_OUT[3]      RW 1 RX ADC LDO Output Voltage Selection
    2    RG_LDO_RXADC_OUT[2]      RW 0
    1    RG_LDO_RXADC_OUT[1]      RW 0
    0    RG_LDO_RXADC_OUT[0]      RW 0
    */
    gc080x_spi_set(dev_handle, 0x81B, 0xA8);

    /*
    ./GC080X_CMD REG_S 0x81A 0x88
    7    RG_LDO_SXLF_OUT[3]   RW 1 XO/DOUB/SXRX PCM/SXTX PCM
    6    RG_LDO_SXLF_OUT[2]   RW 0 LDO Output Voltage Selection
    5    RG_LDO_SXLF_OUT[1]   RW 0
    4    RG_LDO_SXLF_OUT[0]   RW 0
    3    RG_LDO_SX_VCO_OUT[3] RW 1 SXTX and SXRX MBIAS LDO
    2    RG_LDO_SX_VCO_OUT[2] RW 0 Output Voltage Selection
    1    RG_LDO_SX_VCO_OUT[1] RW 0
    0    RG_LDO_SX_VCO_OUT[0] RW 0
    */
    gc080x_spi_set(dev_handle, 0x619, 0x1c);

    FUNC_QUIT();
    return;
}

void  gc080x_ldo_man_ena_set(gc080x_handle_t dev_handle, ena_e enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    /*
    ./GC080X_CMD REG_S 0x816 0x01
    7    RESERVED                 RO
    6    RESERVED                 RO
    5    RESERVED                 RO
    4    RESERVED                 RO
    3    RESERVED                 RO
    2    RESERVED                 RO
    1    RESERVED                 RO
    0    MANUAL_LDO_EN            RW * LDO manual enable
    */
    gc080x_spi_set(dev_handle, 0x816, enable==ENA_ON?1:0);
    FUNC_QUIT();
    return;
}

/*

./GC080X_CMD REG_S 0x803 0x00
7    RESERVED                 RO
6    RESERVED                 RO
5    RESERVED                 RO
4    RESERVED                 RO
3    RG_LDO_SXRX_PCM_EN       RW   SXRX PCM (PFD/CP/MMD) LDO Pass MOS enable
2    RG_LDO_RXSX_LO_EN        RW   RX LO LDO ErrAmp enable
1    RG_LDO_RXFE_EN           RW   RX front-end LDO ErrAmp enable
0    RG_LDO_RXADC_EN          RW * RX ADC LDO ErrAmp enable

./GC080X_CMD REG_S 0x805 0x00
7    RESERVED                 RO
6    RESERVED                 RO
5    RG_LDO_RX2ADC_EN         RW * RX2 ADC LDO PASS MOS enable
4    RG_LDO_RX2SX_LO_EN       RW   RX2 LO LDO PASS MOS Enable
3    RG_LDO_RX2FE_EN          RW   RX2 front-end LDO Pass MOS enable
2    RG_LDO_RX1ADC_EN         RW * RX1 ADC LDO PASS MOS enable
1    RG_LDO_RX1SX_LO_EN       RW   RX1 LO LDO PASS MOS Enable
0    RG_LDO_RX1FE_EN          RW   RX1 front-end LDO Pass MOS enable
*/
void gc080x_ldo_adc_ena(gc080x_handle_t dev_handle , trx_chn_e chan, ena_e on)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    const uint8_t bit_sel[2] = {2,5};
    const int16_t addr_0 = 0x803;
    const int16_t addr_1 = 0x805;

    val = gc080x_spi_get(dev_handle,addr_1);
    if(on==ENA_ON)
    {
        if(BITS_GET(val,bit_sel[chan],bit_sel[chan])==0)
        {
            val = BITS_SET(1,val,bit_sel[chan],bit_sel[chan]);
            gc080x_spi_set(dev_handle,addr_1,val);
        }

        val = gc080x_spi_get(dev_handle,addr_0);
        if(BITS_GET(val,0,0)==0)
        {
            val = BITS_SET(1,val,0,0);
            gc080x_spi_set(dev_handle,addr_0,val);
        }
    }
    else
    {
        if(BITS_GET(val,bit_sel[chan],bit_sel[chan])==1)
        {
            val = BITS_SET(0,val,bit_sel[chan],bit_sel[chan]);
            gc080x_spi_set(dev_handle,addr_1,val);
        }
        if((BITS_GET(val,bit_sel[0],bit_sel[0])==0)&&(BITS_GET(val,bit_sel[1],bit_sel[1])==0))
        {
            val = gc080x_spi_get(dev_handle,addr_0);
            val = BITS_SET(0,val,0,0);
            gc080x_spi_set(dev_handle,addr_0,val);
        }
    }
    FUNC_QUIT();
    return;
}

//typedef enum LDO_CAL_MODULE_E{
//    LDO_SXLF  = 0,
//    LDO_SYSPLL= 1,
//    LDO_TXABB = 2,
//    LDO_TXDAC = 3,
//    LDO_TXFE  = 4,
//    LDO_TXSX  = 5,
//    LDO_RXFE  = 6,
//    LDO_RXSX  = 7,
//    LDO_MDIG
//}ldo_cal_module_e;

//                                         SXLF  SYSPLL  TXABB  TXDAC  TXFE   TXSX   RXFE   RXSX  MDIG
static const uint16_t ldo_out_addr  [9] = {0x81A, 0x819, 0x818, 0x818, 0x817, 0x817, 0x81B, 0x819,0x904};
static const uint8_t  ldo_bits_sel  [9] = {    1,     1,     0,     1,     0,     1,     1,     0,    0};

void gc080x_ldo_out_set(gc080x_handle_t dev_handle, ldo_cal_module_e module, uint8_t reg_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t r_addr = 0x060;
    uint8_t hbp = (ldo_bits_sel[module]<<2) + 3;
    uint8_t lbp = (ldo_bits_sel[module]<<2)    ;
    uint8_t val = gc080x_spi_get(dev_handle,r_addr);

    if(module==LDO_MDIG)
    {
        val = gc080x_spi_get(dev_handle,r_addr);
        val = BITS_SET(reg_val,val,hbp,lbp);
        gc080x_spi_set(dev_handle,ldo_out_addr[module],val);
    }
    else
    {
        hal_spi_bits_set(dev_handle,ldo_out_addr[module],reg_val,hbp,lbp);
    }

    FUNC_QUIT();
    return;
}

void gc080x_ldo_out_get(gc080x_handle_t dev_handle,ldo_cal_module_e module, uint8_t * reg_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t hbp = (ldo_bits_sel[module]<<2) + 3;
    uint8_t lbp = (ldo_bits_sel[module]<<2)    ;

    *reg_val = hal_spi_bits_get(dev_handle,((module==LDO_MDIG)?0x060:ldo_out_addr[module]),hbp,lbp);

    FUNC_QUIT();
    return ;
}

void gc080x_ldo_cal_set(gc080x_handle_t dev_handle, rpt_ldo_cal_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg;
    reg = ((rpt->tx_sx_ldo_out )<<4) | ((rpt->tx_fe_ldo_out));
    gc080x_spi_set(dev_handle, 0x817, reg);

    reg = ((rpt->tx_dac_ldo_out)<<4) | ((rpt->tx_abb_ldo_out));
    gc080x_spi_set(dev_handle, 0x818, reg);

    reg = ((rpt->syspll_ldo_out)<<4) | ((rpt->rx_sx_ldo_out));
    gc080x_spi_set(dev_handle, 0x819,reg);

    reg = ((rpt->sx_lf_ldo_out )<<4) | ((rpt->sx_vco_ldo_out));
    gc080x_spi_set(dev_handle, 0x81A, reg);

    reg = ((rpt->rx_fe_ldo_out )<<4) | ((rpt->rx_adc_ldo_out));
    gc080x_spi_set(dev_handle, 0x81B, reg);

    reg = gc080x_spi_get(dev_handle, 0x60) ;
    reg = (reg & 0xF0)| (rpt->mdig_ldo_out);
    gc080x_spi_set(dev_handle, 0x904, reg);
    FUNC_QUIT();
}

#if LDO_GC080X_CODE_LEVEL==1
typedef struct ldo_sw_cfg {
    ldo_enable_module_e sw_module;
    uint16_t ctr_reg;
    reg_bit_e ctr_bit;
} ldo_sw_cfg_t;

typedef struct ldo_bypass_cfg {
    ldo_bypass_module_e bypass_module;
    uint16_t ctr_reg;
    reg_bit_e ctr_bit;
} ldo_bypass_cfg_t;

typedef struct voltage_selection_cfg {
    ldo_voltage_module_e module;
    uint16_t ctr_reg;
    uint8_t mask;
    uint8_t shift;
} voltage_selection_cfg_t;

static ldo_sw_cfg_t g_ldo_sw_cfg[] = {
    {SYSPLL_LDO_Erramp,                   0x802, BIT7},
    {SYSPLL_PCM_LDO_Pass_Mos,             0x802, BIT5},
    {SYSPLL_VCO_LDO_Pass_MOS,             0x802, BIT4},
    {XO_DOUB_SXRXPCM_SXTXPCM_LDO_ErrAmp,  0x802, BIT3},
    {XO_LDO_Pass_MOS,                     0x802, BIT0},
    {DOUB_LDO_Pass_MOS,                   0x802, BIT1},
    {SXRX_PCM_LDO_Pass_MOS,               0x803, BIT3},
    {SXTX_PCM_LDO_Pass_MOS,               0x804, BIT4},
    {SXTX_SXRX_MBIAS_LDO_ErrAmp_Pass_MOS, 0x802, BIT2},
    {RX_LO_LDO_ErrAmp,                    0x803, BIT2},
    {RX_FE_LDO_ErrAmp,                    0x803, BIT1},
    {RX_ADC_LDO_ErrAmp,                   0x803, BIT0},
    {RX1_ADC_LDO_PASS_MOS,                0x805, BIT2},
    {RX1_LO_LDO_PASS_MOS,                 0x805, BIT1},
    {RX1_FE_LDO_Pass_MOS,                 0x805, BIT0},
    {RX2_ADC_LDO_PASS_MOS,                0x805, BIT5},
    {RX2_LO_LDO_PASS_MOS,                 0x805, BIT4},
    {RX2_FE_LDO_Pass_MOS,                 0x805, BIT3},
    {TX_LO_LDO_ErrAmp,                    0x804, BIT3},
    {TX_PA_LDO_ErrAmp,                    0x804, BIT2},
    {TX_DAC_LDO_ErrAmp,                   0x804, BIT1},
    {TX_ABB_LDO_ErrAmp,                   0x804, BIT0},
    {TX1_PA_LDO_PASS_MOS,                 0x806, BIT3},
    {TX1_IQM_LDO_PASS_MOS,                0x806, BIT2},
    {TX1_DAC_LDO_Pass_MOS,                0x806, BIT1},
    {TX1_ABB_LDO_PASS_MOS,                0x806, BIT0},
    {TX2_PA_LDO_PASS_MOS,                 0x806, BIT7},
    {TX2_IQM_LDO_PASS_MOS,                0x806, BIT6},
    {TX2_DAC_LDO_Pass_MOS,                0x806, BIT5},
    {TX2_ABB_LDO_PASS_MOS,                0x806, BIT4}
};

static ldo_bypass_cfg_t g_ldo_bypass_cfg[] = {
    {SYSPLL_VCO_LDO,      0x81C, BIT5},
    {SYSPLL_PCM_LDO,      0x81C, BIT4},
    {SXTX_SXRX_MBIAS_LDO, 0x81C, BIT3},
    {XO_LDO,              0x81C, BIT2},
    {DOUB_LDO,            0x81C, BIT1},
    {SXTX_PCM_LDO,        0x81D, BIT7},
    {SXRX_PCM_LDO,        0x81D, BIT6},
    {RX1_LO_LDO,          0x81D, BIT2},
    {RX1_FE_LDO,          0x81D, BIT1},
    {RX1_ADC_LDO,         0x81D, BIT0},
    {RX2_LO_LDO,          0x81D, BIT5},
    {RX2_FE_LDO,          0x81D, BIT4},
    {RX2_ADC_LDO,         0x81D, BIT3},
    {TX1_PA_LDO,          0x81E, BIT3},
    {TX1_IQM_LDO,         0x81E, BIT2},
    {TX1_DAC_LDO,         0x81E, BIT1},
    {TX1_ABB_LDO,         0x81E, BIT0},
    {TX2_PA_LDO,          0x81E, BIT7},
    {TX2_IQM_LDO,         0x81E, BIT6},
    {TX2_DAC_LDO,         0x81E, BIT5},
    {TX2_ABB_LDO,         0x81E, BIT4}
};

static voltage_selection_cfg_t g_ldo_voltage_cfg[] = {
    {TXLO_MODULE,                     0x817, 0x0F, 4},
    {TXFE_MODULE,                     0x817, 0xF0, 0},
    {TXDAC_MODULE,                    0x818, 0x0F, 4},
    {TXABB_MODULE,                    0x818, 0xF0, 0},
    {SYSPLL_MODULE,                   0x819, 0x0F, 4},
    {RXLO_MODULE,                     0x819, 0xF0, 0},
    {XO_DOUB_SXRXPCM_SXTXPCM_MODULE,  0x81A, 0x0F, 4},
    {SXTX_SXRX_MBIAS_MODULE,          0x81A, 0xF0, 0},
    {RXFE_MODULE,                     0x81B, 0x0F, 4},
    {RXADC_MODULE,                    0x81B, 0xF0, 0}
};

int8_t gc080x_ldo_on(gc080x_handle_t dev_handle, ldo_enable_module_e module, uint8_t on)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t i, rslt = GC080X_OK;
    int8_t len;

    len = sizeof(g_ldo_sw_cfg) / sizeof(ldo_sw_cfg_t);
    for (i = 0; i < len; i++) {
        if (g_ldo_sw_cfg[i].sw_module == module) {
            if (on)
                hal_reg_set_bit(dev_handle, g_ldo_sw_cfg[i].ctr_reg, g_ldo_sw_cfg[i].ctr_bit);
            else
                hal_reg_clr_bit(dev_handle, g_ldo_sw_cfg[i].ctr_reg, g_ldo_sw_cfg[i].ctr_bit);
            rslt = GC080X_OK;
            break;
        } else {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_ldo_bypass(gc080x_handle_t dev_handle, ldo_bypass_module_e module, uint8_t bypass_ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t i, rslt = GC080X_OK;
    int8_t len;

    len = sizeof(g_ldo_bypass_cfg) / sizeof(ldo_bypass_cfg_t);
    for (i = 0; i < len; i++) {
        if (g_ldo_bypass_cfg[i].bypass_module == module) {
            if (bypass_ena)
                hal_reg_set_bit(dev_handle, g_ldo_bypass_cfg[i].ctr_reg, g_ldo_bypass_cfg[i].ctr_bit);
            else
                hal_reg_clr_bit(dev_handle, g_ldo_bypass_cfg[i].ctr_reg, g_ldo_bypass_cfg[i].ctr_bit);
            rslt = GC080X_OK;
            break;
        } else {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

void gc080x_ldo_voltage_set(gc080x_handle_t dev_handle, ldo_voltage_module_e module, uint8_t selection)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t i;
    uint8_t reg_val, len;

    len = sizeof(g_ldo_voltage_cfg) / sizeof(voltage_selection_cfg_t);
    for (i = 0; i < len; i++)
    {
        if (g_ldo_voltage_cfg[i].module == module)
        {
            reg_val = gc080x_spi_get(dev_handle, g_ldo_voltage_cfg[i].ctr_reg);
            reg_val = reg_val & g_ldo_voltage_cfg[i].mask;
            reg_val = reg_val | (selection << g_ldo_voltage_cfg[i].shift);
            gc080x_spi_set(dev_handle, g_ldo_voltage_cfg[i].ctr_reg, reg_val);
            break;
        }
    }
    FUNC_QUIT();
    return;
}

uint8_t gc080x_ldo_voltage_get(gc080x_handle_t dev_handle, ldo_voltage_module_e module)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t i, len;
    uint8_t reg_val = 0;

    len = sizeof(g_ldo_voltage_cfg) / sizeof(voltage_selection_cfg_t);
    for (i = 0; i < len; i++)
    {
        if (g_ldo_voltage_cfg[i].module == module)
        {
            reg_val = gc080x_spi_get(dev_handle, g_ldo_voltage_cfg[i].ctr_reg);
            reg_val = reg_val >> g_ldo_voltage_cfg[i].shift;
            reg_val = reg_val & 0x0F;
            break;
        }
    }
    FUNC_QUIT();
    return reg_val;
}
#endif

#if 0
static void gc080x_lpbk_tx_pa_set(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, 0x848,  (TRX_CHN2 == chn)?0x03:0x0C);
    FUNC_QUIT();
    return;
}

static void gc080x_lpbk_tx_pa_clr(gc080x_handle_t dev_handle)
{    
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle, 0x848, 0x00);
    FUNC_QUIT();
    return;
}

/************************************************************************************************/
static int32_t gc080x_lpbk_rx_port_ena(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lpbk_port_ctrl = (TRX_CHN2 == chn)?0x846:0x847;

    if(ena)
    {
        switch(port)
        {
        case MIXAP_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x10);break;
        case MIXAN_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x01);break;
        case MIXA_DIFF : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x11);break;
        case MIXBP_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x20);break;
        case MIXBN_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x02);break;
        case MIXB_DIFF : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x22);break;
        case MIXCP_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x40);break;
        case MIXCN_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x04);break;
        case MIXC_DIFF : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x44);break;
        case TXMON:
        default:
        {
            FUNC_QUIT();
            return GC080X_ERR_PARA;
        }
        }
    }
    else
        gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x00);
    
    FUNC_QUIT();
    return GC080X_OK;
}

int32_t gc080x_lpbk_rf_ena(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, ena_e lg_ena, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = 0xD33;

    if(ena)
    {
        if(lg_ena)
        {
            gc080x_spi_set(dev_handle, reg,  (gc080x_spi_get(dev_handle, reg) & 0xF0) | ((TRX_CHN1 == chn)?(0x02):(0x01)));
        }
        else
        {
            gc080x_spi_set(dev_handle, reg,  (gc080x_spi_get(dev_handle, reg) & 0xF0));
        }

        if(GC080X_OK == gc080x_lpbk_rx_port_ena(dev_handle, chn, port, 1))
        {
            gc080x_lpbk_tx_pa_set(dev_handle, chn);
            FUNC_QUIT();
            return GC080X_OK;
        }
        else
        {
            FUNC_QUIT();
            return GC080X_ERR_PARA;
        }
    }
    else
    {
        gc080x_lpbk_tx_pa_clr   (dev_handle);
        gc080x_lpbk_rx_port_ena (dev_handle, chn, port, 0);
        if(lg_ena)
        {
            gc080x_spi_set(dev_handle, reg,  (gc080x_spi_get(dev_handle, reg) & 0xF0) | ((TRX_CHN1 == chn)?(0x02):(0x01)));
        }
        else
        {
            gc080x_spi_set(dev_handle, reg,  (gc080x_spi_get(dev_handle, reg) & 0xF0));
        }
    }
    FUNC_QUIT();
    return GC080X_OK;
}
#endif

void gc080x_lpbk_rf_open(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, ena_e lg_ena)
{
    uint16_t addr_lg = 0xD33;
    if(lg_ena)
    {
        gc080x_spi_set(dev_handle, addr_lg,  (gc080x_spi_get(dev_handle, addr_lg) & 0xF0) | ((TRX_CHN1 == chn)?(0x02):(0x01)));
    }
    else
    {
        gc080x_spi_set(dev_handle, addr_lg,  (gc080x_spi_get(dev_handle, addr_lg) & 0xF0));
    }

    uint8_t val = gc080x_spi_get(dev_handle,0x848);
    if(TRX_CHN1==chn)
    {
        val = BITS_SET(0x3,val,BIT3,BIT2);
    }
    else
    {
        val = BITS_SET(0x3,val,BIT1,BIT0);
    }

    gc080x_spi_set(dev_handle, 0x848,  val);

    uint16_t lpbk_port_ctrl = (TRX_CHN2 == chn)?0x846:0x847;

    switch(port)
    {
    case MIXAP_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x10);break;
    case MIXAN_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x01);break;
    case MIXA_DIFF : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x11);break;
    case MIXBP_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x20);break;
    case MIXBN_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x02);break;
    case MIXB_DIFF : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x22);break;
    case MIXCP_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x40);break;
    case MIXCN_SE  : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x04);break;
    case MIXC_DIFF : gc080x_spi_set(dev_handle, lpbk_port_ctrl, 0x44);break;
    case TXMON:
    default:
        return;
    }

}

void gc080x_lpbk_rf_close(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle,0x846,0x00);
    gc080x_spi_set(dev_handle,0x847,0x00);
    gc080x_spi_set(dev_handle,0x848,0x00);
    gc080x_spi_set(dev_handle,0xD33,(gc080x_spi_get(dev_handle, 0xD33) & 0xF0));
    FUNC_QUIT();
}

#define NUM_BW ( 2 )
const uint16_t g_lut_rx1_bw_addr_list[13]  = {
    0x651,
    0x653,
    0x654,
    0x655,
    0x656,
    0x657,
    0x658,
    0x659,
    0x65D,
    0x65E,
    0x662,
    0x65A,
    0x65B
};

const uint16_t g_lut_rx2_bw_addr_list[13] = {
    0x66F,
    0x671,
    0x672,
    0x673,
    0x674,
    0x675,
    0x676,
    0x677,
    0x67B,
    0x67C,
    0x680,
    0x678,
    0x679
};

const uint16_t g_lut_tx1_bw_addr_list[15]  = {
    0x705 ,
    0x706 ,
    0x707 ,
    0x70B ,
    0x70C ,
    0x70D ,
    0x70E ,
    0x70F ,
    0x710 ,
    0x711 ,
    0x712 ,
    0x713 ,
    0x719 ,
    0x71A ,
    0x738
};

const uint16_t g_lut_tx2_bw_addr_list[15] = {
    0x74D,
    0x74E,
    0x74F,
    0x753,
    0x754,
    0x755,
    0x756,
    0x757,
    0x758,
    0x759,
    0x75A,
    0x75B,
    0x761,
    0x762,
    0x780
};

const uint16_t g_lut_tx1_pa_addr_list[10] = {
    0x71E,
    0x71F,
    0x722,
    0x723,
    0x724,
    0x725,
    0x726,
    0x727,
    0x728,
    0x729
};

const uint16_t g_lut_tx2_pa_addr_list[10] = {
    0x766,
    0x767,
    0x76A,
    0x76B,
    0x76C,
    0x76D,
    0x76E,
    0x76F,
    0x770,
    0x771
};

const uint16_t g_lut_tx1_bb_addr_list[4] = {
    0x715, 0x716, 0x717, 0x718
};

const uint16_t g_lut_tx2_bb_addr_list[4] = {
    0x75D, 0x75E, 0x75F, 0x760
};

const uint16_t g_lut_tx1_dc_addr_list[4] = {
    0x730, 0x731, 0x732, 0x733
};

const uint16_t g_lut_tx2_dc_addr_list[4] = {
    0x778, 0x779, 0x77A, 0x77B
};

const uint16_t g_lut_rx1_band_addr_list[2] = {
    0x66A,
    0x6D7
};

const uint16_t g_lut_rx2_band_addr_list[2] = {
    0x688,
    0x6E7
};

const uint16_t g_lut_sx_tx_cfg_addr_list         [10] = {0x63A,0x63B,0x641,0x642,0x643,0x644,0x645,0x646,0x649,0x64E};
const uint16_t g_lut_sx_rx_cfg_addr_list         [10] = {0x621,0x622,0x628,0x629,0x62A,0x62B,0x62C,0x62D,0x630,0x635};

int8_t gc080x_lut_word_get (gc080x_handle_t dev_handle, lut_index_e lut, uint16_t lut_addr, uint8_t vals[4])
{
    FUNC_ENTER();
    FUNC_PRINT();
    //set addrn
    gc080x_spi_set(dev_handle,0x0B6,(uint8_t)((lut_addr>>8)&0x07));
    gc080x_spi_set(dev_handle,0x0B7,(uint8_t)((lut_addr   )&0xFF));

    //cs
    if(lut>=TXRX_IQ_LUT)
    {
        gc080x_spi_set(dev_handle,0x0B5,0x80);
        gc080x_spi_set(dev_handle,0x0B4,(uint8_t)(1<<(lut-TXRX_IQ_LUT)));
    }
    else
    {
        gc080x_spi_set(dev_handle,0x0B5,0x80|(1<<lut));
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }

    //read data
    vals[0] = gc080x_spi_get(dev_handle,0x0BF);
    vals[1] = gc080x_spi_get(dev_handle,0x0BE);
    vals[2] = gc080x_spi_get(dev_handle,0x0BD);
    vals[3] = gc080x_spi_get(dev_handle,0x0BC);

    // you must first write 0xb4 then 0xb5
    gc080x_spi_set(dev_handle,0x0B4,0x00);
    gc080x_spi_set(dev_handle,0x0B5,0x00);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_lut_word_set(gc080x_handle_t dev_handle, lut_index_e lut, uint16_t lut_addr, uint8_t vals[4])
{
    FUNC_ENTER();
    FUNC_PRINT();
    //set addr
    gc080x_spi_set(dev_handle,0x0B6,(uint8_t)((lut_addr>>8)&0x07));
    gc080x_spi_set(dev_handle,0x0B7,(uint8_t)((lut_addr   )&0xFF));

    //write data
    gc080x_spi_set(dev_handle,0x0BB, vals[0]);
    gc080x_spi_set(dev_handle,0x0BA, vals[1]);
    gc080x_spi_set(dev_handle,0x0B9, vals[2]);
    gc080x_spi_set(dev_handle,0x0B8, vals[3]);

    //cs
    if(lut>=TXRX_IQ_LUT)
    {
        gc080x_spi_set(dev_handle,0x0B4,(uint8_t)(1<<(lut-TXRX_IQ_LUT)));
        gc080x_spi_set(dev_handle,0x0B4,0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle,0x0B5,(uint8_t)((1<<lut)&0x7));
        gc080x_spi_set(dev_handle,0x0B5,0x00);
    }

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_lut_byte_set (gc080x_handle_t dev_handle,lut_index_e lut,uint16_t lut_addr,uint8_t offset,uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lut_vals[4];
    gc080x_lut_word_get(dev_handle, lut, lut_addr, lut_vals);    
    lut_vals[offset] = val;
    gc080x_lut_word_set(dev_handle, lut, lut_addr, lut_vals);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_lut_byte_get(gc080x_handle_t dev_handle,lut_index_e lut,uint16_t lut_addr,uint8_t offset,uint8_t * pval)
{
    uint8_t lut_vals[4];

    gc080x_lut_word_get(dev_handle, lut, lut_addr, lut_vals);
    *pval = lut_vals[offset];

    return 0;
}

typedef struct INN_MAIN_LUT_T
{
    chip_mode_e chip_mode    ;
    ena_e       sx_fc_on     ;
    ena_e       sx_sw_fcal   ;
    tx_port_e   tx_port   [2];
    ena_e       sxtx_to_rx[2];
    ena_e       sxtx_to_tx[2];
    ena_e       sxrx_to_rx[2];
    ena_e       tdd_en       ;
    ena_e       rx_en     [2];
    ena_e       tx_en     [2];
    uint8_t     val_0    [27];
    uint8_t     val_1    [27];
    uint8_t     val_2    [27];
    uint8_t     val_3    [27];
}inn_mainlut_t;

// 0x801-0x807-0x808-0x809
static void _gc080x_lut_mainlut_quick_set_0( inn_mainlut_t * inn )
{
    inn->val_0[0] = 0x0;
    // s1 ~ s25 = 0xEF
    memset(inn->val_0+1, 0xEF, 25*sizeof(uint8_t));
    inn->val_0[26] = (inn->tdd_en==ENA_ON)? 0xEF:0x00;
}

//0x80A 0x602 0x61E 0x61F
static void _gc080x_lut_mainlut_quick_set_1( inn_mainlut_t * inn )
{
    uint8_t state_idx;
    //0x80A - all zeros
    //0x602 - all zeros
    //0x61E
    memset(inn->val_2,0x02,27*sizeof(uint8_t));

    if(inn->sx_sw_fcal==ENA_OFF)
    {
        if(inn->sxrx_to_rx[TRX_CHN1]==ENA_ON||inn->sxrx_to_rx[TRX_CHN2]==ENA_ON)
        {
            for(state_idx=2;state_idx<=5;state_idx++)
            {
                inn->val_2[state_idx] |= 0x10;
            }
            inn->val_2[3] |= 0x04;
        }
    }
    else
    {
        if(inn->sxrx_to_rx[TRX_CHN1]==ENA_ON||inn->sxrx_to_rx[TRX_CHN2]==ENA_ON)
        {
            inn->val_2[1] = 0x06;
            inn->val_2[3] = 0x06;
        }
    }

    // 0x61F
    if(inn->sxrx_to_rx[TRX_CHN1]==ENA_OFF && inn->sxrx_to_rx[TRX_CHN2]==ENA_OFF )
    {
        memset(inn->val_3,0x80,27*sizeof(uint8_t));
    }
    else
    {
        inn->val_3[0] = 0x80;
        memset(inn->val_3+1,0x9F,26*sizeof(uint8_t));
        if(inn->sx_sw_fcal==ENA_OFF)
        {
            memset(inn->val_3+1,0x1F,4*sizeof(uint8_t));
        }
    }
    //printf("xxxx sxrx_to_rx %d %d \n",inn->sxrx_to_rx[TRX_CHN1],inn->sxrx_to_rx[TRX_CHN2]);
    //if(inn->sxrx_to_rx[TRX_CHN1]==ENA_ON||inn->sxrx_to_rx[TRX_CHN2]==ENA_ON)
    //{
    //    memset(inn->val_3+1,0x9F,26*sizeof(uint8_t));
    //    inn->val_3[2] = 0x1F;
    //    inn->val_3[3] = 0x1F;
    //    inn->val_3[4] = 0x1F;
    //}
    //else
    //{
    //    memset(inn->val_3+1,0x80,26*sizeof(uint8_t));
    //}

}

//0x620 0x637 0x638 0x639
static void _gc080x_lut_mainlut_quick_set_2( inn_mainlut_t * inn )
{
    uint8_t state_idx;
    uint8_t set_val;
    // 0x620
    if(inn->sxrx_to_rx[TRX_CHN1]==ENA_OFF && inn->sxrx_to_rx[TRX_CHN2]==ENA_OFF)
    {
        memset(inn->val_0,0x03,sizeof(uint8_t)*27);
    }
    else
    {
        inn->val_0[0] = 0x3;
        set_val = (uint8_t)(
                    (inn->sxrx_to_rx[TRX_CHN1]<<4)|(inn->sxrx_to_rx[TRX_CHN1]<<2)|
                    (inn->sxrx_to_rx[TRX_CHN2]<<5)|(inn->sxrx_to_rx[TRX_CHN2]<<3));

        memset(inn->val_0+1,set_val,sizeof(uint8_t)*26);
        for(state_idx=1;state_idx<=13;state_idx++)
        {
            inn->val_0[state_idx] = inn->val_0[state_idx]|0x03;
        }
        for(state_idx=14;state_idx<=26;state_idx++)
        {
            inn->val_0[state_idx] = inn->val_0[state_idx]|(inn->sx_fc_on<<1);
        }

    }
    // 0x637
    memset(inn->val_1,0x2,sizeof(uint8_t)*27);
    if(inn->sx_sw_fcal==ENA_OFF)
    {
        for(state_idx=2;state_idx<=5;state_idx++)
        {
            inn->val_1[state_idx] = inn->val_1[state_idx] | 0x10;
        }
        inn->val_1[3] = 0x16;
    }
    else
    {
        inn->val_1[1] = 0x06;
        inn->val_1[3] = 0x06;
    }

    // 0x638
    inn->val_2[0] = 0x80;
    for(state_idx=1;state_idx<=26;state_idx++)
    {
        inn->val_2[state_idx] = 0x9F;
    }

    if(inn->sx_sw_fcal==ENA_OFF)
    {
        for(state_idx=1;state_idx<=4;state_idx++)
        {
            inn->val_2[state_idx] = 0x1F;
        }
    }

    // 0x639
    inn->val_3[0] = 0x3;
    set_val = (uint8_t)(
                (inn->sxtx_to_tx[1]<<7)|(inn->sxtx_to_tx[0]<<6)|
                (inn->sxtx_to_rx[1]<<5)|(inn->sxtx_to_rx[0]<<4)|
                (inn->sxtx_to_tx[1]<<3)|(inn->sxtx_to_tx[0]<<2)
            );
    for(state_idx=1;state_idx<=26;state_idx++)
    {
        inn->val_3[state_idx] = set_val;
    }
    for(state_idx=1;state_idx<=13;state_idx++)
    {
        inn->val_3[state_idx] = inn->val_3[state_idx]|0x3;
    }
    for(state_idx=14;state_idx<=26;state_idx++)
    {
        inn->val_3[state_idx] = inn->val_3[state_idx]|(inn->sx_fc_on<<1);
    }

}

// 0x651 0x652 0x665 0x6D0
static void _gc080x_lut_mainlut_quick_set_3( inn_mainlut_t * inn )
{
    uint8_t state_idx;
    // 0x651 all zeros

    // 0x652 all 0x82 except 23,24,25
    for(state_idx=0;state_idx<=26;state_idx++)
    {
        inn->val_1[state_idx] = 0x82;
    }
    for(state_idx=23;state_idx<=25;state_idx++)
    {
        inn->val_1[state_idx] = 0x00;
    }

    // 0x665 all zeros

    // 0x6D0
    if(inn->rx_en[0]==ENA_ON)
    {
        for(state_idx=13;state_idx<=20;state_idx++)
        {
            inn->val_3[state_idx] = 0xEF;
        }
        inn->val_3[23] = 0xEF;
        inn->val_3[25] = 0xEF;
    }
}

//0x6d1 0x696 0x697 0x66f
static void _gc080x_lut_mainlut_quick_set_4( inn_mainlut_t * inn )
{
    uint8_t set_val;
    // 0x6d1
    if(inn->sxrx_to_rx[TRX_CHN1]==ENA_ON || inn->sxtx_to_rx[0]==ENA_ON)
    {
        set_val = (inn->sxtx_to_rx[0]==ENA_OFF)?0x7F:0x5F;
    }
    else
    {
        set_val = 0;
    }
    memset(inn->val_0+13,set_val,8*sizeof(uint8_t));
    inn->val_0[23] = set_val;
    inn->val_0[25] = set_val;

    // 0x696
    memset(inn->val_1,0x30,27*sizeof(uint8_t));
    if(inn->rx_en[TRX_CHN1]==ENA_ON)
    {
        if(inn->tdd_en==ENA_ON)
        {
            inn->val_1[14] = 0x20;
        }
        else
        {
            inn->val_1[2] = 0x20;
        }
    }

    set_val = (inn->rx_en[0]==ENA_ON)?0xEE:0x80;
    if(inn->tdd_en==ENA_ON)
    {
        memset(inn->val_2+4,set_val,23*sizeof(uint8_t));
        inn->val_2[23] = set_val;
        inn->val_2[25] = set_val;
        inn->val_2[26] = set_val;
    }
    else
    {
        memset(inn->val_2+16,set_val,5*sizeof(uint8_t));
        inn->val_2[23] = set_val;
        inn->val_2[25] = set_val;
        inn->val_2[26] = set_val;
    }
}

// 0x670  0x683  0x6E0 0x6E1
static void _gc080x_lut_mainlut_quick_set_5( inn_mainlut_t * inn )
{
    uint8_t state_idx;
    uint8_t set_val;
    // 0x670 s19~s21=0 , others 0x82
    memset(inn->val_0,0x82,27*sizeof(uint8_t));
    for(state_idx=23;state_idx<=25;state_idx++)
    {
        inn->val_0[state_idx] = 0x0;
    }
    // 0x683 - all zeros
    // 0x6E0 -
    set_val = (inn->rx_en[TRX_CHN2]==ENA_ON)?0xEF:0x00;
    memset(inn->val_2+13,set_val,8*sizeof(uint8_t));
    inn->val_2[23] = set_val;
    inn->val_2[25] = set_val;

    // 0x6E1
    if(inn->sxrx_to_rx[TRX_CHN2]==ENA_ON||inn->sxtx_to_rx[TRX_CHN2]==ENA_ON)
    {
        set_val = (inn->sxtx_to_rx[TRX_CHN2]==ENA_ON)?0x5F:0x7F;
        memset(inn->val_3+13,set_val,8*sizeof(uint8_t));
        inn->val_3[23] = set_val;
        inn->val_3[25] = set_val;
    }
}

// 0x6B4  0x6B5 0x700 0x701
static void _gc080x_lut_mainlut_quick_set_6( inn_mainlut_t * inn )
{
    uint8_t set_val;

    memset(inn->val_0    ,0x30 , 27*sizeof(uint8_t));
    inn->val_0[14] = 0x20;

    // 0901 modify
    //inn->val_0[2] = 0x20;
    //inn->val_0[14] = 0x30;

    // 0x6B5
    //memset(inn->val_1+16 ,0xEE ,  5*sizeof(uint8_t));
    //inn->val_1[23]=0xEE;
    //inn->val_1[25]=0xEE;
    //inn->val_1[26]=0xEE;
    memset(inn->val_1+4,0xEE,23*sizeof(uint8_t));

    //memset(inn->val_1 ,0xEE ,  27*sizeof(uint8_t));
    //inn->val_1[0] = 0x00;
    //inn->val_1[1] = 0x00;
    //inn->val_1[2] = 0x00;
    //inn->val_1[3] = 0x00;

    // 0x700
    set_val = (inn->tx_port[TRX_CHN1]==TX_PORT_A)? 0x02:0x04;
    if(inn->tx_en[TRX_CHN1]==ENA_ON)
    {
        memset(inn->val_2+17,set_val,sizeof(uint8_t)*3);
        inn->val_2[21] = set_val;
        inn->val_2[24] = set_val;
        inn->val_2[25] = set_val;
    }
    // 0x701
    memset(inn->val_3,0x37,27*sizeof(uint8_t));
}

//0x702 , 0x703 , 0x704 , 0x72A
static void _gc080x_lut_mainlut_quick_set_7( inn_mainlut_t * inn )
{
    uint8_t set_val;

    if(inn->tx_en[TRX_CHN1]==1)
    {
        inn->val_0[6]  = 0x04;
        inn->val_0[7]  = 0x04;
        inn->val_0[14] = 0x09;
        set_val   = inn->sxtx_to_rx[TRX_CHN1]==ENA_ON?0x2F:0x0F;
        memset(inn->val_0+13,set_val,14*sizeof(uint8_t));
    }

    // 0x703 keep all zeros.
    // 0x704
    inn->val_2[2] = 0x04;
    if(inn->tx_en[TRX_CHN1]==ENA_ON)
    {
        inn->val_2[7] = 0x02;
    }
    // 0x72A keep all zeros
}

//0x791 , 0x748 , 0x749 , 0x74A
static void _gc080x_lut_mainlut_quick_set_8( inn_mainlut_t * inn )
{
    uint8_t set_val;
    //0x791
    memset(inn->val_0,0x20,27*sizeof(uint8_t));
    inn->val_0[0] = 0x27;
    inn->val_0[8] = 0x27;
    memset(inn->val_0+13,0x7F,14*sizeof(uint8_t));

    // 0901 modified
    //memset(inn->val_0+0,0x20,13*sizeof(uint8_t));
    //inn->val_0[8] = 0x27;
    //memset(inn->val_0+13,0x7F,14*sizeof(uint8_t));

    //0x748
    set_val = (inn->tx_port[TRX_CHN2]==TX_PORT_A)? 0x02:0x04;
    if(inn->tx_en[TRX_CHN2]==ENA_ON)
    {
        memset(inn->val_1+17,set_val,3*sizeof(uint8_t));
        inn->val_1[21] = set_val;
        inn->val_1[24] = set_val;
        inn->val_1[25] = set_val;
    }
    //0x749
    memset(inn->val_2,0x37,sizeof(uint8_t)*27);

    //0x74A
    if(inn->tx_en[TRX_CHN2]==ENA_ON)
    {
        inn->val_3[ 6]  = 0x04;
        inn->val_3[ 7]  = 0x04;
        if(inn->tdd_en==ENA_ON)
        {
            memset(inn->val_3+13,0x2F,14*sizeof(uint8_t));
        }
        else
        {
            inn->val_3[14]  = 0x09;
            memset(inn->val_3+15,0x0F,5*sizeof(uint8_t));
            inn->val_3[21]  = 0x0F;
            inn->val_3[24]  = 0x0F;
            inn->val_3[25]  = 0x0F;
        }

    }
}

// 0x74B , 0x74C , 0x772 , 0x7A4
static void _gc080x_lut_mainlut_quick_set_9( inn_mainlut_t * inn )
{
    // 0x74B , all set zeros
    // 0x74C ,
    inn->val_1[2] = 0x4;
    if(inn->tx_en[TRX_CHN2]==ENA_ON)
    {
        inn->val_1[7] = 0x2;
    }
    // 0x772 , all set zeros
    // 0x7A4
    memset(inn->val_3,0x20,27*sizeof(uint8_t));
    inn->val_3[0] = 0x27;
    inn->val_3[8] = 0x27;
    memset(inn->val_3+13,0x7F,14*sizeof(uint8_t));

    // 0901
    //memset(inn->val_3   ,0x20,13*sizeof(uint8_t));
    //memset(inn->val_3+14,0x7f,13*sizeof(uint8_t));
    //inn->val_3 [8] = 0x27;
}

typedef struct CFG_LUT_QUICK_INN_T
{
    uint8_t     first_set    ;
    uint8_t   * val_0        ;
    uint8_t   * val_1        ;
    uint8_t   * val_2        ;
    uint8_t   * val_3        ;
    uint16_t    lut_addr_num ;
    uint16_t    lut_addr_step;
    uint16_t    lut_addr_init;
    lut_index_e lut_type     ;
    uint8_t     buffer[6]    ; // 0~5:  val_0 / val_1 / val_2 / val_3 / addr_h / addr_l /
}cfg_lut_quick_inn_t;

void gc080x_lut_quick_set (gc080x_handle_t dev_handle ,  cfg_lut_quick_inn_t * inn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr_cnt;
    uint16_t lut_addr    ;
    uint8_t  set_val[6];
    uint8_t  set_cnt;
    uint16_t  cs_addr;
    uint16_t  cs_val ;
    uint16_t  lut_addr_num  = inn->lut_addr_num;
    uint16_t  lut_addr_step = inn->lut_addr_step;
    uint16_t  lut_addr_init = inn->lut_addr_init;
    uint16_t  lut_addr_start = (inn->first_set==1)? 1:0;
    const uint16_t  set_addr[6] = {0x0BB,0x0BA,0x0B9,0x0B8,0x0B6,0x0B7};
    cs_addr = (inn->lut_type >= TXRX_IQ_LUT) ? 0x0B4 : 0x0B5;
    cs_val  = (inn->lut_type >= TXRX_IQ_LUT) ? (1<<(inn->lut_type-TXRX_IQ_LUT)) : (1<<inn->lut_type);

    if(inn->first_set==1)
    {
        set_val[0] = inn->val_0[0];
        set_val[1] = inn->val_1[0];
        set_val[2] = inn->val_2[0];
        set_val[3] = inn->val_3[0];
        set_val[4] = (uint8_t)((lut_addr_init>>8)&0xFF);
        set_val[5] = (uint8_t)((lut_addr_init   )&0xFF);
        memcpy(inn->buffer,set_val,6*sizeof(uint8_t));
        for(set_cnt=0;set_cnt<6;set_cnt++)
        {
            gc080x_spi_set(dev_handle,set_addr[set_cnt],set_val[set_cnt]);
        }
        gc080x_spi_set(dev_handle,cs_addr,cs_val);
        //gc080x_us_delay(1);
        gc080x_spi_set(dev_handle,cs_addr,0x00);
        //printf("lut addr %8d | %02x %02x %02x %02x\n",(set_val[4]<<8)|set_val[5],set_val[0],set_val[1],set_val[2],set_val[3]);
        //for(set_cnt=0;set_cnt<6;set_cnt++)
        //{
        //    printf("    w 0x%03x %02x\n",set_addr[set_cnt],set_val[set_cnt]);
        //}
        //printf("    w 0x%03x %02x\n",cs_addr,cs_val);
    }

    for(lut_addr_cnt=lut_addr_start;lut_addr_cnt<lut_addr_num;lut_addr_cnt++)
    {
        lut_addr    = lut_addr_init + lut_addr_step * lut_addr_cnt;
        set_val[0] = inn->val_0[lut_addr_cnt];
        set_val[1] = inn->val_1[lut_addr_cnt];
        set_val[2] = inn->val_2[lut_addr_cnt];
        set_val[3] = inn->val_3[lut_addr_cnt];
        set_val[4] = (uint8_t)((lut_addr>>8)&0xFF);
        set_val[5] = (uint8_t)((lut_addr   )&0xFF);
        //printf("lut addr %8d | %02x %02x %02x %02x\n",(set_val[4]<<8)|set_val[5],set_val[0],set_val[1],set_val[2],set_val[3]);

        //for(set_cnt=0;set_cnt<6;set_cnt++)
        //{
        //    if(inn->buffer[set_cnt]!=set_val[set_cnt])
        //    {
        //        gc080x_spi_set(dev_handle,set_addr[set_cnt],set_val[set_cnt]);
        //        inn->buffer[set_cnt] = set_val[set_cnt];
        //        printf("    w 0x%03x %02x\n",set_addr[set_cnt],set_val[set_cnt]);
        //    }
        //}
        for(set_cnt=0;set_cnt<6;set_cnt++)
        {
            gc080x_spi_set(dev_handle,set_addr[set_cnt],set_val[set_cnt]);
            //printf("    w 0x%03x %02x\n",set_addr[set_cnt],set_val[set_cnt]);
        }

        //gc080x_us_delay(1);
        gc080x_spi_set(dev_handle,cs_addr,cs_val);
        //gc080x_us_delay(1);
        gc080x_spi_set(dev_handle,cs_addr,0x00);

    }
    FUNC_QUIT();
}

void gc080x_lut_mainlut_quick_set(gc080x_handle_t dev_handle , cfg_mainlut_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t               lut_type_idx ;
    trx_chn_e             chn          ;
    inn_mainlut_t         inn          ;
    cfg_lut_quick_inn_t   quick_set_inn;
    ena_e                 sxrx_en[2]   ;

    void          (*func[10])(inn_mainlut_t * inn) = {
        _gc080x_lut_mainlut_quick_set_0,
        _gc080x_lut_mainlut_quick_set_1,
        _gc080x_lut_mainlut_quick_set_2,
        _gc080x_lut_mainlut_quick_set_3,
        _gc080x_lut_mainlut_quick_set_4,
        _gc080x_lut_mainlut_quick_set_5,
        _gc080x_lut_mainlut_quick_set_6,
        _gc080x_lut_mainlut_quick_set_7,
        _gc080x_lut_mainlut_quick_set_8,
        _gc080x_lut_mainlut_quick_set_9
    };

    mode_to_rx_enable    (cfg->chip_mode, inn.rx_en  );
    mode_to_tx_enable    (cfg->chip_mode, inn.tx_en  );
    mode_to_sxrx_enable  (cfg->chip_mode, cfg->lo_hybrid_mode,  sxrx_en );

    for(chn=TRX_CHN1;chn<=TRX_CHN2;chn++)
    {
        inn.sxtx_to_tx[chn] = inn.tx_en[chn];
        inn.sxtx_to_rx[chn] = (ena_e)((inn.rx_en[chn]==ENA_ON) && (sxrx_en[chn]==ENA_OFF  ));
        inn.sxrx_to_rx[chn] = (ena_e)((inn.rx_en[chn]==ENA_ON) && (sxrx_en[chn]==ENA_ON ));
    }

    inn.tdd_en     = mode_to_tdd_sel  (cfg->chip_mode   );
    inn.sx_fc_on   = cfg->sx_fc_on;
    inn.sx_sw_fcal = cfg->sx_sw_fcal;
    inn.tx_port[TRX_CHN1] = cfg->tx_port[TRX_CHN1];
    inn.tx_port[TRX_CHN2] = cfg->tx_port[TRX_CHN2];
    inn.chip_mode         = cfg->chip_mode;

    quick_set_inn.lut_type = MAIN_ENSM_LUT;
    quick_set_inn.lut_addr_num  = 27;
    quick_set_inn.lut_addr_step = 10;

    for(lut_type_idx=0;lut_type_idx<10;lut_type_idx++)
    {
        memset(inn.val_0,0,27*sizeof(uint8_t));
        memset(inn.val_1,0,27*sizeof(uint8_t));
        memset(inn.val_2,0,27*sizeof(uint8_t));
        memset(inn.val_3,0,27*sizeof(uint8_t));

        func[lut_type_idx](&inn);

        quick_set_inn.first_set = (lut_type_idx==0)?1:0;
        quick_set_inn.lut_addr_init = (uint16_t)lut_type_idx;
        quick_set_inn.val_0 = inn.val_0;
        quick_set_inn.val_1 = inn.val_1;
        quick_set_inn.val_2 = inn.val_2;
        quick_set_inn.val_3 = inn.val_3;

        gc080x_lut_quick_set(dev_handle,&quick_set_inn);

    }

    FUNC_QUIT();
}

#if 0

// define three behaviour :
//              write lut : write bytes into chip lut.
//      read  lut :  read bytes from chip lut.
//      load  lut :  read bytes from chip lut and write back to related DA register

#define LUT_CONTENT_PRINT (0)

//int fn_geo_write_init_lut(dev_handle)

// 1  : // main lut
// 2  : // sx_config
// 3  : // tx_gain_lut
// 4  : // sx_cal lut
// 5  : // tx_lo lut
// 6  : // rx_ip2 lut
// 7  : // trx_bw rx1 filter
// 8  : // trx_bw rx2 filter
// 9  : // trx_bw tx1 filter
// 10 : // trx_bw tx2 filter

int fn_geo_cal_lut_addr(uint8_t lut_idx, int reg_cnt)
{
    int lut_addr;
    if (lut_idx == 1)           // main lut
    {
        lut_addr = (reg_cnt % 28) * 10 + (reg_cnt / 28);
    }
    else if (lut_idx == 2)    // sx config
    {
        lut_addr = (reg_cnt / 213) * 213 + ((reg_cnt / 71) % 3) + (reg_cnt * 3) % 213;
    }
    else if (lut_idx == 3)    // tx gain lut
    {
        lut_addr = (((reg_cnt) / 2) % 2) * 100 + (((reg_cnt % 100) / 4) * 2 + ((reg_cnt) % 2)) * 2 + ((reg_cnt) / 100);
    }
    else if (lut_idx == 4)    // sx cal lut
    {
        lut_addr = reg_cnt;
    }
    else if (lut_idx == 5)    //tx_lo lut
    {
        lut_addr = reg_cnt;
    }
    else if (lut_idx == 6)    //rx_ip2 lut
    {
        lut_addr = reg_cnt;
    }
    else if (lut_idx == 7)    // trx_bw rx1 filter
    {
        lut_addr = 664 + (reg_cnt / 32) * 87 + (reg_cnt % 32);
    }
    else if (lut_idx == 8)    // trx_bw rx2 filter
    {
        lut_addr = 696 + (reg_cnt / 32) * 87 + (reg_cnt % 32);
    }
    else if (lut_idx == 9)    // trx_bw tx1 filter
    {
        lut_addr = 9 + (reg_cnt / 32) * 73 + (reg_cnt % 32);
    }
    else if (lut_idx == 10)   // trx_bw tx2 filter
    {
        lut_addr = 41 + (reg_cnt / 32) * 73 + (reg_cnt % 32);
    }
    else
    {
        return GC080X_ERR_UNDEFINED;
    }
    return lut_addr;
}

int8_t gc080x_lut_quick_load(gc080x_handle_t dev_handle, int lut_idx)
{
    FUNC_ENTER();
    FUNC_PRINT();
    unsigned char lut_b07to00 = 0;
    unsigned char lut_b15to08 = 0;
    unsigned char lut_b23to16 = 0;
    unsigned char lut_b31to24 = 0;
    unsigned int  lut_addr = 0;

    unsigned char lut_b07to00_old = 0;
    unsigned char lut_b15to08_old = 0;
    unsigned char lut_b23to16_old = 0;
    unsigned char lut_b31to24_old = 0;
    unsigned int lut_addr_old = 0;

    unsigned int reg_cnt;
    unsigned int reg_num = 0;
    char print_title[50];
    unsigned int cs_addr = 0;
    unsigned int cs_val = 0;
    const uint8_t *target_lut =NULL;
    int8_t ret = 0;

    switch (lut_idx) {

    case 6:                    // rx_ip2 lut
        {
            reg_num = 8;
            strcpy(print_title, "--- rx ip2 lut ----");
            cs_addr = 0xb4;
            cs_val = 0x40;
            target_lut = lut_ip2;
            break;
        }
#if 0
    case 1:                    // main lut
        {
            reg_num = 280;
            strcpy(print_title, "--- main lut ----");
            cs_addr = 0xb5;
            cs_val = 0x01;
            //target_lut = lut_main;
            break;
        }
    case 2:                    // sx_config
        {
            reg_num = 426;
            strcpy(print_title, "--- sx config ----");
            cs_addr = 0xb4;
            cs_val = 0x02;
            target_lut = lut_sx_config_gc080x;
            break;
        }
    case 3:                    // tx_gain_lut
        {
            reg_num = 200;
            strcpy(print_title, "--- tx gain lut ----");
            cs_addr = 0xb4;
            cs_val = 0x04;
            target_lut = tx_bb_gain_lut;
            break;
        }
    case 4:                    // sx_cal lut
        {
            reg_num = 256;
            strcpy(print_title, "--- sx cal lut ----");
            cs_addr = 0xb4;
            cs_val = 0x08;
            target_lut = lut_sx_cal;
            break;
        }
    case 5:                    // tx_lo lut
        {
            reg_num = 32;
            strcpy(print_title, "--- tx lo lut ----");
            cs_addr = 0xb4;
            cs_val = 0x10;
            target_lut = lut_txlo_cal;
            break;
        }

    case 7:                    // trx_bw rx1 filter
        {
            reg_num = NUM_BW * 32;
            strcpy(print_title, "--- rx1 fir filter lut ----");
            cs_addr = 0xb4;
            cs_val = 0x20;
            target_lut = fir_coeff_lut_rx1;
            break;
        }
    case 8:                    // trx_bw rx2 filter
        {
            reg_num = NUM_BW * 32;
            strcpy(print_title, "--- rx2 fir filter lut ----");
            cs_addr = 0xb4;
            cs_val = 0x20;
            target_lut = fir_coeff_lut_rx2;
            break;
        }
    case 9:                    // trx_bw tx1 filter
        {
            reg_num = NUM_BW * 32;
            strcpy(print_title, "--- tx1 fir filter lut ----");
            cs_addr = 0xb4;
            cs_val = 0x20;
            target_lut = fir_coeff_lut_tx1;
            break;
        }
    case 10:                   // trx_bw tx2 filter
        {
            reg_num = NUM_BW * 32;
            strcpy(print_title, "--- tx2 fir filter lut ----");
            cs_addr = 0xb4;
            cs_val = 0x20;
            target_lut = fir_coeff_lut_tx2;
            break;
        }
    default :
        FUNC_QUIT();
        return GC080X_ERR_UNDEFINED;
#endif
    }
#if LUT_CONTENT_PRINT
    gc080x_print("%s\n", print_title);
#endif

    gc080x_spi_set(dev_handle, 0xb4, 0x00);
    gc080x_spi_set(dev_handle, 0xb5, 0x00);

#if LUT_CONTENT_PRINT
    gc080x_print("./ad9361 w 0xb4 0x00\n");
    spi_num++;
    gc080x_print("./ad9361 w 0xb5 0x00\n");
    spi_num++;
#endif

    for (reg_cnt = 0; reg_cnt < reg_num; reg_cnt++)
    {
        lut_b07to00 = target_lut[reg_cnt * 4 + 0];
        lut_b15to08 = target_lut[reg_cnt * 4 + 1];
        lut_b23to16 = target_lut[reg_cnt * 4 + 2];
        lut_b31to24 = target_lut[reg_cnt * 4 + 3];

        lut_addr = fn_geo_cal_lut_addr( lut_idx, reg_cnt);

        //gc080x_print("reg_cnt %d lut_addr %d\n",reg_cnt,lut_addr);
        if (reg_cnt == 0 || ((lut_addr >> 8) != (lut_addr_old >> 8))) {
            gc080x_spi_set(dev_handle, 0xb6, (lut_addr >> 8));
#if LUT_CONTENT_PRINT
            if ((lut_addr >> 8) > 15) {
                gc080x_print("./ad9361 w 0xb6 0x%x\n", (lut_addr >> 8));
                spi_num++;
            } else {
                gc080x_print("./ad9361 w 0xb6 0x0%x\n", (lut_addr >> 8));
                spi_num++;
            }
#endif
        }

        gc080x_spi_set(dev_handle, 0xb7, (lut_addr & 0xff));
#if LUT_CONTENT_PRINT
        if (((lut_addr & 0xff)) > 15) {
            gc080x_print("./ad9361 w 0xb7 0x%x\n", (lut_addr & 0xff));
            spi_num++;
        } else {
            gc080x_print("./ad9361 w 0xb7 0x0%x\n", (lut_addr & 0xff));
            spi_num++;
        }
#endif
        if (reg_cnt == 0 || (lut_b07to00 != lut_b07to00_old)) {
            gc080x_spi_set(dev_handle, 0xbb, lut_b07to00);
#if LUT_CONTENT_PRINT
            if ((lut_b07to00 & 0xff) > 15) {
                gc080x_print("./ad9361 w 0xbb 0x%x\n", (lut_b07to00 & 0xff));
                spi_num++;
            } else {
                gc080x_print("./ad9361 w 0xbb 0x0%x\n", (lut_b07to00 & 0xff));
                spi_num++;
            }
#endif
        }
        if (reg_cnt == 0 || (lut_b15to08 != lut_b15to08_old)) {
            gc080x_spi_set(dev_handle, 0xba, lut_b15to08);
#if LUT_CONTENT_PRINT
            if ((lut_b15to08 & 0xff) > 15) {
                gc080x_print("./ad9361 w 0xba 0x%x\n", (lut_b15to08 & 0xff));
                spi_num++;
            } else {
                gc080x_print("./ad9361 w 0xba 0x0%x\n", (lut_b15to08 & 0xff));
                spi_num++;
            }
#endif
        }

        if (reg_cnt == 0 || (lut_b23to16 != lut_b23to16_old)) {
            gc080x_spi_set(dev_handle, 0xb9, lut_b23to16);
#if LUT_CONTENT_PRINT
            if ((lut_b23to16 & 0xff) > 15) {
                gc080x_print("./ad9361 w 0xb9 0x%x\n", (lut_b23to16 & 0xff));
                spi_num++;
            } else {
                gc080x_print("./ad9361 w 0xb9 0x0%x\n", (lut_b23to16 & 0xff));
                spi_num++;
            }
#endif
        }

        if (reg_cnt == 0 || (lut_b31to24 != lut_b31to24_old)) {
            gc080x_spi_set(dev_handle, 0xb8, lut_b31to24);
#if LUT_CONTENT_PRINT
            if ((lut_b31to24 & 0xff) > 15) {
                gc080x_print("./ad9361 w 0xb8 0x%x\n", (lut_b31to24 & 0xff));
                spi_num++;
            } else {
                gc080x_print("./ad9361 w 0xb8 0x0%x\n", (lut_b31to24 & 0xff));
                spi_num++;
            }
#endif
        }

        gc080x_spi_set(dev_handle, cs_addr, cs_val);
        gc080x_spi_set(dev_handle, cs_addr, 0x00);
#if LUT_CONTENT_PRINT
        if ((cs_addr & 0xff) > 15) {
            gc080x_print("./ad9361 w 0x%x", cs_addr);
        } else {
            gc080x_print("./ad9361 w 0x0%x", cs_addr);
        }
        if ((cs_val & 0xff) > 15) {
            gc080x_print(" 0x%x\n", cs_val);
        } else {
            gc080x_print(" 0x0%x\n", cs_val);
        }
        spi_num++;

        if ((cs_addr & 0xff) > 15) {
            gc080x_print("./ad9361 w 0x%x", cs_addr);
        } else {
            gc080x_print("./ad9361 w 0x0%x", cs_addr);
        }
        gc080x_print(" 0x00\n");
        spi_num++;

#endif
        lut_b07to00_old = lut_b07to00;
        lut_b15to08_old = lut_b15to08;
        lut_b23to16_old = lut_b23to16;
        lut_b31to24_old = lut_b31to24;
        lut_addr_old = lut_addr;
    }
#if LUT_CONTENT_PRINT
    gc080x_print("END %d SPI command\n", spi_num);
#endif
    FUNC_QUIT();
    return ret;
}
#endif

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
const uint16_t g_ensm_addr_list[40] =
{
    0x801, 0x807, 0x808, 0x809,
    0x80A, 0x602, 0x61E, 0x61F,
    0x620, 0x637, 0x638, 0x639,
    0x651, 0x652, 0x665, 0x6D0,
    0x6D1, 0x696, 0x697, 0x66F,
    0x670, 0x683, 0x6E0, 0x6E1,
    0x6B4, 0x6B5, 0x700, 0x701,
    0x702, 0x703, 0x704, 0x72A,
    0x791, 0x748, 0x749, 0x74A,
    0x74B, 0x74C, 0x772, 0x7A4
};

const uint16_t g_lut_trx_band_addr_list[54] = {
    0x703, 0x72A, 0x72C, 0x72D,
    0x72F, 0x714, 0x734, 0x735,
    0x736, 0x708, 0x709, 0x70A,
    0x71D, 0x73D, 0x73E, 0x73F,
    0x71B, 0x71C, 0x720, 0x721,
    0x73B, 0x73C, 0x740, 0x7E0,
    0x74B, 0x772, 0x774, 0x775,
    0x777, 0x75C, 0x77C, 0x77D,
    0x77E, 0x750, 0x751, 0x752,
    0x765, 0x785, 0x786, 0x787,
    0x763, 0x764, 0x768, 0x769,
    0x783, 0x784, 0x788, 0x7E1,
    0x665, 0x66A, 0x6D7, 0x683,
    0x688, 0x6E7
};

const uint16_t g_lut_tx1_band_addr_list[24] =
{
    0x703,
    0x72A,
    0x72C,
    0x72D,
    0x72F,
    0x714,
    0x734,
    0x735,
    0x736,
    0x708,
    0x709,
    0x70A,
    0x71D,
    0x73D,
    0x73E,
    0x73F,
    0x71B,
    0x71C,
    0x720,
    0x721,
    0x73B,
    0x73C,
    0x740,
    0x7E0
};

const uint16_t g_lut_tx2_band_addr_list[24] = {
    0x74B,
    0x772,
    0x774,
    0x775,
    0x777,
    0x75C,
    0x77C,
    0x77D,
    0x77E,
    0x750,
    0x751,
    0x752,
    0x765,
    0x785,
    0x786,
    0x787,
    0x763,
    0x764,
    0x768,
    0x769,
    0x783,
    0x784,
    0x788,
    0x7E1
};

const uint16_t g_lut_trxbw_tx_addr_list[35] = {
    0x705, 0x706, 0x707, 0x70B,
    0x70C, 0x70D, 0x70E, 0x70F,
    0x710, 0x711, 0x712, 0x713,
    0x719, 0x71A, 0x738, 0x79F,
    0x7A0, 0x74D, 0x74E, 0x74F,
    0x753, 0x754, 0x755, 0x756,
    0x757, 0x758, 0x759, 0x75A,
    0x75B, 0x761, 0x762, 0x780,
    0x7B2, 0x7B3, 0x604
};

const uint16_t g_lut_trxbw_rx_addr_list[27] = {
    0x651, 0x653, 0x654, 0x655,
    0x656, 0x657, 0x658, 0x659,
    0x65D, 0x65E, 0x662, 0x65A,
    0x65B, 0x66F, 0x671, 0x672,
    0x673, 0x674, 0x675, 0x676,
    0x677, 0x67B, 0x67C, 0x680,
    0x678, 0x679, 0x6F0
};

const uint16_t g_lut_tx_pa_addr_list[20] = {
    0x71E, 0x71F, 0x722, 0x723,
    0x724, 0x725, 0x726, 0x727,
    0x728, 0x729, 0x766, 0x767,
    0x76A, 0x76B, 0x76C, 0x76D,
    0x76E, 0x76F, 0x770, 0x771
};

const uint16_t g_lut_tx_bb_addr_list[16] = {
    0x715, 0x716, 0x717, 0x718,
    0x730, 0x731, 0x732, 0x733,
    0x75D, 0x75E, 0x75F, 0x760,
    0x778, 0x779, 0x77A, 0x77B
};

int8_t gc080x_lut_mainlut_reg_get(gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t state_index, uint8_t *da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;
    for (i = 0; i < sizeof(g_ensm_addr_list) / sizeof(g_ensm_addr_list[0]); i++)
    {
        if (da_addr == g_ensm_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)state_index * (uint16_t)10 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,MAIN_ENSM_LUT,lut_addr,lut_data);
            *da_val   = lut_data[bitselect];
            FUNC_QUIT();
            return 0;
        }
    }
    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_mainlut_reg_set(gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t state_index, uint8_t da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;
    for (i = 0; i < sizeof(g_ensm_addr_list) / sizeof(g_ensm_addr_list[0]); i++)
    {
        if (da_addr == g_ensm_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)state_index * (uint16_t)10 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,MAIN_ENSM_LUT,lut_addr,lut_data);
            lut_data[bitselect] = da_val;
            gc080x_lut_word_set(dev_handle,MAIN_ENSM_LUT,lut_addr,lut_data);
            FUNC_QUIT();
            return 0;
        }
    }
    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_trx_band_reg_get(gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel , uint8_t *da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for (i = 0; i < sizeof(g_lut_trx_band_addr_list) / sizeof(g_lut_trx_band_addr_list[0]); i++)
    {
        if (da_addr == g_lut_trx_band_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)bd_sel * (uint16_t)14 + (uint16_t)index;
            bitselect = i % 4;
            gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_data);
            *da_val   = lut_data[bitselect];
            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_trx_band_reg_set   (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel , uint8_t  da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index ;
    uint8_t  bitselect;
    uint8_t  i;

    for (i = 0; i < sizeof(g_lut_trx_band_addr_list) / sizeof(g_lut_trx_band_addr_list[0]); i++)
    {
        if (da_addr == g_lut_trx_band_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)bd_sel * (uint16_t)14 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_data);
            lut_data[bitselect] = da_val;
            gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_data);

            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_trx_bw_reg_get     (gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t bw_index   , uint8_t *da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for ( i = 0; i < sizeof(g_lut_trxbw_tx_addr_list) / sizeof(g_lut_trxbw_tx_addr_list[0]); i++)
    {
        if (da_addr == g_lut_trxbw_tx_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)bw_index * (uint16_t)73 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,lut_data);
            *da_val   = lut_data[bitselect];
            FUNC_QUIT();
            return 0;
        }
    }

    for ( i = 0; i < sizeof(g_lut_trxbw_rx_addr_list) / sizeof(g_lut_trxbw_rx_addr_list[0]); i++)
    {
        if (da_addr == g_lut_trxbw_rx_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)657 + (uint16_t)bw_index * (uint16_t)87 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,lut_data);
            *da_val   = lut_data[bitselect];
            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_trx_bw_reg_set     (gc080x_handle_t dev_handle, uint16_t da_addr, uint8_t bw_index   , uint8_t  da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for ( i = 0; i < sizeof(g_lut_trxbw_tx_addr_list) / sizeof(g_lut_trxbw_tx_addr_list[0]); i++)
    {
        if (da_addr == g_lut_trxbw_tx_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)bw_index * (uint16_t)73 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,lut_data);
            lut_data[bitselect] = da_val;
            gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr,lut_data);
            FUNC_QUIT();
            return 0;
        }
    }

    for ( i = 0; i < sizeof(g_lut_trxbw_rx_addr_list) / sizeof(g_lut_trxbw_rx_addr_list[0]); i++)
    {
        if (da_addr == g_lut_trxbw_rx_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)657 + (uint16_t)bw_index * (uint16_t)87 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,lut_data);
            lut_data[bitselect] = da_val;
            gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr,lut_data);
            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_tx_pa_reg_get      (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel     , uint8_t  pa_index  , uint8_t *da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for ( i = 0; i < sizeof(g_lut_tx_pa_addr_list) / sizeof(g_lut_tx_pa_addr_list[0]); i++)
    {
        if (da_addr == g_lut_tx_pa_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)200 + (uint16_t)bd_sel * (uint16_t)45 + (uint16_t)pa_index * (uint16_t)5 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TX_GAIN_LUT,lut_addr,lut_data);
            *da_val   = lut_data[bitselect];
            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_tx_pa_reg_set      (gc080x_handle_t dev_handle, uint16_t da_addr, band_type_e  bd_sel     , uint8_t  pa_index  , uint8_t  da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for ( i = 0; i < sizeof(g_lut_tx_pa_addr_list) / sizeof(g_lut_tx_pa_addr_list[0]); i++)
    {
        if (da_addr == g_lut_tx_pa_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)200 + (uint16_t)bd_sel * (uint16_t)45 + (uint16_t)pa_index * (uint16_t)5 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TX_GAIN_LUT,lut_addr,lut_data);
            lut_data[bitselect] = da_val;
            gc080x_lut_word_set(dev_handle,TX_GAIN_LUT,lut_addr,lut_data);
            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_tx_bb_reg_set      (gc080x_handle_t dev_handle, uint16_t da_addr, bw_type_e  bw_sel     , uint8_t  bb_index  , uint8_t  da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for ( i = 0; i < sizeof(g_lut_tx_bb_addr_list) / sizeof(g_lut_tx_bb_addr_list[0]); i++)
    {
        if (da_addr == g_lut_tx_bb_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)bw_sel * (uint16_t)100 + (uint16_t)bb_index * (uint16_t)4 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TX_GAIN_LUT,lut_addr,lut_data);
            lut_data[bitselect] = da_val;
            gc080x_lut_word_set(dev_handle,TX_GAIN_LUT,lut_addr,lut_data);
            FUNC_QUIT();
            return 0;
        }
    }

    FUNC_QUIT();
    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_tx_bb_reg_get (gc080x_handle_t dev_handle, uint16_t da_addr, bw_type_e    bw_sel     , uint8_t  bb_index  , uint8_t *da_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_data[4];
    uint8_t  index = 0;
    uint8_t  bitselect;
    uint8_t  i;

    for ( i = 0; i < sizeof(g_lut_tx_bb_addr_list) / sizeof(g_lut_tx_bb_addr_list[0]); i++)
    {
        if (da_addr == g_lut_tx_bb_addr_list[i])
        {
            index     = i/4;
            lut_addr  = (uint16_t)bw_sel * (uint16_t)100 + (uint16_t)bb_index * (uint16_t)4 + (uint16_t)index;
            bitselect = i % 4;

            gc080x_lut_word_get(dev_handle,TX_GAIN_LUT,lut_addr,lut_data);
            *da_val   = lut_data[bitselect];
            FUNC_QUIT();
            return 0;
        }
    }

    return GC080X_ERR_UNDEFINED;
}

int8_t gc080x_lut_tx_da_lut_check    (gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e  bd_sel, uint8_t bw_index, uint8_t pa_index , uint8_t bb_index,uint8_t state_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t da_main_lut_reg_list_ch1[]    = {
        0x700,
        0x701,
        0x702,
        0x704
    };
    uint16_t da_main_lut_reg_list_ch2[]    = {
        0x748,
        0x749,
        0x74A,
        0x74C
    };

    uint16_t da_trx_bw_lut_reg_list_ch1[]  = {
        0x705 , //DA_TX1ABB_CBQ                                      1
        0x706 , //DA_TX1ABB_CC1                                      2
        0x707 , //DA_TX1ABB_CC2                                      3
        0x70B , //DA_TX1ABB_OP1_CMILLER                              4
        0x70C , //DA_TX1ABB_OP1_IBIAS                                5
        0x70D , //DA_TX1ABB_OP1_IOUT                                 6
        0x70E , //DA_TX1ABB_VCM,DA_TX1ABB_OP1_RMILLER                7
        0x70F , //DA_TX1ABB_OP2_CMILLER                              8
        0x710 , //DA_TX1ABB_OFFDAC2_IBIAS,DA_TX1ABB_OP2_IBIAS        9
        0x711 , //DA_TX1ABB_OP2_IOUT                                 10
        0x712 , //DA_TX1ABB_OP2_IOUT2                                11
        0x713 , //DA_TX1ABB_PGEN_VBUF_EN,DA_TX1ABB_OP2_RMILLER       12
        0x719 , //DA_TX1ABB_RBQ                                      13
        0x71A , //DA_TX1ABB_RR2                                      14
        0x738   //DA_TX1ABB_RR1                                      15
    };

    uint16_t da_trx_bw_lut_reg_list_ch2[] = {
        0x74D , //DA_TX2ABB_CBQ
        0x74E ,
        0x74F ,
        0x750 ,
        0x751 ,
        0x752 ,
        0x753 ,
        0x754 ,
        0x755 ,
        0x756 ,
        0x757 ,
        0x759 ,
        0x75A ,
        0x75B ,
        0x7E1
    };

    uint16_t da_trxband_lut_reg_list_ch1[] = {
        0x703,
        0x708, //<7:0>DA_TX1ABB_CPGEN
        0x709, //<7:0>DA_TX1ABB_CPGENL
        0x70A, //<7:0>DA_TX1ABB_CPGENU
        0x714, //<7:0>DA_TX1ABB_PGEN_R3
        0x71B, //<7:0>DA_TX1DA_IBG
        0x71C, //<7:0>DA_TX1DA_IPTAT
        0x71D, //<7:0>DA_TX1PA_CAMPM
        0x720, //<7:0>DA_TX1PA_IBG
        0x721, //<7:0>DA_TX1PA_IPTAT
        0x72A,
        0x72C, //<7:4>DA_TX1SX_LO_DLL_LPF_C2   | <3:0>DA_TX1SX_LO_DLL_LPF_C1
        0x72D, //<7:4>DA_TX1SX_LO_DLL_VC_INT   | <3:0>DA_TX1SX_LO_DLL_ICP
        0x72F, //<6:4>DA_TX1SX_LO_FRAC_DCC_SEL | <3:0>DA_TX1SX_LO_FRAC_EDGE
        0x734, //<7:0>DA_TX1ABB_PGEN_R1
        0x735, //<7:0>DA_TX1ABB_PGEN_R2
        0x736, //<7:0>DA_TX1ABB_PGEN_R45
        0x73B, //<7:4>DA_TX1DA_RBIASP          | <3:0>DA_TX1DA_RBIASN
        0x73C, //<7:0>DA_TX1IQM_VBLO
        0x73D, //<7:0>DA_TX1PA_C3LOX
        0x73E, //<7:0>DA_TX1PA_C3LOY
        0x73F, //<7:0>DA_TX1PA_C3LOZ
        0x740, //<7:4>DA_TX1PA_RBIASP          | <3:0>DA_TX1PA_RBIASN
        0x7E0  //<7:4>DA_TX1SX_LO_DLL_CP_IMSN  | <3:0>DA_TX1SX_LO_DLL_CP_IMSP
    };

    uint16_t da_trxband_lut_reg_list_ch2[] = {
        0x74B,
        0x772,
        0x774,
        0x775,
        0x777,
        0x75C,
        0x77C,
        0x77D,
        0x77E,
        0x750,
        0x751,
        0x752,
        0x765,
        0x785,
        0x786,
        0x787,
        0x763,
        0x764,
        0x768,
        0x769,
        0x783,
        0x784,
        0x788,
        0x7E1
    };

    uint16_t da_bb_gain_lut_reg_list_ch1[] = {
        0x715,
        0x716,
        0x717,
        0x718,
        0x730,
        0x731,
        0x732,
        0x733
    };
    uint16_t da_bb_gain_lut_reg_list_ch2[] = {
        0x75D,
        0x75E,
        0x75F,
        0x760,
        0x778,
        0x779,
        0x77A,
        0x77B
    };
    uint16_t da_pa_gain_lut_reg_list_ch1[] = {
        0x71E,
        0x71F,
        0x722,
        0x723,
        0x724,
        0x725,
        0x726,
        0x727,
        0x728,
        0x729
    };
    uint16_t da_pa_gain_lut_reg_list_ch2[] = {
        0x766,
        0x767,
        0x76A,
        0x76B,
        0x76C,
        0x76D,
        0x76E,
        0x76F,
        0x770,
        0x771
    };

    uint16_t i;
    uint8_t lut_val;
    uint8_t reg_val;
    char    str[5];
    uint8_t chn_cnt;
    uint8_t type_cnt;
    uint16_t flag_check_chn[2]= {0,0};
    if(chn==TRX_CHN1||chn==TRX_CH_CNT)
    {
        flag_check_chn[0] = 1;
    }
    if(chn==TRX_CHN2||chn==TRX_CH_CNT)
    {
        flag_check_chn[1] = 1;
    }

    uint16_t * list[2][5] = {
        {da_main_lut_reg_list_ch1,da_trx_bw_lut_reg_list_ch1,da_trxband_lut_reg_list_ch1,da_pa_gain_lut_reg_list_ch1,da_bb_gain_lut_reg_list_ch1},
        {da_main_lut_reg_list_ch2,da_trx_bw_lut_reg_list_ch2,da_trxband_lut_reg_list_ch2,da_pa_gain_lut_reg_list_ch2,da_bb_gain_lut_reg_list_ch2}
    };

    uint8_t list_len[5] = {
        sizeof(da_main_lut_reg_list_ch1    )/sizeof(da_main_lut_reg_list_ch1   [0]),
        sizeof(da_trx_bw_lut_reg_list_ch1  )/sizeof(da_trx_bw_lut_reg_list_ch1 [0]),
        sizeof(da_trxband_lut_reg_list_ch1 )/sizeof(da_trxband_lut_reg_list_ch1[0]),
        sizeof(da_pa_gain_lut_reg_list_ch1 )/sizeof(da_pa_gain_lut_reg_list_ch1[0]),
        sizeof(da_bb_gain_lut_reg_list_ch1 )/sizeof(da_bb_gain_lut_reg_list_ch1[0])
    };

    printf("query difference TX DA register \n");

    for(chn_cnt=0;chn_cnt<2;chn_cnt++)
    {
        for(type_cnt=0;type_cnt<5;type_cnt++)
        {
            if(flag_check_chn[chn_cnt]==1)
            {
                for(i=0;i< list_len[type_cnt];i++)
                {
                    if(type_cnt==0)
                    {
                        if(i==0) printf("main_lut \n");
                        gc080x_lut_mainlut_reg_get    (dev_handle,*(list[chn_cnt][type_cnt]+i),state_index,&lut_val);
                    }
                    else if(type_cnt==1)
                    {
                        if(i==0) printf("trx bw \n");
                        gc080x_lut_trx_bw_reg_get  (dev_handle,*(list[chn_cnt][type_cnt]+i),bw_index,&lut_val);
                    }
                    else if(type_cnt==2)
                    {
                        if(i==0) printf("trx band \n");
                        gc080x_lut_trx_band_reg_get(dev_handle,*(list[chn_cnt][type_cnt]+i),bd_sel,&lut_val);
                    }
                    else if(type_cnt==3)
                    {
                        if(i==0) printf("tx pa \n");
                        gc080x_lut_tx_pa_reg_get   (dev_handle,*(list[chn_cnt][type_cnt]+i),bd_sel,pa_index,&lut_val);
                    }
                    else if(type_cnt==4)
                    {
                        if(i==0) printf("tx bb \n");
                        bw_type_e bw_sel = (bw_index>1)? BW_TYPE_0:BW_TYPE_1;
                        gc080x_lut_tx_bb_reg_get   (dev_handle,*(list[chn_cnt][type_cnt]+i),bw_sel,bb_index,&lut_val);
                    }
                    reg_val = gc080x_spi_get(dev_handle,*(list[chn_cnt][type_cnt]+i));
                    if(reg_val!=lut_val)
                    {
                        dec2hex_addzero_u16(*(list[chn_cnt][type_cnt]+i),3, str);
                        printf("    0x%s | ",str);
                        dec2hex_addzero_u8(reg_val,2, str);
                        printf("reg 0x%s ",str);
                        dec2hex_addzero_u8(lut_val,2, str);
                        printf("lut 0x%s\n",str);
                    }
                    //else
                    //{
                    //    printf("pass: check %03x | %02x %02x\n",*(list[chn_cnt][type_cnt]+i),reg_val,lut_val);
                    //}
                }
            }
        }
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_lut_txdac_da_lut_check (gc080x_handle_t dev_handle, uint8_t state_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t da_main_lut_reg_list[]    = {
        0x791,0x7A4
    };

    uint16_t i;
    uint8_t lut_val;
    uint8_t reg_val;
    char    str[5];
    printf("query difference TX DA register ");
    printf("main_lut \n");
    for(i=0;i< sizeof(da_main_lut_reg_list) / sizeof(da_main_lut_reg_list[0]);i++)
    {
        gc080x_lut_mainlut_reg_get(dev_handle,da_main_lut_reg_list[i],state_index,&lut_val);
        reg_val = gc080x_spi_get(dev_handle,da_main_lut_reg_list[i]);
        if(reg_val!=lut_val)
        {
            dec2hex_addzero_u16(da_main_lut_reg_list[i],3, str);
            printf("    0x%s | ",str);
            dec2hex_addzero_u8(reg_val,2, str);
            printf("reg 0x%s ",str);
            dec2hex_addzero_u8(lut_val,2, str);
            printf("lut 0x%s\n",str);
        }
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_lut_ldo_da_lut_check   (gc080x_handle_t dev_handle, uint8_t state_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t i;
    uint8_t lut_val;
    uint8_t reg_val;
    char    str[5];
    uint16_t da_main_lut_reg_list[]    = {
        0x801,
        0x807,
        0x808,
        0x809,
        0x80A,
        0x808
    };
    for(i=0;i< sizeof(da_main_lut_reg_list) / sizeof(da_main_lut_reg_list[0]);i++)
    {
        gc080x_lut_mainlut_reg_get(dev_handle,da_main_lut_reg_list[i],state_index,&lut_val);
        reg_val = gc080x_spi_get(dev_handle,da_main_lut_reg_list[i]);
        if(reg_val!=lut_val)
        {
            dec2hex_addzero_u16(da_main_lut_reg_list[i],3, str);
            printf("    0x%s | ",str);
            dec2hex_addzero_u8(reg_val,2, str);
            printf("reg 0x%s ",str);
            dec2hex_addzero_u8(lut_val,2, str);
            printf("lut 0x%s\n",str);
        }
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_lut_rx_da_lut_check    (gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e  bd_sel, uint8_t bw_index,uint8_t state_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t da_main_lut_reg_list_ch1[]    = {
        0x652,
        0x6D0,
        0x6D1,
        0x696,
        0x697
    };

    uint16_t da_main_lut_reg_list_ch2[]    = {
        0x670,
        0x6E0,
        0x6E1,
        0x6B4,
        0x6B5
    };

    uint16_t da_trx_bw_lut_reg_list_ch1[]  = {
        0x651,
        0x653,
        0x654,
        0x655,
        0x656,
        0x657,
        0x658,
        0x659,
        0x65D,
        0x65E,
        0x662,
        0x65A,
        0x65B
    };

    uint16_t da_trx_bw_lut_reg_list_ch2[] = {
        0x66F,
        0x671,
        0x672,
        0x673,
        0x674,
        0x675,
        0x676,
        0x677,
        0x67B,
        0x67C,
        0x680,
        0x678,
        0x679,
        0x6F0
    };

    uint16_t da_trxband_lut_reg_list_ch1[] = {
        0x665,
        0x66A,
        0x6D7
    };
    uint16_t da_trxband_lut_reg_list_ch2[] = {
        0x683,
        0x688,
        0x6E7
    };

    uint16_t i;
    uint8_t lut_val;
    uint8_t reg_val;
    char    str[5];
    uint8_t chn_cnt;
    uint8_t type_cnt;
    uint16_t flag_check_chn[2]= {0,0};
    if(chn==TRX_CHN1||chn==TRX_CH_CNT)
    {
        flag_check_chn[0] = 1;
    }
    if(chn==TRX_CHN2||chn==TRX_CH_CNT)
    {
        flag_check_chn[1] = 1;
    }

    uint16_t * list[2][3] = {
        {da_main_lut_reg_list_ch1,da_trx_bw_lut_reg_list_ch1,da_trxband_lut_reg_list_ch1},
        {da_main_lut_reg_list_ch2,da_trx_bw_lut_reg_list_ch2,da_trxband_lut_reg_list_ch2}
    };

    uint8_t list_len[3] = {
        sizeof(da_main_lut_reg_list_ch1    )/sizeof(da_main_lut_reg_list_ch1   [0]),
        sizeof(da_trx_bw_lut_reg_list_ch1  )/sizeof(da_trx_bw_lut_reg_list_ch1 [0]),
        sizeof(da_trxband_lut_reg_list_ch1 )/sizeof(da_trxband_lut_reg_list_ch1[0])
    };

    printf("query difference RX DA register ");
    printf("main_lut \n");

    for(chn_cnt=0;chn_cnt<2;chn_cnt++)
    {
        for(type_cnt=0;type_cnt<3;type_cnt++)
        {
            if(flag_check_chn[chn_cnt]==1)
            {
                for(i=0;i< list_len[type_cnt];i++)
                {
                    if(type_cnt==0)
                    {
                        if(i==0)
                        {
                            printf("main_lut\n");
                        }
                        gc080x_lut_mainlut_reg_get    (dev_handle,*(list[chn_cnt][type_cnt]+i),state_index,&lut_val);
                    }
                    else if(type_cnt==1)
                    {
                        if(i==0)
                        {
                            printf("trxbw_lut\n");
                        }
                        gc080x_lut_trx_bw_reg_get  (dev_handle,*(list[chn_cnt][type_cnt]+i),bw_index,&lut_val);
                    }
                    else if(type_cnt==2)
                    {
                        if(i==0)
                        {
                            printf("trxband_lut\n");
                        }
                        gc080x_lut_trx_band_reg_get(dev_handle,*(list[chn_cnt][type_cnt]+i),bd_sel,&lut_val);
                    }
                    reg_val = gc080x_spi_get(dev_handle,*(list[chn_cnt][type_cnt]+i));
                    if(reg_val!=lut_val)
                    {
                        dec2hex_addzero_u16(*(list[chn_cnt][type_cnt]+i),3, str);
                        printf("    0x%s | ",str);
                        dec2hex_addzero_u8(reg_val,2, str);
                        printf("reg 0x%s ",str);
                        dec2hex_addzero_u8(lut_val,2, str);
                        printf("lut 0x%s\n",str);
                    }
                }
            }
        }
    }
    FUNC_QUIT();
    return 0;
}

#endif

int8_t gc080x_pad_init(gc080x_handle_t dev_handle, dig_if_e dig_if)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr = 0x880;
    if(dig_if ==LVDS_1R1T_DP_FDD_DDR || dig_if==LVDS_2R2T_DP_FDD_DDR || dig_if==LVDS_1R1T_DP_TDD_DDR || dig_if==LVDS_2R2T_DP_TDD_DDR)
    {
        gc080x_spi_set(dev_handle,addr,0x90);
    }
    else
    {
        gc080x_spi_set(dev_handle,addr,0x92);
    }
    FUNC_QUIT();    
    return 0;
}

void gc080x_rssi_1seg_cfg        (gc080x_handle_t dev_handle, trx_chn_e chn, rssi_1seg_cfg_t * cfg           )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val  ;
    uint16_t addr ;

    // set triger mode and 1seg method, then reset this module.
    addr = (chn==TRX_CHN1)?0xE59:0xED9;
    val  = (1<<7) | (0<<3) | cfg->triger_mode;
    gc080x_spi_set(dev_handle,addr,val);
    
    // set delay time
    addr = (chn==TRX_CHN1)?0xE5A:0xEDA;
    val  = cfg->delay_time;
    gc080x_spi_set(dev_handle,addr,val);
    
    // set accumulate num
    addr = (chn==TRX_CHN1)?0xE5C:0xEDC;
    val  = cfg->meas_duration;
    gc080x_spi_set(dev_handle,addr,val);

    FUNC_QUIT();
    return ;
}

void gc080x_rssi_4seg_cfg        (gc080x_handle_t dev_handle, trx_chn_e chn, rssi_4seg_cfg_t * cfg           )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val  ;
    uint16_t addr ;
    
    // set triger mode and 1seg method, then reset this module.
    addr = (chn==TRX_CHN1)?0xE59:0xED9;
    val  = (1<<7) | (0<<3) | cfg->triger_mode;
    gc080x_spi_set(dev_handle,addr,val);
    
    // set delay time
    addr = (chn==TRX_CHN1)?0xE5A:0xEDA;
    val  = cfg->delay_time;
    gc080x_spi_set(dev_handle,addr,val);
    
    // set accumulate num
    addr = (chn==TRX_CHN1)?0xE5C:0xEDC;
    val  = (cfg->meas_duration[0]) | ((cfg->meas_duration[1])<<4);
    gc080x_spi_set(dev_handle,addr,val);
    
    addr = (chn==TRX_CHN1)?0xE5D:0xEDD;
    val  = (cfg->meas_duration[2]) | ((cfg->meas_duration[3])<<4);
    gc080x_spi_set(dev_handle,addr,val);
    
    // set rssi_meas_weight
    addr = (chn==TRX_CHN1)?0xE5E:0xEDE;
    val  = (cfg->meas_weight[0]) | ((cfg->meas_weight[1])<<4);
    gc080x_spi_set(dev_handle,addr,val);
    
    addr = (chn==TRX_CHN1)?0xE5F:0xEDF;
    val  = (cfg->meas_weight[2]) | ((cfg->meas_weight[3])<<4);
    gc080x_spi_set(dev_handle,addr,val);

    // set rssi wait time
    addr = (chn==TRX_CHN1)?0xE5B:0xEDB;
    val  = cfg->wait_time;
    gc080x_spi_set(dev_handle,addr,val);
    
    FUNC_QUIT();
    return ;
}

void gc080x_rssi_ena (gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val  ;
    uint16_t addr ;
    
    // step 1 get config
    addr = (chn==TRX_CHN1)?0xE59:0xED9;
    val  = gc080x_spi_get(dev_handle,addr);
    
    // step 2 reset
    val  = (val& 0x1F) | (1<<7);
    gc080x_spi_set(dev_handle,addr,val);
    
    val  = val&0x1F ;
    gc080x_spi_set(dev_handle,addr,val);    
    
    // step 3 start
    if(ena==1)
    {
        val  = (val&0x1F) | (1<<6);
        gc080x_spi_set(dev_handle,addr,val);
        val  = val&0x1F ;
        gc080x_spi_set(dev_handle,addr,val);
    }
    FUNC_QUIT();
    return ;
}

void gc080x_rssi_symbol_get (gc080x_handle_t dev_handle, trx_chn_e chn, int16_t * symbol_p125dB)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val  ;
    uint16_t addr ;
    int16_t  symbol=0;
    
    // step 1, latch.
    gc080x_rx_gctrl_rpt_act(dev_handle,chn);
    
    // step 2, read data.
    addr = (chn==TRX_CHN1)?0xE72:0xEF2;
    val  =  gc080x_spi_get(dev_handle,addr);
    symbol = (int32_t)val;
    
    addr = (chn==TRX_CHN1)?0xE74:0xEF4;
    val  =  gc080x_spi_get(dev_handle,addr);
    val  =  (val>>3)&0x7;
    symbol = symbol + (((int32_t)val)<<8);
    symbol = (2048 - symbol);
    symbol = -1*symbol  + 24;
    *symbol_p125dB = symbol;
    FUNC_QUIT();
    return ;
}

void gc080x_rssi_preamble_get (gc080x_handle_t dev_handle, trx_chn_e chn,int16_t * preamble_p125dB)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val  ;
    uint16_t addr ;
    int16_t  preamble=0;
    
    // step 1, latch.
    gc080x_rx_gctrl_rpt_act(dev_handle,chn);
    
    // step 2, read data.
    addr = (chn==TRX_CHN1)?0xE72:0xEF2;
    val  =  gc080x_spi_get(dev_handle,addr);
    preamble = (int32_t)val;
    
    addr = (chn==TRX_CHN1)?0xE74:0xEF4;
    val  =  gc080x_spi_get(dev_handle,addr);
    val  = (val>>3)&0x7;

    preamble = preamble + (((int32_t)val)<<8);
    preamble = (2048 - preamble);
    preamble = -1*preamble  + 24;
    *preamble_p125dB = preamble;
    FUNC_QUIT();
    return ;
}

//static uint8_t fn_log2_u32(uint32_t num)
//{
//    int32_t i;
//    for(i=31;i>=0;i--)
//    {
//        if((num>>((uint32_t)i))==0x1)
//        {
//            break;
//        }
//    }
//    return (uint8_t)(i);
//}

void gc080x_rx_ifbuf_ena_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn , ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    /*
    ./GC080X_CMD REG_S 0x6D0 0xFF
    7    DA_RX1_BBFI_BQ1OP1_EN    RW 1 1: ENable BBFI BQ1OP1
    6    DA_RX1_BBFI_BQ1OP2_EN    RW 1 1: ENable BBFI BQ1OP2
    5    DA_RX1_BBFI_BQ2OP1_EN    RW 1 1: ENable BBFI BQ2OP1
    4    DA_RX1_BBFI_BQ2OP2_EN    RW 1 1: ENable BBFI BQ2OP2
    3    DA_RX1_BBFQ_BQ1OP1_EN    RW 1 1: ENable BBFQ BQ1OP1
    2    DA_RX1_BBFQ_BQ1OP2_EN    RW 1 1: ENable BBFQ BQ1OP2
    1    DA_RX1_BBFQ_BQ2OP1_EN    RW 1 1: ENable BBFQ BQ2OP1
    0    DA_RX1_BBFQ_BQ2OP2_EN    RW 1 1: ENable BBFQ BQ2OP2
    attention :
    if enable ifbuf , that meas RX paths must be opened.
    so directly set other bits to 1.
    */
    uint16_t addr = (TRX_CHN1 == chn) ?  0x6D0:0x6E0;
    uint8_t  val;
    val = (ena==ENA_ON)? 0xFF : 0xEF;
    gc080x_spi_set(dev_handle,addr,val); 
    FUNC_QUIT();
    return;
}

/*
./GC080X_CMD REG_S 0x6D0 0x00
7    DA_RX1_BBFI_BQ1OP1_EN    RW 0 1: ENable BBFI BQ1OP1
6    DA_RX1_BBFI_BQ1OP2_EN    RW 0 1: ENable BBFI BQ1OP2
5    DA_RX1_BBFI_BQ2OP1_EN    RW 0 1: ENable BBFI BQ2OP1
4    DA_RX1_BBFI_BQ2OP2_EN    RW 0 1: ENable BBFI BQ2OP2
3    DA_RX1_BBFQ_BQ1OP1_EN    RW 0 1: ENable BBFQ BQ1OP1
2    DA_RX1_BBFQ_BQ1OP2_EN    RW 0 1: ENable BBFQ BQ1OP2
1    DA_RX1_BBFQ_BQ2OP1_EN    RW 0 1: ENable BBFQ BQ2OP1
0    DA_RX1_BBFQ_BQ2OP2_EN    RW 0 1: ENable BBFQ BQ2OP2

./GC080X_CMD REG_S 0x6E0 0x00
7    DA_RX2_BBFI_BQ1OP1_EN    RW 0 1: ENable BBFI BQ1OP1
6    DA_RX2_BBFI_BQ1OP2_EN    RW 0 1: ENable BBFI BQ1OP2
5    DA_RX2_BBFI_BQ2OP1_EN    RW 0 1: ENable BBFI BQ2OP1
4    DA_RX2_BBFI_BQ2OP2_EN    RW 0 1: ENable BBFI BQ2OP2
3    DA_RX2_BBFQ_BQ1OP1_EN    RW 0 1: ENable BBFQ BQ1OP1
2    DA_RX2_BBFQ_BQ1OP2_EN    RW 0 1: ENable BBFQ BQ1OP2
1    DA_RX2_BBFQ_BQ2OP1_EN    RW 0 1: ENable BBFQ BQ2OP1
0    DA_RX2_BBFQ_BQ2OP2_EN    RW 0 1: ENable BBFQ BQ2OP2

*/
void gc080x_rx_ifbuf_ena_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn , ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t state_index;
    for (state_index = 0; state_index < 27; state_index++)
    {
        gc080x_lut_byte_set(
            dev_handle,
            MAIN_ENSM_LUT,
            ((chn==TRX_CHN1)?3:5)+state_index*10,
            ((chn==TRX_CHN1)?3:2),
            ((ena==ENA_ON      ) ? 0xFF : 0xEF)
        );
    }
    FUNC_QUIT();
    return;
}

/*************************************************************************************/

void gc080x_rx_init(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t tmpVal;

    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x666:0x684, 0x0B);
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x667:0x685, 0x82);
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x668:0x686, 0x02);
    //gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x66D:0x68B, 0x00);
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x6D0:0x6E0, 0xEF);
    //gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x6D2:0x6E2, 0xCB);
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x6D2:0x6E2, 0xCB);

    gc080x_spi_set(dev_handle, 0xD34, 0xCC); // TODO RG_RES module

    /*Resolving Rx Gain has variations. */
    tmpVal = (~(gc080x_spi_get(dev_handle, 0x05E) >> 4)) & 0x03; // TODO CM module
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x663:0x681, (gc080x_spi_get(dev_handle, (TRX_CHN1 == chn) ? 0x663:0x681) & 0xCF) | (tmpVal << 4));
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x664:0x682, (gc080x_spi_get(dev_handle, (TRX_CHN1 == chn) ? 0x664:0x682) & 0xCF) | (tmpVal << 4));
    gc080x_spi_set(dev_handle, (TRX_CHN1 == chn) ? 0x651:0x66F, 0x7F);
    
    /* imbalance word */
    gc080x_spi_set(dev_handle,0x0D32,0xBC);
    gc080x_spi_set(dev_handle,0x0D36,0x1A);
    gc080x_spi_set(dev_handle,0x0D31,0xBC);
    gc080x_spi_set(dev_handle,0x0D37,0x1A);

    FUNC_QUIT();
    return;
}

void gc080x_rx_manual_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg = (TRX_CHN1 == chn) ? 0x650:0x66E;
    gc080x_spi_set(dev_handle, reg, (ena)? 0x01 : 0x00);
    FUNC_QUIT();
    return ;
}

void gc080x_rx_imb_set(gc080x_handle_t dev_handle ,trx_chn_e chn , rpt_rx_imb_cal_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_hg[2] = {0xd32,0xd31};
    const uint16_t addr_lg[2] = {0xd36,0xd37};

    gc080x_spi_set(dev_handle,addr_hg[chn],rpt->hg_imb);
    gc080x_spi_set(dev_handle,addr_lg[chn],rpt->lg_imb);

    FUNC_QUIT();
    return;
}

#if RX_BW_USE_LUT_V23==1
#define RX_BW_SCOPE_NUM  ( 8 )
const uint32_t rx_bw_scope[RX_BW_SCOPE_NUM] = {2250000,4000000,7500000,15000000,30000000,50000000,70000000,90000000};
const uint8_t v23_rx_bw_val[9][13] = {
    {0xFF,0x3b,0x3D,0x3D,0x3D,0x3D,0x01,0x81,0x30,0x30,0xFF,0x02,0x50},  // lte1.5
    {0xFF,0x3F,0x3F,0x3F,0x3F,0x3F,0x10,0x90,0x10,0x10,0xFF,0x01,0xC9},  // lte3
    {0x7F,0x3B,0x3D,0x3D,0x3D,0x3D,0x04,0x84,0x04,0x00,0xFF,0x02,0x3E},  // lte5
    {0x7F,0x3B,0x3D,0x3D,0x3D,0x3D,0x02,0x82,0x02,0x00,0xFF,0x02,0x00},  // lte10
    {0x7F,0x45,0x38,0x38,0x38,0x38,0x01,0x81,0x01,0x00,0xE0,0x01,0xFF},  // lte20
    {0x7F,0x3B,0x38,0x38,0x38,0x38,0x01,0x81,0x01,0x00,0x1C,0x01,0x00},  // lte40
    {0x7F,0x3B,0x38,0x38,0x38,0x38,0x01,0x81,0x01,0x00,0x18,0x00,0xAA},  // lte60
    {0x7F,0x3B,0x38,0x38,0x38,0x38,0x03,0x83,0x01,0x00,0x00,0x00,0x46},  // lte80
    {0x7F,0x3B,0x38,0x38,0x38,0x38,0x03,0x83,0x01,0x00,0x00,0x00,0x38}   // lte100
};
#else
#define RX_BW_SCOPE_NUM  ( 7 )
const uint32_t rx_bw_scope[RX_BW_SCOPE_NUM] = {1500000,3000000,6000000,12000000,15000000,25000000,70000000};
/*
                1.5M    3M        6M       12M       15M       25M        70M         >70M
0x651/0x66F     127;    127;      127;     127;      127;      127;       127;        127;
0x653/0x671      63;     63;       59;      59;       59;       59;        59;         59;
0x654/0x672      63;     63;       61;      61;       56;       56;        56;         56;
0x655/0x673      63;     63;       61;      61;       56;       56;        56;         56;
0x656/0x674      63;     63;       61;      61;       56;       56;        56;         56;
0x657/0x675      63;     63;       61;      61;       56;       56;        56;         56;
0x658/0x676      16;     8;         4;       2;        1;        1;         1;          3;
0x659/0x677      144;    136;     132;     130;      129;      129;       129;        131;
0x65D/0x67B      16;     8;        4;        2;        1;        1;         1;          1;
0x65E/0x67C      16;     8;        4;        2;        1;        1;         1;          1;
0x662/0x680      255     255;      255      255;      255;      224;     equation   equation
*/

static const uint8_t rx_bw_reg_0       =   127;
static const uint8_t rx_bw_reg_1   []  = {  63,     63,       59,      59,       59,       59,        59,      59 };
static const uint8_t rx_bw_reg_2345[]  = {  63,     63,       61,      61,       56,       56,        56,      56 };
static const uint8_t rx_bw_reg_7   []  = { 144,    136,      132,     130,      129,      129,       129,     131 };
static const uint8_t rx_bw_reg_689 []  = {  16,      8,        4,       2,        1,        1,         1,       1 };
#endif

int8_t fn_caculate_rx_bandwidth_regs_val( uint32_t bw_hz ,uint8_t val[13])
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t  bw_index;
    uint8_t  i;

    if(bw_hz<MIN_RX_ANA_BANDWIDTH)
    {
        ERROR_HANDLE("rx bandwidth is to small\n");
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }
    else if(bw_hz>MAX_RX_ANA_BANDWIDTH)
    {
        ERROR_HANDLE("rx bandwidth is to large\n");
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }

    for(i=0;i<RX_BW_SCOPE_NUM;i++)
    {
        if(bw_hz<rx_bw_scope[i])
        {
            break;
        }
    }
    bw_index = i;

#if RX_BW_USE_LUT_V23==1
    for(i=0;i<13;i++)
    {
        val[i] = v23_rx_bw_val[bw_index][i];
    }
#else
    uint16_t ctune;
    val[0] = rx_bw_reg_0;
    val[1] = rx_bw_reg_1[bw_index];
    val[2] = rx_bw_reg_2345[bw_index];
    val[3] = rx_bw_reg_2345[bw_index];
    val[4] = rx_bw_reg_2345[bw_index];
    val[5] = rx_bw_reg_2345[bw_index];
    val[6] = rx_bw_reg_689 [bw_index];
    val[7] = rx_bw_reg_7   [bw_index];
    val[8] = rx_bw_reg_689 [bw_index];
    val[9] = 0;
    if(bw_index<=4)
    {
        val[10] = 255;
    }
    else if(bw_index==5)
    {
        val[10] = 224;
    }
    else
    {
        val[10] =(int)((56.0 * 1000 * 1000/bw_hz/1.0)*20);
    }

    ctune = 1<<(bw_index+8);
    if(ctune>1024)
    {
        ctune = 1024;
    }
    ctune = (ctune*10000) / (bw_hz/1000);
    val[11] = (uint8_t)(ctune>>8);
    val[12] = (uint8_t)(ctune&0xff);

#endif
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_bw_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint32_t bw_hz)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;
    uint8_t i;
    uint8_t val[13];
    const uint16_t * addr;
    addr = (chn==TRX_CHN1) ? g_lut_rx1_bw_addr_list : g_lut_rx2_bw_addr_list;
    ret = fn_caculate_rx_bandwidth_regs_val(bw_hz ,val);
    CHECK_RETURN(ret," ");
    for(i=0;i<13;i++)
    {
        gc080x_spi_set(dev_handle,addr[i],val[i]);
    }
    FUNC_QUIT();
    return ret;
}

/*
0x651,0x653，0x654，0x655，
0x656,0x657，0x658，0x659，
0x65D,0x65E，0x662，0x65A，
0x65B|0x66F，0x671，0x672，
0x673,0x674, 0x675，0x676，
0x677,0x67B, 0x67C，0x680，
0x678,0x679, XXXXX, XXXXX
*/

int8_t gc080x_rx_bw_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index , uint32_t bw_hz, rpt_rx_bw_cal_t *rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int8_t   ret;
    uint8_t  i;
    uint8_t  val[13];
    uint8_t  lut_val[4];
    uint16_t lut_addr_ofst;
    lut_addr_ofst = 657 + ((chn==TRX_CHN1)? 0:3) + bw_index*87;

    ret = fn_caculate_rx_bandwidth_regs_val(bw_hz ,val);
    CHECK_RETURN(ret," ");
    val[11] = (uint8_t) (rpt->bbf_c_tune>>8);
    val[12] = (uint8_t) (rpt->bbf_c_tune&0xFF);
    if(chn==TRX_CHN1)
    {
        for(i=0;i<3;i++)
        {
            lut_val[0] = val[i*4+0];
            lut_val[1] = val[i*4+1];
            lut_val[2] = val[i*4+2];
            lut_val[3] = val[i*4+3];
            gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+i, lut_val  );
        }
        gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr_ofst+3,lut_val);
        lut_val[0] = val[12];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+3,lut_val);
    }
    else
    {
        gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr_ofst+0,lut_val);
        lut_val[1] = val[ 0];
        lut_val[2] = val[ 1];
        lut_val[3] = val[ 2];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+0,lut_val  );

        lut_val[0] = val[ 3];
        lut_val[1] = val[ 4];
        lut_val[2] = val[ 5];
        lut_val[3] = val[ 6];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+1,lut_val  );

        lut_val[0] = val[ 7];
        lut_val[1] = val[ 8];
        lut_val[2] = val[ 9];
        lut_val[3] = val[10];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+2,lut_val  );

        gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr_ofst+3,lut_val);
        lut_val[0] = val[11];
        lut_val[1] = val[12];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+3,lut_val);
    }
    FUNC_QUIT();
    return 0;
}

static const uint8_t rx_band_val_0x66A_0x688 = 0x0C;
static const uint8_t rx_band_val_0x6D7_0x6E7 = 0x20;

void gc080x_rx_band_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t * addr;
    addr = (chn==TRX_CHN1)? g_lut_rx1_band_addr_list : g_lut_rx2_band_addr_list;
    gc080x_spi_set(dev_handle,addr[0],rx_band_val_0x66A_0x688);
    gc080x_spi_set(dev_handle,addr[1],rx_band_val_0x6D7_0x6E7);
    FUNC_QUIT();
}

void gc080x_rx_band_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn , band_type_e band_type)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t lut_val[4];
    uint16_t lut_addr;
    lut_addr = 14*((uint16_t)band_type);
    if(chn==TRX_CHN1)
    {
        lut_addr += 12;
        gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
        lut_val[1] = rx_band_val_0x66A_0x688;
        lut_val[2] = rx_band_val_0x6D7_0x6E7;
        gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    }
    else
    {
        lut_addr += 13;
        gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
        lut_val[0] = rx_band_val_0x66A_0x688;
        lut_val[1] = rx_band_val_0x6D7_0x6E7;
        gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    }
    FUNC_QUIT();
}

void gc080x_rx_band_lut_get(gc080x_handle_t dev_handle, trx_chn_e chn , band_type_e band_type ,uint8_t val[2])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lut_val[4];
    uint16_t lut_addr;
    lut_addr = 14*((uint16_t)band_type);
    if(chn==TRX_CHN1)
    {
        lut_addr += 12;
        gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
        val[0] = lut_val[1];
        val[1] = lut_val[2];
    }
    else
    {
        lut_addr += 13;
        gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
        val[0] = lut_val[0];
        val[1] = lut_val[1];
    }
    FUNC_QUIT();
}

void gc080x_rx_bbf_ctune_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn, uint16_t *regVal)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg_h = (TRX_CHN1 == chn) ?  0x65A:0x678;
    int16_t reg_l = (TRX_CHN1 == chn) ?  0x65B:0x679;

    *regVal = ((gc080x_spi_get(dev_handle, reg_h) << 8) | gc080x_spi_get(dev_handle, reg_l));
    
    FUNC_QUIT();
    return;
}

void gc080x_rx_bbf_ctune_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint16_t regVal)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint16_t reg_h = (TRX_CHN1 == chn) ?  0x65A:0x678;
    uint16_t reg_l = (TRX_CHN1 == chn) ?  0x65B:0x679;

    gc080x_spi_set(dev_handle, reg_h, (regVal >> 8) & 0xFF);
    gc080x_spi_set(dev_handle, reg_l, (regVal >> 0) & 0xFF);
    FUNC_QUIT();
    return;
}

void gc080x_rx_bbf_gain_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, bbf_gain_e gn )
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg = (TRX_CHN1 == chn) ? 0x65C:0x67A;
    gc080x_spi_set(dev_handle, reg, (uint8_t)gn);
    FUNC_QUIT();
    return;
}

void gc080x_rx_fe_gain_port_set(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, rxfe_gain_e Gn)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg1 = (TRX_CHN1 == chn) ?  0x660:0x67E;
    int16_t reg2 = (TRX_CHN1 == chn) ?  0x661:0x67F;
    int16_t reg3 = (TRX_CHN1 == chn) ?  0x65F:0x67D;
    int16_t reg4 = (TRX_CHN1 == chn) ?  0x66D:0x68B;
    int8_t regVal;
    int8_t isLowGain;

    switch(Gn)
    {
    case RFFE_G0:
        regVal = 0x00;
        isLowGain = 0;
        break;
    case RFFE_G1:
        regVal = 0x30;
        isLowGain = 0;
        break;
    case RFFE_G2:
        regVal = 0x31;
        isLowGain = 1;
        break;
    case RFFE_G3:
        regVal = 0x33;
        isLowGain = 1;
        break;
    case RFFE_G4:
        regVal = 0x37;
        isLowGain = 1;
        break;
    case RFFE_G5:
        regVal = 0x3F;
        isLowGain = 1;
        break;
    default:
        regVal = 0x00;
        isLowGain = 0;
        break;
    }
    gc080x_spi_set(dev_handle, reg3, regVal);

    switch(port)
    {
    case MIXAN_SE:
        gc080x_spi_set(dev_handle, reg1, isLowGain? (1<<1):(1<<0));
        gc080x_spi_set(dev_handle, reg2, 0x00);
        gc080x_spi_set(dev_handle, reg4, 0xFF);
        break;

    case MIXAP_SE:
        gc080x_spi_set(dev_handle, reg1, isLowGain? (1<<3):(1<<2));
        gc080x_spi_set(dev_handle, reg2, 0x00);
        gc080x_spi_set(dev_handle, reg4, 0xFF);
        break;

    case MIXA_DIFF:
        gc080x_spi_set(dev_handle, reg1, isLowGain? ((1<<3)|(1<<1)):((1<<2)|(1<<0)));
        gc080x_spi_set(dev_handle, reg2, 0x00);
        gc080x_spi_set(dev_handle, reg4, 0x00);
        break;

    case MIXBN_SE:
        gc080x_spi_set(dev_handle, reg1, isLowGain? (1<<5):(1<<4));
        gc080x_spi_set(dev_handle, reg2, 0x00);
        gc080x_spi_set(dev_handle, reg4, 0xFF);
        break;

    case MIXBP_SE:
        gc080x_spi_set(dev_handle, reg1, isLowGain? (1<<7):(1<<6));
        gc080x_spi_set(dev_handle, reg2, 0x00);
        gc080x_spi_set(dev_handle, reg4, 0xFF);
        break;

    case MIXB_DIFF:
        gc080x_spi_set(dev_handle, reg1, isLowGain? ((1<<7)|(1<<5)):((1<<6)|(1<<4)));
        gc080x_spi_set(dev_handle, reg2, 0x00);
        gc080x_spi_set(dev_handle, reg4, 0x00);
        break;

    case MIXCN_SE:
        gc080x_spi_set(dev_handle, reg1, 0x00);
        gc080x_spi_set(dev_handle, reg2,  isLowGain? (1<<1):(1<<0));
        gc080x_spi_set(dev_handle, reg4, 0xFF);
        break;

    case MIXCP_SE:
        gc080x_spi_set(dev_handle, reg1, 0x00);
        gc080x_spi_set(dev_handle, reg2,  isLowGain? (1<<3):(1<<2));
        gc080x_spi_set(dev_handle, reg4, 0xFF);
        break;

    case MIXC_DIFF:
        gc080x_spi_set(dev_handle, reg1, 0x00);
        gc080x_spi_set(dev_handle, reg2,  isLowGain? ((1<<3)|(1<<1)):((1<<2)|(1<<0)));
        gc080x_spi_set(dev_handle, reg4, 0x00);
        break;

    case TXMON:
        gc080x_spi_set(dev_handle, reg1, 0x00);
        gc080x_spi_set(dev_handle, reg2,  isLowGain? (1<<5):(1<<4));
        gc080x_spi_set(dev_handle, reg4, 0x00);
        break;

    default:
        break;
    }
    FUNC_QUIT();
    return;
}

void gc080x_rx_pdet_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t auxadc_sel, uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg = (TRX_CHN1 == chn) ?  0x668:0x686;

    if(ena==ENA_ON)
    {
        gc080x_spi_set(dev_handle, reg, (gc080x_spi_get(dev_handle, reg) & 0x0F) | ((auxadc_sel?(0xA << 4):(0x9 << 4))));
    }
    else
    {
        gc080x_spi_set(dev_handle, reg, (gc080x_spi_get(dev_handle, reg) & 0x0F) & (~(auxadc_sel?(0xA << 4):(0x9 << 4))));
    }
    FUNC_QUIT();
    return;
}

/* Default OffSET_QTIA=0x80, step 3mV */
void gc080x_rx_tia_ofst_q_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t regVal)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg = (TRX_CHN1 == chn) ?  0x6D3:0x6E3;

    gc080x_spi_set(dev_handle, reg, regVal);
    FUNC_QUIT();
    return;
}

/* Default OffSET_QBQ=0x80, step 5mV */
void gc080x_rx_bq_ofst_q_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t regVal)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t reg = (TRX_CHN1 == chn) ?  0x6D4:0x6E4;

    gc080x_spi_set(dev_handle, reg, regVal);
    FUNC_QUIT();
    return;
}

/* Default OffSET_ITIA=0x80, step 3mV */
void gc080x_rx_tia_ofst_i_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t regVal)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg = (TRX_CHN1 == chn) ?  0x6D5:0x6E5;

    gc080x_spi_set(dev_handle, reg, regVal);
    FUNC_QUIT();
    return;
}

/* Default OffSET_IBQ=0x80, step 3mV */
void gc080x_rx_bq_ofst_i_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t regVal)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int16_t reg = (TRX_CHN1 == chn) ?  0x6D6:0x6E6;
    gc080x_spi_set(dev_handle, reg, regVal);
    FUNC_QUIT();
    return;
}

void gc080x_rx_tia_ofst_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, uint8_t lmt_Gn ,uint8_t i_val, uint8_t q_val)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t  rx_port_lut_pos[MIX_CNT] = {48, 54, 18, 36, 42, 12, 24, 30, 6};
    uint8_t  pos;
    uint16_t addr_reg   = (TRX_CHN1 == chn)? 0x102:0x101;
    uint16_t i_data_reg = (TRX_CHN1 == chn)? 0x106:0x104;
    uint16_t q_data_reg = (TRX_CHN1 == chn)? 0x105:0x103;

    pos = rx_port_lut_pos[port];

    /* write addr */
    gc080x_spi_set(dev_handle, addr_reg, pos+lmt_Gn);

    /* write data */
    gc080x_spi_set(dev_handle, i_data_reg, i_val);
    gc080x_spi_set(dev_handle, q_data_reg, q_val);

    /* pulse write */
    if (chn == TRX_CHN1)
    {
        gc080x_spi_set(dev_handle, 0x100, 0x40);
        gc080x_spi_set(dev_handle, 0x100, 0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x100, 0x80);
        gc080x_spi_set(dev_handle, 0x100, 0x00);
    }

    FUNC_QUIT();
    return;
}

void gc080x_rx_bq_ofst_lut_set    (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t lmt_Gn, uint8_t lpf_gn , uint8_t i_val, uint8_t q_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t   addr_reg = (TRX_CHN1 == chn)? 0x10D:0x10C;
    uint16_t i_data_reg = (TRX_CHN1 == chn)? 0x111:0x10F;
    uint16_t q_data_reg = (TRX_CHN1 == chn)? 0x110:0x10E;
    uint16_t  lut_addr;

    /* write addr */
    lut_addr = (uint16_t) (lmt_Gn*13 + lpf_gn);
    gc080x_spi_set(dev_handle, addr_reg, lut_addr);

    /* write data */
    gc080x_spi_set(dev_handle, i_data_reg, i_val);
    gc080x_spi_set(dev_handle, q_data_reg, q_val);

    /* pulse write */
    if (chn == TRX_CHN1)
    {
        gc080x_spi_set(dev_handle, 0x10B, 0x40);
        gc080x_spi_set(dev_handle, 0x10B, 0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x10B, 0x80);
        gc080x_spi_set(dev_handle, 0x10B, 0x00);
    }
    FUNC_QUIT();
    return;
}

void gc080x_rx_dc_cal_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn ,rx_port_e port, rpt_rx_dc_cal_t *rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t i;
    uint8_t j;

    for(i=0;i<6;i++)
    {
        gc080x_rx_tia_ofst_lut_set ( dev_handle, chn, port, i, rpt->tia_i[5-i], rpt->tia_q[5-i]);
    }

    for(i=0;i<6;i++)
    {
        for(j=0;j<13;j++)
        {
            gc080x_rx_bq_ofst_lut_set ( dev_handle, chn,i, j,rpt->bq_i[5-i][12-j], rpt->bq_q[5-i][12-j]);
        }
    }
    FUNC_QUIT();
}

void gc080x_rx_fe_port_fsm_set    (gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port,uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint8_t fsm_about_rx_port[10] =
    {
        0x02, 0x01, 0x03, 0x08, 0x04, 0x0C, 0x20, 0x10, 0x30, 0x40,
    };    
    
    val = (chn == TRX_CHN1) ? 0x0E0: 0x0E1;
    if (ena==1)
    {
        gc080x_spi_set(dev_handle, val, fsm_about_rx_port[port]);
    }
    else
    {
        gc080x_spi_set(dev_handle, val, 0);
    }
    FUNC_QUIT();
}

void gc080x_rx_dc_cal_rpt_init ( rpt_rx_dc_cal_t * rpt )
{
    uint8_t i,j;
    for(i=0;i<6;i++)
    {
        rpt->tia_i[i] = 0x80;
        rpt->tia_q[i] = 0x80;
        for(j=0;j<13;j++)
        {
            rpt->bq_i[i][j] = 0x80;
            rpt->bq_q[i][j] = 0x80;
        }
    }
}

void gc080x_rx_bq_ofst_lut_get(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t lmt_Gn, uint8_t lpf_gn, uint8_t *i_val, uint8_t *q_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr_reg   = (TRX_CHN1 == chn)? 0x10D:0x10C;
    uint16_t q_data_reg = (TRX_CHN1 == chn)? 0x113:0x115;
    uint16_t i_data_reg = (TRX_CHN1 == chn)? 0x112:0x114;
    uint8_t lut_addr = lmt_Gn * 13;

    /* write addr */
    gc080x_spi_set(dev_handle, addr_reg, lut_addr + lpf_gn);

    /* pulse write */
    if (chn == TRX_CHN1)
    {
        gc080x_spi_set(dev_handle, 0x10B, 0x10);
        gc080x_spi_set(dev_handle, 0x10B, 0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x10B, 0x20);
        gc080x_spi_set(dev_handle, 0x10B, 0x00);
    }

    /* read data */
    *q_val = gc080x_spi_get(dev_handle, q_data_reg);
    *i_val = gc080x_spi_get(dev_handle, i_data_reg);

    FUNC_QUIT();
    return;
}

void gc080x_rx_tia_ofst_lut_get(gc080x_handle_t dev_handle, trx_chn_e chn, rx_port_e port, uint8_t lmt_Gn, uint8_t *i_val, uint8_t *q_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t rx_port_lut_pos[MIX_CNT] = {48, 54, 18, 36, 42, 12, 24, 30, 6};
    uint8_t pos;
    uint16_t addr_reg = (TRX_CHN1 == chn)? 0x102:0x101;
    uint16_t q_data_reg = (TRX_CHN1 == chn)? 0x108:0x10A;
    uint16_t i_data_reg = (TRX_CHN1 == chn)? 0x107:0x109;

    pos = rx_port_lut_pos[port];
    /* write addr */
    gc080x_spi_set(dev_handle, addr_reg, pos+lmt_Gn);

    /* pulse write */
    if (chn == TRX_CHN1)
    {
        gc080x_spi_set(dev_handle, 0x100, 0x10);
        gc080x_spi_set(dev_handle, 0x100, 0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x100, 0x20);
        gc080x_spi_set(dev_handle, 0x100, 0x00);
    }

    /* read data */
    *q_val = gc080x_spi_get(dev_handle, q_data_reg);
    *i_val = gc080x_spi_get(dev_handle, i_data_reg);

    FUNC_QUIT();
    return;
}

//const uint8_t lut_ip2[] = {
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20,
//    0x60,0x20,0x60,0x20
//};

void gc080x_rx_ip2_lut_set(gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t index;

    gc080x_spi_set(dev_handle,0x0B6, 0x00); // addr high bits
    gc080x_spi_set(dev_handle,0x0B7, 0x00); // addr low bits

    gc080x_spi_set(dev_handle,0x0BB, 0x60);
    gc080x_spi_set(dev_handle,0x0BA, 0x20);
    gc080x_spi_set(dev_handle,0x0B9, 0x60);
    gc080x_spi_set(dev_handle,0x0B8, 0x20);
    gc080x_spi_set(dev_handle,0x0B5, 0x00);
    gc080x_spi_set(dev_handle,0x0B4, 0x40);
    gc080x_spi_set(dev_handle,0x0B4, 0x00);

    for(index=1;index<8;index++)
    {
        gc080x_spi_set(dev_handle,0x0B7, index); // addr low bits
        gc080x_spi_set(dev_handle,0x0B4, 0x40 );
        gc080x_spi_set(dev_handle,0x0B4, 0x00 );
    }

    FUNC_QUIT();
    return;
}

//////////////////////////////////////////////////////////////////////////////////////////
/******************************************************************************************/
#if 0
static void _gc080x_rx_bw_bbf_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bbf_reg = (TRX_CHN1 == chn) ? 0x651:0x66F;

    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bbf_reg, 657+87*bw_index+0, 0, 0x7F);
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bbf_reg, 657+87*bw_index+3, 0+1, 0x7F);
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_tia_rc_miller_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t tia_r_c_miller_reg = (TRX_CHN1 == chn) ? 0x653:0x671;
    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, tia_r_c_miller_reg, 657+87*bw_index+0, 1, gc080x_spi_get(dev_handle, tia_r_c_miller_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, tia_r_c_miller_reg, 657+87*bw_index+3, 0+2, gc080x_spi_get(dev_handle, tia_r_c_miller_reg));

    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_bq1op1_rc_miller_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bq1_op1_r_c_miller_reg = (TRX_CHN1 == chn) ? 0x654:0x672;
    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq1_op1_r_c_miller_reg, 657+87*bw_index+0, 2, gc080x_spi_get(dev_handle, bq1_op1_r_c_miller_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq1_op1_r_c_miller_reg, 657+87*bw_index+3, 0+3, gc080x_spi_get(dev_handle, bq1_op1_r_c_miller_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_bq1op2_rc_miller_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bq1_op2_r_c_miller_reg = (TRX_CHN1 == chn) ? 0x655:0x673;
    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq1_op2_r_c_miller_reg, 657+87*bw_index+0, 3, gc080x_spi_get(dev_handle, bq1_op2_r_c_miller_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq1_op2_r_c_miller_reg, 657+87*bw_index+4, 0, gc080x_spi_get(dev_handle, bq1_op2_r_c_miller_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_bq2op1_rc_miller_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bq2_op1_r_c_miller_reg = (TRX_CHN1 == chn) ? 0x656:0x674;

    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq2_op1_r_c_miller_reg, 657+87*bw_index+1, 0, gc080x_spi_get(dev_handle, bq2_op1_r_c_miller_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq2_op1_r_c_miller_reg, 657+87*bw_index+4, 1, gc080x_spi_get(dev_handle, bq2_op1_r_c_miller_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_bq2op2_rc_miller_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bq2_op2_r_c_miller_reg = (TRX_CHN1 == chn) ? 0x657:0x675;

    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq2_op2_r_c_miller_reg, 657+87*bw_index+1, 1, gc080x_spi_get(dev_handle, bq2_op2_r_c_miller_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq2_op2_r_c_miller_reg, 657+87*bw_index+4, 2, gc080x_spi_get(dev_handle, bq2_op2_r_c_miller_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_bq1_rdeq_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bq1_rdeq_reg = (TRX_CHN1 == chn) ? 0x658:0x676;

    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq1_rdeq_reg, 657+87*bw_index+1, 2, gc080x_spi_get(dev_handle, bq1_rdeq_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq1_rdeq_reg, 657+87*bw_index+4, 3, gc080x_spi_get(dev_handle, bq1_rdeq_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_bq2_rdeq_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t bq2_rdeq_reg = (TRX_CHN1 == chn) ? 0x659:0x677;

    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq2_rdeq_reg, 657+87*bw_index+1, 3, gc080x_spi_get(dev_handle, bq2_rdeq_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, bq2_rdeq_reg, 657+87*bw_index+5, 0, gc080x_spi_get(dev_handle, bq2_rdeq_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_r_tune_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t r_tune_reg = (TRX_CHN1 == chn) ? 0x65D:0x67B;

    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, r_tune_reg, 657+87*bw_index+2, 0, gc080x_spi_get(dev_handle, r_tune_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, r_tune_reg, 657+87*bw_index+5, 1, gc080x_spi_get(dev_handle, r_tune_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_r_cbpf_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t r_cbpf_reg = (TRX_CHN1 == chn) ? 0x65E:0x67C;
    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, r_cbpf_reg, 657+87*bw_index+2, 1, gc080x_spi_get(dev_handle, r_cbpf_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, r_cbpf_reg, 657+87*bw_index+5, 2, gc080x_spi_get(dev_handle, r_cbpf_reg));
    FUNC_QUIT();
    return;
}

static void _gc080x_rx_bw_ctx_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t ctx_reg = (TRX_CHN1 == chn) ? 0x662:0x680;
    if(TRX_CHN1 == chn)
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, ctx_reg, 657+87*bw_index+2, 2, gc080x_spi_get(dev_handle, ctx_reg));
    else
        gc080x_lut_byte_set(dev_handle, TRX_BW_LUT, bw_index*11, ctx_reg, 657+87*bw_index+5, 3, gc080x_spi_get(dev_handle, ctx_reg));
    FUNC_QUIT();
    return;
}
#endif

#if EN_DETECT_RX_DC_GET_ERR==1
int flag_always_show_dc = 0;
#endif

static const uint16_t addr_rx_dct_i_l[2] = {0x146,0x14A};
static const uint16_t addr_rx_dct_i_h[2] = {0x147,0x14B};
static const uint16_t addr_rx_dct_q_l[2] = {0x148,0x14C};
static const uint16_t addr_rx_dct_q_h[2] = {0x149,0x14D};
/*
./GC080X_CMD REG_S 0x146
7    rx1_i_dc[7]              RW x
6    rx1_i_dc[6]              RW x
5    rx1_i_dc[5]              RW x
4    rx1_i_dc[4]              RW x
3    rx1_i_dc[3]              RW x
2    rx1_i_dc[2]              RW x
1    rx1_i_dc[1]              RW x
0    rx1_i_dc[0]              RW x

./GC080X_CMD REG_S 0x147
7    RESERVED                 RO x
6    RESERVED                 RO x
5    RESERVED                 RO x
4    RESERVED                 RO x
3    RESERVED                 RO x
2    RESERVED                 RO x
1    rx1_i_dc[9]              RW x
0    rx1_i_dc[8]              RW x

./GC080X_CMD REG_S 0x148
7    rx1_q_dc[7]              RW x
6    rx1_q_dc[6]              RW x
5    rx1_q_dc[5]              RW x
4    rx1_q_dc[4]              RW x
3    rx1_q_dc[3]              RW x
2    rx1_q_dc[2]              RW x
1    rx1_q_dc[1]              RW x
0    rx1_q_dc[0]              RW x

./GC080X_CMD REG_S 0x149 0xEC
7    rx1_dc_manual_en         RW 1 dc_remove/blocker enable 1：enable 0：disable
6    rx1_dc_blocker_en        RW 0
5    RESERVED                 RO 0
4    RESERVED                 RO 0
3    RESERVED                 RO 0
2    RESERVED                 RO 0
1    rx1_q_dc[9]              RW x
0    rx1_q_dc[8]              RW x

*/

void gc080x_rx_dc_dig_set ( gc080x_handle_t dev_handle, trx_chn_e chn, int16_t dig_dc_i, int16_t dig_dc_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t dig_dc_i_2s = (uint16_t)((dig_dc_i<0)?(dig_dc_i+1024):dig_dc_i);
    uint16_t dig_dc_q_2s = (uint16_t)((dig_dc_q<0)?(dig_dc_q+1024):dig_dc_q);

    gc080x_spi_set(dev_handle,  addr_rx_dct_i_l[chn], ((uint8_t)BITS_GET(dig_dc_i_2s,7,0 ))       );
    gc080x_spi_set(dev_handle,  addr_rx_dct_i_h[chn], ((uint8_t)BITS_GET(dig_dc_i_2s,9,8 ))       );
    gc080x_spi_set(dev_handle,  addr_rx_dct_q_l[chn], ((uint8_t)BITS_GET(dig_dc_q_2s,7,0 ))       );
    gc080x_spi_set(dev_handle,  addr_rx_dct_q_h[chn], ((uint8_t)BITS_GET(dig_dc_q_2s,9,8 )) | 0x80);
    FUNC_QUIT();
}

static const uint16_t rx_dct_ctrl_0 = 0x04B;
static const uint16_t rx_dct_ctrl_1 = 0x052;
void gc080x_rx_dc_dig_init( gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    /* keep rx dc remove is on */
    gc080x_rx_dc_dig_set(dev_handle,TRX_CHN1,0,0);
    gc080x_rx_dc_dig_set(dev_handle,TRX_CHN2,0,0);

    /*
    Keep RX1_DC_SMP_SEL and RX2_DC_SMP_SEL  constantly equal to 7,
    so that in the subsequent configuration, it can be assumed by default that they are equal to 7.

    ./GC080X_CMD REG_S 0x04B 0xEC
    7    RX1_DC_SMP_SEL[2]        RW 1 RX1 smaple nums =（nums+3)<<1
    6    RX1_DC_SMP_SEL[1]        RW 1
    5    RX1_DC_SMP_SEL[0]        RW 1
    4    RESERVED                 RO 0
    3    RX2_DC_RM_EN             RW 1 Enable RX2 remove DC offset from output data
    2    RX1_DC_RM_EN             RW 1 Enable RX1 remove DC offset from output data
    1    RX2_DC_OFST_EN           RW 0 Enable RX2 DC offset calibration
    0    RX1_DC_OFST_EN           RW 0 Enable RX1 DC offset calibration

    ./GC080X_CMD REG_S 0x052 0x14
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    RESERVED                 RO 0 RX2 smaple nums =（nums+3)<<1
    4    RX2_DC_SMP_SEL[2]        RW 1
    3    RX2_DC_SMP_SEL[1]        RW 1
    2    RX2_DC_SMP_SEL[0]        RW 1
    1    RX2I_DC_OFST[9]          RO 0 RX2 channel I DC offset
    0    RX2I_DC_OFST[8]          RO 0
    */
    gc080x_spi_set(dev_handle,rx_dct_ctrl_0,0xEC);
    gc080x_spi_set(dev_handle,rx_dct_ctrl_1,0x1C);
    FUNC_QUIT();
}

void gc080x_rx_dc_acq_act( gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle,rx_dct_ctrl_0,0xEC);
    gc080x_spi_set(dev_handle,rx_dct_ctrl_0,0xEF);
    FUNC_QUIT();
}
/*
./GC080X_CMD REG_S 0x04D
7    RESERVED                 RO x
6    RESERVED                 RO x
5    RESERVED                 RO x
4    RESERVED                 RO x
3    RX2_AVG_PWR_VLD          RO x Indicate RX2 power calculation done
2    RX1_AVG_PWR_VLD          RO x Indicate RX1 power calculation done
1    RX2_DC_OFST_VLD          RO x Indicate RX2 DC offset calibration done
0    RX1_DC_OFST_VLD          RO x Indicate RX1 DC offset calibration done
*/
static const uint16_t addr_rpt_vld    = 0x04D;
static const uint16_t addr_rpt_i_h[2] = {0x04E,0x052};
static const uint16_t addr_rpt_i_l[2] = {0x04F,0x053};
static const uint16_t addr_rpt_q_h[2] = {0x050,0x054};
static const uint16_t addr_rpt_q_l[2] = {0x051,0x055};
int8_t gc080x_rx_dc_get ( gc080x_handle_t dev_handle, trx_chn_e chn, ena_e tdd_sel ,int16_t *dc_i,int16_t *dc_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    ensm_state_e    ensm_state  ;
    uint8_t         r_data      ;
    uint8_t         try_dc_cnt  ;
    uint8_t         try_st_cnt  ;
    int16_t         dc_val      ;
    int16_t         high_bits   ;
    int16_t         low_bits    ;

    try_dc_cnt = 0;
    try_st_cnt = 0;
    while(1)
    {
        if(tdd_sel==ENA_ON)
        {
            ensm_state = gc080x_ensm_state_get(dev_handle);
        }
        else
        {
            ensm_state = FDD;
        }

        if((ensm_state==TDD_RX && tdd_sel==ENA_ON) || (tdd_sel==ENA_OFF))
        {
            gc080x_rx_dc_acq_act(dev_handle);
        }
        else
        {
            continue;
        }
        try_dc_cnt = 0;
        while(1)
        {
            r_data = gc080x_spi_get(dev_handle,addr_rpt_vld);
            if((r_data>>(chn==TRX_CHN1?0:1))&0x1)
            {
                break;
            }
            try_dc_cnt ++;
            if(try_dc_cnt==255)
            {
                ERROR_HANDLE("cannot readback valid dc");
                FUNC_QUIT();
                return GC080X_ERR_SPI;
            }
        }

        if(tdd_sel==ENA_ON)
        {
            ensm_state = gc080x_ensm_state_get(dev_handle);
        }

        if((ensm_state==TDD_RX && tdd_sel==ENA_ON) || (tdd_sel==ENA_OFF))
        {
            r_data = gc080x_spi_get(dev_handle, addr_rpt_i_h[chn]);
            high_bits = (int16_t)(r_data&0x3);

            r_data = gc080x_spi_get(dev_handle, addr_rpt_i_l[chn]);
            low_bits = (int16_t)r_data;

            dc_val = (high_bits<<8) + low_bits;
            *dc_i = (dc_val >= 512 ) ? dc_val - 1024: dc_val;

            r_data = gc080x_spi_get(dev_handle, addr_rpt_q_h[chn]);
            high_bits = (int16_t)(r_data&0x3);

            r_data = gc080x_spi_get(dev_handle, addr_rpt_q_l[chn]);
            low_bits = (int16_t)r_data;

            dc_val = (high_bits<<8) + low_bits;
            *dc_q = (dc_val >= 512 ) ? dc_val - 1024: dc_val;

            break;
        }
        else
        {
            try_st_cnt ++ ;
            if(try_st_cnt <255)
            {
                continue;
            }
            else
            {
                ERROR_HANDLE("cannot detect TDD RX state");
                FUNC_QUIT();
                return GC080X_ERR_SPI;
            }
        }

    }
    FUNC_QUIT();
    return GC080X_OK;
}

int8_t gc080x_rx_dc_multi_get ( gc080x_handle_t dev_handle, trx_chn_e chn, ena_e tdd_sel , uint16_t num, int32_t *dc_i,int32_t *dc_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int32_t dc_mean_i = 0;
    int32_t dc_mean_q = 0;
    int16_t dc_one_i  = 0;
    int16_t dc_one_q  = 0;
    uint16_t i;
    int8_t  ret = 0;
    for(i=0;i<num;i++)
    {
        ret = gc080x_rx_dc_get ( dev_handle, chn, tdd_sel , &dc_one_i, &dc_one_q);
        CHECK_RETURN(ret," ");
        dc_mean_i += (int32_t)dc_one_i;
        dc_mean_q += (int32_t)dc_one_q;
    }

    CHECK_RX_DC_CONSISTENCY();
    * dc_i = dc_mean_i;
    * dc_q = dc_mean_q;
    
    FUNC_QUIT();
    return ret;
}

#define PIN_GAIN_CHANGE_INCLUDE_DIG (  1   )

#if 1

struct gctrl_para_set{
   gctrl_para_enum  para_e;
   uint16_t         reg;
   reg_bit_e        high_bit;
   reg_bit_e        low_bit;
};

struct gctrl_para_set g_gctrl_para_set[] = {

   {CFG_INIT_SETTING_DELAY,                    0xE00 , BIT7, BIT0},
   {CFG_PDT_SETTING_DELAY,                     0xE01 , BIT7, BIT0},
   {CFG_HBF_SETTING_DELAY,                     0xE02 , BIT7, BIT0},
   {CFG_SPLIT_EXT_LNA_FORCE_ENA,               0xE03 , BIT7, BIT7},
   {CFG_SPLIT_EXT_LNA_FORCE_INDEX,             0xE03 , BIT6, BIT6},
   {CFG_SPLIT_EXT_LNA_ENA,                     0xE03 , BIT5, BIT5},
   {CFG_SPLIT_EXT_LNA_DB,                      0xE03 , BIT4, BIT0},
   {CFG_SPLIT_EXT_LNA_POLARITY,                0xE04 , BIT7, BIT7},
   {CFG_SPLIT_EXT_LNA_INC_TH,                  0xE04 , BIT5, BIT0},
   {CFG_SPLIT_EXT_LNA_DEC_TH,                  0xE05 , BIT5, BIT0},
   {CFG_SPLIT_LNA_INDEX_LIMIT,                 0xE06 , BIT3, BIT3},
   {CFG_SPLIT_LMT_INDEX_LIMIT,                 0xE06 , BIT2, BIT0},
   {CFG_SPLIT_INIT_LNA_INDEX,                  0xE28 , BIT7, BIT7},
   {CFG_SPLIT_INIT_LMT_INDEX,                  0xE28 , BIT6, BIT4},
   {CFG_SPLIT_INIT_LPF_INDEX,                  0xE28 , BIT3, BIT0},
   {CFG_FULL_MAX_INDEX,                        0xE0B , BIT6, BIT0},
   {CFG_FULL_INIT_INDEX,                       0xE2A , BIT6, BIT0},
   {CFG_DIGITAL_GAIN_ENA,                      0xE27 , BIT3, BIT3},
   {CFG_DIGITAL_MAX_INDEX,                     0xE0C , BIT7, BIT0},
   {CFG_DIGITAL_INIT_INDEX,                    0xE29 , BIT7, BIT0},
   {CFG_HBF_LOW_PWR_ENA,                       0xE0E , BIT2, BIT2},
   {CFG_HBF_LOW_PWR_TH,                        0xE23 , BIT6, BIT0},
   {CFG_HBF_LOW_PWR_MEAS_NUM,                  0xE25 , BIT6, BIT4},
   {CFG_HBF_AVP_ENA,                           0xE0E , BIT0, BIT0},
   {CFG_HBF_AVP_MEAS_NUM,                      0xE25 , BIT3, BIT0},
   {CFG_HBF_OVF_ENA,                           0xE0E , BIT1, BIT1},
   {CFG_HBF_OVF_EXCEED_THRESHOLD,              0xE22 , BIT7, BIT0},
   {CFG_LMT_SETTING_COUNTER,                   0xE0F , BIT6, BIT3},
   {CFG_LMT_OVERLOAD_ENA,                      0xE0D , BIT2, BIT2},
   {CFG_LMT_PREVENT_INC_ENA,                   0xE0D , BIT1, BIT1},
   {CFG_LMT_UNDERLOAD_ENA,                     0xE0D , BIT0, BIT0},
   {CFG_LMT_OVERLOAD_THRESHOLD,                0xE10 , BIT7, BIT0},
   {CFG_LMT_OVERLOAD_EXCEED_COUNTER,           0xE13 , BIT7, BIT0},
   {CFG_LMT_OVERLOAD_POWER_COEFF,              0xE16 , BIT5, BIT3},
   {CFG_LMT_PREVENT_INC_THRESHOLD,             0xE11 , BIT7, BIT0},
   {CFG_LMT_PREVENT_EXCEED_COUNTER,            0xE14 , BIT7, BIT0},
   {CFG_LMT_UNDERLOAD_THRESHOLD,               0xE12 , BIT7, BIT0},
   {CFG_LMT_UNDERLOAD_EXCEED_COUNTER,          0xE15 , BIT7, BIT0},
   {CFG_LMT_UNDERLOAD_POWER_COEFF,             0xE16 , BIT2, BIT0},
   {CFG_ADC_OVERLOAD_LG_ENA,                   0xE0D , BIT6, BIT6},
   {CFG_ADC_OVERLOAD_SM_ENA,                   0xE0D , BIT5, BIT5},
   {CFG_ADC_PREVENT_INC_ENA,                   0xE0D , BIT4, BIT4},
   {CFG_ADC_UNDERLOAD_ENA,                     0xE0D , BIT3, BIT3},
   {CFG_ADC_OVERLOAD_LG_THRESHOLD,             0xE19 , BIT7, BIT0},
   {CFG_ADC_OVERLOAD_LG_EXCEED_COUNTER,        0xE1D , BIT7, BIT0},
   {CFG_ADC_OVERLOAD_SM_THRESHOLD,             0xE1A , BIT7, BIT0},
   {CFG_ADC_OVERLOAD_SM_EXCEED_COUNTER,        0xE1E , BIT7, BIT0},
   {CFG_ADC_OVERLOAD_POWER_COEFF,              0xE21 , BIT5, BIT3},
   {CFG_ADC_PREVENT_INC_THRESHOLD,             0xE1B , BIT7, BIT0},
   {CFG_ADC_PREVENT_INC_EXCEED_COUNTER,        0xE1F , BIT7, BIT0},
   {CFG_ADC_UNDERLOAD_THRESHOLD,               0xE1C , BIT7, BIT0},
   {CFG_ADC_UNDERLOAD_EXCEED_COUNTER,          0xE20 , BIT7, BIT0},
   {CFG_ADC_UNDERLOAD_POWER_COEFF,             0xE21 , BIT2, BIT0},
   {CFG_GAIN_TABLE_MODE,                       0xE27 , BIT2, BIT2},
   {CFG_AGC_MODE,                              0xE27 , BIT1, BIT0},
   {CFG_PIN_PLS_GAIN_CHANGE_SEL,               0xE27 , BIT4, BIT4},
   {CFG_SLOW_HBF_OVERFLOW_QUICK_RESP,          0xE2B , BIT7, BIT7},
   {CFG_SLOW_LMT_OVERLOAD_QUICK_RESP,          0xE2B , BIT6, BIT6},
   {CFG_SLOW_LMT_UNDERLOAD_QUICK_RESP,         0xE2B , BIT5, BIT5},
   {CFG_SLOW_ADC_OVERLOAD_LG_QUICK_RESP,       0xE2B , BIT4, BIT4},
   {CFG_SLOW_ADC_OVERLOAD_SM_QUICK_RESP,       0xE2B , BIT3, BIT3},
   {CFG_SLOW_ADC_UNDERLOAD_QUICK_RESP,         0xE2B , BIT2, BIT2},
   {CFG_SLOW_PDT_CLEAR_MODE,                   0xE2B , BIT1, BIT1}, 
   {CFG_SLOW_AGC_GAIN_UPDATE_MODE_ENA,         0xE2B , BIT0, BIT0},
   {CFG_SLOW_FULL_LMT_OVERLOAD_STEP,           0xE2E , BIT7, BIT4},
   {CFG_SLOW_FULL_LMT_UNDERLOAD_STEP,          0xE2E , BIT3, BIT0},
   {CFG_SLOW_FULL_ADC_OVERLOAD_STEP,           0xE2F , BIT7, BIT4},
   {CFG_SLOW_FULL_ADC_UNDERLOAD_STEP,          0xE2F , BIT3, BIT0},
   {CFG_SLOW_SPLIT_LMT_DEC_STEP,               0xE33 , BIT7, BIT6},
   {CFG_SLOW_SPLIT_LMT_INC_STEP,               0xE34 , BIT7, BIT6},
   {CFG_SLOW_SPLIT_LPF_DEC_STEP,               0xE33 , BIT5, BIT3},
   {CFG_SLOW_SPLIT_LPF_INC_STEP,               0xE34 , BIT5, BIT3},
   {CFG_SLOW_SPLIT_DIG_DEC_STEP,               0xE33 , BIT2, BIT0},
   {CFG_SLOW_CALC_TIME,                        0xE30 , BIT7, BIT4},
   {CFG_SLOW_FULL_HBF_OVERFLOW_STEP,           0xE30 , BIT3, BIT0},
   {CFG_SLOW_PIN_SYNC_ENA,                     0xE31 , BIT7, BIT7},
   {CFG_SLOW_AGC_OUTTER_HIGH_STEP,             0xE31 , BIT6, BIT3},
   {CFG_SLOW_AGC_INNER_HIGH_STEP,              0xE31 , BIT2, BIT0},
   {CFG_SLOW_AGC_INNER_LOW_STEP,               0xE32 , BIT2, BIT0},
   {CFG_SLOW_AGC_OUTTER_LOW_STEP,              0xE32 , BIT6, BIT3},
   {CFG_SLOW_AGC_OUTTER_HIGH_TH,               0xE35 , BIT6, BIT0},
   {CFG_SLOW_AGC_INNER_HIGH_TH,                0xE37 , BIT6, BIT0},
   {CFG_SLOW_AGC_INNER_LOW_TH,                 0xE38 , BIT6, BIT0},
   {CFG_SLOW_AGC_OUTTER_LOW_TH,                0xE36 , BIT6, BIT0},
   {CFG_FAST_CALC_TIME,                        0xE3C , BIT3, BIT0},
   {CFG_FAST_S1_EXIT_COUNTER,                  0xE3D , BIT7, BIT0},
   {CFG_FAST_S1_FULL_LARGE_DEC_STEP,           0xE3E , BIT7, BIT4},
   {CFG_FAST_S1_FULL_MEDIUM_DEC_STEP,          0xE3E , BIT2, BIT0},
   {CFG_FAST_S1_FULL_SMALL_DEC_STEP,           0xE3F , BIT2, BIT0},
   {CFG_FAST_S1_SPLIT_LMT_DEC_STEP,            0xE3F , BIT4, BIT3},
   {CFG_FAST_S1_SPLIT_LPF_DEC_STEP,            0xE3F , BIT7, BIT5},
   {CFG_FAST_S1_SPLIT_DIG_DEC_STEP,            0xE40 , BIT2, BIT0},
   {CFG_FAST_S2_ADJUSTMENT_METHOD,             0xE40 , BIT4, BIT3},
   {CFG_FAST_S2_LOCK_POWER_TARGET,             0xE41 , BIT7, BIT0},
   {CFG_FAST_S2_MAX_INC_STEP,                  0xE42 , BIT5, BIT0},
   {CFG_FAST_S2_LIMIT_MAX_ADJ_STEP_ENA,        0xE47 , BIT6, BIT6},
   {CFG_FAST_S2_TO_S2A_MASK,                   0xE48 , BIT3, BIT3},
   {CFG_FAST_S2_TO_S2B_MASK,                   0xE48 , BIT1, BIT1},
   {CFG_FAST_S2A_INC_STEP,                     0xE47 , BIT2, BIT0},
   {CFG_FAST_S2A_EXIT_COUNTER,                 0xE44 , BIT7, BIT0},
   {CFG_FAST_S2B_EXIT_COUNTER,                 0xE43 , BIT7, BIT0},
   {CFG_FAST_S2B_TO_S2A_MASK,                  0xE48 , BIT0, BIT0},
   {CFG_FAST_S3_OVERRANGE_COUNTER,             0xE45 , BIT7, BIT0},
   {CFG_FAST_S3_CONFIRM_COUNTER,               0xE46 , BIT7, BIT0},
   {CFG_FAST_S3_DEC_STEP,                      0xE47 , BIT5, BIT3},
   {CFG_FAST_S3_TO_S2A_MASK,                   0xE48 , BIT2, BIT2},
   {CFG_FAST_S4_AVP_MEAS_NUM,                  0xE48 , BIT7, BIT4},
   {CFG_FAST_UNLOCK_MODE_ENERGY_LOST,          0xE49 , BIT7, BIT6},
   {CFG_FAST_UNLOCK_MODE_EXIST_RX,             0xE49 , BIT5, BIT4},
   {CFG_FAST_UNLOCK_MODE_PIN_ENA,              0xE49 , BIT3, BIT2},
   {CFG_FAST_UNLOCK_MODE_SPI,                  0xE49 , BIT1, BIT0},
   {CFG_FAST_SET_GAIN_BURST_START_SEL,         0xE4A , BIT4, BIT4},
   {CFG_FAST_OPT_GAIN_OFFSET,                  0xE4A , BIT3, BIT0},
   {CFG_FAST_DONT_UNLOCK_LMT_PDT_OVERLOAD,     0xE4B , BIT6, BIT6},
   {CFG_FAST_DONT_UNLOCK_ADC_PDT_OVERLOAD_LG,  0xE4B , BIT5, BIT5},
   {CFG_FAST_DONT_UNLOCK_LMT_PDT_UNDERLOAD,    0xE4B , BIT4, BIT4},
   {CFG_FAST_DONT_UNLOCK_ADC_PDT_UNDERLOAD,    0xE4B , BIT3, BIT3},
   {CFG_FAST_DONT_UNLOCK_ENERGY_LOST,          0xE4B , BIT2, BIT2},
   {CFG_FAST_DONT_UNLOCK_ENERGY_BOOST,         0xE4B , BIT1, BIT1},
   {CFG_FAST_DONT_UNLOCK_PIN_AGC_ENA,          0xE4B , BIT0, BIT0},
   {CFG_FAST_ENERGY_LOST_THRESHOLD_DB,         0xE4C , BIT5, BIT0},
   {CFG_FAST_ENERGY_BOOST_THRESHOLD_DB,        0xE4D , BIT5, BIT0},
   {CFG_FAST_ENERGY_CHANGE_EXIT_COUNTER,       0xE4E , BIT7, BIT0},
   {CFG_FAST_GAIN_LOCK_HOLD_TIME,              0xE4F , BIT7, BIT0},
   {CFG_MGC_MODE,                              0xE53 , BIT0, BIT0},
   {CFG_MGC_ADJ_GAIN_POS_AUTO,                 0xE53 , BIT2, BIT2},
   {CFG_MGC_ADJ_GAIN_POS_LMT,                  0xE53 , BIT1, BIT1},
   {CFG_MGC_INC_STEP,                          0xE54 , BIT5, BIT3},
   {CFG_MGC_DEC_STEP,                          0xE54 , BIT2, BIT0},

};

int8_t gc080x_rx_gctrl_para_set(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_para_enum  para, uint8_t set_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i,len,offset,val;
    offset = (chn == TRX_CHN1)? 0x00 : 0x80;
    len = sizeof(g_gctrl_para_set) / sizeof(struct gctrl_para_set);
    for (i = 0; i < len; i++)
    {
        if(g_gctrl_para_set[i].para_e == para)
        {
            hal_spi_bits_set(dev_handle, g_gctrl_para_set[i].reg + offset, set_val, g_gctrl_para_set[i].high_bit, g_gctrl_para_set[i].low_bit);
            val = 0;
            break;
        }
        else
        {
            val = -1;
        }
    }
    if (val != 0)
    {
        ERROR_HANDLE("invalid input ");
    }
    FUNC_QUIT();
   return val;
}

int8_t gc080x_rx_gctrl_para_get(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_para_enum  para, uint8_t *para_val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t i,len,offset,val;
    uint8_t value;
    offset = (chn == TRX_CHN1)? 0x00 : 0x80;
    len = sizeof(g_gctrl_para_set) / sizeof(struct gctrl_para_set);
    for (i = 0; i < len; i++)
    {
        if(g_gctrl_para_set[i].para_e == para)
        {
            value = hal_spi_bits_get ( dev_handle ,  g_gctrl_para_set[i].reg + offset , g_gctrl_para_set[i].high_bit, g_gctrl_para_set[i].low_bit);
            *para_val = value;
            val = 0;
            break;
        }
        else
        {
            val = -1;
        }
    }
    if (val != 0)
    {
        ERROR_HANDLE("invalid input ");
    }
    FUNC_QUIT();
    return val;
}

int8_t gc080x_rx_gctrl_tsu_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_setup_delay_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t cfg_init_setting_delay = cfg->cfg_init_setting_delay & 0x7F;
    uint8_t cfg_pdt_setting_delay  = cfg->cfg_pdt_setting_delay & 0xFF;
    uint8_t cfg_hbf_setting_delay  = cfg->cfg_hbf_setting_delay & 0xFF;
    gc080x_spi_set(dev_handle, 0xE00 + addr_ofst, cfg_init_setting_delay);
    gc080x_spi_set(dev_handle, 0xE01 + addr_ofst, cfg_pdt_setting_delay);
    gc080x_spi_set(dev_handle, 0xE02 + addr_ofst, cfg_hbf_setting_delay);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_ext_lna_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_ext_lna_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    int8_t val;
    // add local reg value
    val = gc080x_spi_get(dev_handle,0xE03 + addr_ofst);
    val = BITS_SET(cfg->cfg_split_ext_lna_force_ena  ,val,BIT7,BIT7);
    val = BITS_SET(cfg->cfg_split_ext_lna_force_index,val,BIT6,BIT6);
    val = BITS_SET(cfg->cfg_split_ext_lna_ena        ,val,BIT5,BIT5);
    val = BITS_SET(cfg->cfg_split_ext_lna_db         ,val,BIT4,BIT0);
    gc080x_spi_set(dev_handle, 0xE03 + addr_ofst, val);

    val = gc080x_spi_get(dev_handle, 0xE04 + addr_ofst);
    val = BITS_SET(cfg->cfg_split_ext_lna_polarity   ,val,BIT7,BIT7);
    val = BITS_SET(cfg->cfg_split_ext_lna_inc_th     ,val,BIT5,BIT0);
    gc080x_spi_set(dev_handle, 0xE04 + addr_ofst, val);

    val = BITS_SET(cfg->cfg_split_ext_lna_dec_th     ,val,BIT5,BIT0);
    gc080x_spi_set(dev_handle, 0xE05 + addr_ofst, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_full_table_content_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t addr, uint8_t data)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    gc080x_spi_set(dev_handle, 0xE07 + addr_ofst, addr<<1);
    gc080x_spi_set(dev_handle, 0xE08 + addr_ofst, data);
    gc080x_spi_set(dev_handle, 0xE07 + addr_ofst, (addr<<1)|0x1);
    gc080x_spi_set(dev_handle, 0xE07 + addr_ofst, (addr<<1));

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_full_table_max_index_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    gc080x_spi_set(dev_handle, 0xE0B + addr_ofst, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_full_table_init_index_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    gc080x_spi_set(dev_handle, 0xE2A + addr_ofst, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_full_table_content_rpt(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t addr, uint8_t *data)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;

    val = addr<<1 | 0x1;
    gc080x_spi_set(dev_handle, 0xE09 + addr_ofst, val);
    val = addr<<1 ;
    gc080x_spi_set(dev_handle, 0xE09 + addr_ofst, val);

    *data = gc080x_spi_get(dev_handle, 0xE0A + addr_ofst);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_full_table_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_full_table_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t addr;
    uint8_t lmt_index;
    uint8_t lpf_index;
    uint8_t val;
    if(cfg->content == NULL)
    {
        for (addr = 0; addr <= cfg->max_index; addr++)
        {
            lmt_index = (addr / 6);
            lmt_index = (lmt_index > 5) ? 5 : lmt_index;
            lpf_index = addr - 6 * lmt_index;
            val = (lmt_index << 4) + lpf_index;
            gc080x_rx_gctrl_full_table_content_set(dev_handle, chn, addr, val);
        }
    }
    else
    {
        for (addr = 0; addr <= cfg->max_index; addr++)
        {
            val = cfg->content[addr];
            gc080x_rx_gctrl_full_table_content_set(dev_handle, chn, addr, val);
        }
    }
    gc080x_rx_gctrl_full_table_max_index_cfg(dev_handle, chn, cfg->max_index);
    gc080x_rx_gctrl_full_table_init_index_cfg(dev_handle, chn, cfg->init_index); //set the defult gain
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_split_table_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_table_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    uint32_t addr;

    uint8_t cfg_split_lna_index_limit = cfg->cfg_split_lna_index_limit & 0x1;
    uint8_t cfg_split_lmt_index_limit = cfg->cfg_split_lmt_index_limit & 0x7;
    uint8_t cfg_split_init_lna_index  = cfg->cfg_split_init_lna_index  & 0x1;
    uint8_t cfg_split_init_lmt_index  = cfg->cfg_split_init_lmt_index  & 0x7;
    uint8_t cfg_split_init_lpf_index  = cfg->cfg_split_init_lpf_index  & 0xF;

    addr = 0xE06 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);// add
    val = (val & 0xF0) | (cfg_split_lna_index_limit << 3) | (cfg_split_lmt_index_limit);
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE28 + addr_ofst;
    val =
        (cfg_split_init_lna_index << 7) | (cfg_split_init_lmt_index << 4) |
        cfg_split_init_lpf_index;
    gc080x_spi_set(dev_handle, addr, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_dig_gain_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e gctrl_mode, gctrl_dagc_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val,cfg_digital_gain_ena, cfg_digital_max_index,cfg_digital_init_index;
    uint32_t addr;

    if(gctrl_mode == FAST_ATTACK)
    {
        cfg_digital_gain_ena    = 0x01;
        cfg_digital_max_index   = 0x00;
        cfg_digital_init_index  = 0x00;
    }
    else
    {
        cfg_digital_gain_ena    = cfg->cfg_digital_gain_ena   &0x01;
        cfg_digital_max_index   = cfg->cfg_digital_max_index  &0xff;
        cfg_digital_init_index  = cfg->cfg_digital_init_index &0xff;
    }

    addr = 0xE27 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    val = BITS_SET(cfg_digital_gain_ena,val,BIT3,BIT3);
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE0C + addr_ofst;
    gc080x_spi_set(dev_handle, addr, cfg_digital_max_index);

    addr = 0xE29 + addr_ofst;
    gc080x_spi_set(dev_handle, addr, cfg_digital_init_index);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_hbf_lpwr_det_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_hbf_low_pwr_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint32_t addr;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;

    uint8_t cfg_hbf_low_pwr_meas_num = cfg->cfg_hbf_low_pwr_meas_num & 0x7;
    uint8_t cfg_hbf_low_pwr_mask = (~(cfg->cfg_hbf_low_pwr_ena & 0x1)) & 0x1;
    uint8_t cfg_hbf_low_pwr_th = cfg->cfg_hbf_low_pwr_th & 0x7F;

    addr = 0xE0E + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    if (cfg_hbf_low_pwr_mask == 1)
    {
        val = (val & 0xF3) | 0x0C;
        gc080x_spi_set(dev_handle, addr, val);
    }
    else
    {
        val = (val & 0xF3);
        gc080x_spi_set(dev_handle, addr, val);

        addr = 0xE25 + addr_ofst;
        val = gc080x_spi_get(dev_handle, addr);
        val = (val & 0x8F) | ((cfg_hbf_low_pwr_meas_num) << 4);
        gc080x_spi_set(dev_handle, addr, val);

        addr = 0xE24 + addr_ofst;
        if (cfg_hbf_low_pwr_meas_num != 0)
        {
            val = cfg_hbf_low_pwr_meas_num + (1 << (cfg_hbf_low_pwr_meas_num - 1));
        }
        else
        {
            val = 3;
        }
        gc080x_spi_set(dev_handle, addr, val);

        addr = 0xE23 + addr_ofst;
        val = cfg_hbf_low_pwr_th;
        gc080x_spi_set(dev_handle, addr, val);
   }
   FUNC_QUIT();
   return 0;

}

int8_t gc080x_rx_gctrl_hbf_pwr_meas_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_hbf_pwr_meas_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    uint32_t addr;

    uint8_t cfg_hbf_avp_mask = (~(cfg->cfg_hbf_avp_ena & 0x1)) & 0x1;
    uint8_t cfg_hbf_avp_meas_num = cfg->cfg_hbf_avp_meas_num & 0xf;

    addr = 0xE0E + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    val = (val & 0xFE) | cfg_hbf_avp_mask;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE25 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    val = (val & 0xF0) | cfg_hbf_avp_meas_num;
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_hbf_ovf_det_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_hbf_ovf_det_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    uint32_t addr;
    uint8_t cfg_hbf_ovf_mask = (~(cfg->cfg_hbf_ovf_ena & 0x1)) & 0x1;
    uint8_t cfg_hbf_ovf_exceed_threshold = (cfg->cfg_hbf_ovf_exceed_threshold) & 0xFF;

    addr = 0xE0E + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    val = (val & 0xFD) | (cfg_hbf_ovf_mask << 1);
    gc080x_spi_set(dev_handle, addr, val);

    if (cfg_hbf_ovf_mask == 0)
    {
        addr = 0xE22 + addr_ofst;
        gc080x_spi_set(dev_handle, addr, cfg_hbf_ovf_exceed_threshold);
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_lmt_pdt_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_lmt_peak_det_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    uint8_t cfg_lmt_overload_mask = (~(cfg->cfg_lmt_overload_ena & 0x1)) & 0x1;
    uint8_t cfg_lmt_prevent_inc_mask = (~(cfg->cfg_lmt_prevent_inc_ena & 0x1)) & 0x1;
    uint8_t cfg_lmt_underload_mask = (~(cfg->cfg_lmt_underload_ena & 0x1)) & 0x1;

    val = gc080x_spi_get(dev_handle, 0xE0D + addr_ofst);
    val = BITS_SET(cfg_lmt_underload_mask  ,val, BIT0,BIT0);
    val = BITS_SET(cfg_lmt_prevent_inc_mask,val, BIT1,BIT1);
    val = BITS_SET(cfg_lmt_overload_mask   ,val, BIT2,BIT2);
    gc080x_spi_set(dev_handle, 0xE0D + addr_ofst, val);
    gc080x_spi_set(dev_handle, 0xE10 + addr_ofst, cfg->cfg_lmt_overload_threshold);
    gc080x_spi_set(dev_handle, 0xE11 + addr_ofst, cfg->cfg_lmt_prevent_inc_threshold);
    gc080x_spi_set(dev_handle, 0xE12 + addr_ofst, cfg->cfg_lmt_underload_threshold);
    gc080x_spi_set(dev_handle, 0xE13 + addr_ofst, cfg->cfg_lmt_overload_exceed_counter);
    gc080x_spi_set(dev_handle, 0xE14 + addr_ofst, cfg->cfg_lmt_prevent_exceed_counter);
    gc080x_spi_set(dev_handle, 0xE15 + addr_ofst, cfg->cfg_lmt_underload_exceed_counter);

    val = (cfg->cfg_lmt_overload_power_coeff<<3) | (cfg->cfg_lmt_underload_power_coeff);
    gc080x_spi_set(dev_handle, 0xE16 + addr_ofst, val);

    gc080x_rx_gctrl_ana_peak_detect_ena(dev_handle, chn);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_adc_pdt_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_adc_peak_det_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    uint8_t cfg_adc_overload_lg_mask = (~(cfg->cfg_adc_overload_lg_ena & 0x1)) & 0x1;
    uint8_t cfg_adc_overload_sm_mask = (~(cfg->cfg_adc_overload_sm_ena & 0x1)) & 0x1;
    uint8_t cfg_adc_prevent_inc_mask = (~(cfg->cfg_adc_prevent_inc_ena & 0x1)) & 0x1;
    uint8_t cfg_adc_underload_mask = (~(cfg->cfg_adc_underload_ena & 0x1)) & 0x1;

    val = gc080x_spi_get(dev_handle, 0xE0D + addr_ofst);
    // val = BITS_SET(cfg_adc_overload_lg_mask,val,BIT3,BIT3);
    // val = BITS_SET(cfg_adc_overload_sm_mask,val,BIT2,BIT2);
    // val = BITS_SET(cfg_adc_prevent_inc_mask,val,BIT1,BIT1);
    // val = BITS_SET(cfg_adc_underload_mask  ,val,BIT0,BIT0);
    val = BITS_SET(cfg_adc_overload_lg_mask,val,BIT6,BIT6);
    val = BITS_SET(cfg_adc_overload_sm_mask,val,BIT5,BIT5);
    val = BITS_SET(cfg_adc_prevent_inc_mask,val,BIT4,BIT4);
    val = BITS_SET(cfg_adc_underload_mask  ,val,BIT3,BIT3);
    gc080x_spi_set(dev_handle, 0xE0D + addr_ofst, val);

    gc080x_spi_set(dev_handle, 0xE19 + addr_ofst, cfg->cfg_adc_overload_lg_threshold     );
    gc080x_spi_set(dev_handle, 0xE1A + addr_ofst, cfg->cfg_adc_overload_sm_threshold     );
    gc080x_spi_set(dev_handle, 0xE1B + addr_ofst, cfg->cfg_adc_prevent_inc_threshold     );
    gc080x_spi_set(dev_handle, 0xE1C + addr_ofst, cfg->cfg_adc_underload_threshold       );
    gc080x_spi_set(dev_handle, 0xE1D + addr_ofst, cfg->cfg_adc_overload_lg_exceed_counter);
    gc080x_spi_set(dev_handle, 0xE1E + addr_ofst, cfg->cfg_adc_overload_sm_exceed_counter);
    gc080x_spi_set(dev_handle, 0xE1F + addr_ofst, cfg->cfg_adc_prevent_inc_exceed_counter);
    gc080x_spi_set(dev_handle, 0xE20 + addr_ofst, cfg->cfg_adc_underload_exceed_counter  );

    val = (cfg->cfg_adc_overload_power_coeff<<3)|(cfg->cfg_adc_underload_power_coeff);
    gc080x_spi_set(dev_handle, 0xE21 + addr_ofst, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_basic_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_basic_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    //add local reg value
    val = gc080x_spi_get(dev_handle, 0xE27 + addr_ofst);
    val = BITS_SET((cfg->cfg_gain_table_mode==RX_GCTRL_SPLIT_TABLE)?0x1:0x0,val,2,2);
    val = BITS_SET((PIN_GAIN_CHANGE_INCLUDE_DIG                   )        ,val,4,4);
    val = BITS_SET((cfg->cfg_agc_mode                             )        ,val,1,0);

    gc080x_spi_set(dev_handle, 0xE27 + addr_ofst, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_slow_agc_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_slow_agc_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;
    // add local reg value
    val  = (cfg->cfg_slow_hbf_overflow_quick_resp   <<7)|
           (cfg->cfg_slow_lmt_overload_quick_resp   <<6)|
           (cfg->cfg_slow_lmt_underload_quick_resp  <<5)|
           (cfg->cfg_slow_adc_overload_lg_quick_resp<<4)|
           (cfg->cfg_slow_adc_overload_sm_quick_resp<<3)|
           (cfg->cfg_slow_adc_underload_quick_resp  <<2)|
           (cfg->cfg_slow_pdt_clear_mode            <<1)|
           (cfg->cfg_slow_gain_update_mode_ena   <<0);
    gc080x_spi_set(dev_handle, 0xE2B + addr_ofst, val);
    gc080x_spi_set(dev_handle, 0xE2D + addr_ofst,
                      (cfg->cfg_slow_gain_update_counter) & 0xff);
    gc080x_spi_set(dev_handle, 0xE2C + addr_ofst,
                      (cfg->cfg_slow_gain_update_counter >> 8) & 0xff);
    gc080x_spi_set(dev_handle, 0xE3A + addr_ofst,
                      (cfg->cfg_slow_gain_update_counter >> 16) & 0xff);

    val = (cfg->cfg_slow_full_lmt_overload_step <<4) | cfg->cfg_slow_full_lmt_underload_step ;
    gc080x_spi_set(dev_handle, 0xE2E + addr_ofst, val);

    val = (cfg->cfg_slow_full_adc_overload_step <<4) | cfg->cfg_slow_full_adc_underload_step ;
    gc080x_spi_set(dev_handle, 0xE2F + addr_ofst, val);

    val = ( cfg->cfg_slow_calc_time             <<4) | cfg->cfg_slow_full_hbf_overflow_step ;
    gc080x_spi_set(dev_handle, 0xE30 + addr_ofst, val);

    val = (cfg->cfg_slow_pin_sync_ena       <<7    ) |
          (cfg->cfg_slow_outter_high_step   <<3    ) |
          (cfg->cfg_slow_inner_high_step           );
    gc080x_spi_set(dev_handle, 0xE31 + addr_ofst, val);

    val = (cfg->cfg_slow_outter_low_step    <<3    ) |
          (cfg->cfg_slow_inner_low_step            );
    gc080x_spi_set(dev_handle, 0xE32 + addr_ofst, val);

    val = (cfg->cfg_slow_split_lmt_dec_step<<6     ) |
          (cfg->cfg_slow_split_lpf_dec_step<<3     ) |
          (cfg->cfg_slow_split_dig_dec_step        );
    gc080x_spi_set(dev_handle, 0xE33 + addr_ofst, val);

    val = (cfg->cfg_slow_split_lmt_inc_step<<6) |
          (cfg->cfg_slow_split_lpf_inc_step<<3) ;
    gc080x_spi_set(dev_handle, 0xE34 + addr_ofst, val);

    gc080x_spi_set(dev_handle, 0xE35 + addr_ofst,
                      cfg->cfg_slow_outter_high_th + 3);
    gc080x_spi_set(dev_handle, 0xE36 + addr_ofst,
                      cfg->cfg_slow_outter_low_th  + 3);
    gc080x_spi_set(dev_handle, 0xE37 + addr_ofst,
                      cfg->cfg_slow_inner_high_th  + 3);
    gc080x_spi_set(dev_handle, 0xE38 + addr_ofst,
                      cfg->cfg_slow_inner_low_th   + 3);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_fast_agc_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_fast_agc_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint32_t addr;
    uint8_t val;

    addr = 0xE3C + addr_ofst;
    val = (cfg->cfg_fast_calc_time) & 0xf;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE3D + addr_ofst;
    val = cfg->cfg_fast_s1_exit_counter & 0xFF;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE3E + addr_ofst;
    val = (((cfg->cfg_fast_s1_full_large_dec_step & 0xF) << 4) |
           ((cfg->cfg_fast_s1_full_medium_dec_step & 0x7) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE3F + addr_ofst;
    val = (((cfg->cfg_fast_s1_split_lpf_dec_step & 0x7) << 5) |
           ((cfg->cfg_fast_s1_split_lmt_dec_step & 0x3) << 3) |
           ((cfg->cfg_fast_s1_full_small_dec_step & 0x7) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE40 + addr_ofst;
    val = (((cfg->cfg_fast_s2_adjustment_method & 0x3) << 3) |
          ((cfg->cfg_fast_s1_split_dig_dec_step & 0x7) << 0)
       );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE41 + addr_ofst;
    val = (((cfg->cfg_fast_s2_lock_power_target & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE42 + addr_ofst;
    val = (((cfg->cfg_fast_s2_max_inc_step & 0x3F) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE43 + addr_ofst;
    val = (((cfg->cfg_fast_s2b_exit_counter & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE44 + addr_ofst;
    val = (((cfg->cfg_fast_s2a_exit_counter & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE45 + addr_ofst;
    val = (((cfg->cfg_fast_s3_overrange_counter & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE46 + addr_ofst;
    val = (((cfg->cfg_fast_s3_confirm_counter & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE47 + addr_ofst;
    val = (((cfg->cfg_fast_s2_limit_max_adj_step_ena & 0x1) << 6) |
           ((cfg->cfg_fast_s3_dec_step & 0x7) << 3) | ((cfg->cfg_fast_s2a_inc_step & 0x7) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE48 + addr_ofst;
    val = (((cfg->cfg_fast_s4_avp_meas_num          & 0xF) << 4) |
           ((cfg->cfg_fast_s2_to_s2a_mask           & 0x1) << 3) |
           ((cfg->cfg_fast_s3_to_s2a_mask           & 0x1) << 2) |
           ((cfg->cfg_fast_s2_to_s2b_mask           & 0x1) << 1) |
           ((cfg->cfg_fast_s2b_to_s2a_mask          & 0x1) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE49 + addr_ofst;
    val = (((cfg->cfg_fast_unlock_mode_energy_lost  & 0x3) << 6) |
           ((cfg->cfg_fast_unlock_mode_exist_rx     & 0x3) << 4) |
           ((cfg->cfg_fast_unlock_mode_pin_ena      & 0x3) << 2) |
           ((cfg->cfg_fast_unlock_mode_spi          & 0x3) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE4A + addr_ofst;
    val = (((cfg->cfg_fast_set_gain_burst_start_sel & 0x1) << 4) |
           ((cfg->cfg_fast_opt_gain_offset          & 0xF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE4B + addr_ofst;
    val = (((cfg->cfg_fast_dont_unlock_lmt_pdt_overload    & 0x1) << 6) |
           ((cfg->cfg_fast_dont_unlock_adc_pdt_overload_lg & 0x1) << 5) |
           ((cfg->cfg_fast_dont_unlock_lmt_pdt_overload    & 0x1) << 4) |
           ((cfg->cfg_fast_dont_unlock_adc_pdt_underload   & 0x1) << 3) |
           ((cfg->cfg_fast_dont_unlock_energy_lost         & 0x1) << 2) |
           ((cfg->cfg_fast_dont_unlock_energy_boost        & 0x1) << 1) |
           ((cfg->cfg_fast_dont_unlock_pin_agcena          & 0x1) << 0)
    );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE4C + addr_ofst;
    val = (((cfg->cfg_fast_energy_lost_threshold_db & 0x3F) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE4D + addr_ofst;
    val = (((cfg->cfg_fast_energy_boost_threshold_db & 0x3F) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE4E + addr_ofst;
    val = (((cfg->cfg_fast_energy_change_exit_counter & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE4F + addr_ofst;
    val = (((cfg->cfg_fast_gain_lock_hold_time & 0xFF) << 0)
        );
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_mgc_cfg(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_mgc_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val;

    val = (cfg->cfg_mgc_adj_gain_pos_auto<< 2)|
          (cfg->cfg_mgc_adj_gain_pos_lmt << 1)|
          (cfg->cfg_mgc_mode                 );

    gc080x_spi_set(dev_handle, 0xE53 + addr_ofst, val);
    val = (cfg->cfg_mgc_inc_step<<3) | cfg->cfg_mgc_dec_step;
    gc080x_spi_set(dev_handle, 0xE54 + addr_ofst, val);

   FUNC_QUIT();
   return 0;
}

int8_t gc080x_rx_gctrl_mgc_full_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t full_table_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val = full_table_index;
    uint32_t addr;

    addr = 0xE57 + addr_ofst;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE53 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);

    val = BITS_SET(1,val,7,7);
    gc080x_spi_set(dev_handle, addr, val);

    val = BITS_SET(0,val,7,7);
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_mgc_split_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint32_t addr;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;  
    addr = 0xE55 + addr_ofst;
    val = (cfg->lna_index << 7) | (cfg->lmt_index << 4) | cfg->lpf_index;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE53 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);

    val = ((val & 0x7f) | 0x80);
    gc080x_spi_set(dev_handle, addr, val);

    val = (val & 0x7f);
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;

}

int8_t gc080x_rx_gctrl_dig_gain_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t addr;
    uint32_t val;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    addr = 0xE27 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    val = BITS_SET(ena,val,3,3);
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_hbf_avp_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t addr;
    uint32_t val;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    addr = 0xE0E + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);
    val = BITS_SET((ena == 0?1:0),val,BIT1,BIT1);
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_mgc_dig_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t addr;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    gc080x_rx_gctrl_dig_gain_ena(dev_handle, chn, 1);

    addr = 0xE56 + addr_ofst;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE53 + addr_ofst;
    val = gc080x_spi_get(dev_handle, addr);

    val = ((val & 0x7f) | 0x80);
    gc080x_spi_set(dev_handle, addr, val);

    val = (val & 0x7f);
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;

}

int8_t gc080x_rx_gctrl_agc_full_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t full_tab_idx)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    uint8_t val = full_tab_idx;
    uint32_t addr;

    //     if (dev_handle->config->gain_table_mode != FULL_TBL)
    // {
    //     LOG_ERROR("%s in line %d REPORTED ERR for set full gain fail,gain table is split now !\n", __FUNCTION__,__LINE__);
    //     return GC080X_ERR_UNDEFINED ;
    // }

    addr = 0xE2A + addr_ofst;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE53 + addr_ofst;

    // write 1 + write 0 to make index work.
    val = 0x80;
    gc080x_spi_set(dev_handle, addr, val);

    val = 0x00;
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_agc_split_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint32_t addr;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;

    //     if (dev_handle->config->gain_table_mode != SPLIT_TBL)
    // {
    //     LOG_ERROR("%s in line %d REPORTED ERR for set split gain fail,gain table is full now !\n", __FUNCTION__, __LINE__);
    //     return GC080X_ERR_UNDEFINED;
    // }

    addr = 0xE28 + addr_ofst;
    val = (cfg->lna_index << 7) | (cfg->lmt_index << 4) | (cfg->lpf_index);
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE53 + addr_ofst;

    // write 1 + write 0 to make index work.
    val = 0x80;
    gc080x_spi_set(dev_handle, addr, val);

    val = 0x00;
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;

}

int8_t gc080x_rx_gctrl_agc_dig_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint32_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint32_t addr;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;

    addr = 0xE29 + addr_ofst;
    gc080x_spi_set(dev_handle, addr, val);

    addr = 0xE53 + addr_ofst;

    // write 1 + write 0 to make index work.
    val = 0x80;
    gc080x_spi_set(dev_handle, addr, val);

    val = 0x00;
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return 0;

}

int8_t gc080x_rx_gctrl_rpt(gc080x_handle_t dev_handle , trx_chn_e chn, gctrl_get_rpt_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;

    gc080x_rx_gctrl_rpt_act       (dev_handle, chn);

    val = gc080x_spi_get(dev_handle, 0xE68 + addr_ofst);
    rpt->split_gain.lna_index = BITS_GET(val, BIT7, BIT7);
    rpt->split_gain.lmt_index = BITS_GET(val, BIT6, BIT4);
    rpt->split_gain.lpf_index = BITS_GET(val, BIT3, BIT0);

    val = gc080x_spi_get(dev_handle, 0xE6A + addr_ofst);
    rpt->full_gain = val;

    val = gc080x_spi_get(dev_handle, 0xE64 + addr_ofst);
    rpt->adc_flg_overload_lg = BITS_GET(val, BIT3,BIT3);
    rpt->adc_flg_overload_sm = BITS_GET(val, BIT2,BIT2);
    rpt->lmt_flg_overload    = BITS_GET(val, BIT1,BIT1);
    rpt->hbf_flg_overflow    = BITS_GET(val, BIT0,BIT0);

    val = gc080x_spi_get(dev_handle, 0xE65 + addr_ofst);
    rpt->hbf_flg_low_power   = BITS_GET(val, BIT7,BIT7);
    rpt->adc_flg_prevent_inc = BITS_GET(val, BIT6,BIT6);
    rpt->lmt_flg_prevent_inc = BITS_GET(val, BIT5,BIT5);
    rpt->lmt_flg_underload   = BITS_GET(val, BIT4,BIT4);
    rpt->adc_flg_underload   = BITS_GET(val, BIT3,BIT3);

    rpt->lmt_pdt_value = (((uint16_t)BITS_GET       (val, BIT1, BIT0          ))<<8) +
                         (((uint16_t)gc080x_spi_get(dev_handle, 0xE66 + addr_ofst   ))   );

    val = gc080x_spi_get(dev_handle, 0xE67 + addr_ofst);
    //rpt->hbf_avp = -1*((double)(val) - 6)/2;
    rpt->hbf_avp_0p5 = -1*((int8_t)val) + 6;
    rpt->dig_index   = gc080x_spi_get(dev_handle, 0xE69 + addr_ofst);//

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_split_gain_get(gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * split_gain)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    gc080x_rx_gctrl_rpt_act(dev_handle, chn);

    val = gc080x_spi_get(dev_handle, 0xE68 + addr_ofst);
    split_gain->lna_index = BITS_GET(val, BIT7, BIT7);
    split_gain->lmt_index = BITS_GET(val, BIT6, BIT4);
    split_gain->lpf_index = BITS_GET(val, BIT3, BIT0);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_full_gain_get             (gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t  *  full_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint8_t addr_ofst = (chn == TRX_CHN2)? 0x80 : 0;
    gc080x_rx_gctrl_rpt_act(dev_handle, chn);

    val = gc080x_spi_get(dev_handle, 0xE6A + addr_ofst);
    *full_index = val;

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_split_gain_set   (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e mode,   gctrl_split_gain_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==MANUAL_CTRL)
    {
        gc080x_rx_gctrl_mgc_split_gain_set ( dev_handle, chn, cfg);
    }
    else
    {
        gc080x_rx_gctrl_agc_split_gain_set(  dev_handle, chn, cfg);
    }

    FUNC_QUIT();
   return 0;
}

int8_t gc080x_rx_gctrl_full_gain_set  (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_mode_e mode, uint8_t         full_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if(mode==MANUAL_CTRL)
    {
        gc080x_rx_gctrl_mgc_full_gain_set(dev_handle,chn,full_index);
    }
    else
    {
        gc080x_rx_gctrl_agc_full_gain_set(dev_handle,chn,full_index);
    }
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_agc_init_gain_set(gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_cfg_t * gctrl_cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
   
    if(gctrl_cfg->basic.cfg_gain_table_mode == 0)
    {
        gc080x_rx_gctrl_agc_full_gain_set(dev_handle, chn, gctrl_cfg->gain_full.init_index);
    }
    else
    {
        gctrl_split_gain_t cfg;
        cfg.lna_index = 0;
        cfg.lmt_index = gctrl_cfg->gain_split.cfg_split_init_lmt_index;
        cfg.lpf_index = gctrl_cfg->gain_split.cfg_split_init_lpf_index;
        gc080x_rx_gctrl_agc_split_gain_set(dev_handle, chn, &cfg);
    } 

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_pdt_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t pdt_mask)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t offset = (chn == TRX_CHN1) ? 0x00 : 0x80 ;
    uint16_t reg_addr = 0xE0D;
    gc080x_spi_set(dev_handle, reg_addr + offset, pdt_mask);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_rx_gctrl_ana_peak_detect_ena(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
   uint32_t val;

   gc080x_testmux_clr(dev_handle);
   gc080x_spi_set(dev_handle, 0xD2E, 0x00);

   if (chn == TRX_CHN1)
   {
       gc080x_spi_set(dev_handle, 0x861, 0x30);
       gc080x_spi_set(dev_handle, 0x861, 0x00);
       gc080x_spi_set(dev_handle, 0x861, 0x00);
       gc080x_spi_set(dev_handle, 0x861, 0x00);
       gc080x_spi_set(dev_handle, 0x861, 0x30);
       gc080x_spi_set(dev_handle, 0x861, 0x71);
   }
   else
   {
       gc080x_spi_set(dev_handle, 0x86A, 0x30);
       gc080x_spi_set(dev_handle, 0x86A, 0x00);
       gc080x_spi_set(dev_handle, 0x86A, 0x00);
       gc080x_spi_set(dev_handle, 0x86A, 0x00);
       gc080x_spi_set(dev_handle, 0x86A, 0x30);
       gc080x_spi_set(dev_handle, 0x86A, 0x71);
   }

   if (chn == TRX_CHN1)
   {
       gc080x_spi_set(dev_handle, 0x860, 0x00);
       gc080x_spi_set(dev_handle, 0x865, 0x80);
       gc080x_spi_set(dev_handle, 0x865, 0x00);
   }
   else
   {
       gc080x_spi_set(dev_handle, 0x869, 0x00);
       gc080x_spi_set(dev_handle, 0x86E, 0x80);
       gc080x_spi_set(dev_handle, 0x86E, 0x00);
   }

   val = gc080x_spi_get(dev_handle, 0x82C);
   if (chn == TRX_CHN1)
   {
       val = (val & 0x7A) | 0x84;
   }
   else
   {
       val = (val & 0x97) | 0x48;
   }

   gc080x_spi_set(dev_handle, 0x82C, val);

   gc080x_spi_set(dev_handle, 0x835, 0x00);

   val = gc080x_spi_get(dev_handle, 0x843);
   if (chn == TRX_CHN1)
   {
       val = (val & 0xEC) | 0x12;
   }
   else
   {
       val = (val & 0xB3) | 0x48;
   }
   gc080x_spi_set(dev_handle, 0x843, val);

   val = 0x80;
   if (chn == TRX_CHN1)
   {
       val |= (0x10 | 0x02);
       gc080x_spi_set(dev_handle, 0x668, val);
   }
   else
   {
       val |= (0x20 | 0x02);
       gc080x_spi_set(dev_handle, 0x686, val);
   }

   gc080x_spi_set(dev_handle, 0xD35, 0x00);

   FUNC_QUIT();
   return 0;

}

void gc080x_rx_gctrl_pdt_conti(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t   val ;
    // 0x82C
    val = gc080x_spi_get(dev_handle, 0x82C);
    if (chn == TRX_CHN1)
    {
        val = (val & 0x7A) | 0x84;
    }
    else
    {
        val = (val & 0x97) | 0x48;
    }
    gc080x_spi_set(dev_handle, 0x82C, val);

    // 0x843
    val = gc080x_spi_get(dev_handle, 0x843);
    if (chn == TRX_CHN1)
    {
        val = (val & 0xEC) | 0x12;
    }
    else
    {
        val = (val & 0xB3) | 0x48;
    }
    gc080x_spi_set(dev_handle, 0x843, val);

    val = 0x80;
    if (chn == TRX_CHN1)
    {
        val |= (0x10 | 0x02);
        gc080x_spi_set(dev_handle, 0x668, val);
    }
    else
    {
        val |= (0x20 | 0x02);
        gc080x_spi_set(dev_handle, 0x686, val);
    }

    addr = chn==TRX_CHN1?0xE0D:0xE8D;
    val  = gc080x_spi_get(dev_handle,addr);
    val  = BITS_SET(0,val,BIT0,BIT0);
    gc080x_spi_set(dev_handle,addr,val);

    FUNC_QUIT();
}

void gc080x_rx_gctrl_pdt_pause(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val;
    addr = (chn==TRX_CHN1)?0xE0D:0xE8D;
    val  = gc080x_spi_get(dev_handle,addr);
    val  = BITS_SET(1,val,BIT0,BIT0);
    gc080x_spi_set(dev_handle,addr,val);

    // 0x82C
    gc080x_spi_set(dev_handle, 0x82C, 0x00);

    // 0x843
    gc080x_spi_set(dev_handle, 0x843, 0x00);

    if (chn == TRX_CHN1)
    {
        gc080x_spi_set(dev_handle, 0x668, 0x02);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x686, val);
    }
    FUNC_QUIT();
}

int8_t gc080x_rx_gctrl_cfg_set(gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_cfg_t * gctrl_cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t addr;
    uint8_t gain_idx;
    gc080x_rx_gctrl_basic_cfg(dev_handle, chn, &gctrl_cfg->basic);
    gc080x_rx_gctrl_tsu_cfg  (dev_handle, chn, &gctrl_cfg->delay);

    if (gctrl_cfg->ext_lna.cfg_split_ext_lna_ena == 1)
    {
        gc080x_rx_gctrl_ext_lna_cfg(dev_handle, chn, &gctrl_cfg->ext_lna);
    }

    if (gctrl_cfg->basic.cfg_gain_table_mode == 0)
    {
        gc080x_rx_gctrl_full_table_cfg(dev_handle, chn, &gctrl_cfg->gain_full);       
        for (addr = 0; addr <= gctrl_cfg->gain_full.max_index; addr++)
        {
            gc080x_rx_gctrl_full_table_content_rpt(dev_handle, chn, addr, &gain_idx);
        }       
    }

    else
    {
        gc080x_rx_gctrl_split_table_cfg(dev_handle, chn, &gctrl_cfg->gain_split);
    }

    gc080x_rx_gctrl_lmt_pdt_cfg(dev_handle, chn, &gctrl_cfg->lmt_pdt);
    gc080x_rx_gctrl_adc_pdt_cfg(dev_handle, chn, &gctrl_cfg->adc_pdt);
    gc080x_rx_gctrl_hbf_pwr_meas_cfg(dev_handle, chn, &gctrl_cfg->hbf_pwr);
    gc080x_rx_gctrl_hbf_lpwr_det_cfg(dev_handle, chn, &gctrl_cfg->hbf_lpwr);
    gc080x_rx_gctrl_dig_gain_cfg(dev_handle, chn, gctrl_cfg->basic.cfg_agc_mode, &gctrl_cfg->gain_digital);
    gc080x_rx_gctrl_hbf_ovf_det_cfg(dev_handle, chn, &gctrl_cfg->hbf_ovf);

    if (gctrl_cfg->basic.cfg_agc_mode == 0)
    {
        gc080x_rx_gctrl_mgc_cfg(dev_handle, chn, &gctrl_cfg->mgc);
    }
    else if (gctrl_cfg->basic.cfg_agc_mode == 1)
    {
        gc080x_rx_gctrl_slow_agc_cfg(dev_handle, chn, &gctrl_cfg->agc_slow);   
        gc080x_rx_gctrl_agc_init_gain_set(dev_handle, chn, gctrl_cfg      );
    }
    else if (gctrl_cfg->basic.cfg_agc_mode == 2)
    {
        gc080x_rx_gctrl_fast_agc_cfg(dev_handle, chn, &gctrl_cfg->agc_fast);
        gc080x_rx_gctrl_agc_init_gain_set(dev_handle, chn, gctrl_cfg      );
    }
    gc080x_rx_pdet_ena(dev_handle,chn,(auxadc_sel_e)chn,ENA_ON);

    FUNC_QUIT();
    return 0;
}

void gc080x_rx_gctrl_default_cfg_set(  rx_gctrl_mode_e gctrl_mode, rx_gctrl_table_e table_mode , rx_gctrl_cfg_t * gctrl_cfg )
{
   //int8_t          i;
   //uint8_t lmt_index;
   //uint8_t lpf_index;

   gctrl_cfg->basic.cfg_agc_mode                                   = gctrl_mode     ;
   gctrl_cfg->basic.cfg_gain_table_mode                            = table_mode     ;
   gctrl_cfg->delay.cfg_init_setting_delay                         = 30             ;
   gctrl_cfg->delay.cfg_pdt_setting_delay                          = 20             ;
   gctrl_cfg->delay.cfg_hbf_setting_delay                          = 128            ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_ena                        = 0              ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_db                         = 22             ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_polarity                   = 0              ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_inc_th                     = 22             ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_dec_th                     = 18             ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_force_ena                  = 0              ;
   gctrl_cfg->ext_lna.cfg_split_ext_lna_force_index                = 0              ;

   // Full gain table setting
   gctrl_cfg->gain_full.max_index                                  = 42             ;
   gctrl_cfg->gain_full.init_index                                 = 42             ;
   gctrl_cfg->gain_full.content                                    = NULL           ;

   // SPLIT GAIN TABLE setting
   gctrl_cfg->gain_split.cfg_split_lmt_index_limit                 = 5              ;
   gctrl_cfg->gain_split.cfg_split_lna_index_limit                 = 0              ;
   gctrl_cfg->gain_split.cfg_split_init_lna_index                  = 0              ;
   gctrl_cfg->gain_split.cfg_split_init_lmt_index                  = 5              ;
   gctrl_cfg->gain_split.cfg_split_init_lpf_index                  = 12             ;

   // DIGITAL AGC setting
   if (gctrl_cfg->basic.cfg_agc_mode == 2)
   {
       gctrl_cfg->gain_digital.cfg_digital_gain_ena                = 1              ;
       gctrl_cfg->gain_digital.cfg_digital_init_index              = 0              ;
       gctrl_cfg->gain_digital.cfg_digital_max_index               = 0              ;
   }
   else
   {
       gctrl_cfg->gain_digital.cfg_digital_gain_ena                = 0              ;
       gctrl_cfg->gain_digital.cfg_digital_init_index              = 0              ;
       gctrl_cfg->gain_digital.cfg_digital_max_index               = 200            ;
   }

   // LMT peak dectector
   gctrl_cfg->lmt_pdt.cfg_lmt_setting_counter                      = 2              ;
   gctrl_cfg->lmt_pdt.cfg_lmt_overload_ena                         = 1              ;
   gctrl_cfg->lmt_pdt.cfg_lmt_prevent_inc_ena                      = 0              ;
   gctrl_cfg->lmt_pdt.cfg_lmt_underload_ena                        = 0              ;
   gctrl_cfg->lmt_pdt.cfg_lmt_overload_threshold                   = _fn_dbfs_to_lmt_thr(-3)        ;
   gctrl_cfg->lmt_pdt.cfg_lmt_prevent_inc_threshold                = _fn_dbfs_to_lmt_thr(-6)        ;
   gctrl_cfg->lmt_pdt.cfg_lmt_underload_threshold                  = _fn_dbfs_to_lmt_thr(-30)       ;
   gctrl_cfg->lmt_pdt.cfg_lmt_overload_exceed_counter              = 20             ;
   gctrl_cfg->lmt_pdt.cfg_lmt_prevent_exceed_counter               = 20             ;
   gctrl_cfg->lmt_pdt.cfg_lmt_underload_exceed_counter             = 255            ;
   gctrl_cfg->lmt_pdt.cfg_lmt_overload_power_coeff                 = 0              ;
   gctrl_cfg->lmt_pdt.cfg_lmt_underload_power_coeff                = 3              ;
   // ADC peak detector
   gctrl_cfg->adc_pdt.cfg_adc_overload_lg_ena                      = 1              ;
   gctrl_cfg->adc_pdt.cfg_adc_overload_sm_ena                      = 1              ;
   gctrl_cfg->adc_pdt.cfg_adc_prevent_inc_ena                      = 0              ;
   gctrl_cfg->adc_pdt.cfg_adc_underload_ena                        = 0              ;
   gctrl_cfg->adc_pdt.cfg_adc_overload_lg_threshold                = 250            ;
   gctrl_cfg->adc_pdt.cfg_adc_overload_sm_threshold                = 240            ;
   gctrl_cfg->adc_pdt.cfg_adc_prevent_inc_threshold                = 230            ;
   gctrl_cfg->adc_pdt.cfg_adc_underload_threshold                  = 20             ;
   gctrl_cfg->adc_pdt.cfg_adc_overload_lg_exceed_counter           = 250            ;
   gctrl_cfg->adc_pdt.cfg_adc_overload_sm_exceed_counter           = 250            ;
   gctrl_cfg->adc_pdt.cfg_adc_prevent_inc_exceed_counter           = 120            ;
   gctrl_cfg->adc_pdt.cfg_adc_underload_exceed_counter             = 255            ;
   gctrl_cfg->adc_pdt.cfg_adc_overload_power_coeff                 = 2              ;
   gctrl_cfg->adc_pdt.cfg_adc_underload_power_coeff                = 3              ;

   // HBF power measurement\low powr detector\digital overeflow detect
   gctrl_cfg->hbf_pwr.cfg_hbf_avp_ena                              = 1              ;
   gctrl_cfg->hbf_pwr.cfg_hbf_avp_meas_num                         = 10             ;
   gctrl_cfg->hbf_lpwr.cfg_hbf_low_pwr_ena                         = 0              ;
   gctrl_cfg->hbf_lpwr.cfg_hbf_low_pwr_th                          = 50             ;
   gctrl_cfg->hbf_lpwr.cfg_hbf_low_pwr_meas_num                    = 8              ;
   gctrl_cfg->hbf_ovf.cfg_hbf_ovf_ena                              = 0              ;
   gctrl_cfg->hbf_ovf.cfg_hbf_ovf_exceed_threshold                 = 20             ;

   // MGC default setting
   gctrl_cfg->mgc.cfg_mgc_mode                                     = 0              ;
   gctrl_cfg->mgc.cfg_mgc_inc_step                                 = 0              ;
   gctrl_cfg->mgc.cfg_mgc_dec_step                                 = 0              ;
   gctrl_cfg->mgc.cfg_mgc_adj_gain_pos_auto                        = 1              ;
   gctrl_cfg->mgc.cfg_mgc_adj_gain_pos_lmt                         = 0              ;

   // slow attack AGC default setting
   gctrl_cfg->agc_slow.cfg_slow_calc_time                          = 7              ;
   gctrl_cfg->agc_slow.cfg_slow_pin_sync_ena                       = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_pdt_clear_mode                     = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_hbf_overflow_quick_resp            = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_lmt_overload_quick_resp            = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_lmt_underload_quick_resp           = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_adc_overload_lg_quick_resp         = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_adc_overload_sm_quick_resp         = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_adc_underload_quick_resp           = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_gain_update_mode_ena               = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_gain_update_counter                = 307200         ;
   gctrl_cfg->agc_slow.cfg_slow_full_lmt_overload_step             = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_full_lmt_underload_step            = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_full_adc_overload_step             = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_full_adc_underload_step            = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_full_hbf_overflow_step             = 4              ;
   gctrl_cfg->agc_slow.cfg_slow_outter_high_step                   = 3              ;
   gctrl_cfg->agc_slow.cfg_slow_inner_high_step                    = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_inner_low_step                     = 1              ;
   gctrl_cfg->agc_slow.cfg_slow_outter_low_step                    = 3              ;
   gctrl_cfg->agc_slow.cfg_slow_split_lmt_dec_step                 = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_split_lpf_dec_step                 = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_split_dig_dec_step                 = 4              ;
   gctrl_cfg->agc_slow.cfg_slow_split_lmt_inc_step                 = 0              ;
   gctrl_cfg->agc_slow.cfg_slow_split_lpf_inc_step                 = 0              ;
   // set target  to -9 ~ -11 dBfs
   gctrl_cfg->agc_slow.cfg_slow_outter_high_th                     = 6              ;
   gctrl_cfg->agc_slow.cfg_slow_inner_high_th                      = 9              ;
   gctrl_cfg->agc_slow.cfg_slow_inner_low_th                       = 11             ;
   gctrl_cfg->agc_slow.cfg_slow_outter_low_th                      = 18             ;

   // fast attack AGC default setting
   gctrl_cfg->agc_fast.cfg_fast_calc_time                          = 8              ;
   gctrl_cfg->agc_fast.cfg_fast_s1_exit_counter                    = 50             ;
   gctrl_cfg->agc_fast.cfg_fast_s1_full_large_dec_step             = 6              ;
   gctrl_cfg->agc_fast.cfg_fast_s1_full_medium_dec_step            = 5              ;
   gctrl_cfg->agc_fast.cfg_fast_s1_full_small_dec_step             = 3              ;
   gctrl_cfg->agc_fast.cfg_fast_s1_split_lmt_dec_step              = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s1_split_lpf_dec_step              = 1              ;
   gctrl_cfg->agc_fast.cfg_fast_s1_split_dig_dec_step              = 1              ;
   gctrl_cfg->agc_fast.cfg_fast_s2_adjustment_method               = 2              ;
   gctrl_cfg->agc_fast.cfg_fast_s2_lock_power_target               = 24             ;     // 0.5dB / unit
   gctrl_cfg->agc_fast.cfg_fast_s2_max_inc_step                    = 50             ;
   gctrl_cfg->agc_fast.cfg_fast_s2_to_s2a_mask                     = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s2_limit_max_adj_step_ena          = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s2_to_s2b_mask                     = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s2a_exit_counter                   = 100            ;
   gctrl_cfg->agc_fast.cfg_fast_s2a_inc_step                       = 1              ;
   gctrl_cfg->agc_fast.cfg_fast_s2b_to_s2a_mask                    = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s2b_exit_counter                   = 100            ;
   gctrl_cfg->agc_fast.cfg_fast_s3_overrange_counter               = 10             ;
   gctrl_cfg->agc_fast.cfg_fast_s3_confirm_counter                 = 100             ;
   gctrl_cfg->agc_fast.cfg_fast_s3_dec_step                        = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s3_to_s2a_mask                     = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_s4_avp_meas_num                    = 15             ;
   gctrl_cfg->agc_fast.cfg_fast_unlock_mode_energy_lost            = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_unlock_mode_exist_rx               = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_unlock_mode_pin_ena                = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_unlock_mode_spi                    = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_set_gain_burst_start_sel           = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_opt_gain_offset                    = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_lmt_pdt_overload       = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_adc_pdt_overload_lg    = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_lmt_pdt_underload      = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_adc_pdt_underload      = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_energy_lost            = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_energy_boost           = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_dont_unlock_pin_agcena             = 0              ;
   gctrl_cfg->agc_fast.cfg_fast_energy_lost_threshold_db           = 4              ;
   gctrl_cfg->agc_fast.cfg_fast_energy_boost_threshold_db          = 4              ;
   gctrl_cfg->agc_fast.cfg_fast_energy_change_exit_counter         = 10              ;
   gctrl_cfg->agc_fast.cfg_fast_gain_lock_hold_time                = 0              ;

}

uint8_t _fn_dbfs_to_lmt_thr(int8_t dBFS_value )
{
   int8_t i;
   uint8_t lmt_threshold;
   uint8_t table[31] = {
       254, 253, 246, 231, 218, 207, 197, 190, 185, 178, 170,
       164, 160, 154, 152, 148, 146, 142, 141, 139, 137,
       134, 133, 133, 130, 129, 129, 129, 127, 127, 127
   };

   if (dBFS_value < 0)
   
       i = (-1 * dBFS_value) > 30 ? 30 : (-1 * dBFS_value);
   else
       i = 0;

   lmt_threshold = table[i];
   return lmt_threshold;
}

int8_t _fn_lmt_overload_thr_to_dbfs(uint16_t thr,int8_t *dbfs)
{
   uint8_t i;
   uint16_t table[31] = { 254, 253, 246, 231, 218, 207, 197, 190, 185, 178, 170,
       164, 160, 154, 152, 148, 146, 142, 141, 139, 137,
       134, 133, 133, 130, 129, 129, 129, 127, 127, 127
   };

   for (i = 0;i < 31; i++)
   {
       if(table[i] <= thr)
       {
          *dbfs = -1*i;
          break ;

       }

   }

   return 0;
}

int8_t gc080x_rx_gctrl_rpt_act(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
   uint8_t addr_ofst = (chn == TRX_CHN1) ? 0x00 : 0x80;

   gc080x_spi_set(dev_handle, 0xE63 + addr_ofst, 0x00);
   gc080x_spi_set(dev_handle, 0xE63 + addr_ofst, 0x80);
   gc080x_spi_set(dev_handle, 0xE63 + addr_ofst, 0x00);

   FUNC_QUIT();
   return 0;
}

int8_t gc080x_rx_gctrl_debug_buff_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t buf_ena , uint8_t buf_clr)
{
    FUNC_ENTER();
    FUNC_PRINT();
   uint8_t offset = (chn == TRX_CHN1) ? 0x00 : 0x80;
   uint8_t value;

   value = gc080x_spi_get(dev_handle, 0xE70 + offset);

   if (buf_clr == 0)
   {
       if  (buf_ena == 0)
       {
           value = value & 0x3f ;
           gc080x_spi_set(dev_handle, 0xE70 + offset, value);
       }
       else
       {
           value = ((value & 0x3f) | 0x80);
           gc080x_spi_set(dev_handle, 0xE70 + offset, value);
       }
   }
   else
   {
       if (buf_ena == 0)
       {
           value = ((value  & 0x7f) | 0x40 );
       }
       else
       {
           value = ((value & 0x3f) | 0x80);
           gc080x_spi_set(dev_handle, 0xE70 + offset, value);
           value = value | 0xc0;
           gc080x_spi_set(dev_handle, 0xE70 + offset, value);
           value = ((value & 0x3f) | 0x80);
           gc080x_spi_set(dev_handle, 0xE70 + offset, value);
       }
   }

   FUNC_QUIT();
   return 0;
}

int8_t gc080x_rx_gctrl_debug_buff_rpt(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t cfg_gctrl_mode, uint8_t cfg_gain_table_mode )
{
    FUNC_ENTER();
    FUNC_PRINT();
    
   uint8_t i,val, rec_lna_index,rec_lpf_index, rec_lmt_index;
   uint8_t gain_change_by_pdt, lmt_overload_flg_hold, lmt_prevent_inc_flg_hold, lmt_underload_flg_hold, adc_overload_lg_flg_hold;
   uint8_t adc_overload_sm_flg_hold, adc_prevent_inc_flg_hold, hbf_overflow_flg_hold;
   uint8_t rec_lmt_overload, rec_lmt_prevent_inc, rec_adc_overload_lg, rec_adc_overload_sm, rec_adc_prevent_inc;
   uint8_t rec_lmt_underload,rec_adc_underload,rec_hbf_low_power, rec_hbf_overflow;
   uint8_t fast_atk_state;
   uint8_t offset = (chn == TRX_CHN1) ? 0x00 : 0x80;

   for (i = 0; i < 16; i++ )
   {
       val = 0x80 +  15 - i;
       gc080x_spi_set(dev_handle, 0xE70 + offset, val );
       val = 0xA0 + 15 - i ;
       gc080x_spi_set(dev_handle, 0xE70 + offset, val);
       val = 0x80 + 15 -i;
       gc080x_spi_set(dev_handle, 0xE70 + offset, val);

       //rec_dig_index = gc080x_spi_get(dev_handle, 0xE6F);
       val           = gc080x_spi_get(dev_handle, 0xE6E + offset);

       rec_lna_index = BITS_GET(val, BIT7, BIT7);
       rec_lmt_index = BITS_GET(val, BIT6, BIT4);
       rec_lpf_index = BITS_GET(val, BIT3, BIT0);

       if ( cfg_gain_table_mode == 1 )
       {
           gc080x_print("cnt: %3d,lna_idx: %2d, lmt_idx: %2d, lpf_idx: %2d  ", i, rec_lna_index, rec_lmt_index, rec_lpf_index);
       }
       else if(cfg_gain_table_mode == 0)
       {
           gc080x_print("cnt: %3d , full_idx: %2d ", i, val);
       }
       else
       {
           gc080x_print("invalid gain table mode input,please input 0 0r 1 \n");
           FUNC_QUIT();
           return GC080X_ERR_PARA;
       }

       if( cfg_gctrl_mode == 1)
       {
           val = gc080x_spi_get(dev_handle, 0xE6D + offset);

           gain_change_by_pdt           = BITS_GET(val, 7 , 7);
           lmt_overload_flg_hold        = BITS_GET(val, 6 , 6);
           lmt_prevent_inc_flg_hold     = BITS_GET(val, 5 , 5);
           lmt_underload_flg_hold       = BITS_GET(val, 4 , 4);
           adc_overload_lg_flg_hold     = BITS_GET(val, 3 , 3);
           adc_overload_sm_flg_hold     = BITS_GET(val, 2 , 2);
           adc_prevent_inc_flg_hold     = BITS_GET(val, 1 , 1);
           hbf_overflow_flg_hold        = BITS_GET(val, 0 , 0);

           if (gain_change_by_pdt == 0)
           {
               gc080x_print("| gain_change_by_pdt:%2d, %2d, %-5d \n", gain_change_by_pdt,lmt_overload_flg_hold, BITS_GET(val,BIT5,BIT0));
           }
           else
           {
               gc080x_print("| gain_change_by_pdt: %2d, %2d, %2d, %2d, %2d, %2d, %2d, %2d \n",gain_change_by_pdt,
                       lmt_overload_flg_hold, lmt_prevent_inc_flg_hold,lmt_underload_flg_hold,
                        adc_overload_lg_flg_hold, adc_overload_sm_flg_hold, adc_prevent_inc_flg_hold, hbf_overflow_flg_hold);
           }

       }
       else if( cfg_gctrl_mode == 2)
       {
           val = gc080x_spi_get(dev_handle, 0xE6C + offset);

           fast_atk_state = BITS_GET(val, BIT2, BIT0);
           gc080x_print("|");
           if (fast_atk_state == 0)
           {
               gc080x_print("S0_IDLE\t|");

           }
           else if(fast_atk_state == 1)
           {
               gc080x_print("S1_GAIN_DEC\t|");

           }
           else if(fast_atk_state == 2)
           {
               gc080x_print("S2_GAIN_ADJ\t|");
           }
           else if(fast_atk_state == 3)
           {
               gc080x_print("S2a_GAIN_INC\t|");

           }
           else if(fast_atk_state == 4)
           {
               gc080x_print("S2b_EQ_GAIN\t|");
           }
           else if(fast_atk_state == 5)
           {
               gc080x_print("S3_CONFIRM \t|");
           }
           else
           {    gc080x_print("S4_LOCK\t|");
           }
           val = gc080x_spi_get(dev_handle, 0xE6D + offset);

           if (fast_atk_state == 2)
           {
               gc080x_print("avp: %.2f dbfs \n", (double)BITS_GET(val, BIT7, BIT2) );
           }

           else if(fast_atk_state == 3)
           {
               rec_lmt_underload     = BITS_GET(val, 6 , 6 );
               rec_lmt_prevent_inc   = BITS_GET(val, 5 , 5 );
               rec_adc_underload     = BITS_GET(val, 4 , 4 );
               rec_adc_prevent_inc   = BITS_GET(val, 3 , 3 );
               rec_hbf_low_power     = BITS_GET(val, 2 , 2 );

               gc080x_print("lmt_ul: %d,lmt_pre: %d, adc_ul: %d, adc_pre: %d, hbf_low: %d \n",
                       rec_lmt_underload, rec_lmt_prevent_inc, rec_adc_underload,
                       rec_adc_prevent_inc, rec_hbf_low_power);

           }
           else
           {
               rec_lmt_overload    = BITS_GET(val, 7 , 7);
               rec_lmt_prevent_inc = BITS_GET(val, 6 , 6);
               rec_adc_overload_lg = BITS_GET(val, 5 , 5);
               rec_adc_overload_sm = BITS_GET(val, 4 , 4);
               rec_adc_prevent_inc = BITS_GET(val, 3 , 3);
               rec_hbf_overflow    = BITS_GET(val, 2 , 2);

               gc080x_print("lmt_ol: %d, lmt_pre: %d, adc_ol_lg: %d, adc_ol_sm: %d, adc_pre: %d, hbf_of: %d \n",
                       rec_lmt_overload, rec_lmt_prevent_inc, rec_adc_overload_lg,
                       rec_adc_overload_sm, rec_adc_prevent_inc, rec_hbf_overflow);
           }
       }
       else
       {
           gc080x_print("invalid gctrl_mode input, please input 1 or 2 \n");
           FUNC_QUIT();
           return GC080X_ERR_PARA;
       }
   }

   FUNC_QUIT();
   return 0;
}
#else

void gc080x_rx_gctrl_default_cfg_set          (  rx_gctrl_mode_e gctrl_mode, rx_gctrl_table_e table_mode , rx_gctrl_cfg_t * gctrl_cfg )
{
    FUNC_ENTER();
    FUNC_PRINT();

    FUNC_QUIT();
}

int8_t gc080x_rx_gctrl_mgc_split_gain_set        (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t * split_gain)
{
    FUNC_ENTER();
    FUNC_PRINT();

    FUNC_QUIT();
}

int8_t gc080x_rx_gctrl_mgc_full_gain_set         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t full_table_index       )
{
    FUNC_ENTER();
    FUNC_PRINT();

    FUNC_QUIT();
}

int8_t gc080x_rx_gctrl_agc_full_gain_set         (gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t full_tab_inx           )
{
    FUNC_ENTER();
    FUNC_PRINT();

    FUNC_QUIT();
}

int8_t gc080x_rx_gctrl_agc_split_gain_set        (gc080x_handle_t dev_handle, trx_chn_e chn, gctrl_split_gain_t       * cfg )
{
    FUNC_ENTER();
    FUNC_PRINT();

    FUNC_QUIT();
}

int8_t gc080x_rx_gctrl_cfg_set                   (gc080x_handle_t dev_handle, trx_chn_e chn, rx_gctrl_cfg_t           * cfg )
{
    FUNC_ENTER();
    FUNC_PRINT();

    FUNC_QUIT();
}
#endif

void gc080x_rx_qec_rpt_init ( rpt_rx_iq_cal_t * p)
{
    //p->fiiq_real = 0x0000;
    //p->fiiq_imag = 0x0000;
    //memset(p->fdiq_coeff,0,sizeof(int16_t   )*32);
    //p->fdiq_coeff[16] = 0x4000;

    memset(p->mag_ratio ,0,sizeof(uint16_t  )*16);
    memset(p->phg_error ,0,sizeof(int16_t   )*16);

}

//static int8_t fn_rx_qec_fdiq_iqerr_interpo(int32_t * mag_ratio, int32_t * phg_error, uint8_t compen_num, int32_t mag_ratio_calc[32], int32_t phg_ratio_calc[32])
//{
//    uint8_t i;
//    int32_t mag_step;
//    int32_t phg_step;
//    if (compen_num >= 15 )
//        return GC080X_ERR_UNDEFINED;
//
//    for (i = 0; i < compen_num; i++)
//    {
//        mag_ratio_calc[i] = (int32_t) (((int64_t) mag_ratio[i] << 24ll) / ((int64_t) mag_ratio[0]));
//        phg_ratio_calc[i] = (phg_error[i]) - phg_error[0];
//    }
//    mag_ratio_calc[15] = (1 << 24);
//    phg_ratio_calc[15] = 0;
//    mag_step = ((1 << 24) - mag_ratio_calc[compen_num-1]) / (16 - compen_num );
//    phg_step = ((0      ) - phg_ratio_calc[compen_num-1]) / (16 - compen_num );
//    for (i = (compen_num ); i < 16; i++)
//    {
//        mag_ratio_calc[i] = mag_ratio_calc[i - 1] + mag_step;
//        phg_ratio_calc[i] = phg_ratio_calc[i - 1] + phg_step;
//    }
//    return 0;
//}

void gc080x_rx_qec_reg_vld_set(gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  data;

    addr = (((uint16_t)chn)<<11) | 0x203 ;
    data = 0x15;
    gc080x_spi_set(dev_handle,addr, data);

    data = 0x14;
    gc080x_spi_set(dev_handle,addr, data);

    FUNC_QUIT();
    return ;
}

void gc080x_rx_qec_fiiq_reg_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint16_t fiiq_real, uint16_t fiiq_imag)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  data;
    addr = (((uint16_t)chn)<<11) | 0x220 ;
    data = (uint8_t)((fiiq_real>>0) & 0xFF);
    gc080x_spi_set(dev_handle,addr,data);

    addr = (((uint16_t)chn)<<11) | 0x221 ;
    data = (uint8_t)((fiiq_real>>8) & 0xFF);
    gc080x_spi_set(dev_handle,addr,data);

    addr = (((uint16_t)chn)<<11) | 0x224 ;
    data = (uint8_t)((fiiq_imag>>0) & 0xFF);
    gc080x_spi_set(dev_handle,addr,data);

    addr = (((uint16_t)chn)<<11) | 0x225 ;
    data = (uint8_t)((fiiq_imag>>8) & 0xFF);
    gc080x_spi_set(dev_handle,addr,data);

    gc080x_rx_qec_reg_vld_set(dev_handle,chn);
    FUNC_QUIT();
    return ;
}

void gc080x_rx_qec_fiiq_reg_get ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint16_t * fiiq_real, uint16_t * fiiq_imag)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  data;
    addr = (((uint16_t)chn)<<11) | 0x220 ;
    data = gc080x_spi_get(dev_handle,addr);
    *fiiq_real = (uint16_t)data;

    addr = (((uint16_t)chn)<<11) | 0x221 ;
    data = gc080x_spi_get(dev_handle,addr);
    *fiiq_real = (((uint16_t)data)<<8) | *fiiq_real;

    addr = (((uint16_t)chn)<<11) | 0x224 ;
    data = gc080x_spi_get(dev_handle,addr);
    *fiiq_imag = (uint16_t)data;

    addr = (((uint16_t)chn)<<11) | 0x225 ;
    data = gc080x_spi_get(dev_handle,addr);
    *fiiq_imag = (((uint16_t)data)<<8) | *fiiq_imag;
    FUNC_QUIT();
    return ;
}

void gc080x_rx_qec_fdiq_reg_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,int16_t fdiq_coeff[32])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  data;
    uint8_t  tap_idx;
    for(tap_idx=0;tap_idx<32;tap_idx++)
    {
        addr = ((((uint16_t)chn)<<11) | 0x400) + (uint16_t)tap_idx*4 ;
        data = (uint8_t)(fdiq_coeff[tap_idx]&0xff);
        gc080x_spi_set(dev_handle,addr,data);
        addr = addr + 1;
        data = (uint8_t)((fdiq_coeff[tap_idx]>>8)&0xff);
        gc080x_spi_set(dev_handle,addr,data);
    }
    gc080x_rx_qec_reg_vld_set(dev_handle,chn);
    FUNC_QUIT();
    return;
}

void gc080x_rx_qec_fdiq_lut_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t bw_index ,int16_t fdiq_coeff[32])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val[4];
    uint8_t  tap_idx;
    for(tap_idx=0;tap_idx<16;tap_idx++)
    {
        addr = 344 + 512*((uint16_t)chn)+((uint16_t)bw_index)*16+ tap_idx;
        val[0] = (uint8_t)((fdiq_coeff[tap_idx*2+1]   )&0xFF);
        val[1] = (uint8_t)((fdiq_coeff[tap_idx*2+1]>>8)&0xFF);
        val[2] = (uint8_t)((fdiq_coeff[tap_idx*2  ]   )&0xFF);
        val[3] = (uint8_t)((fdiq_coeff[tap_idx*2  ]>>8)&0xFF);
        gc080x_lut_word_set(dev_handle,TXRX_IQ_LUT,addr,val);
    }
    FUNC_QUIT();
    return;
}

void gc080x_rx_qec_fdiq_lut_get ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t bw_index ,int16_t fdiq_coeff[32])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val[4];
    uint8_t  tap_idx;
    for(tap_idx=0;tap_idx<16;tap_idx++)
    {
        addr = 344 + 512*((uint16_t)chn)+((uint16_t)bw_index)*16+ tap_idx;
        gc080x_lut_word_get(dev_handle,TXRX_IQ_LUT,addr,val);
        fdiq_coeff[tap_idx*2+1] = (int16_t)(((uint16_t)val[0]) | (((uint16_t)val[1])<<8));
        fdiq_coeff[tap_idx*2  ] = (int16_t)(((uint16_t)val[2]) | (((uint16_t)val[3])<<8));
    }
    FUNC_QUIT();
    return;
}

void gc080x_rx_qec_fiiq_ena_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  data;
    uint16_t addr;
    addr = (((uint16_t)chn)<<11) | 0x200;
    data = gc080x_spi_get(dev_handle,addr);

    if(ena==0)
    {
        data = data & 0xFB;
    }
    else
    {
        data = data | (1<<2);
    }

    gc080x_spi_set(dev_handle,addr,data);

    FUNC_QUIT();
    return ;
}

void gc080x_rx_qec_fdiq_ena_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  data;
    uint16_t addr;
    addr = (((uint16_t)chn)<<11) | 0x200;
    data = gc080x_spi_get(dev_handle,addr);
    if(ena==0)
    {
        data = data & 0xFD;
    }
    else
    {
        data = data | (1<<1);
    }
    gc080x_spi_set(dev_handle,addr,data);

    FUNC_QUIT();
    return ;
}

// ---------------- module init  ------------------------//
void gc080x_rx_qec_init (gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val;
    uint8_t  data;
    uint16_t tap_idx;
    
    /*
    ./GC080X_CMD REG_S 0x200 0x00
    7    RESERVED                 RO x
    6    RESERVED                 RO x
    5    tx_fiiq_comp_en          RW x 1：enable tx fiiq 0：disable
    4    tx_fdiq_comp_en          RW x 1：enable tx fdiq 0：disable
    3    tx_keep                  RW x 1：send sinewave 0：disable
    2    rx_fiiq_comp_en          RW 0 1：enable rx fiiq 0：disable
    1    rx_fdiq_comp_en          RW 0 1：enable rx fdiq 0：disable
    0    goertzel_start           RW 0 1：enable goertzel 0：disable
    */
    addr = (((uint16_t)chn)<<11) | 0x200 ;    
    val  = gc080x_spi_get(dev_handle,addr);
    val  = BITS_SET(3,val,2,1);
    val  = BITS_SET(0,val,0,0);
    gc080x_spi_set(dev_handle,addr,val);

    // 0x203 set cfg_i_rx_delay_en = 1, cfg_requant_gain = 1
    /*
    ./GC080X_CMD REG_S 0x203 0x14
    7    cfg_req_ovf_clr_tx       RW 0 1:tx qec overflow flag clear 0:
    6    cfg_qec_ovf_clr          RW 0 1:rx qec overflow flag clear 0:
    5    cfg_req_ovf_clr          RW 0 1:requant overflow flag clear 0:
    4    cfg_i_delay_en           RW 1 1：rx fiiq/fdiq  delay enable  0: disable
    3    cfg_requant_gain[1]      RW 0 requant gain selection
    2    cfg_requant_gain[0]      RW 1 
    1    txiq_coe_load_spi        RW 0 txiq filter coef write ,pulse valid
    0    rxiq_coe_load_spi        RW 0 rxiq filter coef write ,pulse valid
    */    
    addr = (((uint16_t)chn)<<11) | 0x203 ;
    gc080x_spi_set(dev_handle,addr,0x14);

    // set rx fiiq : no error
    addr = (((uint16_t)chn)<<11) | 0x220 ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = (((uint16_t)chn)<<11) | 0x221 ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = (((uint16_t)chn)<<11) | 0x224 ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = (((uint16_t)chn)<<11) | 0x225 ;
    gc080x_spi_set(dev_handle,addr,0x00);

    // set rx fdiq : fdiq i coeff no backoof
    addr = (((uint16_t)chn)<<11) | 0x222 ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = (((uint16_t)chn)<<11) | 0x223 ;
    gc080x_spi_set(dev_handle,addr,0x40);

    // set rx fdiq : fdiq q coeff : tap16 = 1,rest = 0
    for(tap_idx=0;tap_idx<32;tap_idx++)
    {
        addr = ((((uint16_t)chn)<<11) | 0x400) + tap_idx*4 ;
        data = 0x00;
        gc080x_spi_set(dev_handle,addr,data);
        addr = addr + 1;
        data = (tap_idx==16)?0x40:0x00;
        gc080x_spi_set(dev_handle,addr,data);
    }
    gc080x_rx_qec_reg_vld_set(dev_handle,chn);

    FUNC_QUIT();
    return ;
}

#define MAX_HW_FCAL_TRY_NUM (1000)
const uint16_t addr_sx_hw_fcal_en      [2] = {0x634,0x64D};
const uint16_t addr_sx_scap_sel_dsm_rst[2] = {0x61E,0x637};
const uint16_t addr_sx_hw_fcal_cfg     [2] = {0x00E,0x019};
const uint16_t addr_sx_dsm_zpl_ena     [2] = {0x61F,0x638};
const uint16_t addr_sx_fcal_status     [2] = {0x012,0x01D};
const uint16_t addr_sx_rx_lo_sel       [2] = {0x6D1,0x6E1};
const uint16_t addr_sx_dsm_int_h       [2] = {0x626,0x63F};
const uint16_t addr_sx_dsm_int_l       [2] = {0x627,0x640};
const uint16_t addr_sx_dsm_frac_h      [2] = {0x623,0x63C};
const uint16_t addr_sx_dsm_frac_m      [2] = {0x624,0x63D};
const uint16_t addr_sx_dsm_frac_l      [2] = {0x625,0x63E};
const uint16_t addr_sx_tx_lo_sel       [2] = {0x702,0x74A};
const uint16_t addr_sx_fcal_tcnt_h     [2] = {0x010,0x01B};
const uint16_t addr_sx_fcal_tcnt_l     [2] = {0x011,0x01C};
const uint16_t addr_sx_config_index    [2] = {0x0C7,0x0C8};
    
void gc080x_sx_init       (gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();

    /*
    ./GC080X_CMD REG_S 0x61A 0x4E
    7    RESERVED                 RO 0
    6    RG_SX_VCO_VB_VAR_SEL[2]  RW 1 SX VCO varactor bias setting
    5    RG_SX_VCO_VB_VAR_SEL[1]  RW 0
    4    RG_SX_VCO_VB_VAR_SEL[0]  RW 0
    3    RG_SX_VCO_VB_SW_Op3V[1]  RW 1 SX VCO cap band switch 0p3V bias Setting
    2    RG_SX_VCO_VB_SW_Op3V[0]  RW 1
    1    RG_SX_VCO_VB_0p8V_SEL[1] RW 1 SX VCO cap band switch 0p8V bias Setting
    0    RG_SX_VCO_VB_0p8V_SEL[0] RW 0

    ./GC080X_CMD REG_S 0x61A 0x4C
    7    RESERVED                 RO 0
    6    RG_SX_VCO_VB_VAR_SEL[2]  RW 1 SX VCO varactor bias setting
    5    RG_SX_VCO_VB_VAR_SEL[1]  RW 0
    4    RG_SX_VCO_VB_VAR_SEL[0]  RW 0
    3    RG_SX_VCO_VB_SW_Op3V[1]  RW 1 SX VCO cap band switch 0p3V bias Setting
    2    RG_SX_VCO_VB_SW_Op3V[0]  RW 1
    1    RG_SX_VCO_VB_0p8V_SEL[1] RW 0 SX VCO cap band switch 0p8V bias Setting
    0    RG_SX_VCO_VB_0p8V_SEL[0] RW 0
    */

    //gc080x_spi_set(dev_handle, 0x61A, 0x4C);
    gc080x_spi_set(dev_handle,0x61A,0x4C);

    /*
    ./GC080X_CMD REG_S 0x619 0x1C
    7    RG_SX_VCO_VCTRL_SEL[1]   RW 0 SX VCO control voltage initial voltage selection
    6    RG_SX_VCO_VCTRL_SEL[0]   RW 0
    5    RG_SX_VCO_VVAR[5]        RW 0 SX MBIAS untrimmed current to trimmed current mapping code
    4    RG_SX_VCO_VVAR[4]        RW 1
    3    RG_SX_VCO_VVAR[3]        RW 1
    2    RG_SX_VCO_VVAR[2]        RW 1
    1    RG_SX_VCO_VVAR[1]        RW 0
    0    RG_SX_VCO_VVAR[0]        RW 0
    */
    gc080x_spi_set(dev_handle, 0x619, 0x1C);

    gc080x_spi_set(dev_handle, 0x620, 0x03);
    gc080x_spi_set(dev_handle, 0x639, 0x03);

    FUNC_QUIT();
    return;

}

void gc080x_xo_init        (gc080x_handle_t dev_handle , xo_type_e xo_sel,chip_ver_e chip_ver)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t val;
    uint16_t addr;

    addr = 0x615;
    val = (xo_sel == TCXO) ? 0x09 : 0x0D;

    if(CHIP_VERSION_GSREDB1 == chip_ver)
    {
        val = val | 0x31;
    }
    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return;
}

void gc080x_x4_init        (gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t  val;
    uint16_t addr;
    addr = 0xD2C;
    val  = 0x26 ;

    gc080x_spi_set(dev_handle, addr, val);

    FUNC_QUIT();
    return ;
}

void gc080x_refclk_init    (gc080x_handle_t dev_handle,   xo_mul_e xo_mul_num ,uint32_t dev_freq)
{
    FUNC_ENTER();
    FUNC_PRINT();
    xo_mul_e init_xo_mul;
    init_xo_mul = fn_xo_mul_calc(dev_freq, xo_mul_num);
    //gc080x_print("%d\n",init_xo_mul);
    if (XO_MUL_4 == init_xo_mul)
    {
        gc080x_spi_set(dev_handle, 0xD04, 0x4C);
        gc080x_spi_set(dev_handle, 0xD08, 0x39);
        gc080x_spi_set(dev_handle, 0xD05, 0xE3);
        gc080x_spi_set(dev_handle, 0xD06, 0xBC);
        gc080x_spi_set(dev_handle, 0xD07, 0xB3);
        gc080x_spi_set(dev_handle, 0xD13, 0x96);
        gc080x_spi_set(dev_handle, 0xD08, 0xB9);
        gc080x_spi_set(dev_handle, 0xD08, 0x39);
        gc080x_spi_set(dev_handle, 0xD00, 0xB6);
        gc080x_spi_set(dev_handle, 0xD03, 0x8A);
        gc080x_spi_set(dev_handle, 0xD2A, 0x3C);
        gc080x_spi_set(dev_handle, 0xD13, 0xC7);
    }
    else if (XO_MUL_2 == init_xo_mul)
    {
        gc080x_spi_set(dev_handle, 0xD2A, 0x14);
        gc080x_spi_set(dev_handle, 0xD13, 0x16);
        gc080x_spi_set(dev_handle, 0xD00, 0x16);
        gc080x_spi_set(dev_handle, 0xD03, 0x80);
        gc080x_spi_set(dev_handle, 0xD06, 0x3C);
        gc080x_spi_set(dev_handle, 0xD07, 0x33);
        gc080x_spi_set(dev_handle, 0xD05, 0x63);
    }
    else if (XO_MUL_1 == init_xo_mul)
    {
        gc080x_spi_set(dev_handle, 0xD2A, 0x00);
        gc080x_spi_set(dev_handle, 0xD13, 0x16);
        gc080x_spi_set(dev_handle, 0xD00, 0x16);
        gc080x_spi_set(dev_handle, 0xD03, 0x80);
        gc080x_spi_set(dev_handle, 0xD06, 0x3C);
        gc080x_spi_set(dev_handle, 0xD07, 0x33);
        gc080x_spi_set(dev_handle, 0xD05, 0x63);
    }

    FUNC_QUIT();
    return;
}

void gc080x_sx_vco_bias_fc_reg_ena (gc080x_handle_t dev_handle , ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    hal_spi_bits_set(dev_handle,0x602,(uint8_t)ena,BIT1,BIT1);
    FUNC_QUIT();
}

void gc080x_sx_vco_bias_fc_lut_ena (gc080x_handle_t dev_handle , ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t state_index;
    uint16_t lut_addr;
    uint8_t  lut_val[4];
    for(state_index=0;state_index<=26;state_index++)
    {
        lut_addr = state_index*10+1;
        gc080x_lut_word_get(dev_handle,MAIN_ENSM_LUT,lut_addr,lut_val);
        lut_val[1] = BITS_SET(ena,lut_val[1],BIT1,BIT1);
        gc080x_lut_word_set(dev_handle,MAIN_ENSM_LUT,lut_addr,lut_val);
    }
    FUNC_QUIT();
}

void  gc080x_sx_lo_init    (gc080x_handle_t dev_handle,  uint8_t lo_num)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    if (lo_num==2)
    {
        gc080x_spi_set(dev_handle, addr_sx_rx_lo_sel[TRX_CHN1], 0x7F);
        gc080x_spi_set(dev_handle, addr_sx_rx_lo_sel[TRX_CHN2], 0x7F);
        gc080x_spi_set(dev_handle, addr_sx_tx_lo_sel[TRX_CHN1], 0x0F);
        gc080x_spi_set(dev_handle, addr_sx_tx_lo_sel[TRX_CHN2], 0x0F);

        val = gc080x_spi_get(dev_handle,0x639);
        val = BITS_SET(0x33,val,BIT7,BIT2);
        gc080x_spi_set(dev_handle, 0x639, val);

        gc080x_spi_set(dev_handle, 0x803, 0x0F);

        val = gc080x_spi_get(dev_handle,0x620);
        val = BITS_SET(0xF,val,BIT5,BIT2);
        gc080x_spi_set(dev_handle, 0x620, val);
        gc080x_spi_set(dev_handle, 0x61F, 0x1F);
        gc080x_spi_set(dev_handle,0x619,0x1c); //
    }
    else
    {
        gc080x_spi_set(dev_handle, addr_sx_rx_lo_sel[TRX_CHN1], 0x5F);
        gc080x_spi_set(dev_handle, addr_sx_rx_lo_sel[TRX_CHN2], 0x5F);
        gc080x_spi_set(dev_handle, addr_sx_tx_lo_sel[TRX_CHN1], 0x2F);
        gc080x_spi_set(dev_handle, addr_sx_tx_lo_sel[TRX_CHN2], 0x2F);

        val = gc080x_spi_get(dev_handle,0x639);
        val = BITS_SET(0x3F,val,BIT7,BIT2);
        gc080x_spi_set(dev_handle, 0x639, val);

        gc080x_spi_set(dev_handle, 0x803, 0x07);
        val = gc080x_spi_get(dev_handle,0x620);
        val = BITS_SET(0x4,val,BIT5,BIT2);
        gc080x_spi_set(dev_handle, 0x620, val);
        gc080x_spi_set(dev_handle, 0x61F, 0x00);
    }
    FUNC_QUIT();
    return;
}

uint16_t sx_to_lo_reg[2] = {0x620,0x639};

void gc080x_sx_ivco_fc_reg_en(gc080x_handle_t dev_handle, sx_sel_e sx_sel, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t val;
    val = gc080x_spi_get(dev_handle,sx_to_lo_reg[sx_sel]);
    val = BITS_SET(ena,val,BIT1,BIT1);
    gc080x_spi_set(dev_handle,sx_to_lo_reg[sx_sel],val);

    FUNC_QUIT();
}

void gc080x_sx_ivco_fc_lut_en(gc080x_handle_t dev_handle , sx_sel_e sx_sel, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val[4];
    uint8_t byte_sel[2] = {0,3};
    uint16_t state_index;
    uint16_t lut_addr;
    for(state_index=14;state_index<=26;state_index++)
    {
        lut_addr = 2 + state_index*10;
        gc080x_lut_word_get(dev_handle,MAIN_ENSM_LUT,lut_addr,val);
        val[byte_sel[sx_sel]] = BITS_SET(ena,val[byte_sel[sx_sel]],BIT1,BIT1);
        gc080x_lut_word_set(dev_handle,MAIN_ENSM_LUT,lut_addr,val);
    }
    FUNC_QUIT();
}

/*
./GC080X_CMD REG_S 0x625 0x1F
7    RG_SXRX_DSM_N_FRAC[7]    RW 0
6    RG_SXRX_DSM_N_FRAC[6]    RW 0
5    RG_SXRX_DSM_N_FRAC[5]    RW 0
4    RG_SXRX_DSM_N_FRAC[4]    RW 1
3    RG_SXRX_DSM_N_FRAC[3]    RW 1
2    RG_SXRX_DSM_N_FRAC[2]    RW 1
1    RG_SXRX_DSM_N_FRAC[1]    RW 1
0    RG_SXRX_DSM_N_FRAC[0]    RW 1
*/
ena_e  fn_sx_mmd_calc(uint32_t ref_freq, uint64_t fvco ,uint8_t *val )
{
    uint64_t div, mmd_mod, mmd_div;
    uint64_t u64tmp;
    ena_e    frac_mmd;

    /* MMD INT */
    div   = (uint64_t)ref_freq * 2;

    mmd_mod = fvco%div;
    mmd_div = fvco/div;

    val[0] = (uint8_t)((mmd_div >> 8) & 0xFF);
    val[1] = (uint8_t)((mmd_div     ) & 0xFF);

    /* MMD FRAC */
    u64tmp = (mmd_mod << 23ull);
    //u64tmp = ROUND_SHIFT_LL((u64tmp<<1ull)/div,1);
    u64tmp = (u64tmp+(div>>1ull))/div;

    val[2] = (uint8_t)((u64tmp >> 16ull) & 0xff);
    val[3] = (uint8_t)((u64tmp >>  8ull) & 0xff);
    val[4] = (uint8_t)((u64tmp         ) & 0xff);

    if ((val[0]==0) && (val[1]==0) && (val[2]==0))
        frac_mmd  = ENA_OFF;
    else
        frac_mmd = ENA_ON;
    
    return frac_mmd;
}

void  gc080x_sx_mmd_set(gc080x_handle_t dev_handle, sx_sel_e sx_sel, uint8_t val[5])
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_spi_set(dev_handle, addr_sx_dsm_int_h [sx_sel], val[0]);
    gc080x_spi_set(dev_handle, addr_sx_dsm_int_l [sx_sel], val[1]);
    gc080x_spi_set(dev_handle, addr_sx_dsm_frac_h[sx_sel], val[2]);
    gc080x_spi_set(dev_handle, addr_sx_dsm_frac_m[sx_sel], val[3]);
    gc080x_spi_set(dev_handle, addr_sx_dsm_frac_l[sx_sel], val[4]);

    FUNC_QUIT();
    return ;
}

void fn_sx_fcal_tcnt_calc(uint64_t flo, uint32_t dev_freq , fcal_div_e fcal_div , sx_fxo_twin_e fxo_twin ,  uint8_t lo_div ,uint8_t val[2])
{
    uint16_t fxo_twin_n;
    uint64_t factor    ;
    uint64_t u64tmp    ;
    
    fxo_twin_n = (16 << (uint16_t)fxo_twin);
    factor     = ((uint64_t )fxo_twin_n) << ((uint64_t )lo_div  );
    u64tmp     = ((uint64_t )factor    ) >> ((uint64_t )fcal_div);
    u64tmp     = u64tmp * flo;
    u64tmp     = u64tmp / ((uint64_t)dev_freq );
    
    val[0]     = (uint8_t)(u64tmp>>8)&0xFF;
    val[1]     = (uint8_t)(u64tmp   )&0xFF;
}

void gc080x_sx_fcal_tcnt_set(gc080x_handle_t dev_handle, sx_sel_e sx_sel,uint8_t val[2])
{
    FUNC_ENTER();
    FUNC_PRINT();
    //uint8_t fcal_tcnt[2];
    //fn_sx_fcal_tcnt_calc(flo, dev_freq , fcal_div , fxo_twin , lo_div , fcal_tcnt);

    gc080x_spi_set(dev_handle, addr_sx_fcal_tcnt_h[sx_sel], val[0]);
    gc080x_spi_set(dev_handle, addr_sx_fcal_tcnt_l[sx_sel], val[1]);

    FUNC_QUIT();
}

uint8_t gc080x_sx_hw_fcal_done_get(gc080x_handle_t dev_handle, sx_sel_e sx_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,addr_sx_fcal_status[sx_sel]);
    val = BITS_GET(val,BIT5,BIT5);

    FUNC_QUIT();
    return val;
}

inline void gc080x_sx_fcal_rst(gc080x_handle_t dev_handle , sx_sel_e sx_sel, ena_e frac_mmd)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_val;

    /* ZPL_EN = 0 */
    reg_val = (frac_mmd==ENA_ON)? 0x1f: 0x0f;
    gc080x_spi_set   (dev_handle, addr_sx_dsm_zpl_ena      [sx_sel], reg_val);
    gc080x_us_delay(50);

    /* Reset dsm      : DA_SXRX_DSM_RSTN = 0    */
    gc080x_spi_set   (dev_handle, addr_sx_scap_sel_dsm_rst [sx_sel], 0x16   );

    gc080x_us_delay(5); // if 10us is not enough, scap will be different during several lock

    /* Release DSM    : DA_SXRX_DSM_RSTN =0 */
    gc080x_spi_set   (dev_handle, addr_sx_scap_sel_dsm_rst [sx_sel], 0x12   );

    /* Enbale ZPL     : DA_SXRX_MMD_ZPL_EN = 1  */
    reg_val = (frac_mmd==ENA_ON)? 0x9f: 0x8f;
    gc080x_spi_set   (dev_handle, addr_sx_dsm_zpl_ena      [sx_sel], reg_val);
    FUNC_QUIT();

}

int8_t gc080x_sx_hw_fcal_act(gc080x_handle_t dev_handle , inn_sx_hw_fcal_t * inn)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int8_t    ret               = 0;
    uint8_t   reg_val              ;
    uint16_t  wait_cnt          = 0;

    /* SX manual enable, FCAL manual disable */
    gc080x_spi_set   (dev_handle, addr_sx_hw_fcal_en       [inn->sx_sel], 0x04);

    /* Open loop      : DA_SXRX_VCO_FCAL_EN = 0 */ 
    gc080x_spi_set   (dev_handle, addr_sx_scap_sel_dsm_rst [inn->sx_sel], 0x12);

    /* Enable HW fcal : SXRX_FCAL_HW_EN = 1 */
    reg_val = (0xD << 4) | (((uint8_t)inn->fxo_twin)<<2) | ((uint8_t)inn->fxo_tsu);
    gc080x_spi_set   (dev_handle, addr_sx_hw_fcal_cfg      [inn->sx_sel], reg_val);

    gc080x_sx_fcal_rst(dev_handle , inn->sx_sel, inn->frac_mmd);

    while((gc080x_sx_hw_fcal_done_get(dev_handle,inn->sx_sel)==0) && wait_cnt !=MAX_HW_FCAL_TRY_NUM)
    {
        wait_cnt ++;
        gc080x_us_delay(10);
        break;
    }

    if(wait_cnt==MAX_HW_FCAL_TRY_NUM)
    {
        ret = GC080X_ERR_SX_UNLOCK;
        FUNC_QUIT();
        return ret;
    }

    /* Disable HW FCAL : SXRX_FCAL_HW_EN = 0    */
    reg_val = (0xC << 4) | (((uint8_t)inn->fxo_twin)<<2) | ((uint8_t)inn->fxo_tsu);
    gc080x_spi_set   (dev_handle, addr_sx_hw_fcal_cfg      [inn->sx_sel], reg_val);

    /* Close loop     : DA_SXRX_VCO_FCAL_EN = 0*/
    gc080x_spi_set   (dev_handle, addr_sx_scap_sel_dsm_rst [inn->sx_sel], 0x02);

    FUNC_QUIT();
    return ret;
}

void gc080x_sx_tx_init(gc080x_handle_t dev_handle )
{
    FUNC_ENTER();
    FUNC_PRINT();
    /*
    ./GC080X_CMD REG_S 0x64A 0x83
    7    RG_SXTX_VCO_BUF_VBP[1]   RW 1 SXTX VCO Buffer PMOS IBIAS selection
    6    RG_SXTX_VCO_BUF_VBP[0]   RW 0
    5    RG_SXTX_VCO_BUF_VBN[1]   RW 0 SXTX VCO Buffer NMOS IBIAS selection
    4    RG_SXTX_VCO_BUF_VBN[0]   RW 0
    3    RESERVED                 RO 0
    2    RG_SXTX_PFD_IN_SW_EN     RW 0 SXTX PFD exchange reference/divided clocks
    1    RG_SXTX_CP_OP2_EN        RW 1 SXTX CP OP2 enable
    0    RG_SXTX_CP_OP1_EN        RW 1 SXTX CP OP1 enable
    */
    gc080x_spi_set(dev_handle, 0x64A, 0x83);
    /*
    ./GC080X_CMD REG_S 0x638 0x1F
    7    DA_SXTX_MMD_ZPL_EN       RW 0 SXTX MMD zero-phase lock enable
    6    DA_SXTX_MMD_FSEL[1]      RW 0 SXTX MMD output signal selection
    5    DA_SXTX_MMD_FSEL[0]      RW 0
    4    DA_SXTX_DSM_EN           RW 1 SXTX DSM enable
    3    DA_SXTX_CP_EN            RW 1 SXTX CP enable
    2    DA_SXTX_VCO_EN           RW 1 SXTX VCO enable
    1    DA_SXTX_PFD_EN           RW 1 SXTX PFD  enable
    0    DA_SXTX_MMD_EN           RW 1 SXTX MMD enable
    */
    gc080x_spi_set(dev_handle, 0x638, 0x1F);
    /*
    ./GC080X_CMD REG_S 0x638 0x9F
    7    DA_SXTX_MMD_ZPL_EN       RW 1 SXTX MMD zero-phase lock enable
    6    DA_SXTX_MMD_FSEL[1]      RW 0 SXTX MMD output signal selection
    5    DA_SXTX_MMD_FSEL[0]      RW 0
    4    DA_SXTX_DSM_EN           RW 1 SXTX DSM enable
    3    DA_SXTX_CP_EN            RW 1 SXTX CP enable
    2    DA_SXTX_VCO_EN           RW 1 SXTX VCO enable
    1    DA_SXTX_PFD_EN           RW 1 SXTX PFD  enable
    0    DA_SXTX_MMD_EN           RW 1 SXTX MMD enable
    */
    gc080x_spi_set(dev_handle, 0x638, 0x9F);

    FUNC_QUIT();
    return;
}

void gc080x_sx_rx_init(gc080x_handle_t dev_handle ,uint8_t lo_num)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_spi_set(dev_handle, 0x631, 0x83);

    if (lo_num==2)
    {
        gc080x_spi_set(dev_handle, 0x61F, 0x1f);
        gc080x_spi_set(dev_handle, 0x61F, 0x9F);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x61F, 0x00);
    }

    FUNC_QUIT();
    return ;
}

void gc080x_sx_config_index_set(gc080x_handle_t dev_handle, sx_sel_e sx_sel, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_spi_set(dev_handle,addr_sx_config_index[sx_sel],index);

    //gc080x_print("SX CONFIG INDEX SET SX%d %d\n",sx_sel,index);
    FUNC_QUIT();
}

/* Sequence: 12500, 12366, 12233, 12101, 11970, 11840, ..., 5801 (67 terms)
 * Differences: start at 134 and decrease by 1 each step.
 * Compute S_n directly with integer arithmetic (32-bit is sufficient here):
 *   S_n = 12500 - 135*(n-1) + (n-1)*n/2  (n is 1-based)
 */
static int32_t term_at_idx1(int32_t n)
{
    int32_t nm1 = n - 1;
    /* (n-1)*n is always even, so division is exact in integers */
    int32_t tri = (nm1 * n) / 2;
    return 12500 - 135 * nm1 + tri;
}

uint8_t fvco_index_calc_gc080x(uint64_t fvco)
{
    /* Binary search with caching of mid values (sequence strictly decreasing) */
    int low = 1;   /* 1-based index */
    int high = 68; /* inclusive */

    /* cache mids: at most ~7 for 66 elements; give small headroom */
    int cand_idx[16];
    int cand_val[16];
    int cand_count = 0;
    int fvco_mhz = (int)(fvco/1000000ull);
    int i;

    uint8_t fvco_index;
    if(fvco_mhz<=12550)
    {
        while (low <= high)
        {
            int mid = (low + high) >> 1; /* 1-based mid */
            int32_t midVal = term_at_idx1(mid);

            /* cache mid index */
            cand_idx[cand_count] = mid;
            cand_val[cand_count] = midVal;
            cand_count ++;

            if (midVal >= fvco_mhz)
            {
                low = mid + 1;
            }
            else
            {
                high = mid - 1;
            }
        }

        /* choose closest among cached mids only; tie -> smaller index */
        int32_t max_diff = 10000;
        int32_t val_diff ;
        int32_t best_idx = 0;
        for ( i = 0; i < cand_count; i++)
        {
            val_diff = abs(cand_val[i]-fvco_mhz);
            if(val_diff<max_diff)
            {
                best_idx = i;
                max_diff = val_diff;
            }
        }
        fvco_index = (uint8_t)(cand_idx[best_idx]) + 3;
    }
    else if(fvco_mhz<=12575)
    {
        fvco_index = 2;
    }
    else if(fvco_mhz<=12650)
    {
        fvco_index = 1;
    }
    else
    {
        fvco_index = 0;
    }

    if(fvco_index>70)
        fvco_index = 70;

    /* Return 1-based index to match MATLAB behavior */
    return fvco_index;
}

const uint8_t ivco_ptat_index[6] = { 10,11,42,48,52,58};
const int8_t  ivco_pata_vfix [5] = { 21,20,16,15,14};

uint8_t fn_fvco_iptat_tepmer_calc(uint8_t fvco_index_target ,int8_t temper)
{
    const uint8_t ivco_max = 0x30; //48
    const uint8_t ivco_min = 0x12; //24   // 2026017 meeting decide to change from 0x18 to 0x12
    uint8_t band_sel;
    int32_t ivco_ref_s32 = (int32_t)ivco_max - ((85 - (int32_t)temper)/ 3);
    uint8_t ivco_ref;
    uint8_t ivco_set;

    if(ivco_ref_s32>(int32_t)ivco_max)
    {
        ivco_ref = ivco_max;
    }
    else if(ivco_ref_s32<(int32_t)ivco_min)
    {
        ivco_ref = ivco_min;
    }
    else
    {
        ivco_ref = (uint8_t)ivco_ref_s32;
    }
    //gc080x_print("ivco_ref = %d - 0x%02x\n",ivco_ref,ivco_ref);

    for(band_sel=0;band_sel<5;band_sel++)
    {
        if(fvco_index_target<=ivco_ptat_index[band_sel])
        {
            ivco_set = ivco_ref - ivco_pata_vfix[band_sel];
            //gc080x_print("ivco_set = %d - 0x%02x\n",ivco_set,ivco_set);
            break;
        }
    }
    if(band_sel==5)
    {
        if(fvco_index_target<=ivco_ptat_index[5])
        {
            ivco_set = (ivco_ref - (14+(52-fvco_index_target)*2));
        }
        else
        {
            ivco_set = ivco_ref;
        }
    }
    if(ivco_set<ivco_min)
    {
        ivco_set = ivco_min;
    }
    else if(ivco_set>ivco_max)
    {
        ivco_set = ivco_max;
    }
    return ivco_set;
}

const uint8_t ivco_regs[6] = {0x9,0xA,0xB,0xC,0xE,0x10};
const uint8_t ivco_ref_idx = 16;
const uint8_t ivco_ref_val = 0x20;

uint8_t fn_fvco_iptat_default_calc(uint8_t fvco_index_target, uint8_t fvco_index_min,uint8_t fvco_iptat_min)
{
    int32_t fvco_iptat_cal_s32    ;
    uint8_t fvco_iptat_cal        ;

    if(fvco_index_target>=ivco_ref_idx)
    {
        fvco_iptat_cal = fn_fvco_iptat_tepmer_calc(fvco_index_target,100);
    }
    else
    {
        if(fvco_index_target>=fvco_index_min)
        {
            fvco_iptat_cal_s32    = (fvco_index_target - fvco_index_min)*2 + fvco_iptat_min;
            if(fvco_iptat_cal_s32>ivco_ref_val)
            {
                fvco_iptat_cal_s32 = ivco_ref_val;
            }
            else if(fvco_iptat_cal_s32<0)
            {
                fvco_iptat_cal_s32 = 0;
            }
            fvco_iptat_cal =(uint8_t)fvco_iptat_cal_s32;
        }
        else
        {
            if(fvco_index_target<=5)
            {
                fvco_iptat_cal = ivco_regs[fvco_index_target];
            }
            else
            {
                fvco_iptat_cal = fn_fvco_iptat_tepmer_calc(fvco_index_target,100);
            }
        }
    }
    return fvco_iptat_cal;
}

const uint8_t ivco_decision_val = 0x18;
uint8_t fn_fvco_iptat_calc(uint8_t fvco_index_target, uint8_t fvco_index_min,uint8_t fvco_iptat_min,int8_t temper)
{
    uint8_t iptat_default;
    uint8_t iptat_temper ;
    uint8_t iptat_final  ;

    if(temper==-128) // temper==-128 means there no temper sensor
    {
        iptat_final = fn_fvco_iptat_default_calc(fvco_index_target, fvco_index_min, fvco_iptat_min);
    }
    else
    {
        if(fvco_index_target<ivco_ref_idx)
        {
            iptat_default = fn_fvco_iptat_default_calc (fvco_index_target , fvco_index_min,fvco_iptat_min);
            iptat_temper  = fn_fvco_iptat_tepmer_calc  (fvco_index_target , temper);
            if(iptat_default<ivco_decision_val)
            {
                iptat_final = iptat_default;
            }
            else
            {
                iptat_final = iptat_temper ;
            }
        }
        else
        {
            iptat_final = fn_fvco_iptat_tepmer_calc(fvco_index_target,temper);
        }
    }
    return iptat_final;
}

uint8_t fn_sx_band_index_calc( uint64_t fvco)
{
    uint8_t fvco_index;
    fvco_index        = fvco_index_calc_gc080x(fvco);    
    return fvco_index;
}

/* TX :  0x63A    0x63B    0x641    0x642    0x643    0x644    0x645    0x646    0x649    0x64E */
/* RX :  0x621    0x622    0x628    0x629    0x62A    0x62B    0x62C    0x62D    0x630    0x635 */

void gc080x_sx_band_reg_set(gc080x_handle_t dev_handle , sx_sel_e sx_sel , uint8_t val[10] )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t         reg_index            ;
    const uint16_t * sx_config_reg        ;

    sx_config_reg = (sx_sel==SX_RX)? g_lut_sx_rx_cfg_addr_list : g_lut_sx_tx_cfg_addr_list;
    //gc080x_print("gc080x_sx_band_reg_set %d \n",sx_sel);
    for(reg_index=0;reg_index<10;reg_index++)
    {
        gc080x_spi_set (dev_handle,sx_config_reg[reg_index],val[reg_index]);
        //gc080x_print("gc080x_sx_band_reg_set 0x%03x to 0x%02x \n",sx_config_reg[reg_index],val[reg_index]);
    }
    
    FUNC_QUIT();
    return ;
}

void gc080x_sx_band_reg_get(gc080x_handle_t dev_handle , sx_sel_e sx_sel , uint8_t val[10] )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t         reg_index            ;
    const uint16_t * sx_config_reg        ;

    sx_config_reg = (sx_sel==SX_RX)? g_lut_sx_rx_cfg_addr_list : g_lut_sx_tx_cfg_addr_list;
    for(reg_index=0;reg_index<10;reg_index++)
    {
        val[reg_index] = gc080x_spi_get (dev_handle,sx_config_reg[reg_index]);
    }

    FUNC_QUIT();
    return ;
}

void gc080x_sx_band_lut_set(gc080x_handle_t dev_handle, uint8_t sx_config_idx,  uint8_t val[10])
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t i;
    uint16_t lut_addr;
    uint8_t lut_val[12];

    for(i = 0; i < 3; i++)
    {
        lut_addr = sx_config_idx * 3 + i;

        lut_val[i*4+0] = val[i*4+0];
        lut_val[i*4+1] = val[i*4+1];
        if(i == 2)
        {
            lut_val[i*4+2] = 0x00;
            lut_val[i*4+3] = 0x00;
        }
        else
        {
            lut_val[i*4+2] = val[i*4+2];
            lut_val[i*4+3] = val[i*4+3];
        }

        gc080x_lut_word_set(dev_handle, SX_CONFIG_LUT, lut_addr, &lut_val[i*4]);
    }

    FUNC_QUIT();
    return ;
}

void gc080x_sx_rx_lo_div_reg_set(gc080x_handle_t dev_handle,  uint8_t lo_div)
{
    FUNC_ENTER();
    FUNC_PRINT();
    gc080x_spi_set(dev_handle,0x665,lo_div-1);
    gc080x_spi_set(dev_handle,0x683,lo_div-1);
    FUNC_QUIT();
}

void gc080x_sx_tx_lo_div_reg_set(gc080x_handle_t dev_handle,  uint8_t lo_div  )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val    ;
    uint8_t  hrm_ena;
    hrm_ena = (lo_div>=2)?0x3:0x0;

    val = gc080x_spi_get(dev_handle,0x703);
    val = (val & 0xFC) | hrm_ena ;
    gc080x_spi_set(dev_handle,0x703,val);

    val = gc080x_spi_get(dev_handle,0x74B);
    val = (val & 0xFC) | hrm_ena ;
    gc080x_spi_set(dev_handle,0x74B,val);

    val = gc080x_spi_get(dev_handle,0x72A);
    val = (val & 0xE0) | (lo_div-1);
    gc080x_spi_set(dev_handle,0x72A,val);

    val = gc080x_spi_get(dev_handle,0x772);
    val = (val & 0xE0) | (lo_div-1);
    gc080x_spi_set(dev_handle,0x772,val);

    FUNC_QUIT();
    return;
}

void gc080x_sx_rx_lo_div_lut_set(gc080x_handle_t dev_handle,  band_type_e band_type , uint8_t lo_div)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  lut_val[4];
    uint16_t lut_addr;
    lut_addr = 14*(uint16_t)band_type+12;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    lut_val[0] = lo_div - 1;
    lut_val[3] = lo_div - 1;
    gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    FUNC_QUIT();
    return;
}

uint8_t gc080x_sx_rx_lo_div_lut_get(gc080x_handle_t dev_handle,  band_type_e band_type )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  lut_val[4];
    uint16_t lut_addr;
    lut_addr = 14*(uint16_t)band_type+12;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    FUNC_QUIT();
    return lut_val[0];
}

void gc080x_sx_tx_lo_div_lut_set(gc080x_handle_t dev_handle, band_type_e band_type , uint8_t lo_div  )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  lut_val[4]  ;
    uint8_t  hrm_ena;
    hrm_ena = (lo_div>=2)?0x3:0x0;

    // SXTX1 - update 0x703 and 0x72A
    lut_addr = 14*(uint16_t)band_type;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    lut_val[0] = (0x07 & 0xFC) | hrm_ena ;
    lut_val[1] = (0x1F & 0xE0) | (lo_div-1);
    gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);

    // SXTX2 - update 0x74B and 0x772
    lut_addr += 6;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    lut_val[0] = (0x07 & 0xFC) | hrm_ena ;
    lut_val[1] = (0x1F & 0xE0) | (lo_div-1);
    gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);

    FUNC_QUIT();
    return;
}

void gc080x_sx_tx_lut_get(gc080x_handle_t dev_handle, band_type_e band_type , uint8_t val[2])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr    ;
    uint8_t  lut_val[4]  ;
    lut_addr = 14*(uint16_t)band_type;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    val[0] = lut_val[0];
    val[1] = lut_val[1];

    FUNC_QUIT();

    return ;
}

void gc080x_sx_tx_lut_set(gc080x_handle_t dev_handle,  band_type_e band_type , uint8_t lo_div)
{
    FUNC_ENTER();
    FUNC_PRINT();        
    uint8_t  lut_val[4];
    uint16_t lut_addr;
    uint8_t  reg_0 ; 
    uint8_t  reg_1 ;

    reg_0 = (1<<2) | ((lo_div>=2)?3:0);
    reg_1 = (lo_div-1);
    
    lut_addr = 14*(uint16_t)band_type;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    lut_val[0] = reg_0;
    lut_val[1] = reg_1;
    gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    
    lut_addr += 6;
    gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    lut_val[0] = reg_0;
    lut_val[1] = reg_1;
    gc080x_lut_word_set(dev_handle,TRX_BAND_LUT,lut_addr,lut_val);
    FUNC_QUIT();
}

void    gc080x_sx_config_lut_sel    (gc080x_handle_t dev_handle, uint8_t lut_type)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,0x0C1);
    val = (val & 0x7F) | (lut_type<<7);
    gc080x_spi_set(dev_handle,0x0C1,val);
    FUNC_QUIT();
}

void gc080x_sx_scap_lut_index_set(gc080x_handle_t dev_handle,sx_sel_e sx_sel,uint16_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t addr_h[2] = {0x0C2,0x0c4};
    const uint16_t addr_l[2] = {0x0C3,0x0c5};
    gc080x_spi_set(dev_handle,addr_h[sx_sel],(uint8_t)((index>>8)     ) );
    gc080x_spi_set(dev_handle,addr_l[sx_sel],(uint8_t)((index   )&0xFF) );
    FUNC_QUIT();

}

void gc080x_sx_scap_lut_set(gc080x_handle_t dev_handle , uint16_t index , uint16_t scap)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr = index / 2;
    uint8_t  lut_val[4];
    gc080x_lut_word_get(dev_handle,SX_CAL_LUT,lut_addr,lut_val);
    lut_val[((index+1)%2)?0:2] = (uint8_t)(( scap >>8 ) & 0xff);
    lut_val[((index+1)%2)?1:3] = (uint8_t)(( scap     ) & 0xff);
    gc080x_lut_word_set(dev_handle,SX_CAL_LUT,lut_addr,lut_val);
    FUNC_QUIT();
}

uint16_t gc080x_sx_scap_get(gc080x_handle_t dev_handle,sx_sel_e sx_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t scap_val;
    if(sx_sel==SX_RX)
    {
        scap_val  = ((uint16_t)gc080x_spi_get(dev_handle,0x018));
        scap_val |= ((uint16_t)gc080x_spi_get(dev_handle,0x017))<<8;
    }
    else
    {
        scap_val  = ((uint16_t)gc080x_spi_get(dev_handle,0x023));
        scap_val |= ((uint16_t)gc080x_spi_get(dev_handle,0x022))<<8;
    }
    FUNC_QUIT();
    return scap_val;
}

void gc080x_sx_manual_ena(gc080x_handle_t dev_handle, sx_sel_e sx_sel, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    /* MANUAL_SXRX_EN = ena */
    val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_en [sx_sel]);
    val = BITS_SET(ena,val,BIT2,BIT2);
    gc080x_spi_set(dev_handle,addr_sx_hw_fcal_en[sx_sel],val);

    FUNC_QUIT();
}

/*
addr_sx_hw_fcal_cfg : 0x00E / 0x019
7    SXRX_FCAL_USE_HW         RW 0 fcal use hw 1:hw 0:lut
6    SXRX_VCO_SCAP_USE_HW     RW X use hardware calibration result
5    SXRX_FCAL_CAL_JUMP       RW 0 0-does not perform vco_scap +1/-1 aflter LSB is calibrated 1-perform vco_scap +1/-1 after LSB is calibrated
4    SXRX_FCAL_HW_EN          RW 0 SXRX hardware calibration enable
3    SXRX_XTAL_CLK_SEL[1]     RW 0 xtal_clk count window selection: 0-31; 1-63; 2-127; 3-255
2    SXRX_XTAL_CLK_SEL[0]     RW 0
1    SXRX_SCAL_DLY_SEL[1]     RW 0 setup time (in fvco/m cycle) 0-63; 1-127; 2-255; 3-511
0    SXRX_SCAL_DLY_SEL[0]     RW 0

addr_sx_hw_fcal_en  : 0x634 / 0x64D
7    RESERVED                 RO 0
6    RESERVED                 RO 1
5    DA_SXRX_FCAL_CNT_EN      RW 0 SXRX FCAL counter enable
4    DA_SXRX_FCAL_CNT_RST     RW 0 SXRX FCAL counter reset (=1, output=0)
3    MANUAL_SXRX_FCAL_EN      RW 0 If high select register DA_SXRX_VCO_SCAP[10:0] else select hardware or LUT
2    MANUAL_SXRX_EN           RW 0 SXRX Manual Mode Enable
1    RG_SXRX_VCO_TCOMP_I[1]   RW 0 SXRX VCO temp compensation IBIAS selection
0    RG_SXRX_VCO_TCOMP_I[0]   RW 0

*/
void gc080x_sx_scap_sel(gc080x_handle_t dev_handle, sx_sel_e sx_sel , scap_sel_e scap_sel)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;

    if(scap_sel==FROM_HW_FCAL)
    {
        /* MANUAL_SXRX_FCAL_EN = 0*/
        val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_en [sx_sel]);
        val = BITS_SET(0,val,BIT3,BIT3);
        gc080x_spi_set(dev_handle,addr_sx_hw_fcal_en[sx_sel],val);

        /* SXRX_VCO_SCAP_USE_HW = 1 SXRX_FCAL_USE_HW = 1 */
        val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_cfg[sx_sel]);
        val = BITS_SET(3,val,BIT7,BIT6);
        gc080x_spi_set(dev_handle,addr_sx_hw_fcal_cfg[sx_sel],val);

    }
    else if(scap_sel==FROM_SCAP_LUT)
    {
        /* MANUAL_SXRX_FCAL_EN = 0 */
        val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_en [sx_sel]);
        val = BITS_SET(0,val,BIT3,BIT3);
        gc080x_spi_set(dev_handle,addr_sx_hw_fcal_en[sx_sel],val);

         /* SXRX_VCO_SCAP_USE_HW = 0 */
        val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_cfg[sx_sel]);
        val = BITS_SET(0,val,BIT6,BIT6);
        gc080x_spi_set(dev_handle,addr_sx_hw_fcal_cfg[sx_sel],val);
    }
    else if(scap_sel==FROM_SPI)
    {
        /* MANUAL_SXRX_FCAL_EN = 1 */
        val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_en [sx_sel]);
        val = BITS_SET(1,val,BIT3,BIT3);
        gc080x_spi_set(dev_handle,addr_sx_hw_fcal_en[sx_sel],val);

        gc080x_spi_set(dev_handle,addr_sx_hw_fcal_cfg[sx_sel],0xC0);
    }
    FUNC_QUIT();
    return ;
}

/*
./GC080X_CMD REG_S 0x00E 0x40
7    SXRX_FCAL_USE_HW         RW 0 fcal use hw 1:hw 0:lut
6    SXRX_VCO_SCAP_USE_HW     RW X use hardware calibration result
5    SXRX_FCAL_CAL_JUMP       RW 0 0-does not perform vco_scap +1/-1 aflter LSB is calibrated 1-perform vco_scap +1/-1 after LSB is calibrated
4    SXRX_FCAL_HW_EN          RW 0 SXRX hardware calibration enable
3    SXRX_XTAL_CLK_SEL[1]     RW X xtal_clk count window selection: 0-31; 1-63; 2-127; 3-255
2    SXRX_XTAL_CLK_SEL[0]     RW X
1    SXRX_SCAL_DLY_SEL[1]     RW X setup time (in fvco/m cycle) 0-63; 1-127; 2-255; 3-511
0    SXRX_SCAL_DLY_SEL[0]     RW X
*/
void gc080x_sx_fcal_tsu_win_set ( gc080x_handle_t dev_handle, sx_sel_e sx_sel , sx_fxo_tsu_e tsu , sx_fxo_twin_e twin)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    val = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_cfg[sx_sel]);
    val = BITS_SET(twin,val,BIT3,BIT2);
    val = BITS_SET(tsu ,val,BIT1,BIT0);
    gc080x_spi_set(dev_handle,addr_sx_hw_fcal_cfg[sx_sel],val);
    FUNC_QUIT();
}

uint8_t gc080x_sx_ivco_ptat_lut_get(gc080x_handle_t dev_handle, sx_cfg_lut_e lut_type , uint8_t fvco_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lut_val[4];
    uint16_t lut_index;

    lut_index = (uint16_t)lut_type*71*3  + fvco_index*3 + 1;
    gc080x_lut_word_get(dev_handle,SX_CONFIG_LUT,lut_index,lut_val);
    FUNC_QUIT();
    return lut_val[2];
}

void gc080x_sx_ivco_ptat_lut_set  (gc080x_handle_t dev_handle, sx_cfg_lut_e lut_type , uint8_t fvco_index , uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lut_val[4];
    uint16_t lut_index;

    lut_index = (uint16_t)lut_type*71*3  + fvco_index*3 + 1;
    gc080x_lut_word_get(dev_handle,SX_CONFIG_LUT,lut_index,lut_val);
    lut_val[2] = val;

    gc080x_lut_word_set(dev_handle,SX_CONFIG_LUT,lut_index,lut_val);

    FUNC_QUIT();
    return ;
}

void  gc080x_sx_vco_vb_0p8V_set   (gc080x_handle_t dev_handle, uint8_t set_val)
{
    uint8_t val;
    val = gc080x_spi_get(dev_handle,0x61A);
    val = BITS_SET(set_val,val,BIT1,BIT0);
    gc080x_spi_set(dev_handle,0x61A,val);

}

uint8_t fn_calc_lo_div(uint64_t fvco_min, uint64_t flo)
{
    uint8_t  lo_div = 1;
    uint8_t  i;
    uint64_t lo_config = 0;

    lo_config = fvco_min >> 7ull;

    for (i=0; i<7; i++)
    {
        if (flo <= lo_config)
        {
            lo_div = 8 - i;
            //LOG_INFO("---flo=%llu, lo_config=%llu, lo_div=%d\n", flo, lo_config, lo_div);
            break;
        }
        //LOG_INFO("flo=%llu, lo_config=%llu, lo_div=%d, i=%d\n", flo, lo_config, lo_div, i);
        lo_config = lo_config << 1;
    }

    return lo_div;
}

ena_e fn_sx_fc_on_calc(uint64_t flo , uint64_t vco_min)
{
    ena_e sx_fc_en;

    /* calc lo_div */
    uint8_t lo_div = fn_calc_lo_div    (vco_min, flo);

    /* calc fvco */
    uint64_t fvco = flo << ((uint64_t)lo_div);

    if(fvco <= 6800000000ULL)
    {
        sx_fc_en = ENA_ON;
    }
    else
    {
        sx_fc_en = ENA_OFF;
    }
    return sx_fc_en;
}
#if 0
int8_t gc080x_sx_status_get (gc080x_handle_t dev_handle , sx_sel_e sx_sel , sts_sx_t * sts)
{

    FUNC_ENTER();
    FUNC_PRINT();
    
    int8_t   ret = 0;
    uint8_t  val_0;
    uint8_t  val_1;
    uint8_t  lut_val[4];
    uint32_t dev_freq = 0;
    
    dev_freq |= ((uint32_t)gc080x_spi_get(dev_handle,0x79C))<<24;
    dev_freq |= ((uint32_t)gc080x_spi_get(dev_handle,0x7A0))<<16;
    dev_freq |= ((uint32_t)gc080x_spi_get(dev_handle,0x7AF))<<8 ;
    dev_freq |= ((uint32_t)gc080x_spi_get(dev_handle,0x7B3))    ;
    
    val_0 = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_en[sx_sel]);
    sts->manual_ena = (ena_e)BITS_GET(val_0,BIT2,BIT2);

    if(sx_sel==SX_TX)
    {
        sts->trx_sel = TX_DIR;
    }
    else
    {
        if(sts->manual_ena==1)
        {
            val_0 = gc080x_spi_get(dev_handle,addr_sx_rx_lo_sel[TRX_CHN1]);
            val_1 = gc080x_spi_get(dev_handle,addr_sx_rx_lo_sel[TRX_CHN2]);
        }
        else
        {
            gc080x_lut_word_get(dev_handle,MAIN_ENSM_LUT,133,lut_val);// STATE13 LOAD rxtx LU2
            val_0 = lut_val[0];
            gc080x_lut_word_get(dev_handle,MAIN_ENSM_LUT,135,lut_val);// STATE13 LOAD rxtx LU2
            val_1 = lut_val[3];
        }
        val_0 = BITS_GET(val_0,BIT5,BIT5);
        val_1 = BITS_GET(val_1,BIT5,BIT5);
        if(val_0||val_1)
        {
            sts->trx_sel = RX_DIR;
        }
        else
        {
            sts->trx_sel = TX_DIR;
        }
    }

    val_0 = gc080x_spi_get(dev_handle,0xD13);
    //xo_mul_e xo_mul_num = (xo_mul_e)BITS_GET(val_0,BIT7,BIT7);
    uint64_t ref_clk   =  (uint64_t)(dev_handle->status.ref_freq* 2);
    uint64_t mmd_int   = 0;
    mmd_int |= ((uint64_t)gc080x_spi_get(dev_handle,addr_sx_dsm_int_h[sx_sel])) << 8ull;
    mmd_int |= ((uint64_t)gc080x_spi_get(dev_handle,addr_sx_dsm_int_l[sx_sel]));

    uint64_t mmd_frac  = 0;
    mmd_frac |= ((uint64_t)gc080x_spi_get(dev_handle,addr_sx_dsm_frac_h[sx_sel])) << 16ull;
    mmd_frac |= ((uint64_t)gc080x_spi_get(dev_handle,addr_sx_dsm_frac_m[sx_sel])) <<  8ull;
    mmd_frac |= ((uint64_t)gc080x_spi_get(dev_handle,addr_sx_dsm_frac_l[sx_sel]))         ;

    sts->vco_freq = (mmd_frac * ref_clk) >> 23ull;
    sts->vco_freq = sts->vco_freq + (ref_clk)*mmd_int;

    sts->frac_mmd = (mmd_frac == 0)? ENA_OFF : ENA_ON ;

    if(sts->manual_ena==1)
    {
        sts->lo_div = gc080x_spi_get(dev_handle,(sx_sel==SX_RX)?0x665:0x72A)+1;
    }
    else
    {
        gc080x_lut_word_get(dev_handle,TRX_BAND_LUT,12,lut_val);
        sts->lo_div = lut_val[0]+1;
    }
    sts->lo_freq =  sts->vco_freq>>((uint64_t)sts->lo_div);

    val_0 = gc080x_spi_get(dev_handle,addr_sx_hw_fcal_cfg[sx_sel]);
    sts->twin = (sx_fxo_twin_e)BITS_GET(val_0,BIT3,BIT2);
    sts->tsu  = (sx_fxo_tsu_e )BITS_GET(val_0,BIT1,BIT0);
    sts->fc_ena = (ena_e)BITS_GET(gc080x_spi_get(dev_handle,0x602),BIT1,BIT1);

    //int i;
    //for(i=0;i<10;i++)
    //{
    //    sts->sx_config[i] = gc080x_spi_get(dev_handle,trx_band)
    //}
    //sts->scap          ;

    //sts->frac_mmd      ;
    //sts->scap_sel      ;
    //
    //gc080x_spi_get(dev_handle,)
    //sts->manual_ena    ;
    //sts->flag_use_sw_cal;

    FUNC_QUIT();
    return ret;

    return 0;
}
#endif

void gc080x_sx_fast_lock_regs_set(gc080x_handle_t dev_handle , sx_sel_e sx_sel, sts_sx_t *sts_new , sts_sx_t *sts_old)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t      * sx_config_reg  ;
    sx_config_reg = (sx_sel==SX_RX)? g_lut_sx_rx_cfg_addr_list : g_lut_sx_tx_cfg_addr_list;

    // update sx_mmd regs
    uint8_t  i;
    uint16_t addr[18];
    uint16_t *p_addr = &addr[0];

    *p_addr = addr_sx_dsm_int_h  [sx_sel];p_addr++; // 0
    *p_addr = addr_sx_dsm_int_l  [sx_sel];p_addr++; // 1
    *p_addr = addr_sx_dsm_frac_h [sx_sel];p_addr++; // 2
    *p_addr = addr_sx_dsm_frac_m [sx_sel];p_addr++; // 3
    *p_addr = addr_sx_dsm_frac_l [sx_sel];p_addr++; // 4
    *p_addr = addr_sx_fcal_tcnt_h[sx_sel];p_addr++; // 5
    *p_addr = addr_sx_fcal_tcnt_l[sx_sel];p_addr++; // 6

    for(i=0;i<10;i++) // 7~16
    {
        *p_addr = sx_config_reg[i];
        p_addr++;
    }
    *p_addr = addr_sx_config_index[sx_sel];p_addr++; // 17

    if(sts_old==NULL)
    {
        uint8_t  *p_val_new  = &(sts_new->mmd_set[0]);
        for(i=0;i<18;i++)
        {
            gc080x_spi_set(dev_handle,addr[i],*p_val_new);
            p_val_new ++;
        }
    }
    else
    {
        uint8_t  *p_val_old  = &(sts_old->mmd_set[0]);
        uint8_t  *p_val_new  = &(sts_new->mmd_set[0]);
        for(i=0;i<18;i++)
        {
            if(*p_val_old!=*p_val_new)
            {
                gc080x_spi_set(dev_handle,addr[i],*p_val_new);
            }
            //gc080x_print("set addr 0x%02x orig 0x%02x new 0x%02x\n",addr[i],*p_val_old,*p_val_new);
            p_val_new++;
            p_val_old++;
        }
    }
    FUNC_QUIT();
}

#ifdef SX_DEBUG_CODE
void ut_fvco_index_calc()
{
    int32_t p1 =      -172;
    int32_t p2 =     64190;
    int32_t p3 = -12020000;
    int32_t p4 =     10800;

    uint32_t gc080x_fvco;
    uint32_t gsred_fvco ;
    uint32_t fvco_old = 12800ull + 100ull;
    uint32_t fvco_new ;
    int32_t i;

    for(i=0;i<71;i++)
    {
        gsred_fvco = (p1*i*i*i+p2*i*i+p3*i)/100000 + p4;
        if(i==0 || i==1 ||i==2)
        {
            fvco_new = fvco_old - 100ull;
        }
        else if(i==3 || i==4)
        {
            fvco_new = fvco_old - 50ull;
        }
        else
        {
            fvco_new = fvco_old - 134 + (i-5);
        }
        fvco_old = fvco_new;
        gc080x_fvco = fvco_new;
        //printf("%4d | %12d  %12d\n",fvco_new,gc080x_fvco,gsred_fvco);
    }

    uint64_t fvco = 12900000000ull;
    uint8_t  index_gc080x;
    uint8_t  index_gcred ;

    //printf("%" PRIu64" %d %d \n",fvco , index_gc080x,index_gcred);

    fvco = 3000000000ull;
    index_gc080x = fvco_index_calc_gc080x(fvco);
    index_gcred  = fvco_index_calc_gsred (fvco);
    //printf("%" PRIu64" %d %d \n",fvco , index_gc080x,index_gcred);

    fvco = 10321000000ull;
    index_gc080x = fvco_index_calc_gc080x(fvco);
    index_gcred  = fvco_index_calc_gsred (fvco);
    //printf("%" PRIu64" %d %d \n",fvco , index_gc080x,index_gcred);

    return;
}

#endif // SX_DEBUG_CODE
/////////////////////////// ref_freq < 90M ////////////////////////////////////////

const uint8_t lut_sx_config_lut_val_0x63A[]      = {0x16,0x15,0x15,0x14,0x17,0x16,0x15,0x15,0x15,0x15,
                                                    0x15,0x15,0x14,0x13,0x13,0x13,0x13,0x13,0x13,0x13,
                                                    0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,
                                                    0x13,0x13,0x13,0x13,0x13,0x12,0x12,0x12,0x12,0x12,
                                                    0x12,0x12,0x12,0x12,0x12,0x12,0x12,0x12,0x12,0x13,
                                                    0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,
                                                    0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x13,0x10,0x10,
                                                    0x10};

const uint8_t lut_sx_config_lut_val_0x63B        = 0x0B;

const uint8_t lut_sx_config_lut_val_0x641[]      = {0x88, 0x44, 0x88};
const uint8_t lut_sx_config_lut_val_0x641_idx[]  = {49, 68};

const uint8_t lut_sx_config_lut_val_0x642        = 0x18;
const uint8_t lut_sx_config_lut_val_0x643        = 0x38;
const uint8_t lut_sx_config_lut_val_0x644        = 0x19;

const uint8_t lut_sx_config_lut_val_0x645        = 0x09;
const uint8_t lut_sx_config_lut_val_0x646        = 0x00;

const uint8_t lut_sx_config_lut_val_0x649[]      = {0xB7,0x9F,0xB7};
const uint8_t lut_sx_config_lut_val_0x649_idx[]  = {49, 68};

const uint8_t lut_sx_config_lut_val_0x64E        = 0x00;

/////////////////////////// ref_freq >= 90M ////////////////////////////////////////

const uint8_t lut_sx_config_lut_val_1_0x63A[]      = {0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x0F,0x0F,0x0E,
                                                    0x0E,0x0E,0x0E,0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,
                                                    0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,0x0D,
                                                    0x0D,0x0D,0x0D,0x0D,0x0D,0x0C,0x0C,0x0C,0x0C,0x0C,
                                                    0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0B,
                                                    0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,
                                                    0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,0x0B,
                                                    0x0B};
                                                    
const uint8_t lut_sx_config_lut_val_1_0x63B        = 0x0B;
const uint8_t lut_sx_config_lut_val_1_0x641        = 0x88;

const uint8_t lut_sx_config_lut_val_1_0x642[]      = {0x1A,0x19,0x18};
const uint8_t lut_sx_config_lut_val_1_0x642_idx[]  = {13, 15};

const uint8_t lut_sx_config_lut_val_1_0x643        = 0x29;
const uint8_t lut_sx_config_lut_val_1_0x644        = 0x19;

const uint8_t lut_sx_config_lut_val_1_0x645        = 0x09;
const uint8_t lut_sx_config_lut_val_1_0x646        = 0x00;

const uint8_t lut_sx_config_lut_val_1_0x649        = 0xB7;
const uint8_t lut_sx_config_lut_val_1_0x64E        = 0x00;

//////////////////////////////////////////////////////////////////////

void fn_sx_band_reg_calc(uint32_t ref_freq ,uint8_t fvco_index, uint8_t val[10])
{
    if(ref_freq <= FREF_FREQ_90M_HZ)
    {
        val[ 0] = lut_sx_config_lut_val_0x63A[fvco_index];
        val[ 1] = lut_sx_config_lut_val_0x63B;
        val[ 2] = extract_value_from_diff_format (fvco_index, lut_sx_config_lut_val_0x641 ,lut_sx_config_lut_val_0x641_idx);
        val[ 3] = lut_sx_config_lut_val_0x642;
        val[ 4] = lut_sx_config_lut_val_0x643;
        val[ 5] = lut_sx_config_lut_val_0x644;
        val[ 6] = lut_sx_config_lut_val_0x645;
        val[ 7] = lut_sx_config_lut_val_0x646 ;
        val[ 8] = extract_value_from_diff_format (fvco_index, lut_sx_config_lut_val_0x649 ,lut_sx_config_lut_val_0x649_idx);
        val[ 9] = lut_sx_config_lut_val_0x64E ;
    }
    else
    {
        val[ 0] = lut_sx_config_lut_val_1_0x63A[fvco_index];
        val[ 1] = lut_sx_config_lut_val_1_0x63B;
        val[ 2] = lut_sx_config_lut_val_1_0x641;
        val[ 3] = extract_value_from_diff_format (fvco_index, lut_sx_config_lut_val_1_0x642 ,lut_sx_config_lut_val_1_0x642_idx);
        val[ 4] = lut_sx_config_lut_val_1_0x643;
        val[ 5] = lut_sx_config_lut_val_1_0x644;
        val[ 6] = lut_sx_config_lut_val_1_0x645;
        val[ 7] = lut_sx_config_lut_val_1_0x646;
        val[ 8] = lut_sx_config_lut_val_1_0x649;
        val[ 9] = lut_sx_config_lut_val_1_0x64E;
    }

}

uint32_t fn_sx_fref_calc(uint32_t dev_freq_hz, xo_mul_e        xo_mul_num)
{
    uint32_t ref_freq = 0;

    ref_freq = dev_freq_hz * fn_xo_mul_calc(dev_freq_hz, xo_mul_num);

    //gc080x_print("Xo Freq(Hz):%d, re_freq(Hz):%d.\n", dev_freq_hz, ref_freq);

    return ref_freq;
}

void gc080x_syspll_init(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();
    /*
    ./GC080X_CMD REG_S 0x605 0xE8
    7    RESERVED                 RO 1
    6    RG_SYSPLL_VCO_IB[1]      RW 1 2'b0x: for 1.92MHz vco frequency; 2'b1x: for 2.4576GHz vco frequency
    5    RG_SYSPLL_VCO_IB[0]      RW 1
    4    RG_SYSPLL_LPF_C1[4]      RW 0 Loop filter C1 select
    3    RG_SYSPLL_LPF_C1[3]      RW 1
    2    RG_SYSPLL_LPF_C1[2]      RW 0
    1    RG_SYSPLL_LPF_C1[1]      RW 0
    0    RG_SYSPLL_LPF_C1[0]      RW 0
    */
    gc080x_spi_set(dev_handle, 0x605, 0xE8);

    /*
    ./GC080X_CMD REG_S 0x6F1 0x15
    7    RESERVED                 RO  0
    6    RESERVED                 RO  0
    5    RG_SYSPLL_VCO_DELAY_RSEL[1]  RW 0 2'b10: for 1.92MHz vco frequency; 2'b01: for 2.4576GHz vco frequency
    4    RG_SYSPLL_VCO_DELAY_RSEL[0]  RW 1
    3    RG_SYSPLL_DIV2_FORAUXADC_EN4 RW 0 Divided by 2 enable in the 4th stage of AUXADC clock post-divider
    2    RG_SYSPLL_DIV5_FORAUXADC_EN3 RW 1 Divided by 5 enable in the 3rd stage of AUXADC clock post-divider
    1    RG_SYSPLL_DIV3_FORAUXADC_EN2 RW 0 Divided by 3 enable in the 2nd stage of AUXADC clock post-divider
    0    RG_SYSPLL_DIV2_FORAUXADC_EN1 RW 1 Divided by 2 enable in the 1st stage of AUXADC clock post-divider
    */
    gc080x_spi_set(dev_handle, 0x6f1, 0x15);

    /*
    ./GC080X_CMD REG_S 0x613 0x01
    7    RG_SYSPLL_SDM_TESTMODEP      RW 0 Reserved
    6    RG_SYSPLL_SDM_SEL[1]         RW 0 SDM struncture select 2’b00: MASH, 2’b01: SLFF, 2’b10/2’b11: SLF2
    5    RG_SYSPLL_SDM_SEL[0]         RW 0
    4    RG_SYSPLL_SDM_MASH_ORDER[1]  RW 0 SDM mash order select MASH order: 2’b00/2’b01: 1st order, 2’b10: 2nd order
    3    RG_SYSPLL_SDM_MASH_ORDER[0]  RW 0
    2    RG_SYSPLL_SDM_DITHERIN_EN    RW 0 in SLFF: 1'b1: add dither after LSB. 1'b0: no dither
    1    RG_SYSPLL_SDM_DITHER_EN      RW 0 in Mash: 1'b1: add dither after LSB. 1'b0: no dither in SLFF: 1'b1: add dither in quantizer. 1'b0: no dither in quantizer.
    0    RG_SYSPLL_SDM_BYPASS         RW 1 SDM bypass enable, the division ratio is restricted with integer typer
    */
    gc080x_spi_set(dev_handle, 0x613, 0x01);

    /*
    ./GC080X_CMD REG_S 0x601 0x8F
    7    RG_SYSPLL_DIGCLK_EN          RW 1
    6    RG_SYSPLL_PFD_IN_SW_EN       RW 0 PFD inputs select. Set this bit to 1 if PFD inputs wrong connected.
    5    RESERVED                     RO 0
    4    RG_SYSPLL_SDM_EN             RW 0 SDM enable
    3    RG_SYSPLL_CP_EN              RW 1 Charge-pump enable
    2    RG_SYSPLL_VCO_CORE_EN        RW 1 VCO enable
    1    RG_SYSPLL_PFD_EN             RW 1 PFD enable
    0    RG_SYSPLL_MMD_EN             RW 1 MMD enable
    */
    gc080x_spi_set(dev_handle, 0x601, 0x8f);

    /*
    ./GC080X_CMD REG_S 0x60B 0x03
    7    RG_SYSPLL_DIG_SEL_FREF        RW 0 in pll bypass mode : 0 --- f_clk_dig=fref/8; 1 --- f_clk_dig=fref.
    6    RG_SYSPLL_RESET_BAR           RW 0 Reserved
    5    RG_SYSPLL_MMD_FSEL[1]         RW 0 Reserved
    4    RG_SYSPLL_MMD_FSEL[0]         RW 0 Reserved
    3    RG_SYSPLL_REF_CLOCK_SCALER[1] RW 0 Reserved
    2    RG_SYSPLL_REF_CLOCK_SCALER[0] RW 0 Reserved
    1    RG_SYSPLL_CP_OP2_EN           RW 1 OP2 in charge-pump enable
    0    RG_SYSPLL_CP_OP1_EN           RW 1 OP1 in charge-pump enable
    */
    gc080x_spi_set(dev_handle, 0x60b, 0x03);

    /*
    ./GC080X_CMD REG_S 0x602 0x00
    7    DA_TX1DAC_FC_EN          RW 0 it's belong to DAC ANA TOP
    6    DA_TX2DAC_FC_EN          RW 0 it's belong to DAC ANA TOP
    5    DA_TX1DAC_SW_OFF         RW 0 it's belong to DAC DIG TOP
    4    DA_TX2DAC_SW_OFF         RW 0 it's belong to DAC DIG TOP
    3    RESERVED                 RO 0
    2    RESERVED                 RO 0
    1    RG_SX_VCO_BIAS_FC_EN     RW 0 SX MBIAS fast charge enable ，its DA config inside with RG suffix
    0    DA_SYSPLL_CP_FC_EN       RW 0 Charge-pump fast charge enable. DA_SX_CP_EN and DA_SX2_CP_FC_EN go to high together,
                                       and DA_SX2_CP_FC_EN remains high for at least 10us before return to low.
    */
    gc080x_spi_set(dev_handle, 0x602, 0x02);

    /*
    ./GC080X_CMD REG_S 0x600 0x0B
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    RG_SYSPLL_BYPASS         RW 0 Bypass mode select, Xtal clock is selected to the output of PLL when high
    4    RG_SYSPLL_CAL_EN         RW 0 Calibration enable, power down PFD in calibration mode
    3    MANUAL_SYSPLL_FCAL_EN    RW 1 If high select register DA_SYSPLL_VCO_SCAP[5:0] else select hardware output
    2    RG_SYSPLL_SDM_VLD        RW 0 SDM configuratioin valid. Rising edge is used to valid the configuration. Pulse width should be larger than two clock cycles.
    1    RG_SYSPLL_SDM_RESET_BAR  RW 1 SDM reset, low active, which should be remained to  "0" for two clock cycles after SX LDO is ready(fast charge finishes)
    0    MANUAL_SYSPLL_EN         RW 1 SYSPLL manual enable
    */
    gc080x_spi_set(dev_handle, 0x600, 0x0B);

    /*
    ./GC080X_CMD REG_S 0x600 0x0B
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    RG_SYSPLL_BYPASS         RW 0 Bypass mode select, Xtal clock is selected to the output of PLL when high
    4    RG_SYSPLL_CAL_EN         RW 0 Calibration enable, power down PFD in calibration mode
    3    MANUAL_SYSPLL_FCAL_EN    RW 1 If high select register DA_SYSPLL_VCO_SCAP[5:0] else select hardware output
    2    RG_SYSPLL_SDM_VLD        RW 0 SDM configuratioin valid. Rising edge is used to valid the configuration. Pulse width should be larger than two clock cycles.
    1    RG_SYSPLL_SDM_RESET_BAR  RW 1 SDM reset, low active, which should be remained to  "0" for two clock cycles after SX LDO is ready(fast charge finishes)
    0    MANUAL_SYSPLL_EN         RW 1 SYSPLL manual enable
    */
    gc080x_spi_set(dev_handle, 0x604, 0x0B);

    /*
    ./GC080X_CMD REG_S 0x60A 0x30
    7    RESERVED                 RO 0
    6    RESERVED                 RO 0
    5    DA_SYSPLL_VCO_SCAP[5]    RW 1 VCO capacitor select
    4    DA_SYSPLL_VCO_SCAP[4]    RW 1
    3    DA_SYSPLL_VCO_SCAP[3]    RW 0
    2    DA_SYSPLL_VCO_SCAP[2]    RW 0
    1    DA_SYSPLL_VCO_SCAP[1]    RW 0
    0    DA_SYSPLL_VCO_SCAP[0]    RW 0
    */
    gc080x_spi_set(dev_handle, 0x60a, 0x30);

    FUNC_QUIT();
    return;
}

typedef struct test_node_switch_cfg {
    internal_tested_node_e tested;
    connected_wire_e connected;
    uint16_t ctrl_reg;
    reg_bit_e ctrl_bit;
} test_node_switch_cfg_t;

typedef struct switch_map_cfg {
    connected_wire_e node1;
    connected_wire_e node2;
    uint16_t ctrl_reg;
    reg_bit_e ctrl_bit;
} switch_map_cfg_t;

typedef struct sub_select_cfg {
    sub_tested_obj_e sub_obj;
    uint16_t ctrl_reg;
    uint8_t value;
} sub_select_cfg_t;

static test_node_switch_cfg_t g_test_dc_cfg_list[] = {
    //{TX1_VP_OFFCAL,            MT1P, 0x83A, BIT0},
    //{TX1_VN_OFFCAL,            MT1N, 0x83A, BIT0},
    //{TX2_VP_OFFCAL,            MT2P, 0x83A, BIT4},
    //{TX2_VN_OFFCAL,            MT2N, 0x83A, BIT4},
    {SX_VCO_DC_TEST_OUT,       MT2P, 0x82A, BIT3},
    {SXTX_DC_TEST_OUT,         MT2P, 0x82A, BIT6},
    {X4_DC_TEST_OUT,           MT2P, 0xD2B, BIT0},
    {AUXADC2_DC_ATST1,         MT2P, 0x842, BIT5},
    {TX1_TEST_DC,              MT1P, 0x82B, BIT4},
    {RX1_DC_T1P,               MT1P, 0x82C, BIT7},
    {SXRX_DC_TEST_OUT,         MT1P, 0x82A, BIT5},
    {SX_XO_DC_TEST_OUT,        MT1P, 0x82A, BIT1},
    {AUXADC1_DC_ATST1,         MT1P, 0x842, BIT7},
    {RX2_DC_T2P,               MT2P, 0x82C, BIT3},
    {TX2_TEST_DC,              MT2P, 0x82B, BIT5},
    {TX1_TEST_TX1DAC_TESTP_DC, MT1P, 0x840, BIT4},
    {TX1_TEST_TX1DAC_TESTN_DC, MT1N, 0x840, BIT4},
    {SYSPLL_TSIG1,             MT1P, 0x82A, BIT2},
    {SYSPLL_TSIG2,             MT1N, 0x82A, BIT2},
    {TX2_TEST_TX2DAC_TESTP_DC, MT2P, 0x83F, BIT4},
    {TX2_TEST_TX2DAC_TESTN_DC, MT2N, 0x83F, BIT4},
    {CM_DC_TP,                 MT1P, 0x841, BIT4},
    {TX1_AMPDET_DCP,           MT1P, 0xD35, BIT1},
    {TX1_AMPDET_DCN,           MT1N, 0xD35, BIT1},
    {TXMON1_2XLO_AMPDET_DCP,   MT1P, 0xD35, BIT3},
    {TXMON1_2XLO_AMPDET_DCN,   MT1N, 0xD35, BIT3},
    {TX2_AMPDET_DCP,           MT2P, 0xD35, BIT0},
    {TX2_AMPDET_DCN,           MT2N, 0xD35, BIT0},
    {TXMON2_2XLO_AMPDET_DCP,   MT2P, 0xD35, BIT2},
    {TXMON2_2XLO_AMPDET_DCN,   MT2N, 0xD35, BIT2},
    {SX_VCO_LDO_DC_TEST,       MT1P, 0x828, BIT0},
    {SXLF_LDO_DC_TEST,         MT1P, 0x828, BIT1},
    {SYSPLL_LDO_DC_TEST,       MT1P, 0x828, BIT2},
    {TXABB_LDO_DC_TEST,        MT1P, 0x829, BIT0},
    {TXDAC_LDO_DC_TEST,        MT1P, 0x829, BIT1},
    {TXFE_LDO_DC_TEST,         MT1P, 0x829, BIT2},
    {SXTX_LDO_DC_TEST,         MT1P, 0x829, BIT3},
    {RXADC_LDO_DC_TEST,        MT1P, 0x829, BIT4},
    {RXFE_LDO_DC_TEST,         MT1P, 0x829, BIT5},
    {SXRX_LDO_DC_TEST,         MT1P, 0x829, BIT6},
    //new add
    {RX1FE_DC_TEST,            MT1P, 0x82C, BIT1},
    {RX2FE_DC_TEST,            MT2P, 0x82C, BIT5},
    {RX1SX_LO_DC_TEST,         MT1P, 0x82C, BIT2},
    {RX2SX_LO_DC_TEST,         MT2P, 0x82C, BIT6},
    {TX1ABB_OP_DC_TEST,        MT1P, 0x83A, BIT1},
    {TX2ABB_OP_DC_TEST,        MT2P, 0x83A, BIT5},
    {TX1ABB_PGEN_DC_TEST,      MT1P, 0x83A, BIT2},
    {TX2ABB_PGEN_DC_TEST,      MT2P, 0x83A, BIT6},
    {TX1IQM_DC_TEST,           MT1P, 0x82B, BIT2},
    {TX2IQM_DC_TEST,           MT2P, 0x82B, BIT0},
    {TX1PA_DC_TEST,            MT1P, 0x82B, BIT3},
    {TX2PA_DC_TEST,            MT2P, 0x82B, BIT1},
    {SYSPLL_VCO_TEST,          MT1P, 0x82A, BIT4},
    {SYSPLL_CP_TEST,           MT1P, 0x82D, BIT2},
    {SYSPLL_TEST,              MT1P, 0x82F, BIT3}
};

static test_node_switch_cfg_t g_test_ac_cfg_list[] = {
    {TX1_TEST_IF_IP,         PAD_T1P, 0x839, BIT1},
    {TX1_TEST_IF_IN,         PAD_T1N, 0x839, BIT0},
    {TX1_TEST_IF_QP,         PAD_T1P, 0x839, BIT3},
    {TX1_TEST_IF_QN,         PAD_T1N, 0x839, BIT2},
    {TX2_TEST_IF_IP,         PAD_T2P, 0x839, BIT5},
    {TX2_TEST_IF_IN,         PAD_T2N, 0x839, BIT4},
    {TX2_TEST_IF_QP,         PAD_T2P, 0x839, BIT7},
    {TX2_TEST_IF_QN,         PAD_T2N, 0x839, BIT6},
    {AUXADC1_SIG_IP_ATST,    PAD_T1P, 0x842, BIT6},
    {AUXADC1_SIG_IN_ATST,    PAD_T1N, 0x842, BIT6},
    {AUXADC2_SIG_IP_ATST,    PAD_T2P, 0x842, BIT4},
    {AUXADC2_SIG_IN_ATST,    PAD_T2N, 0x842, BIT4},
    {RX2ADC_SIG_I_IP_ATST,   PAD_T2P, 0x838, BIT5},
    {RX2ADC_SIG_I_IN_ATST,   PAD_T2N, 0x838, BIT4},
    {RX2ADC_SIG_Q_IP_ATST,   PAD_T2P, 0x838, BIT7},
    {RX2ADC_SIG_Q_IN_ATST,   PAD_T2N, 0x838, BIT6},
    {RX1ADC_SIG_I_IP_ATST,   PAD_T1P, 0x838, BIT1},
    {RX1ADC_SIG_I_IN_ATST,   PAD_T1N, 0x838, BIT0},
    {RX1ADC_SIG_Q_IP_ATST,   PAD_T1P, 0x838, BIT3},
    {RX1ADC_SIG_Q_IN_ATST,   PAD_T1N, 0x838, BIT2},
    {RX1_TIA_IP_T1P,         PAD_T1P, 0x837, BIT5},
    {RX1_TIA_QP_T1P,         PAD_T1P, 0x837, BIT7},
    {RX1_IF_IP_T1P,          PAD_T1P, 0x837, BIT1},
    {RX1_IF_QP_T1P,          PAD_T1P, 0x837, BIT3},
    {RX1_TIA_IN_T1N,         PAD_T1N, 0x837, BIT4},
    {RX1_TIA_QN_T1N,         PAD_T1N, 0x837, BIT6},
    {RX1_IF_IN_T1N,          PAD_T1N, 0x837, BIT0},
    {RX1_IF_QN_T1N,          PAD_T1N, 0x837, BIT2},
    {RX2_TIA_IP_T2P,         PAD_T2P, 0x836, BIT5},
    {RX2_TIA_QP_T2P,         PAD_T2P, 0x836, BIT7},
    {RX2_IF_IP_T2P,          PAD_T2P, 0x836, BIT1},
    {RX2_IF_QP_T2P,          PAD_T2P, 0x836, BIT3},
    {RX2_TIA_IN_T2N,         PAD_T2N, 0x836, BIT4},
    {RX2_TIA_QN_T2N,         PAD_T2N, 0x836, BIT6},
    {RX2_IF_IN_T2N,          PAD_T2N, 0x836, BIT0},
    {RX2_IF_QN_T2N,          PAD_T2N, 0x836, BIT2},
    {SX_XO_CLK_TEST_OUT,     PAD_T1P, 0x82F, BIT2},
    {SXTX_MMD_FOUT_TEST,     PAD_T2P, 0x82F, BIT6},
    {SXRX_MMD_FOUT_TEST,     PAD_T1P, 0x82F, BIT5},
    {TX1_TEST_SX_LO_DLL_CLK, PAD_T1P, 0x82E, BIT2},
    {TX2_TEST_SX_LO_DLL_CLK, PAD_T2P, 0x82E, BIT3},
    {SYSPLL_TO_TXDAC_CLK,    PAD_T1N, 0x83C, BIT3},
    {SYSPLL_TO_RXADC_CLK,    PAD_T1N, 0x83C, BIT2},
    {SYSPLL_TO_DIG_CLK,      PAD_T1N, 0x83C, BIT1},
    {SYSPLL_TO_AUXADC_CLK,   PAD_T1N, 0x83C, BIT0},
    {SYSPLL_MMD_FREQ_OUT,    PAD_T1N, 0x82F, BIT7},
    {CAL160M_TEST,           PAD_T1N, 0xD2B, BIT7},
    {CLK_X2_TEST,            PAD_T1N, 0xD2B, BIT6},
    {CLK_X4_TEST,            PAD_T1N, 0xD2B, BIT5},
    {GT_X2_TEST,             PAD_T1N, 0xD2B, BIT4}
};

static test_node_switch_cfg_t g_auxadc_read_directly_cfg_list[] = {
    {RX1_VPDET_OUT, AUXADC1_SIG_IP, 0x668, BIT4},
    {RX2_VPDET_OUT, AUXADC2_SIG_IP, 0x686, BIT5},
    {TX1SQP,        AUXADC1_SIG_IP, 0x741, BIT4},
    {TX1SQN,        AUXADC1_SIG_IN, 0x741, BIT4},
    {TX2SQP,        AUXADC2_SIG_IP, 0x789, BIT3},
    {TX2SQN,        AUXADC2_SIG_IN, 0x789, BIT3},
    {TX1_VP_OFFCAL, AUXADC1_SIG_IP, 0x83A, BIT0},
    {TX1_VN_OFFCAL, AUXADC1_SIG_IN, 0x83A, BIT0},
    {TX2_VP_OFFCAL, AUXADC2_SIG_IP, 0x83A, BIT4},
    {TX2_VN_OFFCAL, AUXADC2_SIG_IN, 0x83A, BIT4}
};

static test_node_switch_cfg_t g_gnd_cfg_list[] = {
    {AVSS, MT1P, 0x842, BIT0},
    {AVSS, MT1N, 0x842, BIT1},
    {AVSS, MT2P, 0x842, BIT2},
    {AVSS, MT2N, 0x842, BIT3}
};

static switch_map_cfg_t g_auxadc_mt_map_cfg_list[] = {
    {AUXADC1_SIG_IP, MT1P, 0x843, BIT0},
    {AUXADC1_SIG_IN, MT1N, 0x843, BIT1},
    {AUXADC2_SIG_IP, MT2P, 0x843, BIT2},
    {AUXADC2_SIG_IN, MT2N, 0x843, BIT3}
};

static switch_map_cfg_t g_outter_mt_map_cfg_list[] = {
    {PAD_T1P, MT1P, 0x843, BIT4},
    {PAD_T1N, MT1N, 0x843, BIT5},
    {PAD_T2P, MT2P, 0x843, BIT6},
    {PAD_T2N, MT2N, 0x843, BIT7}
};

static sub_select_cfg_t g_sub_select_cfg_list[] = {
    /* SX_MBIAS_DC sub */
    {SX_MBIAS__AVDD18_SXVCO,         0x834, 0x00},
    {SX_MBIAS__SX_VCO_VCTRL_BIAS,    0x834, 0x01},
    {SX_MBIAS__SX_VCO_VAR_BIAS,      0x834, 0x02},
    {SX_MBIAS__SX_VCO_VB_0p8V,       0x834, 0x03},
    {SX_MBIAS__SX_VCO_SW_0p3V,       0x834, 0x04},
    {SX_MBIAS__VCAS_PP,              0x834, 0x05},
    {SX_MBIAS__VB_PP,                0x834, 0x06},
    {SX_MBIAS__IPP10uA_SXVCO,        0x834, 0x07},
    
    /* SXRX_DC sub */
    {SXRX__VDD_VCO,                  0x830, 0x00},
    {SXRX__LDO_SX_PCM_VBNCAS,        0x830, 0x01},
    {SXRX__LDO_SX_PCM_VBPCAS,        0x830, 0x02},
    {SXRX__SX_VCO_VCTRL_TEST_OUT,    0x830, 0x03},
    {SXRX__SX_CP_VBP_TEST,           0x830, 0x04},
    {SXRX__SX_CP_VBN_TEST,           0x830, 0x05},
    {SXRX__VSUP_VCO_BUF,             0x830, 0x06},
    {SXRX__VSUP_LDO,                 0x830, 0x07},

    /* SXTX_DC sub */
    {SXTX__VDD_VCO,                  0x830, 0x00},
    {SXTX__LDO_SX_PCM_VBNCAS,        0x830, 0x10},
    {SXTX__LDO_SX_PCM_VBPCAS,        0x830, 0x20},
    {SXTX__SX_VCO_VCTRL_TEST_OUT,    0x830, 0x30},
    {SXTX__SX_CP_VBP_TEST,           0x830, 0x40},
    {SXTX__SX_CP_VBN_TEST,           0x830, 0x50},
    {SXTX__VSUP_VCO_BUF,             0x830, 0x60},
    {SXTX__VSUP_LDO,                 0x830, 0x70},

    /* RXFE DC sub */
    {RXFE__TP_MIXCN_VBLO_IP_HG,      0x835, 0x00},
    {RXFE__TP_MIXCP_VBLO_IP_HG,      0x835, 0x01},
    {RXFE__TP_MIXBN_VBLO_IP_HG,      0x835, 0x02},
    {RXFE__TP_MIXBP_VBLO_IP_HG,      0x835, 0x03},
    {RXFE__TP_MIXAN_VBLO_IP_HG,      0x835, 0x04},
    {RXFE__TP_MIXAP_VBLO_IP_HG,      0x835, 0x05},
    {RXFE__AVDD12_RX,                0x835, 0x06},

    /* TX1ABB DC sub */
    {TX1ABB__AVSS,                   0x833, 0x00},
    {TX1ABB__AVDD12,                 0x833, 0x01},
    {TX1ABB__VOCM,                   0x833, 0x02},
    {TX1ABB__VICM,                   0x833, 0x03},
    {TX1ABB__VBN,                    0x833, 0x04},
    {TX1ABB__VBNCAS,                 0x833, 0x05},
    {TX1ABB__VBPCAS,                 0x833, 0x06},
    {TX1ABB__VBP,                    0x833, 0x07},

    /* TX1ABB DC sub */
    {TX1ABB__BB0,                    0x833, 0x00},
    {TX1ABB__BB4,                    0x833, 0x04},

    /* TX1IQM DC sub */
    {TX1IQM__FRAC_DCVC,              0x833, 0x00},
    {TX1IQM__FRAC_DCP,               0x833, 0x10},
    {TX1IQM__FRAC_DCM,               0x833, 0x20},
    {TX1IQM__DLL_VCTRL,              0x833, 0x30},
    {TX1IQM__DLL_CP_VBP,             0x833, 0x40},
    {TX1IQM__DLL_CP_VBN,             0x833, 0x50},
    {TX1IQM__VBLO,                   0x833, 0x60},
    {TX1IQM__AVDD12,                 0x833, 0x70},

    /* TX1PA DC sub */
    {TX1PA__VBNMOS_DA,               0x832, 0x00},
    {TX1PA__VBPMOS_DA,               0x832, 0x01},
    {TX1PA__VCM_DA,                  0x832, 0x02},
    {TX1PA__VBNMOS_PA,               0x832, 0x03},
    {TX1PA__VBPMOS_PA,               0x832, 0x04},
    {TX1PA__VCM_PA,                  0x832, 0x05},
    {TX1PA__AVDD12_1,                0x832, 0x06},
    {TX1PA__AVDD12_2,                0x832, 0x07},

    /* TX2ABB DC sub */
    {TX2ABB__AVSS,                   0x832, 0x00},
    {TX2ABB__AVDD12,                 0x832, 0x10},
    {TX2ABB__VOCM,                   0x832, 0x20},
    {TX2ABB__VICM,                   0x832, 0x30},
    {TX2ABB__VBN,                    0x832, 0x40},
    {TX2ABB__VBNCAS,                 0x832, 0x50},
    {TX2ABB__VBPCAS,                 0x832, 0x60},
    {TX2ABB__VBP,                    0x832, 0x70},

    /* TX2ABB DC sub */
    {TX2ABB__BB0,                    0x832, 0x00},
    {TX2ABB__BB4,                    0x832, 0x40},

    /* TX2IQM DC sub */
    {TX2IQM__FRAC_DCVC,              0x831, 0x00},
    {TX2IQM__FRAC_DCP,               0x831, 0x01},
    {TX2IQM__FRAC_DCM,               0x831, 0x02},
    {TX2IQM__DLL_VCTRL,              0x831, 0x03},
    {TX2IQM__DLL_CP_VBP,             0x831, 0x04},
    {TX2IQM__DLL_CP_VBN,             0x831, 0x05},
    {TX2IQM__VBLO,                   0x831, 0x06},
    {TX2IQM__AVDD12,                 0x831, 0x07},

    /* TX2PA DC sub */
    {TX2PA__VBNMOS_DA,               0x831, 0x00},
    {TX2PA__VBPMOS_DA,               0x831, 0x10},
    {TX2PA__VCM_DA,                  0x831, 0x20},
    {TX2PA__VBNMOS_PA,               0x831, 0x30},
    {TX2PA__VBPMOS_PA,               0x831, 0x40},
    {TX2PA__VCM_PA,                  0x831, 0x50},
    {TX2PA__AVDD12_1,                0x831, 0x60},
    {TX2PA__AVDD12_2,                0x831, 0x70},

    /* RXADC */
    {RXADC__I,                       0x835, 0x06},
    {RXADC__Q,                       0x835, 0x07},
    {RXADC__SUB1ADC_I_REF,           0x83E, 0x10},
    {RXADC__SUB2ADC_I_REF,           0x83E, 0x20},
    {RXADC__REFADC_I_REF,            0x83E, 0x50},
    {RXADC__VB1V_GEN_I,              0x83E, 0x60},
    {RXADC__SUB1ADC_Q_REF,           0x83E, 0x10},
    {RXADC__SUB2ADC_Q_REF,           0x83E, 0x20},
    {RXADC__REFADC_Q_REF,            0x83E, 0x50},
    {RXADC__VB1V_GEN_Q,              0x83E, 0x60},

    /* TXDAC */
    {TX1DAC__AVSS_TXDACI,            0x840, 0x50},
    {TX1DAC__TXDACI_I4CAL,           0x840, 0x51},
    {TX1DAC__TXDACI_IMSBSEG,         0x840, 0x52},
    {TX1DAC__TXDACI_CALDAC_VGP1,     0x840, 0x53},
    {TX1DAC__TXDACI_LSB_VGP2,        0x840, 0x54},
    {TX1DAC__TXDACI_LSB_VGP1,        0x840, 0x55},
    {TX1DAC__TXDACI_MSB_VGP2,        0x840, 0x56},
    {TX1DAC__TXDACI_MSB_VGP1,        0x840, 0x57},
    {TX1DAC__AVSS_TXDACQ,            0x840, 0x90},
    {TX1DAC__TXDACQ_I4CAL,           0x840, 0x91},
    {TX1DAC__TXDACQ_IMSBSEG,         0x840, 0x92},
    {TX1DAC__TXDACQ_CALDAC_VGP1,     0x840, 0x93},
    {TX1DAC__TXDACQ_LSB_VGP2,        0x840, 0x94},
    {TX1DAC__TXDACQ_LSB_VGP1,        0x840, 0x95},
    {TX1DAC__TXDACQ_MSB_VGP2,        0x840, 0x96},
    {TX1DAC__TXDACQ_MSB_VGP1,        0x840, 0x97},
    {TX2DAC__AVSS_TXDACI,            0x83F, 0x50},
    {TX2DAC__TXDACI_I4CAL,           0x83F, 0x51},
    {TX2DAC__TXDACI_IMSBSEG,         0x83F, 0x52},
    {TX2DAC__TXDACI_CALDAC_VGP1,     0x83F, 0x53},
    {TX2DAC__TXDACI_LSB_VGP2,        0x83F, 0x54},
    {TX2DAC__TXDACI_LSB_VGP1,        0x83F, 0x55},
    {TX2DAC__TXDACI_MSB_VGP2,        0x83F, 0x56},
    {TX2DAC__TXDACI_MSB_VGP1,        0x83F, 0x57},
    {TX2DAC__AVSS_TXDACQ,            0x83F, 0x90},
    {TX2DAC__TXDACQ_I4CAL,           0x83F, 0x91},
    {TX2DAC__TXDACQ_IMSBSEG,         0x83F, 0x92},
    {TX2DAC__TXDACQ_CALDAC_VGP1,     0x83F, 0x93},
    {TX2DAC__TXDACQ_LSB_VGP2,        0x83F, 0x94},
    {TX2DAC__TXDACQ_LSB_VGP1,        0x83F, 0x95},
    {TX2DAC__TXDACQ_MSB_VGP2,        0x83F, 0x96},
    {TX2DAC__TXDACQ_MSB_VGP1,        0x83F, 0x97},

    /* LDO DC sub */
    {VFB_DC,                         0x835, 0x00},
    {STB2_DC,                        0x835, 0x01},
    {VREF_DC,                        0x835, 0x02},
    {LDO_VERR_AMP_DC,                0x835, 0x03},

    /* syspll DC sub */
    {SYSPLL__CP_VBP_TEST,            0x834, 0x00},
    {SYSPLL__CP_VBN_TEST,            0x834, 0x10},
    {SYSPLL__VC_TEST,                0x834, 0x20},
    {SYSPLL__VBP_VCO_TEST,           0x834, 0x30},
    {SYSPLL__VPP2_TEST,              0x834, 0x40},
    {SYSPLL__VPP1_TEST,              0x834, 0x50},
    {SYSPLL__AVDD12_SYSPLL_CLK,      0x834, 0x60},
    {SYSPLL__AVDD12_VCO_SYSPLL_VCO,  0x834, 0x70},

    /* MDIG DC */
    {MDIG__DC,                       0x835, 0x04}
};

static int8_t __testmux_cfg(
        void          * dev_handle,
        test_node_switch_cfg_t * list,
        int16_t                  len,
        internal_tested_node_e   tested,
        uint8_t                  enable
)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t rslt = GC080X_OK;
    int16_t i;
    uint8_t val;
    for (i = 0; i < len; i++)
    {
        if (list[i].tested == tested)
        {
            val = gc080x_spi_get(dev_handle,list[i].ctrl_reg);
            val = BITS_SET(enable,val,list[i].ctrl_bit,list[i].ctrl_bit);
            gc080x_spi_set(dev_handle,list[i].ctrl_reg,val);
            rslt = GC080X_OK;
            break;
        }
        else
        {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

void gc080x_testmux_clr(gc080x_handle_t dev_handle)
{
    FUNC_ENTER();
    FUNC_PRINT();    
    uint8_t reg_val;

    reg_val = gc080x_spi_get(dev_handle, 0xD35);
    reg_val = reg_val & 0xF0;
    gc080x_spi_set(dev_handle, 0xD35, reg_val);

    reg_val = gc080x_spi_get(dev_handle,0x741);
    reg_val = BITS_SET(0,reg_val,BIT4,BIT4);
    gc080x_spi_set(dev_handle,0x741,reg_val);

    reg_val = gc080x_spi_get(dev_handle,0x789);
    reg_val = BITS_SET(0,reg_val,BIT3,BIT3);
    gc080x_spi_set(dev_handle,0x789,reg_val);

    gc080x_spi_set(dev_handle, 0x828, 0x00);
    gc080x_spi_set(dev_handle, 0x829, 0x00);
    gc080x_spi_set(dev_handle, 0x82A, 0x00);
    gc080x_spi_set(dev_handle, 0x82B, 0x00);
    gc080x_spi_set(dev_handle, 0x82C, 0x00);
    gc080x_spi_set(dev_handle, 0x82D, 0x00);
    gc080x_spi_set(dev_handle, 0x82E, 0x00);
    gc080x_spi_set(dev_handle, 0x82F, 0x00);
    gc080x_spi_set(dev_handle, 0x830, 0x00);
    gc080x_spi_set(dev_handle, 0x831, 0x00);
    gc080x_spi_set(dev_handle, 0x832, 0x00);
    gc080x_spi_set(dev_handle, 0x833, 0x00);
    gc080x_spi_set(dev_handle, 0x834, 0x00);
    gc080x_spi_set(dev_handle, 0x835, 0x00);
    gc080x_spi_set(dev_handle, 0x836, 0x00);
    gc080x_spi_set(dev_handle, 0x837, 0x00);
    gc080x_spi_set(dev_handle, 0x838, 0x00);
    gc080x_spi_set(dev_handle, 0x839, 0x00);
    gc080x_spi_set(dev_handle, 0x83A, 0x00);
    gc080x_spi_set(dev_handle, 0x83B, 0x00);
    gc080x_spi_set(dev_handle, 0x83C, 0x00);
    gc080x_spi_set(dev_handle, 0x83D, 0x00);
    gc080x_spi_set(dev_handle, 0x83E, 0x00);
    gc080x_spi_set(dev_handle, 0x83F, 0x00);
    gc080x_spi_set(dev_handle, 0x840, 0x00);
    gc080x_spi_set(dev_handle, 0x841, 0x00);
    gc080x_spi_set(dev_handle, 0x842, 0x00);
    gc080x_spi_set(dev_handle, 0x843, 0x00);
    gc080x_spi_set(dev_handle, 0xD2B, 0x00);
    FUNC_QUIT();    
}

int8_t gc080x_testmux_node_cfg(gc080x_handle_t dev_handle, 
          internal_tested_node_e tested, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();        
    int8_t rslt = GC080X_OK;
    int16_t len;

    len = sizeof(g_test_dc_cfg_list) / sizeof(test_node_switch_cfg_t);
    rslt = __testmux_cfg(dev_handle, g_test_dc_cfg_list, len, tested, enable);
    if (rslt == GC080X_OK)
    {
        FUNC_QUIT();
        return rslt;
    }

    len = sizeof(g_test_ac_cfg_list) / sizeof(test_node_switch_cfg_t);
    rslt = __testmux_cfg(dev_handle, g_test_ac_cfg_list, len, tested, enable);
    if (rslt == GC080X_OK)
    {
        FUNC_QUIT();
        return rslt;
    }

    len = sizeof(g_auxadc_read_directly_cfg_list) / sizeof(test_node_switch_cfg_t);
    rslt = __testmux_cfg(dev_handle, g_auxadc_read_directly_cfg_list, len, tested, enable);
    FUNC_QUIT();
    
    return rslt;
}

int8_t gc080x_testmux_mt_cfg(gc080x_handle_t dev_handle, 
                                    connected_wire_e intermediate, 
                                    connected_wire_e test, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();        
    int8_t  rslt = GC080X_OK;
    int16_t i, len;
    uint8_t val;
    len = sizeof(g_auxadc_mt_map_cfg_list) / sizeof(switch_map_cfg_t);
    for (i = 0; i < len; i++)
    {
        if ((g_auxadc_mt_map_cfg_list[i].node2 == intermediate) && 
                      (g_auxadc_mt_map_cfg_list[i].node1 == test))
        {
            val = gc080x_spi_get(dev_handle, g_auxadc_mt_map_cfg_list[i].ctrl_reg);
            val = BITS_SET(enable,val, g_auxadc_mt_map_cfg_list[i].ctrl_bit, g_auxadc_mt_map_cfg_list[i].ctrl_bit);
            gc080x_spi_set(dev_handle,g_auxadc_mt_map_cfg_list[i].ctrl_reg,val);
            FUNC_QUIT();
            return GC080X_OK;
        } else {
            rslt = GC080X_ERR_PARA;
        }
    }

    len = sizeof(g_outter_mt_map_cfg_list) / sizeof(switch_map_cfg_t);
    for (i = 0; i < len; i++) {
        if ((g_outter_mt_map_cfg_list[i].node2 == intermediate) &&
                (g_outter_mt_map_cfg_list[i].node1 == test))
        {
            val = gc080x_spi_get(dev_handle, g_outter_mt_map_cfg_list[i].ctrl_reg);
            val = BITS_SET(enable,val, g_outter_mt_map_cfg_list[i].ctrl_bit, g_outter_mt_map_cfg_list[i].ctrl_bit);
            gc080x_spi_set(dev_handle,g_outter_mt_map_cfg_list[i].ctrl_reg,val);

            FUNC_QUIT();
            return GC080X_OK;
        } else {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_testmux_gnd_cfg(gc080x_handle_t dev_handle, 
                       connected_wire_e intermediate, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();        
    int8_t rslt = GC080X_OK;
    int16_t i, len;
    uint8_t val;

    len = sizeof(g_gnd_cfg_list) / sizeof(test_node_switch_cfg_t);
    for (i = 0; i < len; i++)
    {
        if (g_gnd_cfg_list[i].connected == intermediate)
        {
            val = gc080x_spi_get(dev_handle, g_gnd_cfg_list[i].ctrl_reg);
            val = BITS_SET(enable,val, g_gnd_cfg_list[i].ctrl_bit, g_gnd_cfg_list[i].ctrl_bit);
            gc080x_spi_set(dev_handle,g_gnd_cfg_list[i].ctrl_reg,val);

            rslt = GC080X_OK;
            break;
        }
        else
        {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

int8_t gc080x_testmux_sub_sel(gc080x_handle_t dev_handle, sub_tested_obj_e sub_obj , ena_e ena )
{
    FUNC_ENTER();
    FUNC_PRINT();    
    int8_t rslt = GC080X_OK;
    int16_t len, i;

    len = sizeof(g_sub_select_cfg_list) / sizeof(sub_select_cfg_t);
    for (i = 0; i < len; i++)
    {
        if (g_sub_select_cfg_list[i].sub_obj == sub_obj)
        {
            if(ena==ENA_ON)
            {
                gc080x_spi_set(dev_handle, g_sub_select_cfg_list[i].ctrl_reg, g_sub_select_cfg_list[i].value);
            }
            else
            {
                gc080x_spi_set(dev_handle, g_sub_select_cfg_list[i].ctrl_reg, 0x0);
            }
            rslt = GC080X_OK;
            break;
        }
        else
        {
            rslt = GC080X_ERR_PARA;
        }
    }
    FUNC_QUIT();
    return rslt;
}

/*
typedef enum LDO_CAL_MODULE_E{
    LDO_SXLF  = 0,
    LDO_SYSPLL,
    LDO_TXABB ,
    LDO_TXDAC ,
    LDO_TXFE  ,
    LDO_TXSX  ,
    LDO_RXFE  ,
    LDO_RXSX  ,
    LDO_MDIG
}ldo_cal_module_e;
*/
void gc080x_testmux_ldo_meas_en(gc080x_handle_t dev_handle , ldo_cal_module_e module, ena_e en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t sub_addr = 0x835;
    uint16_t node_addr ;
    uint8_t  node_val  ;
    uint8_t  sub_val   ;

    if(module==LDO_MDIG)
    {
        sub_val   = 0x04; // MDIG__DC
        node_addr = 0x841;
        node_val  = 0x10;
    }
    else
    {
        sub_val   = 0x03; // LDO_VERR_AMP_DC
        node_addr = (module<=LDO_SYSPLL)? 0x828:0x829;
        if(module<=LDO_SYSPLL)
        {
            node_val = 1<<(module-LDO_SXLF+1);
        }
        else if(module<=LDO_TXSX)
        {
            node_val = (1<<(module-LDO_SYSPLL-1));
        }
        else
        {
            node_val = (1<<(module-LDO_SYSPLL));
        }
    }

    // step1 set sub node
    gc080x_spi_set(dev_handle, sub_addr,(en==ENA_ON)? sub_val:0);

    // step2 set top node
    gc080x_spi_set(dev_handle,node_addr,(en==ENA_ON)? node_val:0);

    // step3 connect mt1p to auxadc , gc_testmux_mt_cfg(dev_handle, MT1P, AUXADC1_SIG_IP, 1);
    gc080x_spi_set(dev_handle,0x843,(en==ENA_ON)?0x01:0x00);

    // step4 conntect auxadc n to vss.
    FUNC_QUIT();
}

void gc080x_testmux_tx_dc_meas_en(gc080x_handle_t dev_handle , trx_chn_e chn, iq_sel_e iq_sel, tx_dcc_module_e module, ena_e en)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t sub_addr[2] = {0x833,0x832};
    const uint8_t  sub_val [2][2] =     // [iq_sel][module]
    {
        {0x03,0x02},
        {0x01,0x00}
    };
    const uint16_t node_addr   = 0x83A;
    const uint8_t  node_val[2] = {0x01,0x10}; // [chan]

    // step1 set sub node
    gc080x_spi_set(dev_handle, sub_addr[chn],(en==ENA_ON)? ((sub_val[iq_sel][module])<<((chn==TRX_CHN1)?0:4)):0);

    // step2 set top node ：RG_TX1ABB_DC_OFFSET/ RG_TX2ABB_DC_OFFSET = 1
    gc080x_spi_set(dev_handle, node_addr    ,(en==ENA_ON)? node_val[chn]:0);

    // step3 mt need not connect to pad or auxadc
    gc080x_spi_set(dev_handle, 0x843 , 0x0);

    // step4 mt need not connect to gnd
    gc080x_spi_set(dev_handle, 0x842 , 0x0);
    FUNC_QUIT();

}

int8_t gc080x_tone_ena    (gc080x_handle_t dev_handle, trx_chn_e chn, tone_cfg_t * cfg)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr_0,addr_1,addr_2;
    uint8_t  val;
    addr_0 = (chn==TRX_CHN1)? 0x200: 0xA00;
    addr_1 = (chn==TRX_CHN1)? 0x202: 0xA02;
    addr_2 = (chn==TRX_CHN1)? 0x20E: 0xA0E;

    uint8_t tone_freq_0_abs  = (cfg->tone_freq_0<0)? ((uint8_t)(-1*cfg->tone_freq_0)) : ((uint8_t)(cfg->tone_freq_0));
    uint8_t tone_freq_1_abs  = (cfg->tone_freq_1<0)? ((uint8_t)(-1*cfg->tone_freq_1)) : ((uint8_t)(cfg->tone_freq_1));
    uint8_t tone_freq_0_sign = (cfg->tone_freq_0<0)? 1:0;
    uint8_t tone_freq_1_sign = (cfg->tone_freq_1<0)? 1:0;
    uint8_t tone_scenario    = (tone_freq_0_sign==0)? 0x3 : 0x2;
    
    if(cfg->ena == ENA_OFF)
    {
        val = gc080x_spi_get(dev_handle,addr_0);
        val = val & 0x37;
        gc080x_spi_set(dev_handle,addr_0,val);
    }
    else
    {
        if(((tone_freq_0_sign^tone_freq_1_sign)==1 && cfg->two_tone==1) || tone_freq_0_abs>=32 || (tone_freq_1_abs >=32 &&cfg->two_tone==1 ))
        {
            ERROR_HANDLE("detect un-accepted para");
            FUNC_QUIT();
            return GC080X_ERR_RANGE_OUT;
        }
        tone_freq_0_abs = tone_freq_0_abs& 0x1F;
        tone_freq_1_abs = tone_freq_1_abs& 0x1F;

        val = (cfg->two_tone<<7) | tone_freq_0_abs | (tone_scenario<<5);
        gc080x_spi_set(dev_handle,addr_1,val);
        
        if(cfg->two_tone==ENA_ON)
        {
            val = tone_freq_1_abs;
            gc080x_spi_set(dev_handle,addr_2,val);    
        }

        val = gc080x_spi_get(dev_handle,addr_0);
        val = val | (0x1<<3);
        gc080x_spi_set(dev_handle,addr_0,val);
    }
    FUNC_QUIT();
    return 0;
}

/*************************************************************************************************************** */

/**
 * @file tx.c
 * @version V1.0.0
 * @date 2024-11-05
 * @brief tx module register operation
 * @details include tx pa gain, tx bb gain, tx bandwidth calibration, tx dc offset calibration
 *
 * @htmlonly
 * <span style="font-weight: bold">Histroty:</span>
 * @endhtmlonly
 *
 * Version |   Date    |    Author    |    Description
 * --------|-----------|--------------|----------------
 * V1.0.0  |2024-11-05 |  haixiangs   |  Initial Version
 *
 * <h2><center>&copy;COPYRIGHT 2024 GEO Technology Co., Ltd. ALL RIGHTS RESERVED.</center></h2>
 *
 */

int8_t gc080x_tx_init       (gc080x_handle_t dev_handle , chip_mode_e chip_mode)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret = 0;

    ena_e tx_ena[2];
    ena_e tdd_sel;
    mode_to_chn_enable(chip_mode,tx_ena);
    tdd_sel = mode_to_tdd_sel(chip_mode);

    if(tx_ena[0]==ENA_ON)
    {
        gc080x_spi_set(dev_handle, 0x747, 0x01);
        gc080x_spi_set(dev_handle, 0x700, 0x00);
        gc080x_spi_set(dev_handle, 0x703, 0x07);
        gc080x_spi_set(dev_handle, 0x719, 0x00);
        gc080x_spi_set(dev_handle, 0x738, 0x80);
        gc080x_spi_set(dev_handle, 0x739, 0x84);
        gc080x_spi_set(dev_handle, 0x71E, 0x00);
        gc080x_spi_set(dev_handle, 0x71F, 0x40);
        gc080x_spi_set(dev_handle, 0x722, 0x00);
        gc080x_spi_set(dev_handle, 0x723, 0x00);
        gc080x_spi_set(dev_handle, 0x724, 0x00);
        gc080x_spi_set(dev_handle, 0x725, 0xFF);
        gc080x_spi_set(dev_handle, 0x726, 0x32);
        gc080x_spi_set(dev_handle, 0x727, 0x03);
        gc080x_spi_set(dev_handle, 0x728, 0xC0);
        gc080x_spi_set(dev_handle, 0x729, 0x40);
        gc080x_spi_set(dev_handle, 0x701, 0x37);

        if(tdd_sel==ENA_ON)
        {
            gc080x_spi_set(dev_handle, 0x799, 0x60);
            gc080x_spi_set(dev_handle, 0x737, 0xc0);
            gc080x_spi_set(dev_handle, 0x738, 0xc0);
        }

        //
        gc080x_tx_dig_index_set(dev_handle, TRX_CHN1 , 24);
    }

    if(tx_ena[1]==ENA_ON)
    {
        gc080x_spi_set(dev_handle, 0x78f, 0x01);
        gc080x_spi_set(dev_handle, 0x748, 0x00);
        gc080x_spi_set(dev_handle, 0x74b, 0x07);
        gc080x_spi_set(dev_handle, 0x761, 0x00);
        gc080x_spi_set(dev_handle, 0x780, 0x80);
        gc080x_spi_set(dev_handle, 0x781, 0x84);
        gc080x_spi_set(dev_handle, 0x766, 0x00);
        gc080x_spi_set(dev_handle, 0x767, 0x40);
        gc080x_spi_set(dev_handle, 0x76A, 0x00);
        gc080x_spi_set(dev_handle, 0x76B, 0x00);
        gc080x_spi_set(dev_handle, 0x76C, 0x00);
        gc080x_spi_set(dev_handle, 0x76D, 0xFF);
        gc080x_spi_set(dev_handle, 0x76E, 0x32);
        gc080x_spi_set(dev_handle, 0x76F, 0x03);
        gc080x_spi_set(dev_handle, 0x770, 0xC0);
        gc080x_spi_set(dev_handle, 0x771, 0x40);
        gc080x_spi_set(dev_handle, 0x749, 0x37);

        if(tdd_sel==ENA_ON)
        {
            gc080x_spi_set(dev_handle, 0x7ac, 0x60);
            gc080x_spi_set(dev_handle, 0x77f, 0xc0);
            gc080x_spi_set(dev_handle, 0x780, 0xc0);
        }

        gc080x_tx_dig_index_set(dev_handle, TRX_CHN2 , 24);
    }

    FUNC_QUIT();
    return ret;
}

/**
 * @brief enable or disable tx manual mode,if disable, tx port will be controll
 *
 * @param dev_handle chip object
 * @param chn channel number TRX_CHN1 or TRX_CHN2
 * @param enable 0: disable, 1: enable
 * @return int 0: success, -1: fail
 */
int8_t gc080x_tx_manual_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint16_t reg = (chn==TRX_CHN1) ? 0x747 : 0x78F;
    val = gc080x_spi_get(dev_handle,reg);
    val = BITS_SET(enable,val,BIT0,BIT0);
    gc080x_spi_set(dev_handle, reg, val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_gain_delay_mode_set(gc080x_handle_t dev_handle,  uint8_t immed)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;

    val = gc080x_spi_get(dev_handle,0x0D7);
    val = BITS_SET(immed,val,BIT5,BIT5);
    gc080x_spi_set(dev_handle, 0x0D7, val);

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set the tx bb gain attenuation in fsm mode
 *
 * @param dev_handle chip object
 * @param index gain step: 1dBm range: 0~24dbm
 * @param immed 0: not immediate, 1: immediate
 * @return int 0: success, -1: fail
 */
int8_t gc080x_tx_bb_index_set(gc080x_handle_t dev_handle, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_val;

    if(index > 24)
    {
        ERROR_HANDLE("tx_bb_gain_index_set: index is invalid\n");
        FUNC_QUIT();
        return GC080X_ERR_PARA;
    }

    /* tx bb gain index */
    reg_val = gc080x_spi_get(dev_handle, 0x0C1);
    reg_val = (index & 0x1F) | (reg_val & 0xE0);
    gc080x_spi_set(dev_handle, 0x0C1, reg_val);

    FUNC_QUIT();
    return 0;
}

/**
 * @brief Set the tx pa gain attenuation in manual mode
 *
 * @param dev_handle chip object
 * @param index gain step: 3dbm, range: 0~8 ==> 0~24dbm
 * @param immed 0: not immediate, 1: immediate
 * @return int 0: success, -1: fail
 */
int8_t gc080x_tx_pa_index_set(gc080x_handle_t dev_handle, uint8_t index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t reg_val;

    if(index > 8)
    {
       ERROR_HANDLE("tx_pa_gain_index_set: index is invalid\n");
       FUNC_QUIT();
       return GC080X_ERR_PARA;
    }

    /* tx pa gain index */
    reg_val = gc080x_spi_get(dev_handle, 0x0CB);
    reg_val = (index & 0x0F) | (reg_val & 0xF0);
    gc080x_spi_set(dev_handle, 0x0CB, reg_val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_dig_index_set(gc080x_handle_t dev_handle, trx_chn_e trx_sel, uint16_t dig_index)
{
    FUNC_ENTER();
    FUNC_PRINT();

    /* tx pa gain index */
    gc080x_spi_set(dev_handle,(trx_sel==TRX_CHN1)?0x0E5:0x0E7,(dig_index>>8)&0x1 );
    gc080x_spi_set(dev_handle,(trx_sel==TRX_CHN1)?0x0E6:0x0E8,(dig_index   )&0xFF);

    FUNC_QUIT();
    return 0;
}

/**
 * @brief set tx bandwidth calibration register
 *
 * @param dev_handle chip object
 * @param chn channel number TRX_CHN1 or TRX_CHN2
 * @param val set tx bandwidth calibration register value
 * @return int 0: success, -1: fail
 */
void gc080x_tx_bw_cal_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn , rpt_tx_bw_cal_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t tx_cbq_reg   [2] = {0x705,0x74D};
    const uint16_t tx_ctune_reg1[2] = {0x706,0x74E};
    const uint16_t tx_ctune_reg2[2] = {0x707,0x74F};

    gc080x_spi_set(dev_handle, tx_cbq_reg   [chn], rpt->cbq  );
    gc080x_spi_set(dev_handle, tx_ctune_reg1[chn], rpt->cc1  );
    gc080x_spi_set(dev_handle, tx_ctune_reg2[chn], rpt->cc2  );

    FUNC_QUIT();
    return;
}

const uint16_t addr_tx_fc_en[2] = {0x701,0x749};
int8_t gc080x_tx_pa_fc_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;

    val = gc080x_spi_get(dev_handle,addr_tx_fc_en[chn]);
    val = BITS_SET(enable,val,BIT1,BIT1);
    gc080x_spi_set(dev_handle,addr_tx_fc_en[chn],val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_abb_fc_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;

    val = gc080x_spi_get(dev_handle,addr_tx_fc_en[chn]);
    val = BITS_SET(enable,val,BIT0,BIT0);
    gc080x_spi_set(dev_handle,addr_tx_fc_en[chn],val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_pa_igb_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = (chn==TRX_CHN1) ? 0x71B : 0x763;
    gc080x_spi_set(dev_handle, reg, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_pa_iptax_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = (chn==TRX_CHN1) ? 0x71C : 0x764;
    gc080x_spi_set(dev_handle, reg, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_pa_ampm_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = (chn==TRX_CHN1) ? 0x71F : 0x767;
    gc080x_spi_set(dev_handle, reg, val);
    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_pa_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = (chn==TRX_CHN1) ? 0x702 : 0x74A;
    uint8_t val;

    val = gc080x_spi_get(dev_handle,reg);
    val = BITS_SET(enable,val,BIT3,BIT3);
    gc080x_spi_set(dev_handle,reg,val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_iqm_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = (chn==TRX_CHN1) ? 0x702 : 0x74A;
    uint8_t val;

    val = gc080x_spi_get(dev_handle,reg);
    val = BITS_SET(enable,val,BIT2,BIT2);
    gc080x_spi_set(dev_handle,reg,val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_abb_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = chn==TRX_CHN1 ? 0x702 : 0x74A;
    uint8_t val;

    val = gc080x_spi_get(dev_handle,reg);
    val = BITS_SET(enable,val,BIT0,BIT0);
    gc080x_spi_set(dev_handle,reg,val);

    FUNC_QUIT();
    return 0;
}

int8_t gc080x_tx_hmr_mode_ena(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = chn==TRX_CHN1 ? 0x703 : 0x74B;
    uint8_t val;

    val = gc080x_spi_get(dev_handle,reg);
    val = BITS_SET(enable,val,BIT1,BIT1);
    gc080x_spi_set(dev_handle,reg,val);

    FUNC_QUIT();
    return 0;
}

void gc080x_tx_abb_ext_en(gc080x_handle_t dev_handle, trx_chn_e chn, ena_e ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t val;
    uint16_t addr = (chn==TRX_CHN1) ? 0x73A:0x782;

    val = gc080x_spi_get(dev_handle,addr);
    val = BITS_SET(ena,val,BIT0,BIT0);
    gc080x_spi_set(dev_handle,addr,val);

    FUNC_QUIT();
}

//const static uint16_t g_lut_tx1_bw_addr_list[15] = {0x705,0x706,0x707,0x70B,0x70C,0x70D,0x70E,0x70F,0x710,0x711,0x712,0x713,0x719,0x71A,0x738};
#if TX_BW_USE_LUT_V23==1
#define TX_BW_SCOPE_NUM  ( 8 )
const uint32_t tx_bw_scope[TX_BW_SCOPE_NUM] = {2250000,4000000,7500000,15000000,30000000,50000000,70000000,90000000};
const uint8_t v23_tx_bw_val[9][15] = {
    {0x00,0xF6,0xF6,0x80,0x18,0x3C,0x9A,0x71,0x10,0x32,0x32,0xC8,0x00,0x20,0x80}, // lte1.5
    {0x00,0xF6,0xF6,0x80,0x18,0x3C,0x9A,0x71,0x10,0x32,0x32,0xC8,0x00,0x20,0x80}, // lte3
    {0x00,0xE0,0xE0,0x80,0x18,0x3C,0x9A,0x71,0x10,0x32,0x32,0xC8,0x00,0x80,0x80}, // lte5
    {0x00,0xA0,0xA0,0x80,0x14,0x3C,0x9A,0x71,0x0C,0x32,0x32,0xC8,0x00,0x80,0x80}, // lte10
    {0x00,0x50,0x50,0x60,0x10,0x3C,0x9A,0x91,0x08,0x32,0x32,0xC8,0x00,0x80,0x80}, // lte20
    {0x00,0x20,0x20,0x40,0x0C,0x3C,0x98,0x81,0x06,0x32,0x32,0xC8,0x00,0x80,0x80}, // lte40
    {0x00,0x18,0x18,0x30,0x0C,0x3C,0x98,0x59,0x06,0x32,0x32,0xC8,0x00,0x80,0x80}, // lte60
    {0x00,0x10,0x10,0x24,0x08,0x3C,0x94,0x59,0x04,0x32,0x32,0xC8,0x00,0x80,0x80}, // lte80
    {0x3A,0x0A,0x3A,0x50,0x08,0x3C,0x94,0xa1,0x04,0x32,0x32,0xC8,0x80,0x80,0x80}  // lte100
};

#else
#define TX_BW_SCOPE_NUM ( 9 )
static const uint32_t tx_bw_scope[9] =
{//Hz
    700000,
    1400000,
    5000000,
    10000000,
    20000000,
    40000000,
    60000000,
    80000000,
    100000000
};
#endif

/**
 * @brief according to the bandwidth, calculate the tx bandwidth register value
 *
 * @param dev_handle chip object
 * @param bandwidth current tx bandwidth
 * @param regs_val calculate tx bandwidth register value, regs_val[0]~regs_val[14]
 * @return int 0: success, -1: fail
 */

//const static uint16_t g_lut_tx1_bw_addr_list[15] = {0x705,0x706,0x707,0x70B,0x70C,0x70D,0x70E,0x70F,0x710,0x711,0x712,0x713,0x719,0x71A,0x738};
//const static uint16_t g_lut_tx2_bw_addr_list[15] = {0x74D,0x74E,0x74F,0x753,0x754,0x755,0x756,0x757,0x758,0x759,0x75A,0x75B,0x761,0x762,0x780};

int8_t fn_caculate_tx_bandwidth_regs_val(chip_mode_e mode, uint32_t bandwidth, uint8_t  regs_val[15])
{
    if(bandwidth<MIN_TX_ANA_BANDWIDTH)
    {
        ERROR_HANDLE("tx bandwidth is to small\n");
        return GC080X_ERR_PARA;
    }
    else if(bandwidth>MAX_TX_ANA_BANDWIDTH)
    {
        ERROR_HANDLE("tx bandwidth is to large\n");
        return GC080X_ERR_PARA;
    }
    ena_e tdd_sel = mode_to_tdd_sel(mode);

#if TX_BW_USE_LUT_V23==1
    uint8_t i;
    for(i=0;i<TX_BW_SCOPE_NUM;i++)
    {
        if(bandwidth<tx_bw_scope[i])
        {
            break;
        }
    }
    uint8_t bw_index = i;

    for(i=0;i<15;i++)
    {
        regs_val[i] = v23_tx_bw_val[bw_index][i];
    }

    if(tdd_sel==ENA_ON)
    {
        regs_val[14] = 0xC0;
    }
    else
    {
        regs_val[14] = 0x80;
    }
#else
    uint32_t val;
    if (bandwidth <= tx_bw_scope[4])
    {
        //const static uint16_t g_lut_tx1_bw_addr_list[15] = {0x705,0x706,0x707,0x70B,0x70C,0x70D,0x70E,0x70F,0x710,0x711,0x712,0x713,0x719,0x71A,0x738};
        regs_val[0] = 0x0;
        val = ((uint32_t)1600000000) / bandwidth;
        val = (val > 255) ? 255 : val;
        regs_val[1] = (uint8_t)val;
        regs_val[2] = (uint8_t)val;
        regs_val[3] = 128;
        val = 14 + 40000000 / bandwidth;
        val = (val > 255) ? 255 : val;
        regs_val[4] = (uint8_t)val;
        regs_val[5] = 60;
        regs_val[6] = 154;
        regs_val[7] = 113;
        val = 4 + 80000000 / bandwidth;
        val = (val > 255) ? 255 : val;
        regs_val[8]  = (uint8_t)val;
        regs_val[9]  = 50;
        regs_val[10] = 50;
        regs_val[11] = 200;
        regs_val[12] = 0;
        regs_val[13] = 128;
        if (tdd_sel==ENA_ON)
        {
            regs_val[14] = 192;
        }
        else
        {
            regs_val[14] = 128;
        }
    }
    else
    {
        //const static uint16_t g_lut_tx1_bw_addr_list[15] = {0x705,0x706,0x707,0x70B,0x70C,0x70D,0x70E,0x70F,0x710,0x711,0x712,0x713,0x719,0x71A,0x738};

        val = 2 + 800000000 / bandwidth;
        val = (val > 255) ? 255 : val;
        regs_val[ 0] = (uint8_t)val;
        regs_val[ 1] = (uint8_t)val;
        regs_val[ 2] = (uint8_t)val;
        regs_val[ 3] = 80;
        regs_val[ 4] = 8;
        regs_val[ 5] = 60;
        regs_val[ 6] = 148;
        regs_val[ 7] = 161;
        regs_val[ 8] = 4;
        regs_val[ 9] = 50;
        regs_val[10] = 50;
        regs_val[11] = 200;
        regs_val[12] = 128;
        regs_val[13] = 128;
        if (tdd_sel==ENA_ON)
        {
            regs_val[14] = 192;
        }
        else
        {
            regs_val[14] = 128;
        }
    }
#endif

    return GC080X_OK;
}

/*
0x705 : TX1 CBQ REG
0x706 : TX1 CTUNE reg1
0x707 : TX1 CTUNE reg2
0x79F : TX1 HBF
0x7A0 : TX1 HBF TW LV (not used)
0x74D : TX2 CBQ reg
0x74E : TX2 CTUNE reg1
0x74F : TX2 CTUNE reg2
0x7B2 : TX2 HBF
0x7B3 : TX2 HBF TW LV (not used)
0x604 : SYSPLL DIV FOR DAC

0 0x705,0x706,0x707,0x70B,
1 0x70C,0x70D,0x70E,0x70F,
2 0x710,0x711,0x712,0x713,
3 0x719,0x71A,0x738,0x79F,

4 0x7A0,0x74D,0x74E,0x74F,
5 0x753,0x754,0x755,0x756,
6 0x757,0x758,0x759,0x75A,
7 0x75B,0x761,0x762,0x780,
8 0x7B2,0x7B3,0x604

after remove
0 XXXXX,XXXXX,XXXXX,0x70B,
1 0x70C,0x70D,0x70E,0x70F,
2 0x710,0x711,0x712,0x713,
3 0x719,0x71A,0x738,0x79F,

4 XXXXX,XXXXX,XXXXX,XXXXX,
5 0x753,0x754,0x755,0x756,
6 0x757,0x758,0x759,0x75A,
7 0x75B,0x761,0x762,0x780,
8 0x7B2,0x7B3,0x604
*/

uint8_t lut_tx_bb_gain_0x716[25] = {0x00,0xF0,0xE8,0xE0,0xD6,0xD1,0xC8,0xC0,0xB8,0xB0,0xA8,0xA8,0xA0,0xA0,0xA0,0x98,0x98,0x98,0x90,0x90,0x90,0x90,0x88,0x88,0x88};
uint8_t lut_tx_bb_gain_0x717[25] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x02,0x02,0x02,0x03,0x03,0x03,0x04,0x05,0x06,0x06,0x06,0x07};
uint8_t lut_tx_bb_gain_0x718[25] = {0x00,0x18,0x43,0x6A,0x8C,0xBD,0xE6,0x04,0x2C,0x4A,0x68,0xC2,0xE0,0x44,0xA8,0xD0,0x48,0xCA,0xDE,0x7E,0x46,0x0E,0x0E,0xF4,0xE4};

int8_t gc080x_tx_bb_gain_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bb_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  lut_tx_bb_gain_0x715;
    uint8_t  ret=0;
    lut_tx_bb_gain_0x715 = (bb_index==0) ? 0x01 : 0x0;
    gc080x_spi_set(dev_handle,(chn==TRX_CHN1)?g_lut_tx1_bb_addr_list[0]:g_lut_tx2_bb_addr_list[0],lut_tx_bb_gain_0x715);
    gc080x_spi_set(dev_handle,(chn==TRX_CHN1)?g_lut_tx1_bb_addr_list[1]:g_lut_tx2_bb_addr_list[1],lut_tx_bb_gain_0x716[bb_index]);
    gc080x_spi_set(dev_handle,(chn==TRX_CHN1)?g_lut_tx1_bb_addr_list[2]:g_lut_tx2_bb_addr_list[2],lut_tx_bb_gain_0x717[bb_index]);
    gc080x_spi_set(dev_handle,(chn==TRX_CHN1)?g_lut_tx1_bb_addr_list[3]:g_lut_tx2_bb_addr_list[3],lut_tx_bb_gain_0x718[bb_index]);
    FUNC_QUIT();
    return ret;
}

/* quick set for all bb index */
int8_t gc080x_tx_bb_gain_lut_set  (gc080x_handle_t dev_handle, trx_chn_e chn , bw_type_e bw_type , uint8_t bb_index_num , uint8_t * bb_index_vec )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  ret = 0;
    uint8_t  val[4];
    uint16_t lut_addr;
    uint8_t  bb_index;
    uint8_t  i;
    for(i=0;i<bb_index_num;i++)
    {
        bb_index = bb_index_vec[i];
        val[0] = (bb_index==0) ? 0x01 : 0x0;
        val[1] = lut_tx_bb_gain_0x716[bb_index];
        val[2] = lut_tx_bb_gain_0x717[bb_index];
        val[3] = lut_tx_bb_gain_0x718[bb_index];
        lut_addr = bw_type*100 + bb_index*4 + ((chn==TRX_CHN1)? 0:2) ;
        gc080x_lut_word_set(dev_handle, TX_GAIN_LUT, lut_addr, val);
    }
    FUNC_QUIT();
    return ret;
}

/**
 * @brief tx dc offset calibration register
 * @brief 0x730~0x733: TRX_CHN1, 0x778~0x77B: TRX_CHN2
 * @warning only use in tx dc offset calibration
 *
 */
const uint16_t tx_dc_offset_reg[2][4] = {
        {0x730, 0x731, 0x732, 0x733},
        {0x778, 0x779, 0x77A, 0x77B},
};

/**
 * @brief set tx dc offset calibration register
 *
 * @param dev_handle chip object
 * @param chn channel number TRX_CHN1 or TRX_CHN2
 * @param index the index of gc080x_tx_dc_offset_cal_iqch_regs
 * @param val set tx dc offset calibration register value
 * @return int 0 success, -1 fail
 */

int8_t _gc080x_tx_dc_format_trans(int8_t val)
{
    int8_t   real_val;
    if(val<0)
    {
        real_val = (val&0x7F) + 1;
        real_val = -1*real_val;
    }
    else
    {
        real_val = val&0x7F;
    }
    return real_val;
}

int8_t gc080x_tx_dc_ofst_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, iq_sel_e iq_sel, tx_dcc_module_e module , int8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    int8_t   ret = 0;
    int8_t   real_val;
    const uint16_t * tx_dc_addr_sel;

    real_val = _gc080x_tx_dc_format_trans(val);

    tx_dc_addr_sel = (chn==TRX_CHN1)?g_lut_tx1_dc_addr_list:g_lut_tx2_dc_addr_list;
    addr = tx_dc_addr_sel[iq_sel*2+module];

    //addr = 0x730 + ((chn==TRX_CHN1)?0x0:0x48) + ((uint16_t)module) + ((iq_sel==SEL_I)?0x0:0x2);
    gc080x_spi_set(dev_handle, addr, (uint8_t)real_val);
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_tx_dc_ofst_lut_set  (gc080x_handle_t dev_handle, trx_chn_e chn , bw_type_e bw_type , rpt_tx_dc_cal_t * tx_dc_cal_rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t ret=0;
    uint16_t lut_addr;
    uint8_t  val[4];
    uint8_t  bb_index;
    for(bb_index=0;bb_index<25;bb_index++)
    {
        val[0] = (uint8_t)_gc080x_tx_dc_format_trans(tx_dc_cal_rpt->tia_i);
        val[1] = (uint8_t)_gc080x_tx_dc_format_trans(tx_dc_cal_rpt->bbf_i);
        val[2] = (uint8_t)_gc080x_tx_dc_format_trans(tx_dc_cal_rpt->tia_q);
        val[3] = (uint8_t)_gc080x_tx_dc_format_trans(tx_dc_cal_rpt->bbf_q);
        lut_addr = bw_type*100+bb_index*4 + ((chn==TRX_CHN1)?1:3) ;
        gc080x_lut_word_set(dev_handle, TX_GAIN_LUT, lut_addr, val);
    }

    FUNC_QUIT();
    return ret;
}

const uint8_t  lut_tx_pa_gain_0x71E   = 0x00;
const uint8_t  lut_tx_pa_gain_0x71F   = 0x40;
const uint8_t  lut_tx_pa_gain_0x722[] = {0x00,0x99,0x42,0x19,0x0C,0x0A,0x08,0x06,0x0A};
const uint8_t  lut_tx_pa_gain_0x723[] = {0x00,0x30,0x80,0x82,0xB4,0xA1,0xA1,0xA8,0x86};
const uint8_t  lut_tx_pa_gain_0x725[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0x77,0x73,0x33,0x31};
const uint8_t  lut_tx_pa_gain_0x726[] = {0x32,0x32,0x32,0x32,0x32,0x64,0xC8,0xC8,0xC8};
const uint8_t  lut_tx_pa_gain_0x727[] = {0x03,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01};
const uint8_t  lut_tx_pa_gain_0x728   = 0xC0;
const uint8_t  lut_tx_pa_gain_0x729   = 0x40;

int8_t gc080x_tx_pa_gain_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t pa_index)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t * addr ;
    uint8_t  val[10];
    uint8_t  i;
    int8_t  ret=0;
    val[0]= lut_tx_pa_gain_0x71E          ;
    val[1]= lut_tx_pa_gain_0x71F          ;
    val[2]= lut_tx_pa_gain_0x722[pa_index];
    val[3]= lut_tx_pa_gain_0x723[pa_index];
    val[4]= lut_tx_pa_gain_0x723[pa_index];
    val[5]= lut_tx_pa_gain_0x725[pa_index];
    val[6]= lut_tx_pa_gain_0x726[pa_index];
    val[7]= lut_tx_pa_gain_0x727[pa_index];
    val[8]= lut_tx_pa_gain_0x728          ;
    val[9]= lut_tx_pa_gain_0x729          ;

    addr = (chn==TRX_CHN1)? g_lut_tx1_pa_addr_list : g_lut_tx2_pa_addr_list;
    for(i=0;i<10;i++)
    {
        gc080x_spi_set(dev_handle,addr[i],val[i]);
    }
    FUNC_QUIT();
    return ret;
}

void gc080x_tx_pa_gain_lut_set  (gc080x_handle_t dev_handle,  trx_chn_e chn, band_type_e band_type , uint8_t pa_index_num ,  uint8_t * pa_index_vec)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t set_addr[6] = {0x0BB,0x0BA,0x0B9,0x0B8,0x0B6,0x0B7};

    uint8_t  i            ;
    uint8_t  pa_index     ;
    uint8_t  lut_reg_index;
    uint16_t lut_addr     ;
    uint8_t  set_val[6]   ;
    uint8_t  set_val_old[6];
    uint8_t  set_cnt      ;
    uint8_t  first_set    =0;

    // enable write
    gc080x_spi_set(dev_handle,0x0B5,0x00);

    for(lut_reg_index=0;lut_reg_index<3;lut_reg_index++)
    {
        for(i =0;i<pa_index_num;i++)
        {
            pa_index = pa_index_vec[i];
            if(chn==TRX_CHN1)
            {
                if(lut_reg_index==0 )
                {
                    set_val[0] = lut_tx_pa_gain_0x71E;
                    set_val[1] = lut_tx_pa_gain_0x71F;
                    set_val[2] = lut_tx_pa_gain_0x722[pa_index];
                    set_val[3] = lut_tx_pa_gain_0x723[pa_index];
                }
                else if(lut_reg_index==1)
                {
                    set_val[0] = lut_tx_pa_gain_0x723[pa_index];
                    set_val[1] = lut_tx_pa_gain_0x725[pa_index];
                    set_val[2] = lut_tx_pa_gain_0x726[pa_index];
                    set_val[3] = lut_tx_pa_gain_0x727[pa_index];
                }
                else if(lut_reg_index==2)
                {
                    set_val[0] = lut_tx_pa_gain_0x728;
                    set_val[1] = lut_tx_pa_gain_0x729;
                    set_val[2] = lut_tx_pa_gain_0x71E;
                    set_val[3] = lut_tx_pa_gain_0x71F;
                }
            }
            else
            {
                if(lut_reg_index==0)
                {
                    set_val[0] = lut_tx_pa_gain_0x728;
                    set_val[1] = lut_tx_pa_gain_0x729;
                    set_val[2] = lut_tx_pa_gain_0x71E;
                    set_val[3] = lut_tx_pa_gain_0x71F;
                }
                else if(lut_reg_index==1)
                {
                    set_val[0] = lut_tx_pa_gain_0x722[pa_index];
                    set_val[1] = lut_tx_pa_gain_0x723[pa_index];
                    set_val[2] = lut_tx_pa_gain_0x723[pa_index];
                    set_val[3] = lut_tx_pa_gain_0x725[pa_index];
                }
                else if(lut_reg_index==2)
                {
                    set_val[0] = lut_tx_pa_gain_0x726[pa_index];
                    set_val[1] = lut_tx_pa_gain_0x727[pa_index];
                    set_val[2] = lut_tx_pa_gain_0x728;
                    set_val[3] = lut_tx_pa_gain_0x729;
                }
            }

            lut_addr   = 200 + ((uint16_t)band_type)*45 + ((uint16_t)pa_index)*5 + ((uint16_t)lut_reg_index) + ((chn==TRX_CHN1)?0:2);
            set_val[4] = (uint8_t)(lut_addr>>8 );
            set_val[5] = (uint8_t)(lut_addr&0xFF);

            for(set_cnt=0;set_cnt<6;set_cnt++)
            {
                if(set_val[set_cnt]!=set_val_old[set_cnt] || first_set == 0)
                {
                    gc080x_spi_set(dev_handle,set_addr[set_cnt],set_val[set_cnt]);
                    set_val_old[set_cnt] = set_val[set_cnt];
                }
            }
            gc080x_spi_set(dev_handle,0x0B4,0x4);
            gc080x_spi_set(dev_handle,0x0B4,0x0);

            //gc080x_lut_word_set (dev_handle, TX_GAIN_LUT, lut_addr, set_val);
            first_set = 1;
        }
    }
    FUNC_QUIT();

}

const uint8_t lut_band_lut_val_0x72C        = 0xA8;
const uint8_t lut_band_lut_val_0x72D        = 0x48;
const uint8_t lut_band_lut_val_0x72F        = 0x11;
const uint8_t lut_band_lut_val_0x714        = 0xD0;
const uint8_t lut_band_lut_val_0x734     [] = {0xA0,0x60};
const uint8_t lut_band_lut_val_0x734_idx [] = {6};
const uint8_t lut_band_lut_val_0x735     [] = {0xA0,0x00};
const uint8_t lut_band_lut_val_0x735_idx [] = {6};
const uint8_t lut_band_lut_val_0x736     [] = {0xA0,0x00};
const uint8_t lut_band_lut_val_0x736_idx [] = {6};
const uint8_t lut_band_lut_val_0x708        = 0x00;
const uint8_t lut_band_lut_val_0x709        = 0x18;
const uint8_t lut_band_lut_val_0x70A        = 0x18;
const uint8_t lut_band_lut_val_0x71D     [] = {0x1A,0x18,0x10,0x08};
const uint8_t lut_band_lut_val_0x71D_idx [] = {6,7,8};
const uint8_t lut_band_lut_val_0x73D     [] = {0x70,0x40,0x14};
const uint8_t lut_band_lut_val_0x73D_idx [] = {6,8};
const uint8_t lut_band_lut_val_0x73E     [] = {0x70,0x40,0xF};
const uint8_t lut_band_lut_val_0x73E_idx [] = {6,8};
const uint8_t lut_band_lut_val_0x73F     [] = {0x70,0x40,0xF};
const uint8_t lut_band_lut_val_0x73F_idx [] = {6,8};
const uint8_t lut_band_lut_val_0x71B        = 0x33;
const uint8_t lut_band_lut_val_0x71C        = 0x33;
const uint8_t lut_band_lut_val_0x720        = 0x63;
const uint8_t lut_band_lut_val_0x721        = 0x63;
const uint8_t lut_band_lut_val_0x73B        = 0xFF;
const uint8_t lut_band_lut_val_0x73C        = 0x60;
const uint8_t lut_band_lut_val_0x740     [] = {0xFF,0x11};
const uint8_t lut_band_lut_val_0x740_idx [] = {6};
const uint8_t lut_band_lut_val_0x7E0        = 0x00;

const uint16_t tx1_band_lut_addr[22] = {0x72C,0x72D,0x72F,0x714,0x734,0x735,0x736,0x708,0x709,0x70A,0x71D,0x73D,0x73E,0x73F,0x71B,0x71C,0x720,0x721,0x73B,0x73C,0x740,0x7E0};
const uint16_t tx2_band_lut_addr[22] = {0x774,0x775,0x777,0x75C,0x77C,0x77D,0x77E,0x750,0x751,0x752,0x765,0x785,0x786,0x787,0x763,0x764,0x768,0x769,0x783,0x784,0x788,0x7E1};

uint8_t gc080x_trx_band_range_get(uint64_t flo , uint64_t fvco_min)
{
    uint8_t i;
    uint16_t g_trx_band_range[9] = {600,900,1400,1900,2400,2800,3200,5000,6000};
    uint16_t flo_u16 = (uint16_t)(flo/1000000ull);

    g_trx_band_range[5] = ((uint16_t)(fvco_min/1000000ULL)) /2;
    g_trx_band_range[6] = g_trx_band_range[5] + 400;;

    for(i=0;i<9;i++)
    {
        if(flo_u16<g_trx_band_range[i])
        {
            break;
        }
    }
    return i;
}

//g_trx_band_range[9] = {600,900,1400,1900,2400,2800,3200,5000,6000};
int8_t fn_calc_tx_band_regs(uint64_t flo, uint64_t fvco_min, uint8_t val[22])
{

    int8_t ret =0;
    uint8_t band_index = gc080x_trx_band_range_get(flo,fvco_min);
    val[ 0] = lut_band_lut_val_0x72C ;
    val[ 1] = lut_band_lut_val_0x72D ;
    val[ 2] = lut_band_lut_val_0x72F ;
    val[ 3] = lut_band_lut_val_0x714 ;
    val[ 4] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x734 ,lut_band_lut_val_0x734_idx);
    val[ 5] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x735 ,lut_band_lut_val_0x735_idx);
    val[ 6] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x736 ,lut_band_lut_val_0x736_idx);
    val[ 7] = lut_band_lut_val_0x708 ;
    val[ 8] = lut_band_lut_val_0x709 ;
    val[ 9] = lut_band_lut_val_0x70A ;
    val[10] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x71D ,lut_band_lut_val_0x71D_idx);
    val[11] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x73D ,lut_band_lut_val_0x73D_idx);
    val[12] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x73E ,lut_band_lut_val_0x73E_idx);
    val[13] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x73F ,lut_band_lut_val_0x73F_idx);
    val[14] = lut_band_lut_val_0x71B ;
    val[15] = lut_band_lut_val_0x71C ;
    val[16] = lut_band_lut_val_0x720 ;
    val[17] = lut_band_lut_val_0x721 ;
    val[18] = lut_band_lut_val_0x73B ;
    val[19] = lut_band_lut_val_0x73C ;
    val[20] = extract_value_from_diff_format (band_index, lut_band_lut_val_0x740 ,lut_band_lut_val_0x740_idx);
    val[21] = lut_band_lut_val_0x7E0 ;

    return ret;
}

int8_t gc080x_tx_band_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn ,uint64_t flo,uint64_t fvco_min)
{
    FUNC_ENTER();
    FUNC_PRINT();
    const uint16_t * addr;
    uint8_t val[22];
    uint8_t i;
    int8_t  ret = 0;

    addr = (chn==TRX_CHN1)?tx1_band_lut_addr:tx2_band_lut_addr;
    fn_calc_tx_band_regs(flo,fvco_min,val);

    for(i=0;i<22;i++)
    {
        gc080x_spi_set(dev_handle,addr[i],val[i]);
    }
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_tx_band_lut_set    (gc080x_handle_t dev_handle, trx_chn_e chn , band_type_e band_type, uint64_t flo,uint64_t fvco_min)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  tx_band_reg[22];
    uint8_t  i;
    int8_t   ret = 0;
    uint8_t  val[4];
    uint16_t lut_addr;
    uint16_t lut_ofst;
    uint16_t lut_index;

    lut_ofst = (band_type==BAND_TYPE_0)?0:12;
    lut_ofst = lut_ofst + ((chn==TRX_CHN1)? 0:6);

    fn_calc_tx_band_regs(flo,fvco_min,tx_band_reg);

    for(lut_index=0;lut_index<=5;lut_index++)
    {
        lut_addr = lut_index + lut_ofst;
        if(lut_index==0)
        {
            gc080x_lut_word_get (dev_handle, TRX_BAND_LUT, lut_addr, val);
            val[2] = tx_band_reg[0];
            val[3] = tx_band_reg[1];
        }
        else
        {
            for(i=0;i<4;i++)
            {
                val[i] = tx_band_reg[2+(lut_index-1)*4+i];
            }
        }
        gc080x_lut_word_set(dev_handle, TRX_BAND_LUT, lut_addr, val);
        //printf("lut_index- %d - write 0x%02x 0x%02x 0x%02x 0x%02x\n",lut_addr,val[0],val[1],val[2],val[3]);
    }
    FUNC_QUIT();
    return ret;
}

/*
0x705 : TX1 CBQ REG
0x706 : TX1 CTUNE reg1
0x707 : TX1 CTUNE reg2
0x79F : TX1 HBF
0x7A0 : TX1 HBF TW LV (not used)
0x74D : TX2 CBQ reg
0x74E : TX2 CTUNE reg1
0x74F : TX2 CTUNE reg2
0x7B2 : TX2 HBF
0x7B3 : TX2 HBF TW LV (not used)
0x604 : SYSPLL DIV FOR DAC

0 0x705,0x706,0x707,0x70B,
1 0x70C,0x70D,0x70E,0x70F,
2 0x710,0x711,0x712,0x713,
3 0x719,0x71A,0x738,0x79F,

4 0x7A0,0x74D,0x74E,0x74F,
5 0x753,0x754,0x755,0x756,
6 0x757,0x758,0x759,0x75A,
7 0x75B,0x761,0x762,0x780,
8 0x7B2,0x7B3,0x604

after remove
0 0x705,0x706,0x707,0x70B,
1 0x70C,0x70D,0x70E,0x70F,
2 0x710,0x711,0x712,0x713,
3 0x719,0x71A,0x738,XXXXX,

4 XXXXX,0x74D,0x74E,0x74F,
5 0x753,0x754,0x755,0x756,
6 0x757,0x758,0x759,0x75A,
7 0x75B,0x761,0x762,0x780,
8 XXXXX,XXXXX,XXXXX
*/

void gc080x_tx_bw_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t regs_val[15])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t    i;
    const uint16_t * tx_bw_reg;

    tx_bw_reg = (chn==TRX_CHN1)?g_lut_tx1_bw_addr_list:g_lut_tx2_bw_addr_list;

    for (i = 0; i < 15; i++)
    {
        gc080x_spi_set(dev_handle, tx_bw_reg[i], regs_val[i]);
    }
    FUNC_QUIT();
    return;
}

/*
0x705 : TX1 CBQ REG
0x706 : TX1 CTUNE reg1
0x707 : TX1 CTUNE reg2
0x79F : TX1 HBF
0x7A0 : TX1 HBF TW LV (not used)
0x74D : TX2 CBQ reg
0x74E : TX2 CTUNE reg1
0x74F : TX2 CTUNE reg2
0x7B2 : TX2 HBF
0x7B3 : TX2 HBF TW LV (not used)
0x604 : SYSPLL DIV FOR DAC

0 0x705,0x706,0x707,0x70B,
1 0x70C,0x70D,0x70E,0x70F,
2 0x710,0x711,0x712,0x713,
3 0x719,0x71A,0x738,0x79F,

4 0x7A0,0x74D,0x74E,0x74F,
5 0x753,0x754,0x755,0x756,
6 0x757,0x758,0x759,0x75A,
7 0x75B,0x761,0x762,0x780,
8 0x7B2,0x7B3,0x604

after remove
0 0x705,0x706,0x707,0x70B,
1 0x70C,0x70D,0x70E,0x70F,
2 0x710,0x711,0x712,0x713,
3 0x719,0x71A,0x738,XXXXX,

4 XXXXX,0x74D,0x74E,0x74F,
5 0x753,0x754,0x755,0x756,
6 0x757,0x758,0x759,0x75A,
7 0x75B,0x761,0x762,0x780,
8 XXXXX,XXXXX,XXXXX
*/

int8_t gc080x_tx_bw_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index , uint8_t reg_val[15])
{
    FUNC_ENTER();
    FUNC_PRINT();
    int8_t     ret=0;

    uint8_t    lut_val[4];
    uint16_t   lut_addr_ofst;

    lut_addr_ofst = ((uint16_t)bw_index*73) + ((chn==TRX_CHN1)? 0:4);

    if(chn==TRX_CHN1)
    {
        //0 0x705,0x706,0x707,0x70B,
        //1 0x70C,0x70D,0x70E,0x70F,
        //2 0x710,0x711,0x712,0x713,
        //3 0x719,0x71A,0x738,XXXXX,
        lut_val[0] = reg_val[0];
        lut_val[1] = reg_val[1];
        lut_val[2] = reg_val[2];
        lut_val[3] = reg_val[3];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+0, lut_val  );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+0,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);
        lut_val[0] = reg_val[4];
        lut_val[1] = reg_val[5];
        lut_val[2] = reg_val[6];
        lut_val[3] = reg_val[7];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+1, lut_val  );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+1,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);
        lut_val[0] = reg_val[8];
        lut_val[1] = reg_val[9];
        lut_val[2] = reg_val[10];
        lut_val[3] = reg_val[11];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+2, lut_val  );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+2,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);

        gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr_ofst+3, lut_val  );
        lut_val[0] = reg_val[12];
        lut_val[1] = reg_val[13];
        lut_val[2] = reg_val[14];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+3, lut_val  );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+3,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);
    }
    else
    {
        //4 XXXXX,0x74D,0x74E,0x74F, XXXX can set to blank
        //5 0x753,0x754,0x755,0x756,
        //6 0x757,0x758,0x759,0x75A,
        //7 0x75B,0x761,0x762,0x780,
        //8 XXXXX,XXXXX,XXXXX
        lut_val[0] = 0;
        lut_val[1] = reg_val[0];
        lut_val[2] = reg_val[1];
        lut_val[3] = reg_val[2];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+0, lut_val   );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+0,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);

        lut_val[0] = reg_val[3];
        lut_val[1] = reg_val[4];
        lut_val[2] = reg_val[5];
        lut_val[3] = reg_val[6];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+1, lut_val );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+1,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);

        lut_val[0] = reg_val[7];
        lut_val[1] = reg_val[8];
        lut_val[2] = reg_val[9];
        lut_val[3] = reg_val[10];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+2, lut_val );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+2,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);
        lut_val[0] = reg_val[11];
        lut_val[1] = reg_val[12];
        lut_val[2] = reg_val[13];
        lut_val[3] = reg_val[14];
        gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr_ofst+3, lut_val );
        //printf("lut addr %d , value 0x%x 0x%x 0x%x 0x%x\n",lut_addr_ofst+3,lut_val[0],lut_val[1],lut_val[2],lut_val[3]);
    }
    FUNC_QUIT();
    return ret;
}

int8_t gc080x_tx_dc_cal_rpt_init(rpt_tx_dc_cal_t *rpt)
{
    rpt->tia_i  = 0x80;
    rpt->tia_q  = 0x80;
    rpt->bbf_i  = 0x80;
    rpt->bbf_q  = 0x80;

    return 0;
}

/**
 * @brief enable or disable tx port in manual mode
 * @param dev_handle chip object
 * @param chn channel number TRX_CHN1 or TRX_CHN2
 * @param port port number TX_A or TX_B
 * @param enable 1: enable, 0: disable
 * @return 0: success, -1: fail
 */
int8_t gc080x_tx_port_reg_set(gc080x_handle_t dev_handle, trx_chn_e chn , tx_port_e port, ena_e enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t port_reg = (chn==TRX_CHN1) ? 0x700 : 0x748;
    uint8_t  reg_val  = (port == TX_PORT_A) ? 0x02 : 0x04;
    if(enable==ENA_ON)
    {
        gc080x_spi_set(dev_handle, port_reg, reg_val);
    }
    else
    {
        gc080x_spi_set(dev_handle, port_reg, 0x00);
    }
    FUNC_QUIT();
    return 0;
}

/**
 * @brief set tx port lut value,set state 17,18,19,21,24,25 lut value to enable or disable tx port in fsm mode
 *
 * @param dev_handle chip object
 * @param chn channel number TRX_CHN1 or TRX_CHN2
 * @param port tx port TX_A or TX_B
 * @param enable 0: disable, 1: enable
 * @return int 0: success, -1: fail
 */
/*

./GC080X_CMD REG_S 0x700 0x00
7    RESERVED                 RO 0
6    RESERVED                 RO 0
5    RESERVED                 RO 0
4    RESERVED                 RO 0
3    RESERVED                 RO 0
2    DA_TX1PA_PORT[1]         RW 0 1: ENable TX port B
1    DA_TX1PA_PORT[0]         RW 0 1: ENable TX port A
0    RESERVED                 RO 0

./GC080X_CMD REG_S 0x748 0x00
7    RESERVED                 RO 0
6    RESERVED                 RO 0
5    RESERVED                 RO 0
4    RESERVED                 RO 0
3    RESERVED                 RO 0
2    DA_TX2PA_PORT[1]         RW 0 1: ENable TX port B
1    DA_TX2PA_PORT[0]         RW 0 1: ENable TX port A
0    RESERVED                 RO 0

*/
int8_t gc080x_tx_port_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn , tx_port_e port, ena_e enable)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t lut_val = 0;

    if(enable == ENA_ON)
    {
        if(port == TX_PORT_A)
            lut_val = 0x02;
        else
            lut_val = 0x04;
    }
    else
    {
        lut_val = 0x00;
    }

    if (chn == TRX_CHN1)
    {
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 176, 2, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 186, 2, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 196, 2, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 216, 2, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 246, 2, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 256, 2, lut_val);
    }
    else
    {
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 178, 1, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 188, 1, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 198, 1, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 218, 1, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 248, 1, lut_val);
        gc080x_lut_byte_set(dev_handle, MAIN_ENSM_LUT, 258, 1, lut_val);

    }
    FUNC_QUIT();
    return 0;
}

/*
./GC080X_CMD REG_S 0x705 0x00   // RX2 is 0x74D
7    DA_TX1ABB_CBQ[7]         RW 0 TXABB Biquad input Cbank
6    DA_TX1ABB_CBQ[6]         RW 0
5    DA_TX1ABB_CBQ[5]         RW 0
4    DA_TX1ABB_CBQ[4]         RW 0
3    DA_TX1ABB_CBQ[3]         RW 0
2    DA_TX1ABB_CBQ[2]         RW 0
1    DA_TX1ABB_CBQ[1]         RW 0
0    DA_TX1ABB_CBQ[0]         RW 0

./GC080X_CMD REG_S 0x706 0x00   // RX2 is 0x74E
7    DA_TX1ABB_CC1[7]         RW 0 TXABB TIA Cbank
6    DA_TX1ABB_CC1[6]         RW 0
5    DA_TX1ABB_CC1[5]         RW 0
4    DA_TX1ABB_CC1[4]         RW 0
3    DA_TX1ABB_CC1[3]         RW 0
2    DA_TX1ABB_CC1[2]         RW 0
1    DA_TX1ABB_CC1[1]         RW 0
0    DA_TX1ABB_CC1[0]         RW 0

./GC080X_CMD REG_S 0x707 0x00   // RX2 is 0x74F
7    DA_TX1ABB_CC2[7]         RW 0 TXABB Biquad feedback Cbank
6    DA_TX1ABB_CC2[6]         RW 0
5    DA_TX1ABB_CC2[5]         RW 0
4    DA_TX1ABB_CC2[4]         RW 0
3    DA_TX1ABB_CC2[3]         RW 0
2    DA_TX1ABB_CC2[2]         RW 0
1    DA_TX1ABB_CC2[1]         RW 0
0    DA_TX1ABB_CC2[0]         RW 0
*/

void gc080x_tx_bw_cal_lut_set(gc080x_handle_t dev_handle, trx_chn_e chn, uint8_t bw_index, uint8_t val)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  reg_vals[4];
    uint16_t lut_addr     = ((uint16_t)chn)*4  + ((uint16_t)bw_index) * 73;
    uint8_t  bit_start[2] = {0,1};
    uint8_t  bit_index   ;
    gc080x_lut_word_get(dev_handle,TRX_BW_LUT,lut_addr,reg_vals);
    for(bit_index=0;bit_index<3;bit_index++)
    {
        reg_vals[bit_index+bit_start[chn]] = val;
        reg_vals[bit_index+bit_start[chn]] = val;
        reg_vals[bit_index+bit_start[chn]] = val;
    }
    gc080x_lut_word_set(dev_handle,TRX_BW_LUT,lut_addr,reg_vals);

    FUNC_QUIT();
    return ;
}

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
uint8_t gc080x_tx_pa_igb_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = chn==TRX_CHN1 ? 0x71B : 0x763;
    FUNC_QUIT();
    return gc080x_spi_get(dev_handle, reg);
}

uint8_t gc080x_tx_pa_iptax_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = chn==TRX_CHN1 ? 0x71C : 0x764;
    FUNC_QUIT();
    return gc080x_spi_get(dev_handle, reg);
}

uint8_t gc080x_tx_pa_ampm_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t reg = chn==TRX_CHN1 ? 0x71F : 0x767;
    FUNC_QUIT();
    return gc080x_spi_get(dev_handle, reg);
}

uint8_t gc080x_tx_dc_ofst_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn, iq_sel_e iq_sel, tx_dcc_module_e module )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr    ;
    uint8_t  val     ;
    int8_t   real_val;
    const uint16_t * tx_dc_addr_sel;
    tx_dc_addr_sel = (chn==TRX_CHN1)?g_lut_tx1_dc_addr_list:g_lut_tx2_dc_addr_list;
    addr = tx_dc_addr_sel[iq_sel*2+module];
    val = gc080x_spi_get(dev_handle, addr );

    if(val>=128)
    {
        real_val = 127 - (int8_t)val;
    }
    else
    {
        real_val = (int8_t)val;
    }

    FUNC_QUIT();
    return real_val;
}

void gc080x_tx_dc_ofst_lut_get  (gc080x_handle_t dev_handle, trx_chn_e chn , bw_type_e bw_type , rpt_tx_dc_cal_t * tx_dc_cal_rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    uint8_t  val[4];
    uint8_t  bb_index;
    rpt_tx_dc_cal_t curr;
    for(bb_index=0;bb_index<25;bb_index++)
    {
        lut_addr = bw_type*100+bb_index*4 + ((chn==TRX_CHN1)?1:3) ;
        gc080x_lut_word_get(dev_handle, TX_GAIN_LUT, lut_addr, val);

        curr.tia_i = (val[0]>=128)? (127-((int8_t)val[0])):((int8_t)val[0]);
        curr.bbf_i = (val[1]>=128)? (127-((int8_t)val[1])):((int8_t)val[1]);
        curr.tia_q = (val[2]>=128)? (127-((int8_t)val[2])):((int8_t)val[2]);
        curr.bbf_q = (val[3]>=128)? (127-((int8_t)val[3])):((int8_t)val[3]);

        if(bb_index==0)
        {
            tx_dc_cal_rpt->tia_i = curr.tia_i;
            tx_dc_cal_rpt->tia_q = curr.tia_q;
            tx_dc_cal_rpt->bbf_i = curr.bbf_i;
            tx_dc_cal_rpt->bbf_q = curr.bbf_q;
        }
    }

    FUNC_QUIT();
    return ;
}

void gc080x_tx_bw_cal_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn, rpt_tx_bw_cal_t * rpt)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t tx_cbq_reg;
    uint16_t tx_ctune_reg1;
    uint16_t tx_ctune_reg2;

    if(chn == TRX_CHN1)
    {
        tx_cbq_reg = 0x705;
        tx_ctune_reg1 = 0x706;
        tx_ctune_reg2 = 0x707;
    }
    else
    {
        tx_cbq_reg = 0x74D;
        tx_ctune_reg1 = 0x74E;
        tx_ctune_reg2 = 0x74F;
    }

    rpt->cbq = gc080x_spi_get(dev_handle, tx_cbq_reg   );
    rpt->cc1 = gc080x_spi_get(dev_handle, tx_ctune_reg1);
    rpt->cc2 = gc080x_spi_get(dev_handle, tx_ctune_reg2);

    //gc080x_print("tx_bw_cal_reg_get: 0x%x=0x%x, 0x%x=0x%x, 0x%x=0x%x\n",
    //                    tx_cbq_reg,gc080x_spi_get(dev_handle, tx_cbq_reg),
    //                    tx_ctune_reg1,gc080x_spi_get(dev_handle, tx_ctune_reg1),
    //                    tx_ctune_reg2,gc080x_spi_get(dev_handle, tx_ctune_reg2));

    FUNC_QUIT();
    return ;
}

#endif

void gc080x_tx_lol_rpt_init(rpt_tx_lol_cal_t * p)
{
    uint8_t bb_index;
    for(bb_index=0;bb_index<MAX_TX_BB_INDEX_USED_NUM;bb_index++)
    {
        p->dc_i[bb_index] = 0;
        p->dc_q[bb_index] = 0;
    }
}

void gc080x_tx_lol_reg_set  ( gc080x_handle_t dev_handle, trx_chn_e chn, int16_t dc_i, int16_t dc_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t addr;
    int8_t  data;
    if(dc_i<0)
    {
        dc_i = dc_i + (1<<16);
    }
    if(dc_q<0)
    {
        dc_q = dc_q + (1<<16);
    }

    addr = (((uint16_t)chn)<<11) | 0x240;
    data = (dc_i >> 0)&0xFF;
    gc080x_spi_set(dev_handle,addr,data);

    addr = (((uint16_t)chn)<<11) | 0x241;
    data = (dc_i >> 8)&0xFF;
    gc080x_spi_set(dev_handle,addr,data);

    addr = (((uint16_t)chn)<<11) | 0x244;
    data = (dc_q >> 0)&0xFF;
    gc080x_spi_set(dev_handle,addr,data);

    addr = (((uint16_t)chn)<<11) | 0x245;
    data = (dc_q >> 8)&0xFF;
    gc080x_spi_set(dev_handle,addr,data);

    gc080x_tx_qec_reg_vld_set ( dev_handle, chn );

    FUNC_QUIT();
    return ;
}

void gc080x_tx_lol_lut_set  ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, int16_t dc_i, int16_t dc_q )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    lut_addr = 512*((uint16_t)chn) + ((uint16_t)band_sel)*100+ ((uint16_t)(bw_sel))*50 +  ((uint16_t)bb_index)*2;

    uint8_t  val[4];
    val[0] = (uint8_t)((dc_q   )&0xFF);
    val[1] = (uint8_t)((dc_q>>8)&0xFF);
    val[2] = (uint8_t)((dc_i   )&0xFF);
    val[3] = (uint8_t)((dc_i>>8)&0xFF);

    gc080x_lut_word_set(dev_handle,TXRX_IQ_LUT,lut_addr,val);
    //gc080x_print("lut_addr %d | %02x%02x%02x%02x",lut_addr,val[3],val[2],val[1],val[0]);

    FUNC_QUIT();
    return ;
}

void gc080x_tx_lol_lut_get  ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, int16_t * dc_i, int16_t * dc_q )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  val[4];
    uint16_t lut_addr;
    lut_addr = 512*((uint16_t)chn) + ((uint16_t)band_sel)*100+ ((uint16_t)(bw_sel))*50 +  ((uint16_t)bb_index)*2;
    gc080x_lut_word_get(dev_handle,TXRX_IQ_LUT,lut_addr,val);

    *dc_i = (int16_t)(((uint16_t)val[2])|(((uint16_t)val[3])<<8));
    *dc_q = (int16_t)(((uint16_t)val[0])|(((uint16_t)val[1])<<8));

    //gc080x_print("lut_addr %d | %02x%02x%02x%02x",lut_addr,val[3],val[2],val[1],val[0]);

    FUNC_QUIT();
}

// ---------------- module init  ------------------------//
void gc080x_tx_lol_init (gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();

    gc080x_tx_lol_reg_set(dev_handle,chn,0,0);

    FUNC_QUIT();
    return ;
}

#if GC080X_CODE_LEVEL==GC080X_CODE_LEVEL_NO_LIMIT
void gc080x_tx_lol_reg_get(gc080x_handle_t dev_handle, trx_chn_e chn , int16_t * dc_i, int16_t * dc_q)
{
    FUNC_ENTER();
    FUNC_PRINT();
    int16_t addr;
    uint16_t val;

    addr = (((uint16_t)chn)<<11) | 0x240;
    val  = ((uint16_t)gc080x_spi_get(dev_handle,addr));

    addr = (((uint16_t)chn)<<11) | 0x241;
    val |= ((uint16_t)gc080x_spi_get(dev_handle,addr))<<8;
    *dc_i = (int16_t)val;

    addr = (((uint16_t)chn)<<11) | 0x244;
    val  = ((uint16_t)gc080x_spi_get(dev_handle,addr));

    addr = (((uint16_t)chn)<<11) | 0x245;
    val |= ((uint16_t)gc080x_spi_get(dev_handle,addr))<<8;
    *dc_q = (int16_t)val;

    FUNC_QUIT();
}

#endif

void gc080x_tx_qec_rpt_init(rpt_tx_iq_cal_t * p)
{
    uint8_t bb_index;
    for(bb_index=0;bb_index<MAX_TX_BB_INDEX_USED_NUM;bb_index++)
    {
        p->mag_ratio[bb_index] = 1<<24;
        p->phg_error[bb_index] = 0;
    }
}

// --------------- tx module ------------------------ //
void gc080x_tx_qec_reg_vld_set(gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  data;

    addr = (((uint16_t)chn)<<11) | 0x203 ;
    data = 0x16;
    gc080x_spi_set(dev_handle,addr, data);

    data = 0x14;
    gc080x_spi_set(dev_handle,addr, data);
    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_fiiq_iqerr_to_word(int32_t mag_ratio, int32_t phg_error, uint16_t *fiiq_real, uint16_t *fiiq_imag)
{
    int64_t fiiq_gm_cos_inv;
    int64_t fiiq_tan;
    int32_t cos_out;
    int32_t sin_out;

    cal_cos_sin(phg_error, &cos_out, &sin_out);
    fiiq_gm_cos_inv = ((int64_t) mag_ratio * (int64_t) cos_out);   // X.48
    fiiq_gm_cos_inv = (1ll << 58ll) / (fiiq_gm_cos_inv >> 14ll);   // 48 -14 = 34
    fiiq_gm_cos_inv = fiiq_gm_cos_inv >> 10ll;
    if (fiiq_gm_cos_inv < 0)
        fiiq_gm_cos_inv = fiiq_gm_cos_inv + (1ll << 16ll);
    *fiiq_real = (uint16_t) fiiq_gm_cos_inv;

    fiiq_tan = ((int64_t) sin_out << 24ll) / (int64_t) cos_out;
    fiiq_tan = fiiq_tan >> 10ll;
    fiiq_tan = (fiiq_tan < 0) ? (fiiq_tan + (1ll << 16ll)) : fiiq_tan;
    *fiiq_imag = (uint16_t) fiiq_tan;
    return;
}

void gc080x_tx_qec_fiiq_reg_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint16_t fiiq_real, uint16_t fiiq_imag)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  data;

    // fiiq_imag low 8bit, image = tan(theta)
    addr = (((uint16_t)chn)<<11) | 0x249 ;
    data = (uint8_t)((fiiq_imag>> 8) & 0xFF);
    gc080x_spi_set(dev_handle,addr, data);

    // fiiq_imga low 8bit, image = tan(theta)
    addr = (((uint16_t)chn)<<11) | 0x248 ;
    data = (uint8_t)((fiiq_imag    ) & 0xFF);
    gc080x_spi_set(dev_handle,addr, data);

    // fiiq_real high 8bit,real = 1/cos(theta)
    addr = (((uint16_t)chn)<<11) | 0x24D ;
    data = (uint8_t)((fiiq_real>> 8) & 0xFF);
    gc080x_spi_set(dev_handle,addr, data);

    // fiiq_real low 8bit ,real = 1/cos(theta)
    addr = (((uint16_t)chn)<<11) | 0x24C ;
    data = (uint8_t)((fiiq_real    ) & 0xFF);
    gc080x_spi_set(dev_handle,addr, data);

    gc080x_tx_qec_reg_vld_set(dev_handle,chn);
    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_fiiq_lut_set ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, uint16_t fiiq_real, uint16_t fiiq_imag)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    lut_addr = 512*((uint16_t)chn) + ((uint16_t)band_sel)*100+ ((uint16_t)bw_sel)*50 +  ((uint16_t)bb_index)*2 + 1;

    uint8_t  val[4];
    val[2] = (uint8_t)((fiiq_imag   )&0xFF);
    val[3] = (uint8_t)((fiiq_imag>>8)&0xFF);
    val[0] = (uint8_t)((fiiq_real   )&0xFF);
    val[1] = (uint8_t)((fiiq_real>>8)&0xFF);

    gc080x_lut_word_set(dev_handle,TXRX_IQ_LUT,lut_addr,val);

    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_fiiq_lut_get ( gc080x_handle_t dev_handle, trx_chn_e chn, band_type_e band_sel, bw_type_e bw_sel, uint8_t bb_index, uint16_t *fiiq_real, uint16_t *fiiq_imag)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr;
    lut_addr = 512*((uint16_t)chn) + ((uint16_t)band_sel)*100+ ((uint16_t)bw_sel)*50 +  ((uint16_t)bb_index)*2 + 1;

    uint8_t  val[4];
    gc080x_lut_word_get(dev_handle,TXRX_IQ_LUT,lut_addr,val);
    *fiiq_real = ((uint16_t)val[0]) | (((uint16_t)val[1])<<8);
    *fiiq_imag = ((uint16_t)val[2]) | (((uint16_t)val[3])<<8);

    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_fdiq_reg_set ( gc080x_handle_t dev_handle, trx_chn_e chn , int16_t fdiq_real, int16_t fdiq_imag[32])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  data;
    uint16_t tap_idx;
    uint16_t addr;

    addr = ((((uint16_t)chn)<<11) | 0x226);
    data = (uint8_t)(fdiq_real&0xFF);
    gc080x_spi_set(dev_handle,addr,data);

    addr = ((((uint16_t)chn)<<11) | 0x227);
    data = (uint8_t)((fdiq_real>>8)&0xFF);
    gc080x_spi_set(dev_handle,addr,data);

    for(tap_idx=0;tap_idx<32;tap_idx++)
    {
        //printf("%d %d\n",tap_idx,fdiq_imag[tap_idx]);
        addr = ((((uint16_t)chn)<<11) | 0x300) + tap_idx*4 ;
        data = (uint8_t)(fdiq_imag[tap_idx]&0xFF);
        gc080x_spi_set(dev_handle,addr,data);

        addr = addr + 1;
        data = (uint8_t)((fdiq_imag[tap_idx]>>8)&0xFF);
        gc080x_spi_set(dev_handle,addr,data);
    }
    gc080x_tx_qec_reg_vld_set     ( dev_handle, chn );
    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_fdiq_lut_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t bw_index ,int16_t  fdiq_coeff[32])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val[4];
    uint8_t  tap_idx;
    for(tap_idx=0;tap_idx<16;tap_idx++)
    {
        addr = 200 + 512*((uint16_t)chn)+((uint16_t)bw_index)*16+ tap_idx;
        val[0] = (uint8_t)((fdiq_coeff[tap_idx*2+1]   )&0xFF);
        val[1] = (uint8_t)((fdiq_coeff[tap_idx*2+1]>>8)&0xFF);
        val[2] = (uint8_t)((fdiq_coeff[tap_idx*2  ]   )&0xFF);
        val[3] = (uint8_t)((fdiq_coeff[tap_idx*2  ]>>8)&0xFF);
        gc080x_lut_word_set(dev_handle,TXRX_IQ_LUT,addr,val);
    }
    FUNC_QUIT();
    return;
}

void gc080x_tx_qec_fdiq_lut_get      ( gc080x_handle_t dev_handle, trx_chn_e chn , uint8_t bw_index , int16_t  fdiq_coeff[32])
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val[4];
    uint8_t  tap_idx;

    for(tap_idx=0;tap_idx<16;tap_idx++)
    {
        addr = 200 + 512*((uint16_t)chn)+((uint16_t)bw_index)*16+ tap_idx;
        gc080x_lut_word_get(dev_handle,TXRX_IQ_LUT,addr,val);
        fdiq_coeff[tap_idx*2+1] = (int16_t)(((uint16_t)val[0]) | (((uint16_t)val[1])<<8));
        fdiq_coeff[tap_idx*2  ] = (int16_t)(((uint16_t)val[2]) | (((uint16_t)val[3])<<8));
    }

    FUNC_QUIT();
}

void gc080x_tx_qec_fiiq_lol_ena_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  data;
    uint16_t addr;
    addr = (((uint16_t)chn)<<11) | 0x200;
    data = gc080x_spi_get(dev_handle,addr);

    if(ena==0)
    {
        data = data & 0xDF;
    }
    else
    {
        data = data | (1<<5);
    }

    gc080x_spi_set(dev_handle,addr,data);
    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_fdiq_ena_set ( gc080x_handle_t dev_handle, trx_chn_e chn ,uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint8_t  data;
    uint16_t addr;
    addr = (((uint16_t)chn)<<11) | 0x200;
    data = gc080x_spi_get(dev_handle,addr);

    if(ena==0)
    {
        data = data & 0xEF;
    }
    else
    {
        data = data | (1<<4);
    }
    gc080x_spi_set(dev_handle,addr,data);
    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_gain_reg_set     ( gc080x_handle_t dev_handle, trx_chn_e chn,  uint16_t gain_dbfs_f8b)
{
    FUNC_ENTER();
    FUNC_PRINT();

    uint8_t data;
    uint16_t addr;
    int16_t fiiq_coeff;

    fiiq_coeff = tx_qec_gain_calc(gain_dbfs_f8b);

    // i brach
    addr = (((uint16_t)chn)<<11) | 0x226;
    data = (fiiq_coeff >> 0) & 0xFF;
    gc080x_spi_set(dev_handle,addr, data);

    addr = (((uint16_t)chn)<<11) | 0x227;
    data = (fiiq_coeff >> 8) & 0xFF;
    gc080x_spi_set(dev_handle,addr, data);

    // q brach
    addr = (((uint16_t)chn)<<11) | 0x340;
    data = (uint8_t)(fiiq_coeff&0xff);
    gc080x_spi_set(dev_handle,addr, data);

    addr = (((uint16_t)chn)<<11) | 0x341;
    data = (uint8_t)((fiiq_coeff>>8)&0xff);
    gc080x_spi_set(dev_handle,addr, data);

    // let coeff valid
    gc080x_tx_qec_reg_vld_set(dev_handle, chn);
    FUNC_QUIT();
    return ;
}

void gc080x_tx_qec_gain_lut_set     ( gc080x_handle_t dev_handle, trx_chn_e chn,  uint8_t bw_index, uint16_t gain_dbfs_f8b)
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t lut_addr = 200 + (512*(uint16_t)chn) + (uint16_t)bw_index*16 + 8;
    int16_t  fiiq_coeff;
    uint8_t  val[4];
    fiiq_coeff = tx_qec_gain_calc(gain_dbfs_f8b);
    gc080x_tx_qec_gain_reg_set  ( dev_handle, chn         , gain_dbfs_f8b);

    val[0] = 0;
    val[1] = 0;
    val[2] = (uint8_t)((fiiq_coeff   )&0xFF);
    val[3] = (uint8_t)((fiiq_coeff>>8)&0xFF);

    gc080x_lut_word_set         ( dev_handle, TXRX_IQ_LUT , lut_addr ,val);
    FUNC_QUIT();

}

// ---------------- module init  ------------------------//
void gc080x_tx_qec_init (gc080x_handle_t dev_handle, trx_chn_e chn )
{
    FUNC_ENTER();
    FUNC_PRINT();
    uint16_t addr;
    uint8_t  val ;
    uint16_t tap_idx;
    uint16_t ofst ;
    ofst = (chn==TRX_CHN1)? 0 : 2048;
    // 0x200
    /*
    ./GC080X_CMD REG_S 0x200 0x00
    7    RESERVED                 RO x
    6    RESERVED                 RO x
    5    tx_fiiq_comp_en          RW 0 1：enable tx fiiq 0：disable
    4    tx_fdiq_comp_en          RW 0 1：enable tx fdiq 0：disable
    3    tx_keep                  RW x 1：send sinewave 0：disable
    2    rx_fiiq_comp_en          RW x 1：enable rx fiiq 0：disable
    1    rx_fdiq_comp_en          RW x 1：enable rx fdiq 0：disable
    0    goertzel_start           RW x 1：enable goertzel 0：disable
    */
    addr = ofst + 0x200 ;    
    val  = gc080x_spi_get(dev_handle,addr);
    val  = BITS_SET(0x3,val,5,4);
    val  = BITS_SET(0x3,val,2,1);
    gc080x_spi_set(dev_handle,addr,val);    
    
    /*
    ./GC080X_CMD REG_S 0x201 0x88
    7    RESERVED                 RO 0 
    6    RESERVED                 RO 0 
    5    goertzel_iq_sel[1]       RW 0 1：input of goertzel 1 is I  0：input of goertzel 1 is Q
    4    goertzel_iq_sel[0]       RW 0 1：input of goertzel 2 is I  0：input of goertzel 2 is Q
    3    cfg_i_tx_delay_en        RW 1 1：tx fiiq/fdiq  delay enable  0: disable
    2    rx_i_inv                 RW 0 1: rx_i inverted 0:normal
    1    rx_q_inv                 RW 0 1: rx_q inverted 0:normal
    0    rx_iq_swap               RW 0 1: rx_iq swapped 0:normal
    */
    addr = ofst + 0x201 ;    
    gc080x_spi_set(dev_handle,addr,0x08);

    // set tx fiiq : no error
    addr = ofst + 0x248 ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = ofst + 0x249 ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = ofst + 0x24C ;
    gc080x_spi_set(dev_handle,addr,0x00);
    addr = ofst + 0x24D ;
    gc080x_spi_set(dev_handle,addr,0x40);

    // set tx fdiq : fdiq i coeff 1db backoff
    addr = ofst + 0x226 ;
    gc080x_spi_set(dev_handle,addr,0x0A);
    addr = ofst + 0x227 ;
    gc080x_spi_set(dev_handle,addr,0x39);

    // set tx fdiq : fdiq q coeff 1db backoff
    for(tap_idx=0;tap_idx<32;tap_idx++)
    {
        addr = (ofst + 0x300) + tap_idx*4 ;
        val  = (tap_idx==16)?0x0A:0x00;
        gc080x_spi_set(dev_handle,addr,val);
        addr = addr + 1;
        val = (tap_idx==16)?0x39:0x00;
        gc080x_spi_set(dev_handle,addr,val);
    }
    gc080x_tx_qec_reg_vld_set(dev_handle,chn);

    FUNC_QUIT();
    return ;
}

void gc080x_xo_fc_ena(gc080x_handle_t dev_handle , uint8_t ena)
{
    FUNC_ENTER();
    FUNC_PRINT();
    if (ena==0)
    {
        gc080x_spi_set(dev_handle, 0x614, 0x00);
    }
    else
    {
        gc080x_spi_set(dev_handle, 0x614, 0x02);
    }
    FUNC_QUIT();
}

