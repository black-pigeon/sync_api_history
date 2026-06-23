// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : fmql_gc080x
// Create 	 : 2026-06-18
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps

module e200_iqtaxi(
    inout wire [14:0]       DDR_addr,
    inout wire [2:0]        DDR_ba,
    inout wire              DDR_cas_n,
    inout wire              DDR_ck_n,
    inout wire              DDR_ck_p,
    inout wire              DDR_cke,
    inout wire              DDR_cs_n,
    inout wire [3:0]        DDR_dm,
    inout wire [31:0]       DDR_dq,
    inout wire [3:0]        DDR_dqs_n,
    inout wire [3:0]        DDR_dqs_p,
    inout wire              DDR_odt,
    inout wire              DDR_ras_n,
    inout wire              DDR_reset_n,
    inout wire              DDR_we_n,
    inout wire              FIXED_IO_ddr_vrn,
    inout wire              FIXED_IO_ddr_vrp,
    inout wire [53:0]       FIXED_IO_mio,
    inout wire              FIXED_IO_ps_clk,
    inout wire              FIXED_IO_ps_porb,
    inout wire              FIXED_IO_ps_srstb,

    // AD936x - SPI Interface:
    input wire              rx_clk_in_p,
    input wire              rx_clk_in_n,
    input wire              rx_frame_in_p,
    input wire              rx_frame_in_n,
    input wire   [ 5:0]     rx_data_in_p,
    input wire   [ 5:0]     rx_data_in_n,
    output wire             tx_clk_out_p,
    output wire             tx_clk_out_n,
    output wire             tx_frame_out_p,
    output wire             tx_frame_out_n,
    output wire  [ 5:0]     tx_data_out_p,
    output wire  [ 5:0]     tx_data_out_n,

    output wire             enable,
    output wire             txnrx,

    inout wire              gpio_resetb,
    inout wire              gpio_sync,
    inout wire              gpio_en_agc,
    inout wire   [ 3:0]     gpio_ctl,
    inout wire   [ 7:0]     gpio_status,

    output wire             spi_csn,
    output wire             spi_clk,
    output wire             spi_mosi,
    input wire              spi_miso,

    // AD936x - Always on 40MHz clock:
    input  wire	 			CLK_40MHz_FPGA  ,

    // PPS or 10 MHz 
    input  wire             PPS_IN_EXT      ,
    input  wire             CLKIN_10MHz     ,
    input  wire             CLKIN_10MHz_REQ ,

    // Clock disciplining / AD5662 controls
    output wire             CLK_40M_DAC_nSYNC,
    output wire             CLK_40M_DAC_SCLK ,
    output wire             CLK_40M_DAC_DIN ,

    // RF Hardware Control
    output wire             tx_amp_en1      ,

    // rgmii interface
    output  wire          	mdc 			,
    inout   wire          	mdio 			,
    input	wire			rgmii_rxc		,
    input	wire			rgmii_rx_ctl	,
    input	wire	[3:0]	rgmii_rxd 		,
    output  wire	 		rgmii_txc 		,
    output  wire	 		rgmii_tx_ctl	,
    output  wire	[3:0]	rgmii_txd    	,
    output  wire          	eth_phy_rst_n  	,

    // PS Connections
    inout   wire    [14:0]  PS_DDR3_addr    ,
    inout   wire    [2:0]   PS_DDR3_ba      ,
    inout   wire            PS_DDR3_cas_n   ,
    inout   wire            PS_DDR3_ck_n    ,
    inout   wire            PS_DDR3_ck_p    ,
    inout   wire            PS_DDR3_cke     ,
    inout   wire            PS_DDR3_cs_n    ,
    inout   wire    [3:0]   PS_DDR3_dm      ,
    inout   wire    [31:0]  PS_DDR3_dq      ,
    inout   wire    [3:0]   PS_DDR3_dqs_n   ,
    inout   wire    [3:0]   PS_DDR3_dqs_p   ,
    inout   wire            PS_DDR3_odt     ,
    inout   wire            PS_DDR3_ras_n   ,
    inout   wire            PS_DDR3_reset_n ,
    inout   wire            PS_DDR3_we_n    ,
    inout   wire            PS_MIO_ddr_vrn  ,
    inout   wire            PS_MIO_ddr_vrp  ,
    inout   wire    [53:0]  PS_MIO_mio      ,
    inout   wire            PS_MIO_ps_clk   ,
    inout   wire            PS_MIO_ps_porb  ,
    inout   wire            PS_MIO_ps_srstb

);

    wire            clk200;
    wire            clk200_bufg;

    //====================================================
    // UOE  related port
    //====================================================
    wire            eth_clk;
    wire            eth_rx_rst_n;
    // ethernet to xport
    wire [31:0]     e2x_tdata;
    wire [3:0]      e2x_tkeep;
    wire            e2x_tlast;
    wire            e2x_tready;
    wire            e2x_tvalid;

    wire [31:0]     rxc_e2x_tdata;
    wire [3:0]      rxc_e2x_tkeep;
    wire            rxc_e2x_tlast;
    wire            rxc_e2x_tready;
    wire            rxc_e2x_tvalid;

    // xport to ethernet
    wire [31:0]     x2e_tdata;
    wire [3:0]      x2e_tkeep;
    wire            x2e_tlast;
    wire            x2e_tready;
    wire            x2e_tvalid;

    wire [31:0]     txc_x2e_tdata;
    wire [3:0]      txc_x2e_tkeep;
    wire            txc_x2e_tlast;
    wire            txc_x2e_tready;
    wire            txc_x2e_tvalid;

    // xport to cpu
    wire [31:0]     x2c_tdata;
    wire [3:0]      x2c_tkeep;
    wire            x2c_tlast;
    wire            x2c_tready;
    wire            x2c_tvalid;

    wire [31:0]     rxc_x2c_tdata;
    wire [3:0]      rxc_x2c_tkeep;
    wire            rxc_x2c_tlast;
    wire            rxc_x2c_tready;
    wire            rxc_x2c_tvalid;

    // cpu to ethernet
    wire [31:0]     c2x_tdata;
    wire [3:0]      c2x_tkeep;
    wire            c2x_tlast;
    wire            c2x_tready;
    wire            c2x_tvalid;

    wire [31:0]     txc_c2x_tdata;
    wire [3:0]      txc_c2x_tkeep;
    wire            txc_c2x_tlast;
    wire            txc_c2x_tready;
    wire            txc_c2x_tvalid;
    

    // xport to chdr vita
    wire [63:0]     x2v_tdata;
    wire            x2v_tlast;
    wire [15:0]     x2v_tuser;
    wire            x2v_tready;
    wire            x2v_tvalid;
    // chdr vita to xport
    wire [63:0]     v2x_tdata;
    wire            v2x_tlast;
    wire [15:0]     v2x_tuser;
    wire            v2x_tready;
    wire            v2x_tvalid;

    // xport to chdr vita
    wire [63:0]     x2v_tdata_x;
    wire            x2v_tlast_x;
    wire [15:0]     x2v_tuser_x;
    wire            x2v_tready_x;
    wire            x2v_tvalid_x;

    // chdr vita to xport
    wire [63:0]     v2x_tdata_x;
    wire            v2x_tlast_x;
    wire [15:0]     v2x_tuser_x;
    wire            v2x_tready_x;
    wire            v2x_tvalid_x;


    // axi sdr control
    wire [31:0]     axi_sdr_ctrl_araddr     ;
    wire [2:0]      axi_sdr_ctrl_arprot     ;
    wire [0:0]      axi_sdr_ctrl_arready    ;
    wire [0:0]      axi_sdr_ctrl_arvalid    ;
    wire [31:0]     axi_sdr_ctrl_awaddr     ;
    wire [2:0]      axi_sdr_ctrl_awprot     ;
    wire [0:0]      axi_sdr_ctrl_awready    ;
    wire [0:0]      axi_sdr_ctrl_awvalid    ;
    wire [0:0]      axi_sdr_ctrl_bready     ;
    wire [1:0]      axi_sdr_ctrl_bresp      ;
    wire [0:0]      axi_sdr_ctrl_bvalid     ;
    wire [31:0]     axi_sdr_ctrl_rdata      ;
    wire [0:0]      axi_sdr_ctrl_rready     ;
    wire [1:0]      axi_sdr_ctrl_rresp      ;
    wire [0:0]      axi_sdr_ctrl_rvalid     ;
    wire [31:0]     axi_sdr_ctrl_wdata      ;
    wire [0:0]      axi_sdr_ctrl_wready     ;
    wire [3:0]      axi_sdr_ctrl_wstrb      ;
    wire [0:0]      axi_sdr_ctrl_wvalid     ;

    wire [3:0]      m_axi_vfifo_us5_awid    ;
    wire [31:0]     m_axi_vfifo_us5_awaddr  ;
    wire [7:0]      m_axi_vfifo_us5_awlen   ;
    wire [2:0]      m_axi_vfifo_us5_awsize  ;
    wire [1:0]      m_axi_vfifo_us5_awburst ;
    wire [0:0]      m_axi_vfifo_us5_awlock  ;
    wire [3:0]      m_axi_vfifo_us5_awcache ;
    wire [2:0]      m_axi_vfifo_us5_awprot  ;
    wire [3:0]      m_axi_vfifo_us5_awqos   ;
    wire            m_axi_vfifo_us5_awvalid ;
    wire            m_axi_vfifo_us5_awready ;
    wire [63:0]     m_axi_vfifo_us5_wdata   ;
    wire [7:0]      m_axi_vfifo_us5_wstrb   ;
    wire            m_axi_vfifo_us5_wlast   ;
    wire            m_axi_vfifo_us5_wvalid  ;
    wire            m_axi_vfifo_us5_wready  ;
    wire [3:0]      m_axi_vfifo_us5_bid     ;
    wire [1:0]      m_axi_vfifo_us5_bresp   ;
    wire            m_axi_vfifo_us5_bvalid  ;
    wire            m_axi_vfifo_us5_bready  ;
    wire [3:0]      m_axi_vfifo_us5_arid    ;
    wire [31:0]     m_axi_vfifo_us5_araddr  ;
    wire [7:0]      m_axi_vfifo_us5_arlen   ;
    wire [2:0]      m_axi_vfifo_us5_arsize  ;
    wire [1:0]      m_axi_vfifo_us5_arburst ;
    wire [0:0]      m_axi_vfifo_us5_arlock  ;
    wire [3:0]      m_axi_vfifo_us5_arcache ;
    wire [2:0]      m_axi_vfifo_us5_arprot  ;
    wire [3:0]      m_axi_vfifo_us5_arqos   ;
    wire            m_axi_vfifo_us5_arvalid ;
    wire            m_axi_vfifo_us5_arready ;
    wire [3:0]      m_axi_vfifo_us5_rid     ;
    wire [63:0]     m_axi_vfifo_us5_rdata   ;
    wire [1:0]      m_axi_vfifo_us5_rresp   ;
    wire            m_axi_vfifo_us5_rlast   ;
    wire            m_axi_vfifo_us5_rvalid  ;
    wire            m_axi_vfifo_us5_rready  ;
    wire [31:0]     buffer_used             ;

    wire [63:0]     h2c_fifo_post_tdata     ;
    wire            h2c_fifo_post_tready    ;
    wire            h2c_fifo_post_tvalid    ;
    wire [63:0]     h2c_fifo_pre_tdata      ;
    wire            h2c_fifo_pre_tready     ;
    wire            h2c_fifo_pre_tvalid     ;

    wire [63:0]     c2h_fifo_post_tdata     ;
    wire            c2h_fifo_post_tready    ;
    wire            c2h_fifo_post_tvalid    ;
    wire [63:0]     c2h_fifo_pre_tdata      ;
    wire            c2h_fifo_pre_tready     ;
    wire            c2h_fifo_pre_tvalid     ;

    //====================================================
    //custom iq wrapper
    //====================================================
    wire               [  63: 0]        rx_tdata                    ;
    wire               [   7: 0]        rx_tkeep                    ;
    wire                                rx_tlast                    ;
    wire                                rx_tready                   ;
    wire                                rx_tvalid                   ;

    wire               [  63: 0]        rx_iq_tdata                 ;
    wire               [   7: 0]        rx_iq_tkeep                 ;
    wire                                rx_iq_tlast                 ;
    wire                                rx_iq_tready                ;
    wire                                rx_iq_tvalid                ;

    wire               [  63: 0]        fc_tdata                    ;
    wire               [   7: 0]        fc_tkeep                    ;
    wire                                fc_tlast                    ;
    wire                                fc_tready                   ;
    wire                                fc_tvalid                   ;

    wire               [  63: 0]        rx_v2x_tdata                ;
    wire               [   7: 0]        rx_v2x_tkeep                ;
    wire               [  15: 0]        rx_v2x_tuser                ;
    wire                                rx_v2x_tlast                ;
    wire                                rx_v2x_tready               ;
    wire                                rx_v2x_tvalid               ;

    wire               [  63: 0]        tx_tdata                    ;
    wire               [  15: 0]        tx_tuser                    ;
    wire               [   7: 0]        tx_tkeep                    ;
    wire                                tx_tlast                    ;
    wire                                tx_tready                   ;
    wire                                tx_tvalid                   ;


    wire               [  63: 0]        tx2vfifo_tdata              ;
    wire               [  15: 0]        tx2vfifo_tuser              ;
    wire               [   7: 0]        tx2vfifo_tkeep              ;
    wire                                tx2vfifo_tlast              ;
    wire                                tx2vfifo_tready             ;
    wire                                tx2vfifo_tvalid             ;

    wire               [  63: 0]        iq_frame_rx_tdata           ;
    wire               [   7: 0]        iq_frame_rx_tkeep           ;
    wire                                iq_frame_rx_tlast           ;
    wire                                iq_frame_rx_tready          ;
    wire                                iq_frame_rx_tvalid          ;

    wire               [  63: 0]        iq_frame_tx_tdata           ;
    wire               [   7: 0]        iq_frame_tx_tkeep           ;
    wire                                iq_frame_tx_tlast           ;
    wire                                iq_frame_tx_tready          ;
    wire                                iq_frame_tx_tvalid          ;

    wire                                get_current_vita_time       ;
    wire                                get_lastpps_vita_time       ;
    wire               [  63: 0]        vita_time                   ;
    wire               [  63: 0]        vita_time_last_pps          ;
    wire               [  63: 0]        set_vita_timestamp          ;
    wire               [   2: 0]        set_time_mode               ;
    wire                                time_mode_strobe            ;
    wire               [  63: 0]        tx_timestamp                ;
    wire               [  31: 0]        rx_sample_bytes             ;
    wire               [  31: 0]        max_sample_bytes_per_packet ;
    wire                                capture_one_block           ;
    wire               [  63: 0]        rx_sync_timestamp           ;
    wire                                rx_sync_timestamp_strobe    ;
    wire               [   1: 0]        rx_mode                     ;
    wire                                rx_mode_strobe              ;
    wire                                mode_exit                   ;
    wire                                stream_start                ;
    wire                                reset_pl_n                  ;
    wire               [   7: 0]        channel_enable              ;
    wire               [  15: 0]        dma_s2mm_pkt_per_burst      ;
    wire               [  31: 0]        tx_samples_per_packet       ;
    wire               [   2: 0]        tx_source_sel               ;
    wire                                ignore_tx_timestamps        ;
    wire               [  15: 0]        noise_idx_start             ;
    wire               [  15: 0]        noise_idx_end               ;
    wire                                noise_cfg_update            ;
    wire               [  31: 0]        tx_dds_freq_ctrl_word       ;
    wire               [  31: 0]        fc_window                   ;
    wire                                sync_in                     ;
    wire               [   1: 0]        pps_select                  ;
    wire               [   1: 0]        switch_iq                   ;
    wire               [  47: 0]        my_eth_addr                 ;
    wire               [  31: 0]        my_ipv4_addr                ;
	//====================================================
    //custom iq wrapper
    //====================================================
    wire               [   7: 0]        hb_chain_sel                ;
    wire               [   7: 0]        hb_fir_int_sel              ;
    wire               [   7: 0]        hb_fir_dec_sel              ;
    wire                                hb_enable                   ;
    wire                                post_src_ready              ;
    wire                                pre_src_valid               ;
    wire               [  15: 0]        pre_src_i                   ;
    wire               [  15: 0]        pre_src_q                   ;
    wire               [  15: 0]        pre_dec_i                   ;
    wire               [  15: 0]        pre_dec_q                   ;
    wire                                pre_dec_valid               ;
    wire                                post_src_valid              ;
    wire               [  15: 0]        post_src_i                  ;
    wire               [  15: 0]        post_src_q                  ;
    wire               [  15: 0]        post_int_i                  ;
    wire               [  15: 0]        post_int_q                  ;
    wire                                post_int_valid              ;
    //====================================================
    //rf front control
    //====================================================
    wire                                clk_200M                    ;
    wire               [   1: 0]        rx_band_sel                 ;
    wire                                rx_lna_en                   ;
    wire               [   6: 0]        rx_dsa_att                  ;
    wire                                tx_band_sel                 ;
    wire                                tx_pa_en                    ;
    wire                                lmx2594_dynamic_en          ;
    wire               [  31: 0]        lmx2594_dynamic_num         ;
    wire               [  31: 0]        lmx2594_dynamic_n           ;
    wire                                lmx2594_port_a_en           ;
    wire                                lmx2594_port_b_en           ;
    wire                                lmx2594_vco_ena             ;
    wire                                lmx2594_vco_enb             ;
    wire               [   0: 0]        vcxo_dac_mode               ;
    wire               [  15: 0]        vcxo_dac_user_set_value     ;
    wire               [   1: 0]        vcxo_dac_ref_sel            ;

    //====================================================
    //dma iq
    //====================================================
    wire                                mm2s_rstn                   ;/*synthesis keep*/
    wire                                s2mm_rstn                   ;/*synthesis keep*/
    wire                                s2mm_rstn_rs;
    wire                                mm2s_rstn_rs;
    wire                                AXIS_S2MM_IQ_tready         ;/*synthesis keep*/
    wire               [   4: 0]        AXIS_S2MM_IQ_tid            ;
    wire               [   4: 0]        AXIS_S2MM_IQ_tdest          ;
    wire               [  63: 0]        AXIS_S2MM_IQ_tdata          ;/*synthesis keep*/
    wire               [   7: 0]        AXIS_S2MM_IQ_tkeep          ;
    wire                                AXIS_S2MM_IQ_tlast          ;/*synthesis keep*/
    wire               [   3: 0]        AXIS_S2MM_IQ_tuser          ;
    wire                                AXIS_S2MM_IQ_tvalid         ;/*synthesis keep*/
    wire               [   4: 0]        AXIS_MM2S_IQ_tid            ;
    wire               [   4: 0]        AXIS_MM2S_IQ_tdest          ;
    wire               [  63: 0]        AXIS_MM2S_IQ_tdata          ;/*synthesis keep*/
    wire               [   7: 0]        AXIS_MM2S_IQ_tkeep          ;/*synthesis keep*/
    wire                                AXIS_MM2S_IQ_tlast          ;/*synthesis keep*/
    wire               [   3: 0]        AXIS_MM2S_IQ_tuser          ;
    wire                                AXIS_MM2S_IQ_tvalid         ;/*synthesis keep*/
    wire                                AXIS_MM2S_IQ_tready         ;/*synthesis keep*/
    wire                                AXIS_S2MM_IQ_transfer       ;/*synthesis keep*/
    wire               [  31: 0]        AXIS_S2MM_IQ_len            ;/*synthesis keep*/

    wire               [  31: 0]        capture_len                 ;/*synthesis keep*/
    wire               [  31: 0]        dma_block_size              ;/*synthesis keep*/
    wire                                capture_start               ;/*synthesis keep*/
    wire                                dma_is_ready                ;/*synthesis keep*/
    wire               [  31: 0]        transfered_len_samp         ;/*synthesis keep*/
    wire               [  31: 0]        replay_len                  ;/*synthesis keep*/
    wire                                replay_start                ;/*synthesis keep*/
    wire                                replay_stop                 ;/*synthesis keep*/
    wire               [  31: 0]        transfered_len_rply         ;/*synthesis keep*/
    wire               [  15: 0]        replay_i                    ;
    wire               [  15: 0]        replay_q                    ;
    wire                                replay_valid                ;
    wire               [  15: 0]        sample_i                    ;
    wire               [  15: 0]        sample_q                    ;
    wire                                sample_valid                ;
    wire               [  63: 0]        dna                         ;
    wire               [  31: 0]        iic_ctrl_reg_in             ;
    wire               [  31: 0]        iic_ctrl_reg_out            ;
    wire               [  15: 0]        iic_addr                    ;
    wire                                CLKIN_10MHz_EN              ;

    wire                                bus_rst_n                   ;
    wire                                radio_clk                   ;
    wire                                radio_rst                   ;
    wire                                gc080x_init_done            ;
    wire               [  15: 0]        sample_ext_i                ;
    wire               [  15: 0]        sample_ext_q                ;
    wire                                sample_ext_valid            ;
    wire               [  15: 0]        sample_ext_i1               ;
    wire               [  15: 0]        sample_ext_q1               ;
    wire               [  15: 0]        ch0_dac_i                  ;
    wire               [  15: 0]        ch0_dac_q                  ;
    wire                                ch0_dac_valid              ;
    wire                                ch0_dac_ready              ;
    wire                                ch0_dac_data_valid         ;
    wire               [  15: 0]        ch1_dac_i                  ;
    wire               [  15: 0]        ch1_dac_q                  ;
    wire                                ch1_dac_valid              ;


    wire            FCLK_RESET1_N;
    wire    [63:0]  gpio_i;
    wire    [63:0]  gpio_o;
    wire    [63:0]  gpio_t;

    wire        ad9361_clk;
    wire        ad9361_rst;
    wire [15:0] adc_data_i0;
    wire [15:0] adc_data_i1;
    wire [15:0] adc_data_q0;
    wire [15:0] adc_data_q1;
    wire        adc_valid_i0;
    wire [15:0] dac_data_i0;
    wire [15:0] dac_data_i1;
    wire [15:0] dac_data_q0;
    wire [15:0] dac_data_q1;
    wire        dac_valid_i0;
    
    ad_iobuf #(.DATA_WIDTH(15)) i_iobuf (
    .dio_t (gpio_t[14:0]),
    .dio_i (gpio_o[14:0]),
    .dio_o (gpio_i[14:0]),
    .dio_p ({ gpio_resetb,        // 14:14
              gpio_sync,          // 13:13
              gpio_en_agc,        // 12:12
              gpio_ctl,           // 11: 8
              gpio_status}));     //  7: 0


    //====================================================
    //clock related
    //====================================================
    wire    bus_clk;
    wire    bus_rst;
    wire    eth_rst;

    // The PS AXI-Lite master for axi_sdr_ctrl is clocked from eth_clk in the
    // block design. Keep the custom IQ/control fabric in that same domain so
    // PS register accesses cannot hang on an unclocked slave.
    assign bus_clk = eth_clk;
    assign bus_rst = ~eth_rx_rst_n;
    assign eth_rst = ~eth_rx_rst_n;


    ///////////////////////////////////////////////////////////////////////
    // Create sync reset signals
    ///////////////////////////////////////////////////////////////////////
    assign eth_phy_rst_n = 1'b1;


    axi_center_control u_axi_center_control_v1 (
        .get_current_vita_time              (get_current_vita_time     ),
        .get_lastpps_vita_time              (get_lastpps_vita_time     ),
        .vita_time                          (vita_time                 ),
        .vita_time_last_pps                 (vita_time_last_pps        ),
        .set_vita_timestamp                 (set_vita_timestamp        ),
        .set_time_mode                      (set_time_mode             ),
        .time_mode_strobe                   (time_mode_strobe          ),
        .tx_timestamp                       (tx_timestamp              ),
        .rx_sample_bytes                    (rx_sample_bytes           ),
        .max_sample_bytes_per_packet        (max_sample_bytes_per_packet),
        .capture_one_block                  (capture_one_block         ),
        .rx_sync_timestamp                  (rx_sync_timestamp         ),
        .rx_sync_timestamp_strobe           (rx_sync_timestamp_strobe  ),
        .rx_mode                            (rx_mode                   ),
        .rx_mode_strobe                     (rx_mode_strobe            ),
        .mode_exit                          (mode_exit                 ),
        .stream_start                       (stream_start              ),
        .channel_enable                     (channel_enable            ),
        .dma_s2mm_pkt_per_burst             (dma_s2mm_pkt_per_burst    ),
        .axi_dma_rst_n                      (reset_pl_n                ),
        .tx_samples_per_packet              (tx_samples_per_packet     ),
        .tx_source_sel                      (tx_source_sel             ),
        .ignore_tx_timestamps               (ignore_tx_timestamps      ),
        .tx_dds_freq_ctrl_word              (tx_dds_freq_ctrl_word     ),
        .fc_window                          (fc_window                 ),
        .sync_in                            (sync_in                   ),
        .pps_select                         (pps_select                ),
        .switch_iq                          (switch_iq                 ),
        .my_ipv4_addr                       (my_ipv4_addr              ),
        .my_eth_addr                        (my_eth_addr               ),
        .dma_rx_bytes_len                   (AXIS_S2MM_IQ_len          ),
        .dma_rx_start                       (AXIS_S2MM_IQ_transfer     ),
        .iq_frame_sor_sel                   (                          ),
        .replay_len                         (replay_len                ),
        .replay_start                       (replay_start              ),
        .replay_stop                        (replay_stop               ),
        .transfered_len_rply                (transfered_len_rply       ),
        .capture_len                        (capture_len               ),
        .dma_block_size                     (dma_block_size            ),
        .capture_start                      (capture_start             ),
        .dma_is_ready                       (dma_is_ready              ),
        .transfered_len_samp                (transfered_len_samp       ),
        .dna                                (dna                       ),
        .iic_ctrl_reg_set                   (iic_ctrl_reg_in           ),
        .iic_ctrl_reg_get                   (iic_ctrl_reg_out          ),
        .iic_addr                           (iic_addr                  ),
        .hb_chain_sel                       (hb_chain_sel              ),
            //rf_front_ctrl signals
        .rx_band_sel                        (rx_band_sel               ),
        .rx_lna_en                          (rx_lna_en                 ),
        .rx_dsa_att                         (rx_dsa_att                ),
        .tx_band_sel                        (tx_band_sel               ),
        .tx_pa_en                           (tx_pa_en                  ),
        .lmx2594_dynamic_en                 (lmx2594_dynamic_en        ),
        .lmx2594_dynamic_num                (lmx2594_dynamic_num       ),
        .lmx2594_dynamic_n                  (lmx2594_dynamic_n         ),
        .lmx2594_port_a_en                  (lmx2594_port_a_en         ),
        .lmx2594_port_b_en                  (lmx2594_port_b_en         ),
        .lmx2594_vco_ena                    (lmx2594_vco_ena           ),
        .lmx2594_vco_enb                    (lmx2594_vco_enb           ),
        .vcxo_dac_mode                      (vcxo_dac_mode             ),
        .vcxo_dac_user_set_value            (vcxo_dac_user_set_value   ),
        .vcxo_dac_ref_sel                   (vcxo_dac_ref_sel          ),
        .CLKIN_10MHZ_EN                     (CLKIN_10MHz_EN           ),
        .S_AXI_ACLK                         (eth_clk                   ),
        .S_AXI_ARESETN                      (eth_rx_rst_n             ),
        .S_AXI_AWADDR                       (axi_sdr_ctrl_awaddr[8:0]),
        .S_AXI_AWPROT                       (axi_sdr_ctrl_awprot    ),
        .S_AXI_AWVALID                      (axi_sdr_ctrl_awvalid   ),
        .S_AXI_AWREADY                      (axi_sdr_ctrl_awready   ),
        .S_AXI_WDATA                        (axi_sdr_ctrl_wdata     ),
        .S_AXI_WSTRB                        (axi_sdr_ctrl_wstrb     ),
        .S_AXI_WVALID                       (axi_sdr_ctrl_wvalid    ),
        .S_AXI_WREADY                       (axi_sdr_ctrl_wready    ),
        .S_AXI_BRESP                        (axi_sdr_ctrl_bresp     ),
        .S_AXI_BVALID                       (axi_sdr_ctrl_bvalid    ),
        .S_AXI_BREADY                       (axi_sdr_ctrl_bready    ),
        .S_AXI_ARADDR                       (axi_sdr_ctrl_araddr[8:0]),
        .S_AXI_ARPROT                       (axi_sdr_ctrl_arprot    ),
        .S_AXI_ARVALID                      (axi_sdr_ctrl_arvalid   ),
        .S_AXI_ARREADY                      (axi_sdr_ctrl_arready   ),
        .S_AXI_RDATA                        (axi_sdr_ctrl_rdata     ),
        .S_AXI_RRESP                        (axi_sdr_ctrl_rresp     ),
        .S_AXI_RVALID                       (axi_sdr_ctrl_rvalid    ),
        .S_AXI_RREADY                       (axi_sdr_ctrl_rready    ) 
    );
    
    assign bus_rst_n = ~bus_rst;
    assign gc080x_init_done = 1'b1;

    ad9361_iq_clock_convert #(
        .RADIO_CLK_DIV4(1)
    ) u_ad9361_iq_clock_convert (
        .ad9361_clk(ad9361_clk),
        .ad9361_rst(ad9361_rst | bus_rst),
        .adc_data_i0(adc_data_i0),
        .adc_data_q0(adc_data_q0),
        .adc_data_i1(adc_data_i1),
        .adc_data_q1(adc_data_q1),
        .adc_valid(adc_valid_i0),
        .dac_data_i0(dac_data_i0),
        .dac_data_q0(dac_data_q0),
        .dac_data_i1(dac_data_i1),
        .dac_data_q1(dac_data_q1),
        .dac_valid(dac_valid_i0),
        .radio_clk(radio_clk),
        .radio_rst(radio_rst),
        .sample_rx_ext_i0(sample_ext_i),
        .sample_rx_ext_q0(sample_ext_q),
        .sample_rx_ext_i1(sample_ext_i1),
        .sample_rx_ext_q1(sample_ext_q1),
        .sample_rx_ext_valid(sample_ext_valid),
        .sample_tx_ext_i0(ch0_dac_i),
        .sample_tx_ext_q0(ch0_dac_q),
        .sample_tx_ext_i1(16'd0),
        .sample_tx_ext_q1(16'd0),
        .sample_tx_ext_valid(ch0_dac_valid)
    );

    assign pre_src_i = sample_ext_i;
    assign pre_src_q = sample_ext_q;
    assign pre_src_valid = sample_ext_valid;

    assign post_src_valid = ch0_dac_data_valid;
    assign post_src_i = ch0_dac_i;
    assign post_src_q = ch0_dac_q;

    assign post_int_i = post_src_i;
    assign post_int_q = post_src_q;
    assign post_int_valid = post_src_valid;

    assign pre_dec_i = pre_src_i;
    assign pre_dec_q = pre_src_q;
    assign pre_dec_valid = pre_src_valid;

    assign sample_i = sample_ext_i;
    assign sample_q = sample_ext_q;
    assign sample_valid = sample_ext_valid;
    assign replay_i = 16'd0;
    assign replay_q = 16'd0;
    assign replay_valid = 1'b0;
    assign dma_is_ready = 1'b0;
    assign transfered_len_samp = 32'd0;
    assign transfered_len_rply = 32'd0;

    // ch0_dac_valid is produced by the TX deframer/upack chain, following the
    // E100 semantics: it marks valid IQ samples parsed from host packets.
    assign ch0_dac_ready = dac_valid_i0;

    // E200 IQTAXI uses only the UOE/Ethernet IQ path.
    assign iq_frame_tx_tdata = tx_tdata;
    assign iq_frame_tx_tkeep = tx_tkeep;
    assign iq_frame_tx_tlast = tx_tlast;
    assign iq_frame_tx_tvalid = tx_tvalid;
    assign tx_tready = iq_frame_tx_tready;
    assign tx_tkeep = tx_tvalid ? 8'hff : 8'h00;

    assign iq_frame_rx_tready = rx_iq_tready;
    assign rx_iq_tdata = iq_frame_rx_tdata;
    assign rx_iq_tkeep = iq_frame_rx_tkeep;
    assign rx_iq_tlast = iq_frame_rx_tlast;
    assign rx_iq_tvalid = iq_frame_rx_tvalid;

    // DMA IQ ports are not used in the E200 UOE build.
    assign AXIS_MM2S_IQ_tdata = 64'd0;
    assign AXIS_MM2S_IQ_tkeep = 8'd0;
    assign AXIS_MM2S_IQ_tlast = 1'b0;
    assign AXIS_MM2S_IQ_tvalid = 1'b0;
    assign AXIS_MM2S_IQ_tready = 1'b0;
    assign AXIS_MM2S_IQ_tid = 5'd0;
    assign AXIS_MM2S_IQ_tdest = 5'd0;
    assign AXIS_MM2S_IQ_tuser = 4'd0;
    assign AXIS_S2MM_IQ_tready = 1'b0;
    assign AXIS_S2MM_IQ_tdata = 64'd0;
    assign AXIS_S2MM_IQ_tkeep = 8'd0;
    assign AXIS_S2MM_IQ_tlast = 1'b0;
    assign AXIS_S2MM_IQ_tvalid = 1'b0;

	

    iq_framework_wrapper u_iq_framework_wrapper(
        .radio_clk                          (radio_clk                 ),
        .bus_clk                            (bus_clk                   ), 
        .radio_rst                          (radio_rst  | (~gc080x_init_done)),
        .clear                              (1'b0                      ),
        .pps                                (1'b0                      ),
        .ch0_adc_i                          (sample_ext_i              ),
        .ch0_adc_q                          (sample_ext_q              ),

        .ch0_adc_valid                      (sample_ext_valid          ),
        .ch1_adc_i                          (                          ),
        .ch1_adc_q                          (                          ),
        .ch1_adc_valid                      (                          ),
        .ch0_dac_i                          (ch0_dac_i                 ),
        .ch0_dac_q                          (ch0_dac_q                 ),
        .ch0_dac_valid                      (ch0_dac_valid             ),
        .ch0_dac_ready                      (ch0_dac_ready             ),
        .ch0_dac_data_valid                 (ch0_dac_data_valid        ),
        .ch1_dac_i                          (ch1_dac_i                 ),
        .ch1_dac_q                          (ch1_dac_q                 ),
        .ch1_dac_valid                      (ch1_dac_valid             ),

        .get_current_vita_time_b            (get_current_vita_time     ),
        .get_lastpps_vita_time_b            (get_lastpps_vita_time     ),
        .vita_time_b                        (vita_time                 ),
        .vita_time_last_pps_b               (vita_time_last_pps        ),
        .set_vita_timestamp_b               (set_vita_timestamp        ),
        .set_time_mode_b                    (set_time_mode             ),
        .time_mode_strobe_b                 (time_mode_strobe          ),
        .tx_timestamp_b                     (tx_timestamp              ),
        .capture_one_block_b                (capture_one_block         ),
        .rx_sync_timestamp_b                (rx_sync_timestamp         ),
        .rx_sync_timestamp_strobe_b         (rx_sync_timestamp_strobe  ),
        .rx_mode_b                          (rx_mode                   ),
        .rx_mode_strobe_b                   (rx_mode_strobe            ),
        .mode_exit_b                        (mode_exit                 ),
        .stream_start_b                     (stream_start              ),
        .channel_enable_b                   (channel_enable            ),
        .rx_sample_bytes_b                  (rx_sample_bytes           ),
        .max_sample_bytes_per_packet_b      (max_sample_bytes_per_packet),
        .dma_s2mm_pkt_per_burst_b           (dma_s2mm_pkt_per_burst    ),
        .tx_samples_per_packet_b            (tx_samples_per_packet     ),
        .tx_source_sel_b                    (tx_source_sel            ),
        .ignore_tx_timestamps_b             (ignore_tx_timestamps      ),
        .tx_dds_freq_ctrl_word_b            (tx_dds_freq_ctrl_word     ),
        .fc_window_b                        (fc_window                 ),
        .sync_in_b                          (sync_in                   ),

        .user_bus_clk                       (bus_clk                   ),
        .user_bus_rst                       (bus_rst                   ),
        .user_bus_rx_tdata                  (iq_frame_rx_tdata         ),
        .user_bus_rx_tkeep                  (iq_frame_rx_tkeep         ),//o
        .user_bus_rx_tlast                  (iq_frame_rx_tlast         ),
        .user_bus_rx_tready                 (iq_frame_rx_tready        ),
        .user_bus_rx_tvalid                 (iq_frame_rx_tvalid        ),
        .user_bus_tx_tdata                  (iq_frame_tx_tdata         ),
        .user_bus_tx_tkeep                  (iq_frame_tx_tkeep         ),
        .user_bus_tx_tlast                  (iq_frame_tx_tlast         ),
        .user_bus_tx_tready                 (iq_frame_tx_tready        ),
        .user_bus_tx_tvalid                 (iq_frame_tx_tvalid        ) 
    );

    axi_mux#(
        .PRIO                               (0                         ),
        .WIDTH                              (64                        ),
        .PRE_FIFO_SIZE                      (6                         ),
        .SIZE                               (2                         ) 
    )u_axi_mux(
        .clk                                (bus_clk                   ),
        .reset                              (bus_rst                   ),
        .clear                              (1'b0                      ),
        .i_tdata                            ({rx_iq_tdata, fc_tdata}   ),
        .i_tlast                            ({rx_iq_tlast, fc_tlast}   ),
        .i_tvalid                           ({rx_iq_tvalid, fc_tvalid} ),
        .i_tready                           ({rx_iq_tready, fc_tready} ),
        .o_tdata                            (rx_tdata                  ),
        .o_tlast                            (rx_tlast                  ),
        .o_tvalid                           (rx_tvalid                 ),
        .o_tready                           (rx_tready                 ) 
    );

    assign      rx_tkeep                  = rx_tvalid ? 8'hFF : 8'h00;

    axis_add_uoe_port u_axis_add_uoe_port(
        .clk                                (bus_clk                   ),
        .rst                                (bus_rst                   ),
        .i_tdata                            (rx_tdata                  ),
        .i_tkeep                            (rx_tkeep                  ),
        .i_tvalid                           (rx_tvalid                 ),
        .i_tlast                            (rx_tlast                  ),
        .i_tready                           (rx_tready                 ),
        .o_tdata                            (rx_v2x_tdata              ),
        .o_tkeep                            (rx_v2x_tkeep              ),
        .o_tuser                            (rx_v2x_tuser              ),
        .o_tvalid                           (rx_v2x_tvalid             ),
        .o_tlast                            (rx_v2x_tlast              ),
        .o_tready                           (rx_v2x_tready             ) 
    );

    vfifo_monitor u_vfifo_monitor(
        .clk                                (bus_clk                   ),
        .rst                                (bus_rst                   ),
        .buffer_used                        (buffer_used               ),
        .fc_tdata                           (fc_tdata                  ),
        .fc_tvalid                          (fc_tvalid                 ),
        .fc_tlast                           (fc_tlast                  ),
        .fc_tready                          (fc_tready                 ) 
    );

    //====================================================
    //deepfifo
    //====================================================
    deepfifo_module # (
        .log2_ram_size_addr                 (22                        ),
        .log2_fifo_words                    (9                         ),
        .fifo_pre_threshold                 (128                       ),
        .fifo_post_threshold                (128                       ),
        .FIFO_DATA_WIDTH                    (64                        ),
        .C_M_AXI_TARGET_SLAVE_BASE_ADDR     (32'h18000000              ),
        .C_M_AXI_BURST_LEN                  (256                        ),
        .C_M_AXI_ID_WIDTH                   (4                         ),
        .C_M_AXI_ADDR_WIDTH                 (32                        ),
        .C_M_AXI_DATA_WIDTH                 (64                        ),
        .C_M_AXI_AWUSER_WIDTH               (1                         ),
        .C_M_AXI_ARUSER_WIDTH               (1                         ),
        .C_M_AXI_WUSER_WIDTH                (1                         ),
        .C_M_AXI_RUSER_WIDTH                (1                         ),
        .C_M_AXI_BUSER_WIDTH                (1                         ) 
        )
    u_deepfifo_module (
        .fifo_clk                           (bus_clk                   ),
        .fifo_rst                           (bus_rst                   ),
        .fifo_pre_tvalid                    (tx2vfifo_tvalid           ),
        .fifo_pre_tready                    (tx2vfifo_tready           ),
        .fifo_pre_tdata                     (tx2vfifo_tdata            ),
        .fifo_pre_wr_count                  (                          ),
        .fifo_post_tvalid                   (tx_tvalid                 ),
        .fifo_post_tready                   (tx_tready                 ),
        .fifo_post_tdata                    (tx_tdata                  ),
        .fifo_post_tlast                    (tx_tlast                  ),
        .fifo_post_rd_count                 (                          ),
        .buffer_used                        (buffer_used               ),
        .M_AXI_ACLK                         (bus_clk                   ),
        .M_AXI_ARESETN                      (bus_rst_n                 ),
        .M_AXI_AWID                         (m_axi_vfifo_us5_awid      ),
        .M_AXI_AWADDR                       (m_axi_vfifo_us5_awaddr    ),
        .M_AXI_AWLEN                        (m_axi_vfifo_us5_awlen     ),
        .M_AXI_AWSIZE                       (m_axi_vfifo_us5_awsize    ),
        .M_AXI_AWBURST                      (m_axi_vfifo_us5_awburst   ),
        .M_AXI_AWLOCK                       (m_axi_vfifo_us5_awlock    ),
        .M_AXI_AWCACHE                      (m_axi_vfifo_us5_awcache   ),
        .M_AXI_AWPROT                       (m_axi_vfifo_us5_awprot    ),
        .M_AXI_AWQOS                        (m_axi_vfifo_us5_awqos     ),
        .M_AXI_AWUSER                       (                          ),
        .M_AXI_AWVALID                      (m_axi_vfifo_us5_awvalid   ),
        .M_AXI_AWREADY                      (m_axi_vfifo_us5_awready   ),
        .M_AXI_WDATA                        (m_axi_vfifo_us5_wdata     ),
        .M_AXI_WSTRB                        (m_axi_vfifo_us5_wstrb     ),
        .M_AXI_WLAST                        (m_axi_vfifo_us5_wlast     ),
        .M_AXI_WUSER                        (                          ),
        .M_AXI_WVALID                       (m_axi_vfifo_us5_wvalid    ),
        .M_AXI_WREADY                       (m_axi_vfifo_us5_wready    ),
        .M_AXI_BID                          (m_axi_vfifo_us5_bid       ),
        .M_AXI_BRESP                        (m_axi_vfifo_us5_bresp     ),
        .M_AXI_BUSER                        (                          ),
        .M_AXI_BVALID                       (m_axi_vfifo_us5_bvalid    ),
        .M_AXI_BREADY                       (m_axi_vfifo_us5_bready    ),
        .M_AXI_ARID                         (m_axi_vfifo_us5_arid      ),
        .M_AXI_ARADDR                       (m_axi_vfifo_us5_araddr    ),
        .M_AXI_ARLEN                        (m_axi_vfifo_us5_arlen     ),
        .M_AXI_ARSIZE                       (m_axi_vfifo_us5_arsize    ),
        .M_AXI_ARBURST                      (m_axi_vfifo_us5_arburst   ),
        .M_AXI_ARLOCK                       (m_axi_vfifo_us5_arlock    ),
        .M_AXI_ARCACHE                      (m_axi_vfifo_us5_arcache   ),
        .M_AXI_ARPROT                       (m_axi_vfifo_us5_arprot    ),
        .M_AXI_ARQOS                        (m_axi_vfifo_us5_arqos     ),
        .M_AXI_ARUSER                       (                          ),
        .M_AXI_ARVALID                      (m_axi_vfifo_us5_arvalid   ),
        .M_AXI_ARREADY                      (m_axi_vfifo_us5_arready   ),
        .M_AXI_RID                          (m_axi_vfifo_us5_rid       ),
        .M_AXI_RDATA                        (m_axi_vfifo_us5_rdata     ),
        .M_AXI_RRESP                        (m_axi_vfifo_us5_rresp     ),
        .M_AXI_RLAST                        (m_axi_vfifo_us5_rlast     ),
        .M_AXI_RUSER                        (                          ),
        .M_AXI_RVALID                       (m_axi_vfifo_us5_rvalid    ),
        .M_AXI_RREADY                       (m_axi_vfifo_us5_rready    ) 
    );

`ifndef SIMULATION
    wire [255:0] probe0;
    // [63:0] tx2vfifo_tdata, [80:64] tx2vfifo control,
    // [147:81] deepfifo output, [179:148] buffer_used,
    // [191:180] AXI handshake, [255:192] AXI address/len/reset.
    assign probe0 = {
        12'd0,
        bus_rst_n,
        bus_rst,
        m_axi_vfifo_us5_arlen,
        m_axi_vfifo_us5_awlen,
        m_axi_vfifo_us5_araddr[15:0],
        m_axi_vfifo_us5_awaddr[15:0],
        m_axi_vfifo_us5_rlast,
        m_axi_vfifo_us5_rready,
        m_axi_vfifo_us5_rvalid,
        m_axi_vfifo_us5_arready,
        m_axi_vfifo_us5_arvalid,
        m_axi_vfifo_us5_bready,
        m_axi_vfifo_us5_bvalid,
        m_axi_vfifo_us5_wlast,
        m_axi_vfifo_us5_wready,
        m_axi_vfifo_us5_wvalid,
        m_axi_vfifo_us5_awready,
        m_axi_vfifo_us5_awvalid,
        buffer_used,
        tx_tready,
        tx_tvalid,
        tx_tlast,
        tx_tdata,
        tx2vfifo_tready,
        tx2vfifo_tvalid,
        tx2vfifo_tlast,
        tx2vfifo_tuser,
        tx2vfifo_tdata
    };

    ila_0 u_ila_tx_bus (
        .clk(bus_clk),
        .probe0(probe0)
    );
`endif



    //====================================================
    //chdr xport
    //====================================================
    sfp_chdr_cpu_xport_axi_1g u_sfp_chdr_cpu_xport_axi_1g(
        .clk             ( eth_clk             ),
        .rst             ( ~eth_rx_rst_n      ),
        .m_eth_rx_tdata  ( e2x_tdata  ),
        .m_eth_rx_tkeep  ( e2x_tkeep  ),
        .m_eth_rx_tlast  ( e2x_tlast  ),
        .m_eth_rx_tvalid ( e2x_tvalid ),
        .m_eth_rx_tready ( e2x_tready ),
        .rxc_e2x_tdata   ( rxc_e2x_tdata   ),
        .rxc_e2x_tkeep   ( rxc_e2x_tkeep   ),
        .rxc_e2x_tlast   ( rxc_e2x_tlast   ),
        .rxc_e2x_tvalid  ( rxc_e2x_tvalid  ),
        .rxc_e2x_tready  ( rxc_e2x_tready  ),
        .x2v_tdata       ( x2v_tdata_x       ),
        .x2v_tlast       ( x2v_tlast_x       ),
        .x2v_tuser       ( x2v_tuser_x       ),
        .x2v_tvalid      ( x2v_tvalid_x      ),
        .x2v_tready      ( x2v_tready_x      ),
        .x2c_tdata       ( x2c_tdata       ),
        .x2c_tkeep       ( x2c_tkeep       ),
        .x2c_tlast       ( x2c_tlast       ),
        .x2c_tready      ( x2c_tready      ),
        .x2c_tvalid      ( x2c_tvalid      ),
        .rxc_x2c_tdata   ( rxc_x2c_tdata   ),
        .rxc_x2c_tkeep   ( rxc_x2c_tkeep   ),
        .rxc_x2c_tlast   ( rxc_x2c_tlast   ),
        .rxc_x2c_tvalid  ( rxc_x2c_tvalid  ),
        .rxc_x2c_tready  ( rxc_x2c_tready  ),
        .c2x_tdata       ( c2x_tdata       ),
        .c2x_tkeep       ( c2x_tkeep       ),
        .c2x_tlast       ( c2x_tlast       ),
        .c2x_tready      ( c2x_tready      ),
        .c2x_tvalid      ( c2x_tvalid      ),
        .txc_c2x_tdata   ( txc_c2x_tdata   ),
        .txc_c2x_tkeep   ( txc_c2x_tkeep   ),
        .txc_c2x_tlast   ( txc_c2x_tlast   ),
        .txc_c2x_tvalid  ( txc_c2x_tvalid  ),
        .txc_c2x_tready  ( txc_c2x_tready  ),
        .v2x_tdata       ( v2x_tdata_x       ),
        .v2x_tlast       ( v2x_tlast_x       ),
        .v2x_tuser       ( v2x_tuser_x       ),
        .v2x_tready      ( v2x_tready_x      ),
        .v2x_tvalid      ( v2x_tvalid_x      ),
        .s_eth_tx_tdata  ( x2e_tdata  ),
        .s_eth_tx_tkeep  ( x2e_tkeep  ),
        .s_eth_tx_tlast  ( x2e_tlast  ),
        .s_eth_tx_tready ( x2e_tready ),
        .s_eth_tx_tvalid ( x2e_tvalid  ),
        .txc_x2e_tdata   ( txc_x2e_tdata   ),
        .txc_x2e_tkeep   ( txc_x2e_tkeep   ),
        .txc_x2e_tlast   ( txc_x2e_tlast   ),
        .txc_x2e_tvalid  ( txc_x2e_tvalid  ),
        .txc_x2e_tready  ( txc_x2e_tready  )
    );

    


    // Clock crossing fifo from dma(clk40) to sfp(bus_clk)
    axi_fifo_2clk #(.WIDTH(1+16+64), .SIZE(6)) x2v_fifo_2clk_i (
        .reset(eth_rst),
        .i_aclk(eth_clk),
        .i_tdata({x2v_tlast_x, x2v_tuser_x, x2v_tdata_x}),
        .i_tvalid(x2v_tvalid_x),
        .i_tready(x2v_tready_x),
        .o_aclk(bus_clk),
        .o_tdata({tx2vfifo_tlast, tx2vfifo_tuser, tx2vfifo_tdata}),
        .o_tvalid(tx2vfifo_tvalid),
        .o_tready(tx2vfifo_tready)
    );

    // Clock crossing fifo from sfp(bus_clk) to dma(clk40)
    axi_fifo_2clk #(.WIDTH(1+16+64), .SIZE(6)) v2x_fifo_2clk_i (
        .reset(bus_rst),
        .i_aclk(bus_clk),
        .i_tdata({rx_v2x_tlast, rx_v2x_tuser, rx_v2x_tdata}),
        .i_tvalid(rx_v2x_tvalid),
        .i_tready(rx_v2x_tready),
        .o_aclk(eth_clk),
        .o_tdata({v2x_tlast_x, v2x_tuser_x, v2x_tdata_x}),
        .o_tvalid(v2x_tvalid_x),
        .o_tready(v2x_tready_x)
    );

    system_wrapper u_system_wrapper(
        .DDR_addr          ( DDR_addr          ),
        .DDR_ba            ( DDR_ba            ),
        .DDR_cas_n         ( DDR_cas_n         ),
        .DDR_ck_n          ( DDR_ck_n          ),
        .DDR_ck_p          ( DDR_ck_p          ),
        .DDR_cke           ( DDR_cke           ),
        .DDR_cs_n          ( DDR_cs_n          ),
        .DDR_dm            ( DDR_dm            ),
        .DDR_dq            ( DDR_dq            ),
        .DDR_dqs_n         ( DDR_dqs_n         ),
        .DDR_dqs_p         ( DDR_dqs_p         ),
        .DDR_odt           ( DDR_odt           ),
        .DDR_ras_n         ( DDR_ras_n         ),
        .DDR_reset_n       ( DDR_reset_n       ),
        .DDR_we_n          ( DDR_we_n          ),
        .FIXED_IO_ddr_vrn  ( FIXED_IO_ddr_vrn  ),
        .FIXED_IO_ddr_vrp  ( FIXED_IO_ddr_vrp  ),
        .FIXED_IO_mio      ( FIXED_IO_mio      ),
        .FIXED_IO_ps_clk   ( FIXED_IO_ps_clk   ),
        .FIXED_IO_ps_porb  ( FIXED_IO_ps_porb  ),
        .FIXED_IO_ps_srstb ( FIXED_IO_ps_srstb ),
        .clk200            (             ),
        .FCLK_RESET1_N     ( FCLK_RESET1_N     ),
        
        .gpio_i            ( gpio_i            ),
        .gpio_o            ( gpio_o            ),
        .gpio_t            ( gpio_t            ),

        .phy_mdio_mdc      ( mdc               ),
        .phy_mdio_mdio_io  ( mdio              ),
        .phy_rgmii_rd      ( rgmii_rxd         ),
        .phy_rgmii_rx_ctl  ( rgmii_rx_ctl      ),
        .phy_rgmii_rxc     ( rgmii_rxc         ),
        .phy_rgmii_td      ( rgmii_txd         ),
        .phy_rgmii_tx_ctl  ( rgmii_tx_ctl      ),
        .phy_rgmii_txc     ( rgmii_txc         ),
        .phy_rst_n         (      ),

        .rx_clk_in_p        (rx_clk_in_p        ),
        .rx_clk_in_n        (rx_clk_in_n        ),
        .rx_frame_in_p      (rx_frame_in_p      ),
        .rx_frame_in_n      (rx_frame_in_n      ),
        .rx_data_in_p       (rx_data_in_p       ),
        .rx_data_in_n       (rx_data_in_n       ),
        .tx_clk_out_p       (tx_clk_out_p       ),
        .tx_clk_out_n       (tx_clk_out_n       ),
        .tx_frame_out_p     (tx_frame_out_p     ),
        .tx_frame_out_n     (tx_frame_out_n     ),
        .tx_data_out_p      (tx_data_out_p      ),
        .tx_data_out_n      (tx_data_out_n      ),

        .ad9361_clk         (ad9361_clk ),
        .ad9361_rst         (ad9361_rst ),
        .adc_data_i0        (adc_data_i0    ),
        .adc_data_i1        (adc_data_i1    ),
        .adc_data_q0        (adc_data_q0    ),
        .adc_data_q1        (adc_data_q1    ),
        .adc_valid_i0       (adc_valid_i0   ),

        .dac_data_i0        (dac_data_i0    ),
        .dac_data_i1        (dac_data_i1    ),
        .dac_data_q0        (dac_data_q0    ),
        .dac_data_q1        (dac_data_q1    ),
        .dac_valid_i0       (dac_valid_i0   ),


        .eth_clk           ( eth_clk           ),
        .eth_rx_rst_n      ( eth_rx_rst_n      ),

        // xport to cpu (XPORT==>CPU RX)
        .x2c_tdata         ( x2c_tdata         ),
        .x2c_tkeep         ( x2c_tkeep         ),
        .x2c_tlast         ( x2c_tlast         ),
        .x2c_tready        ( x2c_tready        ),
        .x2c_tvalid        ( x2c_tvalid        ),

        .rxc_x2c_tdata     ( rxc_x2c_tdata     ),
        .rxc_x2c_tkeep     ( rxc_x2c_tkeep     ),
        .rxc_x2c_tlast     ( rxc_x2c_tlast     ),
        .rxc_x2c_tready    ( rxc_x2c_tready    ),
        .rxc_x2c_tvalid    ( rxc_x2c_tvalid    ),


        // cpu to xport (CPU==>XPORT TX)
        .c2x_tdata         ( c2x_tdata         ),
        .c2x_tkeep         ( c2x_tkeep         ),
        .c2x_tlast         ( c2x_tlast         ),
        .c2x_tready        ( c2x_tready        ),
        .c2x_tvalid        ( c2x_tvalid        ),

        .txc_c2x_tdata      (txc_c2x_tdata     ),
        .txc_c2x_tkeep      (txc_c2x_tkeep     ),
        .txc_c2x_tlast      (txc_c2x_tlast     ),
        .txc_c2x_tready     (txc_c2x_tready    ),
        .txc_c2x_tvalid     (txc_c2x_tvalid    ),


        // ethernet to xport (ETH==>XPORT RX)
        .e2x_tdata         ( e2x_tdata         ),
        .e2x_tkeep         ( e2x_tkeep         ),
        .e2x_tlast         ( e2x_tlast         ),
        .e2x_tready        ( e2x_tready        ),
        .e2x_tvalid        ( e2x_tvalid        ),
        
        .rxc_e2x_tdata     ( rxc_e2x_tdata     ),
        .rxc_e2x_tkeep     ( rxc_e2x_tkeep     ),
        .rxc_e2x_tlast     ( rxc_e2x_tlast     ),
        .rxc_e2x_tready    ( rxc_e2x_tready    ),
        .rxc_e2x_tvalid    ( rxc_e2x_tvalid    ),

        // xport to ethernet (XPORT==>ETH TX)
        .x2e_tdata         ( x2e_tdata         ),
        .x2e_tkeep         ( x2e_tkeep         ),
        .x2e_tlast         ( x2e_tlast         ),
        .x2e_tready        ( x2e_tready        ),
        .x2e_tvalid        ( x2e_tvalid        ),

        .txc_x2e_tdata      (txc_x2e_tdata     ),
        .txc_x2e_tkeep      (txc_x2e_tkeep     ),
        .txc_x2e_tlast      (txc_x2e_tlast     ),
        .txc_x2e_tready     (txc_x2e_tready    ),
        .txc_x2e_tvalid     (txc_x2e_tvalid    ),

        //axi sdr control
        .axi_sdr_ctrl_araddr    (axi_sdr_ctrl_araddr    ),      
        .axi_sdr_ctrl_arprot    (axi_sdr_ctrl_arprot    ),      
        .axi_sdr_ctrl_arready   (axi_sdr_ctrl_arready   ),     
        .axi_sdr_ctrl_arvalid   (axi_sdr_ctrl_arvalid   ),     
        .axi_sdr_ctrl_awaddr    (axi_sdr_ctrl_awaddr    ),      
        .axi_sdr_ctrl_awprot    (axi_sdr_ctrl_awprot    ),      
        .axi_sdr_ctrl_awready   (axi_sdr_ctrl_awready   ),     
        .axi_sdr_ctrl_awvalid   (axi_sdr_ctrl_awvalid   ),     
        .axi_sdr_ctrl_bready    (axi_sdr_ctrl_bready    ),      
        .axi_sdr_ctrl_bresp     (axi_sdr_ctrl_bresp     ),
        .axi_sdr_ctrl_bvalid    (axi_sdr_ctrl_bvalid    ),      
        .axi_sdr_ctrl_rdata     (axi_sdr_ctrl_rdata     ),
        .axi_sdr_ctrl_rready    (axi_sdr_ctrl_rready    ),      
        .axi_sdr_ctrl_rresp     (axi_sdr_ctrl_rresp     ),
        .axi_sdr_ctrl_rvalid    (axi_sdr_ctrl_rvalid    ),      
        .axi_sdr_ctrl_wdata     (axi_sdr_ctrl_wdata     ),
        .axi_sdr_ctrl_wready    (axi_sdr_ctrl_wready    ),      
        .axi_sdr_ctrl_wstrb     (axi_sdr_ctrl_wstrb     ),
        .axi_sdr_ctrl_wvalid    (axi_sdr_ctrl_wvalid    ),      

        // TX DDR-backed deep FIFO through PS HP AXI port
        .s_axi_vfifo_araddr     (m_axi_vfifo_us5_araddr  ),
        .s_axi_vfifo_arburst    (m_axi_vfifo_us5_arburst ),
        .s_axi_vfifo_arcache    (m_axi_vfifo_us5_arcache ),
        .s_axi_vfifo_arid       (m_axi_vfifo_us5_arid    ),
        .s_axi_vfifo_arlen      (m_axi_vfifo_us5_arlen   ),
        .s_axi_vfifo_arlock     (m_axi_vfifo_us5_arlock  ),
        .s_axi_vfifo_arprot     (m_axi_vfifo_us5_arprot  ),
        .s_axi_vfifo_arqos      (m_axi_vfifo_us5_arqos   ),
        .s_axi_vfifo_arready    (m_axi_vfifo_us5_arready ),
        .s_axi_vfifo_arsize     (m_axi_vfifo_us5_arsize  ),
        .s_axi_vfifo_arvalid    (m_axi_vfifo_us5_arvalid ),
        .s_axi_vfifo_awaddr     (m_axi_vfifo_us5_awaddr  ),
        .s_axi_vfifo_awburst    (m_axi_vfifo_us5_awburst ),
        .s_axi_vfifo_awcache    (m_axi_vfifo_us5_awcache ),
        .s_axi_vfifo_awid       (m_axi_vfifo_us5_awid    ),
        .s_axi_vfifo_awlen      (m_axi_vfifo_us5_awlen   ),
        .s_axi_vfifo_awlock     (m_axi_vfifo_us5_awlock  ),
        .s_axi_vfifo_awprot     (m_axi_vfifo_us5_awprot  ),
        .s_axi_vfifo_awqos      (m_axi_vfifo_us5_awqos   ),
        .s_axi_vfifo_awready    (m_axi_vfifo_us5_awready ),
        .s_axi_vfifo_awsize     (m_axi_vfifo_us5_awsize  ),
        .s_axi_vfifo_awvalid    (m_axi_vfifo_us5_awvalid ),
        .s_axi_vfifo_bid        (m_axi_vfifo_us5_bid     ),
        .s_axi_vfifo_bready     (m_axi_vfifo_us5_bready  ),
        .s_axi_vfifo_bresp      (m_axi_vfifo_us5_bresp   ),
        .s_axi_vfifo_bvalid     (m_axi_vfifo_us5_bvalid  ),
        .s_axi_vfifo_rdata      (m_axi_vfifo_us5_rdata   ),
        .s_axi_vfifo_rid        (m_axi_vfifo_us5_rid     ),
        .s_axi_vfifo_rlast      (m_axi_vfifo_us5_rlast   ),
        .s_axi_vfifo_rready     (m_axi_vfifo_us5_rready  ),
        .s_axi_vfifo_rresp      (m_axi_vfifo_us5_rresp   ),
        .s_axi_vfifo_rvalid     (m_axi_vfifo_us5_rvalid  ),
        .s_axi_vfifo_wdata      (m_axi_vfifo_us5_wdata   ),
        .s_axi_vfifo_wlast      (m_axi_vfifo_us5_wlast   ),
        .s_axi_vfifo_wready     (m_axi_vfifo_us5_wready  ),
        .s_axi_vfifo_wstrb      (m_axi_vfifo_us5_wstrb   ),
        .s_axi_vfifo_wvalid     (m_axi_vfifo_us5_wvalid  ),

        .spi0_clk_i         ( 1'b0             ),
        .spi0_clk_o         ( spi_clk      ),
        .spi0_csn_i         ( 1'b1             ),
        .spi0_csn_0_o       ( spi_csn         ),
        .spi0_csn_1_o       (                  ),
        .spi0_csn_2_o       (                  ),
        .spi0_sdi_i         ( spi_miso      ),
        .spi0_sdo_i         ( 1'b0             ),
        .spi0_sdo_o         ( spi_mosi       )
    );

endmodule
`default_nettype wire
