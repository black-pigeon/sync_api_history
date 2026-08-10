#include "platform.h"
#include "rx_dc_tracking_task.h"

#define RX_DC_TRACKING_DEBUG (1)
#define RX_DC_TRACKING_PRINT (0)

#if LINUX_OS
pthread_mutex_t     rx_dc_track_Lock;
#endif
static int _fn_rx_dc_cal_ena(rf_chip_phy_t * phy, int channel_sel, int ena)
{
    unsigned int w_addr;
    unsigned int w_data;
    unsigned int r_addr;
    unsigned int r_data;
    unsigned int flg_ok = 0;
    if (ena == 0)
    {
         w_addr = 0x04B;
         w_data = 0x0ec;

        hal_spi_write_reg(phy, w_addr,w_data);
    }
    else
    {
        if (channel_sel == TRX_CHN1)
        {
            r_addr = 0x04B;
            r_data = hal_spi_read_reg(phy, r_addr);

            w_addr = r_addr;
            w_data = (r_data & 0x1a) | (0xed);
            hal_spi_write_reg(phy, w_addr,w_data);
        }
        else
        {
            r_addr = 0x04B;
            r_data = hal_spi_read_reg(phy, r_addr);

            w_addr = r_addr;
            w_data = (r_data & 0x15) | (0xee);
            hal_spi_write_reg(phy, w_addr,w_data);
        }
    }
    flg_ok = 0;
    return flg_ok;
}


static int _fn_dc_tracking_dc_offset_get(rf_chip_phy_t * phy, int channel_sel, int try_num , int * dc_offset_i, int * dc_offset_q)
{
    unsigned int r_addr;
    unsigned int r_data;
    unsigned int flg_vld = 0 ;
    unsigned int high_bits = 0;
    unsigned int low_bits  = 0;
    int dc_val = 0;
    int mean_i = 0;
    int mean_q = 0;
    int i;
    int cnt;
    for (i = 0; i < try_num; i++)
    {
        _fn_rx_dc_cal_ena(phy, channel_sel,0);
        _fn_rx_dc_cal_ena(phy, channel_sel,1);
        // r_addr = RX_DC_PWR_STATE_0;
        r_addr = 0x04D;
        flg_vld = 0;
        cnt = 10;
        do
        {
            r_data = hal_spi_read_reg(phy, r_addr);
            flg_vld = (channel_sel == TRX_CHN1) ? (r_data & 0x1 ): ((r_data>>1)&0x1);

            if(--cnt == 0)
            {
                _fn_rx_dc_cal_ena(phy, channel_sel, 0);
                *dc_offset_i = 0;
                *dc_offset_q = 0;
                LOG_ERROR("Rx%d get_adc_offset Timeout, Err.\n", channel_sel);
                return -1;
            }
        }while(flg_vld==0);

        r_addr = (channel_sel == TRX_CHN1) ? 0x04E: 0x52;
        r_data = hal_spi_read_reg(phy, r_addr);
        high_bits = r_data&0x3;

        r_addr = (channel_sel == TRX_CHN1) ? 0x4F: 0x53;
        r_data = hal_spi_read_reg(phy, r_addr);
        low_bits = r_data;

        dc_val = (high_bits<<8) + low_bits;
        dc_val = (dc_val >= 512 ) ? dc_val - 1024: dc_val;
        mean_i = mean_i + dc_val;

        r_addr = (channel_sel == TRX_CHN1) ? 0x50: 0x54;
        r_data = hal_spi_read_reg(phy, r_addr);
        high_bits = r_data&0x3;

        r_addr = (channel_sel == TRX_CHN1) ? 0x51: 0x55;
        r_data = hal_spi_read_reg(phy, r_addr);
        low_bits = r_data;

        dc_val = (high_bits<<8) + low_bits;
        dc_val = (dc_val >= 512 ) ? dc_val - 1024: dc_val;
        mean_q = mean_q + dc_val;
    }

    _fn_rx_dc_cal_ena(phy, channel_sel,0);
    *dc_offset_i = mean_i;
    *dc_offset_q = mean_q;

    return 0;
}

#if defined(RX_DC_TRACKING_DEBUG) && (RX_DC_TRACKING_DEBUG)
static void rx_dc_tracking_dumpfile(rf_chip_phy_t *phy, TRX_CHN_ENUM chn, char *filename)
{
#if HAVE_FS
    FILE  *fpOut    = NULL;
    char  buf[512]  = {0};
    int   try_num   = 10;
    int   pos_stat  = 0;
    short lmt_index = 0;
    short lpf_index = 0;
    int dc_offset_i = 0;
    int dc_offset_q = 0;
    unsigned char bq_offset_i  = 0;
    unsigned char bq_offset_q  = 0;
    unsigned char tia_offset_i = 0;
    unsigned char tia_offset_q = 0;

    

    /* write the result to $outfile. */    
    fpOut = fopen(filename, "a+");
    if (fpOut == NULL)
    {
        LOG_MAIN("[INFO], the %s open fail, go ahead!\r\n", fpOut);
    }    
    else
    {
           
        _fn_dc_tracking_dc_offset_get(phy, chn, try_num, &dc_offset_i, &dc_offset_q);
        GCTRL_GET_SPLIT_GAIN(phy, chn, &lmt_index, &lpf_index);
        rx_dc_get_bq_lut_setting_by_idx(phy, chn, lmt_index, lpf_index, &bq_offset_i, &bq_offset_q);
        rx_dc_get_tia_lut_pos(phy, chn, &pos_stat);
        rx_dc_get_tia_lut_setting_by_idx(phy, chn, pos_stat, lmt_index, &tia_offset_i, &tia_offset_q);
        
        sprintf(buf, "TRX_CHN%d, lmt_index:%2d, lpf_index:%2d, try_num:%3d, DCI: %5d, DCQ: %5d, ",
            chn + 1, lmt_index, lpf_index, try_num, dc_offset_i, dc_offset_q);
        sprintf(buf+strlen(buf), "BQ_OFFSET_I:0x%02x, BQ_OFFSET_Q:0x%02x, pos_stat:%2d, TIA_OFFSET_I:0x%02x, TIA_OFFSET_Q:0x%02x\n", 
            bq_offset_i, bq_offset_q, pos_stat, tia_offset_i, tia_offset_q);       
        
        fseek(fpOut, 0, SEEK_END);  
        fputs(buf, fpOut);
        fclose(fpOut);
    }
#endif
}
#endif

static void fn_geo_rx_read_lut_tia_offset(
    rf_chip_phy_t * phy,
    int             chan,
    int             lmt_index,
    int *           tia_i_word,
    int *           tia_q_word)
{
    int tia_index            ;
    int reg_tia_table_addr   ;
    int reg_tia_table_cfg    ;
    int reg_tia_table_rdata_i;
    int reg_tia_table_rdata_q;
    int tia_table_addr       ;
    int data;
	int addr;
	int rx_port_lut_pos[MIX_CNT] = {48, 54, 18, 36, 42, 12, 24, 30, 6};
	
    tia_index =  5-lmt_index;
    tia_table_addr = rx_port_lut_pos[phy->config->rx_port[chan]]+tia_index;
    
    reg_tia_table_cfg     = 0x100;
    if (chan == 0)
    {
        reg_tia_table_addr    = 0x102;
        reg_tia_table_rdata_i = 0x107;
        reg_tia_table_rdata_q = 0x108;		
    }
    else
    {
        reg_tia_table_addr    = 0x101;
        reg_tia_table_rdata_i = 0x109;
        reg_tia_table_rdata_q = 0x10A;
    }

    hal_spi_write_reg(phy, reg_tia_table_addr ,tia_table_addr   );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Read LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_addr,
		tia_table_addr);	
	#endif	
	
    if(chan == 0)
    {
		data = 0x10;
    }
    else
    {
		data = 0x20;
        
    }
	hal_spi_write_reg(phy,reg_tia_table_cfg,data   );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Read LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_cfg,
		data);	
	#endif	

	
	data = 0x00;
    hal_spi_write_reg(phy,reg_tia_table_cfg,data);
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Read LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_cfg,
		data);	
	#endif	
	
    * tia_i_word = hal_spi_read_reg(phy,reg_tia_table_rdata_i);
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Read LUT TIA ch%d : r 0x%x = %x\n",
        chan,
		reg_tia_table_rdata_i,
		*tia_i_word);	
	#endif	
	
    * tia_q_word = hal_spi_read_reg(phy,reg_tia_table_rdata_q);
    
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Read LUT TIA ch%d : r 0x%x = %x\n",
        chan,
		reg_tia_table_rdata_q,
		*tia_q_word);	
	#endif	
}

static void fn_geo_rx_write_lut_tia_offset(
    rf_chip_phy_t* phy,
    int            chan,
    int            lmt_index,
    int            tia_i_word,
    int            tia_q_word)
{
    int tia_index           ;
    int reg_tia_table_addr   ;
    int reg_tia_table_cfg    ;
    int reg_tia_table_wdata_i;
    int reg_tia_table_wdata_q;
    int tia_table_addr       ;
	int rx_port_lut_pos[MIX_CNT] = {48, 54, 18, 36, 42, 12, 24, 30, 6};
    
    tia_index =  5-lmt_index  ;
    tia_table_addr = rx_port_lut_pos[phy->config->rx_port[chan]]+tia_index;
    //LOG_MDEBUG(phy,TRX_QEC_CAL,"Write LUT TIA ch%d : lmt_index%d\n",chan,lmt_index);	
		
    reg_tia_table_cfg     = 0x100;
    if (chan == 0)
    {
        reg_tia_table_addr    = 0x102;
        reg_tia_table_wdata_i = 0x106;
        reg_tia_table_wdata_q = 0x105;
    }
    else
    {
        reg_tia_table_addr    = 0x101;
        reg_tia_table_wdata_i = 0x104;
        reg_tia_table_wdata_q = 0x103;
    }

    tia_i_word = tia_i_word <   0?   0:tia_i_word;
    tia_i_word = tia_i_word > 255? 255:tia_i_word;
    tia_q_word = tia_q_word <   0?   0:tia_q_word;
    tia_q_word = tia_q_word > 255? 255:tia_q_word;
    
    hal_spi_write_reg(phy, reg_tia_table_addr    ,tia_table_addr   );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Write LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_addr,
		tia_table_addr);	
	#endif		
	
    hal_spi_write_reg(phy, reg_tia_table_wdata_i ,tia_i_word       );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Write LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_wdata_i,
		tia_i_word);	
	#endif
	
    hal_spi_write_reg(phy, reg_tia_table_wdata_q ,tia_q_word       );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Write LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_wdata_q,
		tia_q_word);	
	#endif	
	
	int data;
    if(chan==0)
    {
		data = 0x40;
    }
    else
    {
		data = 0x80;
    }
	hal_spi_write_reg(phy, reg_tia_table_cfg     ,  data   );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Write LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_cfg,
		data);	
	#endif		
    hal_spi_write_reg(phy, reg_tia_table_cfg     ,  0x00   );
	#if RX_DC_TRACKING_PRINT==1
    LOG_MDEBUG(phy,TRX_QEC_CAL,"Write LUT TIA ch%d : w 0x%x = %x\n",
        chan,
		reg_tia_table_cfg,
		0x00);	
	#endif			
}


static void fn_geo_rx_read_lut_bq_offset(
    rf_chip_phy_t * phy,
    int             chan,
    int             lmt_index,
    int             lpf_index,
    int *           bq_i_word,
    int *           bq_q_word
)
{
    int rfe_index            ;
    int bbf_index            ;
    int reg_bq_table_addr    ;
    int reg_bq_table_cfg     ;
    int reg_bq_table_rdata_i ;
    int reg_bq_table_rdata_q ;
    int bq_table_addr        ;

    rfe_index =  5-lmt_index ;
    bbf_index = 12-lpf_index ;
    
    reg_bq_table_cfg     = 0x10B;
    if (chan == 0)
    {
        reg_bq_table_addr    = 0x10D;
        reg_bq_table_rdata_i = 0x112;
        reg_bq_table_rdata_q = 0x113;
    }
    else
    {
        reg_bq_table_addr    = 0x10C;
        reg_bq_table_rdata_i = 0x114;
        reg_bq_table_rdata_q = 0x115;
    }
    bq_table_addr = bbf_index + rfe_index*13;
    hal_spi_write_reg(phy, reg_bq_table_addr ,bq_table_addr   );

    if(chan == 0)
    {
        hal_spi_write_reg(phy, reg_bq_table_cfg ,0x10   );
    }
    else
    {
        hal_spi_write_reg(phy, reg_bq_table_cfg ,0x20   );
    }
    hal_spi_write_reg(phy,reg_bq_table_cfg,0x00);
   
    * bq_i_word = hal_spi_read_reg(phy,reg_bq_table_rdata_i);
    * bq_q_word = hal_spi_read_reg(phy,reg_bq_table_rdata_q);

}

static void fn_geo_rx_write_lut_bq_offset(
    rf_chip_phy_t* phy,
    int            chan,
    int            lmt_index,
    int            lpf_index,
    int            bq_i_word,
    int            bq_q_word)
{
    int rfe_index           ;
    int bbf_index           ;
    int reg_bq_table_addr   ;
    int reg_bq_table_cfg    ;
    int reg_bq_table_wdata_i;
    int reg_bq_table_wdata_q;
    int bq_table_addr       ;
    
    rfe_index = 5  - lmt_index  ;
    bbf_index = 12 - lpf_index ;
    
    reg_bq_table_cfg     = 0x10B;
    if (chan == 0)
    {
        reg_bq_table_addr    = 0x10D;
        reg_bq_table_wdata_i = 0x111;
        reg_bq_table_wdata_q = 0x110;
    }
    else
    {
        reg_bq_table_addr    = 0x10C;
        reg_bq_table_wdata_i = 0x10F;
        reg_bq_table_wdata_q = 0x10E;
    }
    bq_table_addr = bbf_index + rfe_index*13;
    bq_i_word = bq_i_word <   0?   0:bq_i_word;
    bq_i_word = bq_i_word > 255? 255:bq_i_word;
    bq_q_word = bq_q_word <   0?   0:bq_q_word;
    bq_q_word = bq_q_word > 255? 255:bq_q_word;
    
    hal_spi_write_reg(phy, reg_bq_table_addr    ,bq_table_addr   );
    hal_spi_write_reg(phy, reg_bq_table_wdata_i ,bq_i_word       );
    hal_spi_write_reg(phy, reg_bq_table_wdata_q ,bq_q_word       );
    if(chan==0)
    {
        hal_spi_write_reg(phy, reg_bq_table_cfg     ,0x40   );
    }
    else
    {
        hal_spi_write_reg(phy, reg_bq_table_cfg     ,0x80   );
    }
    hal_spi_write_reg(phy, reg_bq_table_cfg         ,0x00   );
}

static void fn_geo_rx_read_dig_dc_offset(
    rf_chip_phy_t* phy,
    int            chan,
    int *          dig_dc_i,
    int *          dig_dc_q)
{
    int dc_i_addr_low   ;
    int dc_i_addr_high  ;
    int dc_q_addr_low   ;
    int dc_q_addr_high  ;
    int dc_i_data_high  ;
    int dc_i_data_low   ;
    int dc_q_data_low   ;
    int dc_q_data_high  ;
    if (chan == 0)
    {
        dc_i_addr_low  = 0x146;
        dc_i_addr_high = 0x147;
        dc_q_addr_low  = 0x148;
        dc_q_addr_high = 0x149;
        
    }
    else
    {
        dc_i_addr_low  = 0x14A;
        dc_i_addr_high = 0x14B;
        dc_q_addr_low  = 0x14C;
        dc_q_addr_high = 0x14D; 
    }
    dc_i_data_low  = hal_spi_read_reg(phy,dc_i_addr_low         );   
    dc_i_data_high = hal_spi_read_reg(phy,dc_i_addr_high        );
    dc_q_data_low  = hal_spi_read_reg(phy,dc_q_addr_low         );
    dc_q_data_high = hal_spi_read_reg(phy,dc_q_addr_high) & 0x3  ;

    if (dc_i_data_high >= 2)
    {
        * dig_dc_i =  dc_i_data_low + (dc_i_data_high*256) -1024  ;

    }
    else
    {
        * dig_dc_i = dc_i_data_low + (dc_i_data_high*256)         ;                
    }

    if (dc_q_data_high >= 2)
    {
        * dig_dc_q = dc_q_data_low + (dc_q_data_high*256) - 1024 ;
        
    } 
    else
    {
        * dig_dc_q = dc_q_data_low + (dc_q_data_high*256)         ;
    }

}


static void fn_rx_manual_set_dig_dc_offset(
   rf_chip_phy_t* phy,
   int            chan,
   int        dig_dc_i,
   int        dig_dc_q)
{   
    int dc_i_addr_low   ;
    int dc_i_addr_high  ;
    int dc_q_addr_low   ;
    int dc_q_addr_high  ;
    int  dig_dc_i_low   ;
    int  dig_dc_i_high  ;
    int  dig_dc_q_low   ;
    int  dig_dc_q_high  ;
    int val             ;

    if(chan == 0)
    {
        dc_i_addr_low  = 0x146;
        dc_i_addr_high = 0x147;
        dc_q_addr_low  = 0x148;
        dc_q_addr_high = 0x149;   

    }
    else
    {
        dc_i_addr_low  = 0x14A;
        dc_i_addr_high = 0x14B;
        dc_q_addr_low  = 0x14C;
        dc_q_addr_high = 0x14D;   
    }

    if(dig_dc_i >= 0 )
    {
        dig_dc_i_low  = dig_dc_i & 0xff ;
        dig_dc_i_high = dig_dc_i >> 8   ;
    }
    else 
    {
        dig_dc_i_low  = (dig_dc_i+1024) & 0xff;
        dig_dc_i_high = (dig_dc_i+1024) >> 8  ;   
    }

        if(dig_dc_q >= 0 )
    {
        dig_dc_q_low  = dig_dc_q & 0xff ;
        dig_dc_q_high = dig_dc_q >> 8   ;
    }
    else 
    {
        dig_dc_q_low  = (dig_dc_q+1024) & 0xff;
        dig_dc_q_high = (dig_dc_q+1024) >> 8  ;   
    }

    hal_spi_write_reg(phy,  dc_i_addr_low,  dig_dc_i_low );

	hal_spi_write_reg(phy,  dc_i_addr_high, dig_dc_i_high );
	hal_spi_write_reg(phy,  dc_q_addr_low,	dig_dc_q_low );
	hal_spi_write_reg(phy,	dc_q_addr_high, dig_dc_q_high | 0x80);	

}

static void fn_rx_manual_enable_dig_dc_offset(
	rf_chip_phy_t* phy,
	int 		  chan,
    int           enable)
{	int     data;
	if (enable)
    {
        if(chan == 0)
        {   fn_rx_set_dc_remove_ena(phy, chan,1);
            data = hal_spi_read_reg(phy, 0x149);
            data = SET_BIT(data, BIT7);
            hal_spi_write_reg(phy, 0x149, data);
        }
        else
        {   fn_rx_set_dc_remove_ena(phy, chan,1);
            data = hal_spi_read_reg(phy, 0x14D);
            data = SET_BIT(data, BIT7);
            hal_spi_write_reg(phy, 0x14D, data);
        }
    }	
    else
    {   
        if (chan == 0)
        {   fn_rx_set_dc_remove_ena(phy, chan,0);
            data = hal_spi_read_reg(phy, 0x149);
            data = CLR_BIT(data, BIT7);
            hal_spi_write_reg(phy, 0x149, data);
        }
        else
        {   fn_rx_set_dc_remove_ena(phy, chan,0);
            data = hal_spi_read_reg(phy, 0x14D);
            data = CLR_BIT(data, BIT7);
            hal_spi_write_reg(phy, 0x14D, data);
        }
    }
}

static void fn_tdd_rx_get_adc_offset(rf_chip_phy_t *phy, int channel_sel, int try_num , int * dc_offset_i, int * dc_offset_q)
{
    unsigned int r_addr;
    unsigned int r_data;
    unsigned int flg_vld = 0 ;
    unsigned int high_bits = 0;
    unsigned int low_bits  = 0;
    int dc_val   = 0;
    int dc_val_i = 0;
    int dc_val_q = 0;
    int mean_i   = 0;
    int mean_q   = 0; 
	int cnt 	 = 0;
    int flg_rx_state;
	
	while(1)
	{
		flg_rx_state = hal_spi_read_reg(phy, 0xDA);
		
		 if(flg_rx_state == 3)
		 {
			_fn_rx_dc_cal_ena(phy, channel_sel,0);
			_fn_rx_dc_cal_ena(phy, channel_sel,1);
			r_addr = 0x4D;


			do
			{   r_data = hal_spi_read_reg(phy, r_addr);
				flg_vld = (channel_sel == 0) ? (r_data & 0x1 ): ((r_data>>1)&0x1);
			}while(flg_vld == 0);	
					
				flg_rx_state = hal_spi_read_reg(phy, 0xDA);
				if(flg_rx_state == 3)
				{			
					r_addr = (channel_sel == 0) ? 0x4E: 0x52;
					r_data = hal_spi_read_reg(phy, r_addr);
					high_bits = r_data&0x3;

					r_addr = (channel_sel == 0) ? 0x4F: 0x53;
					r_data = hal_spi_read_reg(phy, r_addr);
					low_bits = r_data;

					dc_val = (high_bits<<8) + low_bits;
					dc_val_i = (dc_val >= 512 ) ? dc_val - 1024: dc_val;
					

					r_addr = (channel_sel == 0) ? 0x50: 0x54;
					r_data = hal_spi_read_reg(phy, r_addr);
					high_bits = r_data&0x3;

					r_addr = (channel_sel == 0) ? 0x51: 0x55;
					r_data = hal_spi_read_reg(phy, r_addr);
					low_bits = r_data;

					dc_val = (high_bits<<8) + low_bits;
					dc_val_q = (dc_val >= 512 ) ? dc_val - 1024: dc_val;
					
					mean_i = mean_i + dc_val_i;
					mean_q = mean_q + dc_val_q; 
					
					cnt ++;
					if (cnt == try_num)
					{
						break;
					}
				}
				else
				{
					continue;
				}	
		
		}
		else
		{
				continue;
		}
	}
	
    _fn_rx_dc_cal_ena(phy, channel_sel,0);
    *dc_offset_i = mean_i;
    *dc_offset_q = mean_q;   
}

static const int  log2_bbf [13] = { 1000,  1000,  960,  920,  880 , 850 , 800 , 600, 600,  600,  600,  600 ,600};
static int rx_dc_tracking(rf_chip_phy_t *phy,int chn , RX_DC_TRACK_CFG * cfg)
{
    int dc_offset_i     ;
    int dc_offset_q     ;
    int bq_offset_i_old ;
    int bq_offset_q_old ;
    int bq_offset_i_new ;
    int bq_offset_q_new ;
    int tia_offset_i_old;
    int tia_offset_q_old;
    int tia_offset_i_new;
    int tia_offset_q_new;
    int max_abs_value   ; 
    GCTRL_GET_RPT_T rpt_old;
    GCTRL_GET_RPT_T rpt_new ;
    
    GCTRL_GET_RPT(phy, chn,&rpt_old);   
    if (cfg->cfg_tdd_mode == 1)
	{
		fn_tdd_rx_get_adc_offset(phy, chn , cfg->cfg_raw_sample_num , &dc_offset_i, &dc_offset_q);
	}
	else
	{	
        _fn_dc_tracking_dc_offset_get(phy, chn , cfg->cfg_raw_sample_num , &dc_offset_i, &dc_offset_q);    
    }
	fn_geo_rx_read_lut_bq_offset(phy , chn, rpt_old.rpt_lmt_index, rpt_old.rpt_lpf_index,&bq_offset_i_old,&bq_offset_q_old);
    
    bq_offset_i_new = bq_offset_i_old;
    bq_offset_q_new = bq_offset_q_old;
    
    max_abs_value = (abs(dc_offset_i) > abs(dc_offset_q)) ?  abs(dc_offset_i):abs(dc_offset_q);
    //max_abs_value = 0;
    if(max_abs_value > cfg->cfg_dc_thrd_raw)
    {
        if(abs(dc_offset_i) > abs(dc_offset_q) )
        {
            if(dc_offset_i>0)
            {
                bq_offset_i_new = bq_offset_i_old - 1;
            }
            else 
            {
                bq_offset_i_new = bq_offset_i_old + 1; 
            }
        }
        else 
        {
            if(dc_offset_q>0)
            {
                bq_offset_q_new = bq_offset_q_old - 1;
            }
            else 
            {
                bq_offset_q_new = bq_offset_q_old + 1; 
            }        
        }

        fn_geo_rx_write_lut_bq_offset(
            phy,
            chn,
            rpt_old.rpt_lmt_index,
            rpt_old.rpt_lpf_index,
            bq_offset_i_new,
            bq_offset_q_new);
        
        LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track update | BBF %d DCI %-.4f DCQ %-.4f | %-4d %-4d %-4d %-4d\n",
            chn,
            ((float)dc_offset_i)/ ((float)cfg->cfg_raw_sample_num),((float)dc_offset_q)/((float)cfg->cfg_raw_sample_num),
            bq_offset_i_old,bq_offset_q_old,
            bq_offset_i_new,bq_offset_q_new);
    }
    else if ( cfg->cfg_track_tia_offset == 1)
    {	
		if (cfg->cfg_tdd_mode == 1)
		{
			fn_tdd_rx_get_adc_offset(phy, chn , cfg->cfg_fine_sample_num , &dc_offset_i, &dc_offset_q);
		}
		else
		{	
			_fn_dc_tracking_dc_offset_get(phy, chn , cfg->cfg_fine_sample_num , &dc_offset_i, &dc_offset_q);    
		}	    
        fn_geo_rx_read_lut_tia_offset(phy , chn, rpt_old.rpt_lmt_index, &tia_offset_i_old,&tia_offset_q_old);
    
        tia_offset_i_new = tia_offset_i_old;
        tia_offset_q_new = tia_offset_q_old;
    
        max_abs_value = (abs(dc_offset_i) > abs(dc_offset_q)) ?  abs(dc_offset_i):abs(dc_offset_q);
        if(max_abs_value > cfg->cfg_dc_thrd_fine[rpt_old.rpt_lmt_index])
        {
            if(abs(dc_offset_i) > abs(dc_offset_q) )
            {
                if(dc_offset_i>0)
                {
                    tia_offset_i_new = tia_offset_i_old + 1;
                }
                else
                {
                    tia_offset_i_new = tia_offset_i_old - 1; 
                }
            }
            else 
            {
                if(dc_offset_q>0)
                {
                    tia_offset_q_new = tia_offset_q_old + 1;
                }
                else 
                {
                    tia_offset_q_new = tia_offset_q_old - 1; 
                }    
            }

            fn_geo_rx_write_lut_tia_offset(
                phy,
                chn,
                rpt_old.rpt_lmt_index,
                tia_offset_i_new,
                tia_offset_q_new);
            
            LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track update | TIA %d DCI %-.4f DCQ %-.4f | %-4d %-4d %-4d %-4d\n",
                chn,
                ((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num),((float)dc_offset_q)/((float)cfg->cfg_fine_sample_num),
                tia_offset_i_old,tia_offset_q_old,
                tia_offset_i_new,tia_offset_q_new
            );
            phy->rxdc_track_thread[chn].hold_cnt=0;
        }
        else
        {
            LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track Hold | chan %d DCI %-.4f DCQ %-.4f | %-4d %-4d\n",
                chn,
                ((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num),((float)dc_offset_q)/((float)cfg->cfg_fine_sample_num),
                bq_offset_i_old,bq_offset_q_old
            );            
            phy->rxdc_track_thread[chn].hold_cnt++;
						
            if(phy->rxdc_track_thread[chn].hold_cnt >=10)  
            {
#if LINUX_OS
                rx_dc_tracking_action_stop(phy,chn);
#endif
                phy->rxdc_track_thread[chn].thread.need_exit=1;
                phy->rxdc_track_thread[chn].hold_cnt=0;
                phy->rxdc_track_thread[chn].track_cnt=0; 
            }
        }
    }
    else
    {
        LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track Hold | chan %d DCI %-.4f DCQ %-.4f | %-4d %-4d\n",
            chn,
            ((float)dc_offset_i)/ ((float)cfg->cfg_raw_sample_num),
            ((float)dc_offset_q)/ ((float)cfg->cfg_raw_sample_num),
            bq_offset_i_old, bq_offset_q_old
        );
    }
    phy->rxdc_track_thread[chn].track_cnt++;
	if(phy->rxdc_track_thread[chn].track_cnt >= RX_DC_TRACK_MAX_CNT)
	{
#if LINUX_OS
                rx_dc_tracking_action_stop(phy,chn);
#endif		
        phy->rxdc_track_thread[chn].thread.need_exit=1;	
		phy->rxdc_track_thread[chn].hold_cnt=0;
		phy->rxdc_track_thread[chn].track_cnt=0;
	}
}

static int rx_dc_tracking_ena_digital_offset(rf_chip_phy_t *phy,int chn , RX_DC_TRACK_CFG * cfg)
{
    int dc_offset_i     ;
    int dc_offset_q     ;
    int bq_offset_i_old ;
    int bq_offset_q_old ;
    int bq_offset_i_new ;
    int bq_offset_q_new ;
    int tia_offset_i_old;
    int tia_offset_q_old;
    int tia_offset_i_new;
    int tia_offset_q_new;
	int dig_dc_i	;
	int dig_dc_q	;
    int dig_manual_enable ;
    int max_abs_value   ; 
    int flg             ;
    GCTRL_GET_RPT_T rpt_old;
    GCTRL_GET_RPT_T rpt_new ;
    
    GCTRL_GET_RPT(phy, chn,&rpt_old);   
   // fn_rx_manual_enable_dig_dc_offset(phy,chn,0); 
    dig_manual_enable = cfg->cfg_track_dig_offset;
	if (cfg->cfg_tdd_mode == 1)
	{
		fn_tdd_rx_get_adc_offset(phy, chn , cfg->cfg_raw_sample_num , &dc_offset_i, &dc_offset_q);
	}
	else
	{	
		_fn_dc_tracking_dc_offset_get(phy, chn , cfg->cfg_raw_sample_num , &dc_offset_i, &dc_offset_q);    
    }
	fn_geo_rx_read_lut_bq_offset(phy , chn, rpt_old.rpt_lmt_index, rpt_old.rpt_lpf_index,&bq_offset_i_old,&
    bq_offset_q_old);       
   
    bq_offset_i_new = bq_offset_i_old;
    bq_offset_q_new = bq_offset_q_old;  
    
    max_abs_value = (abs(dc_offset_i) > abs(dc_offset_q)) ?  abs(dc_offset_i):abs(dc_offset_q);
    //max_abs_value = 0;
    int raw_real_th = cfg->cfg_dc_thrd_raw*log2_bbf[12-rpt_old.rpt_lpf_index] /1000   ;

    if(max_abs_value > raw_real_th  )  
     {                      
        if(abs(dc_offset_i) > abs(dc_offset_q) )
        {
            if(dc_offset_i>0)
            {
                bq_offset_i_new = bq_offset_i_old - 1;
            }
            else 
            {
                bq_offset_i_new = bq_offset_i_old + 1; 
            }
            flg = 0;
        }
        else 
        {
            if(dc_offset_q>0)
            {
                bq_offset_q_new = bq_offset_q_old - 1;
            }
            else 
            {
                bq_offset_q_new = bq_offset_q_old + 1; 
            }  
            flg = 1;      
        }
        
        fn_geo_rx_write_lut_bq_offset(
            phy,
            chn,
            rpt_old.rpt_lmt_index,
            rpt_old.rpt_lpf_index,
            bq_offset_i_new,
            bq_offset_q_new);
        
        LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track update | BBF %d DCI %-.4f DCQ %-.4f | %-4d %-4d  %d \n",
            chn,
            ((float)dc_offset_i)/ ((float)cfg->cfg_raw_sample_num),((float)dc_offset_q)/((float)cfg->cfg_raw_sample_num),            
            bq_offset_i_new,bq_offset_q_new,flg);  

    }
    else 
        if ( cfg->cfg_track_tia_offset == 1)
        {
			if (cfg->cfg_tdd_mode == 1 )
			{
				fn_tdd_rx_get_adc_offset(phy, chn , cfg->cfg_fine_sample_num , &dc_offset_i, &dc_offset_q);
			}
			else
			{	
				_fn_dc_tracking_dc_offset_get(phy, chn , cfg->cfg_fine_sample_num , &dc_offset_i, &dc_offset_q);    
			} 

        fn_geo_rx_read_lut_tia_offset(phy , chn, rpt_old.rpt_lmt_index, &tia_offset_i_old,&tia_offset_q_old);   

        tia_offset_i_new = tia_offset_i_old;
        tia_offset_q_new = tia_offset_q_old;
    
        max_abs_value = (abs(dc_offset_i) > abs(dc_offset_q)) ?  abs(dc_offset_i):abs(dc_offset_q);

        int fine_real_value = (cfg->cfg_dc_thrd_fine[rpt_old.rpt_lmt_index]*log2_bbf[12-rpt_old.rpt_lpf_index] /1000) ;
            if(max_abs_value > fine_real_value)
            {             
                                                
                if(abs(dc_offset_i) > abs(dc_offset_q) )
                {
                    if(dc_offset_i>0)
                    {
                        tia_offset_i_new = tia_offset_i_old + 1;
                    }
                    else
                    {
                        tia_offset_i_new = tia_offset_i_old - 1; 
                    }
                    flg = 2;
                }
                else 
                {
                    if(dc_offset_q>0)
                    {
                        tia_offset_q_new = tia_offset_q_old + 1;
                    }
                    else 
                    {
                        tia_offset_q_new = tia_offset_q_old - 1; 
                    }    
                    flg = 3;
                }
                    fn_geo_rx_write_lut_tia_offset(
                            phy,
                            chn,
                            rpt_old.rpt_lmt_index,
                            tia_offset_i_new,
                            tia_offset_q_new);
                        
                LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track update | TIA %d DCI %-.4f DCQ %-.4f |  %-4d %-4d %d\n",
                    chn,
                    ((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num),((float)dc_offset_q)/((float)cfg->cfg_fine_sample_num),              
                    tia_offset_i_new,tia_offset_q_new, flg); 
                        
                                            
                    phy->rxdc_track_thread[chn].hold_cnt=0;
            }
            else 
                if (dig_manual_enable == 1)
                    {   
                        fn_geo_rx_read_dig_dc_offset(phy, chn,	&dig_dc_i, &dig_dc_q);
                    if ((abs((float)dc_offset_i/ (float)cfg->cfg_fine_sample_num- dig_dc_i )< 0.7)&& 
                        (abs((float)dc_offset_q/ (float)cfg->cfg_fine_sample_num- dig_dc_q )< 0.7))
                    {   
                        //fn_rx_manual_enable_dig_dc_offset(phy, chn,dig_manual_enable);
                        phy->rxdc_track_thread[chn].hold_cnt++; 
                        
                        if(phy->rxdc_track_thread[chn].hold_cnt >= cfg->cfg_hold_exit_counter )                      
                    {                                    
#if LINUX_OS
                        rx_dc_tracking_action_stop(phy,chn);
#endif
                            phy->rxdc_track_thread[chn].thread.need_exit=1;
                            phy->rxdc_track_thread[chn].hold_cnt=0;
                            phy->rxdc_track_thread[chn].track_cnt=0;                            
                        }	
                        else
                        {
                                LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track DIG Hold | chan %d DCI %-.4f DCQ %-.4f DIG DCI%-4d DIG DCQ%-4d \n",
                                chn, ((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num),
                                 ((float)dc_offset_q)/((float)cfg->cfg_fine_sample_num), dig_dc_i, dig_dc_q);
                        }		

                    }                   
                
                    else					
                    {   
                    phy->rxdc_track_thread[chn].hold_cnt = 0;
                    fn_rx_manual_set_dig_dc_offset(phy,chn,(int)round(((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num)),
                        (int)round((float)dc_offset_q/ (float)cfg->cfg_fine_sample_num));
                    //fn_rx_manual_enable_dig_dc_offset(phy, chn,dig_manual_enable);
                    //fn_rx_set_dc_remove_ena(phy, chn,1);
                    LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track DIG DC offset update | chan %d DCI %-.4f DCQ %-.4f DIG DCI %-4d DIG DCQ %-4d  \n",
                    chn,((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num),
                        ((float)dc_offset_q)/((float)cfg->cfg_fine_sample_num),
                        (int)round(((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num)),
                        (int)round(((float)dc_offset_q)/ ((float)cfg->cfg_fine_sample_num)));
                    }
                }        
                else
                {                         
                    phy->rxdc_track_thread[chn].hold_cnt++;                     
                    if(phy->rxdc_track_thread[chn].hold_cnt >= cfg->cfg_hold_exit_counter)
                    {         
                            
#if LINUX_OS
                rx_dc_tracking_action_stop(phy,chn);
#endif
                    phy->rxdc_track_thread[chn].thread.need_exit=1;
                    phy->rxdc_track_thread[chn].hold_cnt=0;
                    phy->rxdc_track_thread[chn].track_cnt=0;                    
                    }	
                    else
                    {                                                    
						LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track Hold | chan %d DCI %-.4f DCQ %-.4f | %-4d %-4d %-4d %-4d\n",
						chn,
						((float)dc_offset_i)/ ((float)cfg->cfg_fine_sample_num),((float)dc_offset_q)/((float)cfg->cfg_fine_sample_num),
						bq_offset_i_new,bq_offset_q_new,tia_offset_i_new,tia_offset_q_new);
                    }	
                }           
    }
    else
    {
        LOG_MDEBUG(phy,TRX_QEC_CAL,"DC Track Hold | chan %d DCI %-.4f DCQ %-.4f | %-4d %-4d %-4d %-4d\n",
        chn,
        ((float)dc_offset_i)/ ((float)cfg->cfg_raw_sample_num),
        ((float)dc_offset_q)/ ((float)cfg->cfg_raw_sample_num),
        bq_offset_i_new,bq_offset_q_new,tia_offset_i_new,tia_offset_q_new  );
        
    }
        phy->rxdc_track_thread[chn].track_cnt++;
        if(phy->rxdc_track_thread[chn].track_cnt >= cfg->cfg_update_exit_counter)
	{
#if LINUX_OS
                rx_dc_tracking_action_stop(phy,chn);
#endif		
        phy->rxdc_track_thread[chn].thread.need_exit=1;	
		phy->rxdc_track_thread[chn].hold_cnt=0;
		phy->rxdc_track_thread[chn].track_cnt=0;
	}
    
}

void *rx1_dc_tracking_task(void *arg)  //fix
{
    rf_chip_phy_t *phy = (rf_chip_phy_t *)arg;       
    rx_ana_tracking_thread_var *ptrack_thread = (rx_ana_tracking_thread_var *) (&phy->rxdc_track_thread[TRX_CHN1]);  
    RX_DC_TRACK_CFG dc_track_cfg;

    memcpy(&dc_track_cfg, &(ptrack_thread->track_cfg), sizeof(RX_DC_TRACK_CFG));
    dc_track_cfg.cfg_track_tia_offset = ptrack_thread->tia;     /* can be update by iio_demo */
	
	if ((phy->config->mode >= CH1_FDD) && (phy->config->mode <= CH1_CH2_FDD)) {
		dc_track_cfg.cfg_tdd_mode = 0;
	}
	else {
	    dc_track_cfg.cfg_tdd_mode = 1;

	}
    LOG_MAIN("dc_track_cfg.cfg_raw_sample_num=%d\n", dc_track_cfg.cfg_raw_sample_num);
    LOG_MAIN("dc_track_cfg.cfg_fine_sample_num=%d\n", dc_track_cfg.cfg_fine_sample_num);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_raw=%d\n", dc_track_cfg.cfg_dc_thrd_raw);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[0]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[0]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[1]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[1]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[2]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[2]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[3]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[3]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[4]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[4]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[5]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[5]);
    LOG_MAIN("dc_track_cfg.cfg_update_exit_counter=%d\n", dc_track_cfg.cfg_update_exit_counter);
    LOG_MAIN("dc_track_cfg.cfg_hold_exit_counter=%d\n", dc_track_cfg.cfg_hold_exit_counter);
    LOG_MAIN("dc_track_cfg.cfg_interval_detect=%d\n", dc_track_cfg.cfg_interval_detect);
    LOG_MAIN("dc_track_cfg.cfg_interval_update=%d\n", dc_track_cfg.cfg_interval_update);
    LOG_MAIN("dc_track_cfg.cfg_track_dig_offset=%d\n", dc_track_cfg.cfg_track_dig_offset);
    LOG_MAIN("dc_track_cfg.cfg_track_tia_offset=%d\n", dc_track_cfg.cfg_track_tia_offset);
	LOG_MAIN("dc_track_cfg.cfg_dc_tracking_mode=%d\n", dc_track_cfg.cfg_dc_tracking_mode);

#if LINUX_OS
    while (!ptrack_thread->thread.need_exit)/*  */
    {
        pthread_mutex_lock(&rx_dc_track_Lock);    
        if (dc_track_cfg.cfg_dc_tracking_mode == 0 ) 
        {
            rx_dc_tracking(phy, TRX_CHN1, &dc_track_cfg);
        }
        else
        {
            rx_dc_tracking_ena_digital_offset(phy, TRX_CHN1, &dc_track_cfg);
        }
        
#if defined(RX_DC_TRACKING_DEBUG) && (RX_DC_TRACKING_DEBUG)
        if (ptrack_thread->debug)
            rx_dc_tracking_dumpfile(phy, TRX_CHN1, "test/rx1trackinglog.txt");
#endif 
        pthread_mutex_unlock(&rx_dc_track_Lock);
        /*Delay time */
        CHIP_DELAY(dc_track_cfg.cfg_interval_detect);
    }
#else 
    if(ptrack_thread->thread.need_exit==0)
    {
        dc_track_cfg.cfg_track_tia_offset=1;
        if (dc_track_cfg.cfg_dc_tracking_mode == 0 ) 
        {
            rx_dc_tracking(phy, TRX_CHN1, &dc_track_cfg);
        }
        else
        {
            rx_dc_tracking_ena_digital_offset(phy, TRX_CHN1, &dc_track_cfg);
        }
    }
#endif
}

void *rx2_dc_tracking_task(void *arg)
{
    rf_chip_phy_t *phy = (rf_chip_phy_t *)arg;
    rx_ana_tracking_thread_var *ptrack_thread = (rx_ana_tracking_thread_var *) (&phy->rxdc_track_thread[TRX_CHN2]);
    RX_DC_TRACK_CFG dc_track_cfg;

    memcpy(&dc_track_cfg, &(ptrack_thread->track_cfg), sizeof(RX_DC_TRACK_CFG));
    dc_track_cfg.cfg_track_tia_offset = ptrack_thread->tia;     /* can be update by iio_demo */
	
	if ((phy->config->mode >= CH1_FDD) && (phy->config->mode <= CH1_CH2_FDD)) {
		dc_track_cfg.cfg_tdd_mode = 0;
	}	
	else {
	    dc_track_cfg.cfg_tdd_mode = 1;

	}
    LOG_MAIN("dc_track_cfg.cfg_raw_sample_num=%d\n", dc_track_cfg.cfg_raw_sample_num);
    LOG_MAIN("dc_track_cfg.cfg_fine_sample_num=%d\n", dc_track_cfg.cfg_fine_sample_num);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_raw=%d\n", dc_track_cfg.cfg_dc_thrd_raw);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[0]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[0]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[1]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[1]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[2]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[2]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[3]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[3]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[4]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[4]);
    LOG_MAIN("dc_track_cfg.cfg_dc_thrd_fine[5]=%d\n", dc_track_cfg.cfg_dc_thrd_fine[5]);
    LOG_MAIN("dc_track_cfg.cfg_update_exit_counter=%d\n", dc_track_cfg.cfg_update_exit_counter);
    LOG_MAIN("dc_track_cfg.cfg_hold_exit_counter=%d\n", dc_track_cfg.cfg_hold_exit_counter);
    LOG_MAIN("dc_track_cfg.cfg_interval_detect=%d\n", dc_track_cfg.cfg_interval_detect);
    LOG_MAIN("dc_track_cfg.cfg_interval_update=%d\n", dc_track_cfg.cfg_interval_update);
    LOG_MAIN("dc_track_cfg.cfg_track_dig_offset=%d\n", dc_track_cfg.cfg_track_dig_offset);
    LOG_MAIN("dc_track_cfg.cfg_track_tia_offset=%d\n", dc_track_cfg.cfg_track_tia_offset);

#if LINUX_OS
    while (!ptrack_thread->thread.need_exit)
    {
        pthread_mutex_lock(&rx_dc_track_Lock);
        if (dc_track_cfg.cfg_dc_tracking_mode == 0 ) 
        {
            rx_dc_tracking(phy, TRX_CHN2, &dc_track_cfg);
        }
        else
        {
            rx_dc_tracking_ena_digital_offset(phy, TRX_CHN2, &dc_track_cfg);
        }
#if defined(RX_DC_TRACKING_DEBUG) && (RX_DC_TRACKING_DEBUG)
        if (ptrack_thread->debug)
            rx_dc_tracking_dumpfile(phy, TRX_CHN2, "test/rx2trackinglog.txt");
#endif
        pthread_mutex_unlock(&rx_dc_track_Lock);
        /*Delay time */
        CHIP_DELAY(dc_track_cfg.cfg_interval_detect);
    } 
#else 
    if(ptrack_thread->thread.need_exit==0)
    {
        dc_track_cfg.cfg_track_tia_offset=1;
        if (dc_track_cfg.cfg_dc_tracking_mode == 0 ) 
        {
            rx_dc_tracking(phy, TRX_CHN2, &dc_track_cfg);
        }
        else
        {
            rx_dc_tracking_ena_digital_offset(phy, TRX_CHN2, &dc_track_cfg);
        }
    }
#endif

}

int rx_dc_tracking_action_start(rf_chip_phy_t *phy, int chn, int tia, int debug)
{
    int ret = 0;
    rx_ana_tracking_thread_var *ptrack_thread = NULL;

    ret = valid_channel(chn, phy->config->mode);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for invalid TRX_CHN%d.\n", __FUNCTION__, __LINE__, chn + 1);
        return -1;
    }

    ptrack_thread = (rx_ana_tracking_thread_var *) (&phy->rxdc_track_thread[chn]);
    if (TASK_HANDLE_VALID(ptrack_thread->thread.tid))
    {
        LOG_MAIN("%s in line %d TRX_CHN%d task has been started.\n", __FUNCTION__, __LINE__, chn + 1);
        return 0;
    }
    
    ptrack_thread->debug = debug;
    ptrack_thread->tia = tia;
    ptrack_thread->thread.need_exit = 0;
    ret =  (chn == TRX_CHN1) ? create_task(&ptrack_thread->thread.tid, rx1_dc_tracking_task, phy) :
        create_task(&ptrack_thread->thread.tid, rx2_dc_tracking_task, phy) ;
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR careate rx dc tracking task for TRX_CHN%d fail\n", 
            __FUNCTION__, __LINE__, chn + 1);
    }        

    return ret;
}

int rx_dc_tracking_action_stop(rf_chip_phy_t *phy, int chn)
{
    int ret = 0;
    rx_ana_tracking_thread_var *ptrack_thread = NULL;    

    ret = valid_channel(chn, phy->config->mode);    
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for invalid TRX_CHN%d.\n", __FUNCTION__, __LINE__, chn + 1);
        return -1;
    }

    ptrack_thread = (rx_ana_tracking_thread_var *) (&phy->rxdc_track_thread[chn]);

    if (TASK_HANDLE_VALID(ptrack_thread->thread.tid)) {
        ptrack_thread->thread.need_exit = 1;
        stop_task(&ptrack_thread->thread.tid);
        TASK_HANDLE_INVALID(ptrack_thread->thread.tid);
    }
    return 0;
}

int rx_dc_tracking_action_restart(rf_chip_phy_t *phy, int chn, int tia, int debug)
{
    int ret;

    ret = rx_dc_tracking_action_stop(phy, chn);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for stop rx dc tracking fail.\n", __FUNCTION__, __LINE__);
    }
    ret != rx_dc_tracking_action_start(phy, chn, tia, debug);
    if (ret != 0)
    {
        LOG_ERROR("%s in line %d REPORTED ERR for start rx dc tracking fail.\n", __FUNCTION__, __LINE__);
    }

    return ret;
}
