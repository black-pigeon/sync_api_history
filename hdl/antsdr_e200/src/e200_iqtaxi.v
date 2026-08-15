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
    output wire             CLKIN_10MHz_REQ ,

    // Clock disciplining / LTC2630 controls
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

    //====================================================
    // UOE  related port
    //====================================================
    wire            eth_clk;
    wire            eth_rx_rst_n;
    wire            internal_dma_rst_n_raw;
    wire            internal_dma_rst_n;
    wire            record_replay_dma_rst_n_raw;
    wire            record_replay_dma_rst_n;
    wire [47:0]     my_eth_addr;
    wire [31:0]     my_ipv4_addr;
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


    // //ADI DMA
    // wire [63:0] m_axis_dac_tdata;
    // wire [3:0]  m_axis_dac_tdest;
    // wire [7:0]  m_axis_dac_tid;
    // wire [7:0]  m_axis_dac_tkeep;
    // wire        m_axis_dac_tlast;
    // wire        m_axis_dac_tready;
    // wire [7:0]  m_axis_dac_tstrb;
    // wire [0:0]  m_axis_dac_tuser;
    // wire        m_axis_dac_tvalid;
    // wire [63:0] s_axis_adc_tdata;
    // wire [3:0]  s_axis_adc_tdest;
    // wire [7:0]  s_axis_adc_tid;
    // wire [7:0]  s_axis_adc_tkeep;
    // wire        s_axis_adc_tlast;
    // wire        s_axis_adc_tready;
    // wire [7:0]  s_axis_adc_tstrb;
    // wire [0:0]  s_axis_adc_tuser;
    // wire        s_axis_adc_tvalid;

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

    wire [1:0]      e200_pll_ref_select_axi;
    wire [15:0]     e200_pll_manual_dac_axi;
    wire            e200_pll_locked;
    wire            e200_pll_ref_valid;
    wire            e200_pll_ref_is_10mhz;
    wire            e200_pll_ref_is_pps;
    wire            e200_pll_clock_locked;
    wire [15:0]     e200_pll_dac_value;
    wire            e200_pll_ref_input;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_locked_meta;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_locked_eth;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_ref_valid_meta;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_ref_valid_eth;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_ref_is_10mhz_meta;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_ref_is_10mhz_eth;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_ref_is_pps_meta;
    (* ASYNC_REG = "TRUE" *) reg e200_pll_ref_is_pps_eth;
    (* ASYNC_REG = "TRUE" *) reg [15:0] e200_pll_dac_value_meta;
    (* ASYNC_REG = "TRUE" *) reg [15:0] e200_pll_dac_value_eth;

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

    assign m_axi_vfifo_us5_bid = 4'd0;
    assign m_axi_vfifo_us5_rid = 4'd0;

    wire [31:0]     m_axi_vfifo_rx_awaddr   ;
    wire [7:0]      m_axi_vfifo_rx_awlen    ;
    wire [2:0]      m_axi_vfifo_rx_awsize   ;
    wire [1:0]      m_axi_vfifo_rx_awburst  ;
    wire [0:0]      m_axi_vfifo_rx_awlock   ;
    wire [3:0]      m_axi_vfifo_rx_awcache  ;
    wire [2:0]      m_axi_vfifo_rx_awprot   ;
    wire [3:0]      m_axi_vfifo_rx_awqos    ;
    wire            m_axi_vfifo_rx_awvalid  ;
    wire            m_axi_vfifo_rx_awready  ;
    wire [63:0]     m_axi_vfifo_rx_wdata    ;
    wire [7:0]      m_axi_vfifo_rx_wstrb    ;
    wire            m_axi_vfifo_rx_wlast    ;
    wire            m_axi_vfifo_rx_wvalid   ;
    wire            m_axi_vfifo_rx_wready   ;
    wire [1:0]      m_axi_vfifo_rx_bresp    ;
    wire            m_axi_vfifo_rx_bvalid   ;
    wire            m_axi_vfifo_rx_bready   ;
    wire [31:0]     m_axi_vfifo_rx_araddr   ;
    wire [7:0]      m_axi_vfifo_rx_arlen    ;
    wire [2:0]      m_axi_vfifo_rx_arsize   ;
    wire [1:0]      m_axi_vfifo_rx_arburst  ;
    wire [0:0]      m_axi_vfifo_rx_arlock   ;
    wire [3:0]      m_axi_vfifo_rx_arcache  ;
    wire [2:0]      m_axi_vfifo_rx_arprot   ;
    wire [3:0]      m_axi_vfifo_rx_arqos    ;
    wire            m_axi_vfifo_rx_arvalid  ;
    wire            m_axi_vfifo_rx_arready  ;
    wire [63:0]     m_axi_vfifo_rx_rdata    ;
    wire [1:0]      m_axi_vfifo_rx_rresp    ;
    wire            m_axi_vfifo_rx_rlast    ;
    wire            m_axi_vfifo_rx_rvalid   ;
    wire            m_axi_vfifo_rx_rready   ;

    wire [2:0]      m_axi_record_awid       ;
    wire [31:0]     m_axi_record_awaddr     ;
    wire [7:0]      m_axi_record_awlen      ;
    wire [2:0]      m_axi_record_awsize     ;
    wire [1:0]      m_axi_record_awburst    ;
    wire [0:0]      m_axi_record_awlock     ;
    wire [3:0]      m_axi_record_awcache    ;
    wire [2:0]      m_axi_record_awprot     ;
    wire [3:0]      m_axi_record_awqos      ;
    wire            m_axi_record_awvalid    ;
    wire            m_axi_record_awready    ;
    wire [63:0]     m_axi_record_wdata      ;
    wire [7:0]      m_axi_record_wstrb      ;
    wire            m_axi_record_wlast      ;
    wire            m_axi_record_wvalid     ;
    wire            m_axi_record_wready     ;
    wire [2:0]      m_axi_record_bid        ;
    wire [1:0]      m_axi_record_bresp      ;
    wire            m_axi_record_bvalid     ;
    wire            m_axi_record_bready     ;
    wire [2:0]      m_axi_record_arid       ;
    wire [31:0]     m_axi_record_araddr     ;
    wire [7:0]      m_axi_record_arlen      ;
    wire [2:0]      m_axi_record_arsize     ;
    wire [1:0]      m_axi_record_arburst    ;
    wire [0:0]      m_axi_record_arlock     ;
    wire [3:0]      m_axi_record_arcache    ;
    wire [2:0]      m_axi_record_arprot     ;
    wire [3:0]      m_axi_record_arqos      ;
    wire            m_axi_record_arvalid    ;
    wire            m_axi_record_arready    ;
    wire [2:0]      m_axi_record_rid        ;
    wire [63:0]     m_axi_record_rdata      ;
    wire [1:0]      m_axi_record_rresp      ;
    wire            m_axi_record_rlast      ;
    wire            m_axi_record_rvalid     ;
    wire            m_axi_record_rready     ;

    wire [2:0]      m_axi_replay_awid       ;
    wire [31:0]     m_axi_replay_awaddr     ;
    wire [7:0]      m_axi_replay_awlen      ;
    wire [2:0]      m_axi_replay_awsize     ;
    wire [1:0]      m_axi_replay_awburst    ;
    wire [0:0]      m_axi_replay_awlock     ;
    wire [3:0]      m_axi_replay_awcache    ;
    wire [2:0]      m_axi_replay_awprot     ;
    wire [3:0]      m_axi_replay_awqos      ;
    wire            m_axi_replay_awvalid    ;
    wire            m_axi_replay_awready    ;
    wire [63:0]     m_axi_replay_wdata      ;
    wire [7:0]      m_axi_replay_wstrb      ;
    wire            m_axi_replay_wlast      ;
    wire            m_axi_replay_wvalid     ;
    wire            m_axi_replay_wready     ;
    wire [2:0]      m_axi_replay_bid        ;
    wire [1:0]      m_axi_replay_bresp      ;
    wire            m_axi_replay_bvalid     ;
    wire            m_axi_replay_bready     ;
    wire [2:0]      m_axi_replay_arid       ;
    wire [31:0]     m_axi_replay_araddr     ;
    wire [7:0]      m_axi_replay_arlen      ;
    wire [2:0]      m_axi_replay_arsize     ;
    wire [1:0]      m_axi_replay_arburst    ;
    wire [0:0]      m_axi_replay_arlock     ;
    wire [3:0]      m_axi_replay_arcache    ;
    wire [2:0]      m_axi_replay_arprot     ;
    wire [3:0]      m_axi_replay_arqos      ;
    wire            m_axi_replay_arvalid    ;
    wire            m_axi_replay_arready    ;
    wire [2:0]      m_axi_replay_rid        ;
    wire [63:0]     m_axi_replay_rdata      ;
    wire [1:0]      m_axi_replay_rresp      ;
    wire            m_axi_replay_rlast      ;
    wire            m_axi_replay_rvalid     ;
    wire            m_axi_replay_rready     ;

    wire [63:0]     axis_record_rx_tdata    ;
    wire [7:0]      axis_record_rx_tkeep    ;
    wire            axis_record_rx_tlast    ;
    wire            axis_record_rx_tready   ;
    wire            axis_record_rx_tvalid   ;
    wire [63:0]     axis_replay_tx_tdata    ;
    wire [7:0]      axis_replay_tx_tkeep    ;
    wire            axis_replay_tx_tlast    ;
    wire            axis_replay_tx_tready   ;
    wire            axis_replay_tx_tvalid   ;
    wire [63:0]     internal_rx_tdata       ;
    wire [7:0]      internal_rx_tkeep       ;
    wire            internal_rx_tlast       ;
    wire            internal_rx_tready      ;
    wire            internal_rx_tvalid      ;
    wire [63:0]     internal_tx_tdata       ;
    wire [7:0]      internal_tx_tkeep       ;
    wire            internal_tx_tlast       ;
    wire            internal_tx_tready      ;
    wire            internal_tx_tvalid      ;

    wire [31:0]     buffer_used             ;


    //====================================================
    //custom iq wrapper
    //====================================================
    wire               [  63: 0]        rx_tdata                    ;
    wire               [   7: 0]        rx_tkeep                    ;
    wire                                rx_tlast                    ;
    wire                                rx_tready                   ;
    wire                                rx_tvalid                   ;

    wire               [  63: 0]        rx_iq_tdata                 ;
    wire                                rx_iq_tlast                 ;
    wire                                rx_iq_tready                ;
    wire                                rx_iq_tvalid                ;

    wire               [  63: 0]        fc_tdata                    ;
    wire                                fc_tlast                    ;
    wire                                fc_tready                   ;
    wire                                fc_tvalid                   ;
    wire                                tx_late_event               ;
    wire                                tx_seq_error_event          ;
    wire                                tx_underrun_event           ;
    wire                                tx_eob_ack_event            ;
    wire               [  63: 0]        tx_late_event_time         ;
    wire               [  63: 0]        tx_seq_error_event_time    ;
    wire               [  63: 0]        tx_underrun_event_time     ;
    wire               [  63: 0]        tx_eob_ack_event_time      ;

    wire               [  63: 0]        rx_v2x_tdata                ;
    wire               [   7: 0]        rx_v2x_tkeep                ;
    wire               [  15: 0]        rx_v2x_tuser                ;
    wire                                rx_v2x_tlast                ;
    wire                                rx_v2x_tready               ;
    wire                                rx_v2x_tvalid               ;

    wire               [  63: 0]        tx_tdata                    ;
    wire                                tx_tlast                    ;
    wire                                tx_tready                   ;
    wire                                tx_tvalid                   ;


    wire               [  63: 0]        tx2vfifo_tdata              ;
    wire               [  15: 0]        tx2vfifo_tuser              ;
    wire                                tx2vfifo_tlast              ;
    wire                                tx2vfifo_tready             ;
    wire                                tx2vfifo_tvalid             ;

    wire               [  63: 0]        rx_deepfifo_tdata           ;
    wire                                rx_deepfifo_tlast           ;
    wire                                rx_deepfifo_tready          ;
    wire                                rx_deepfifo_tvalid          ;
    wire                                rx_deepfifo_input_ready     ;
    wire               [  31: 0]        rx_deepfifo_buffer_used     ;
    wire               [   8: 0]        rx_deepfifo_pre_wr_count    ;
    wire               [   8: 0]        rx_deepfifo_post_rd_count   ;
    wire               [  15: 0]        rx_deepfifo_debug_status    ;
    wire                                rx_deepfifo_core_idle       ;
    wire                                rx_deepfifo_clear           ;
    wire                                rx_deepfifo_local_rst       ;
    wire                                rx_deepfifo_local_rst_n     ;
    wire                                rx_deepfifo_session_block   ;
    wire                                rx_deepfifo_clear_req       ;
    wire                                rx_uoe_deepfifo_tready      ;
    reg                                 rx_deepfifo_pause           ;
    reg                                 rx_deepfifo_cleanup_pending ;
    reg                [   5: 0]        rx_deepfifo_clear_shift     ;
    reg                [  15: 0]        rx_deepfifo_cleanup_timeout ;

    wire               [  63: 0]        iq_frame_rx_tdata           ;
    wire               [   7: 0]        iq_frame_rx_tkeep           ;
    wire                                iq_frame_rx_tlast           ;
    wire                                iq_frame_rx_tready          ;
    wire                                iq_frame_rx_tvalid          ;

    wire               [  63: 0]        iq_frame_dma_rx_tdata       ;
    wire               [   7: 0]        iq_frame_dma_rx_tkeep       ;
    wire                                iq_frame_dma_rx_tlast       ;
    wire                                iq_frame_dma_rx_tready      ;
    wire                                iq_frame_dma_rx_tvalid      ;

    wire               [  63: 0]        iq_frame_tx_tdata           ;
    wire                                iq_frame_tx_tlast           ;
    wire                                iq_frame_tx_tready          ;
    wire                                iq_frame_tx_tvalid          ;

    wire                                get_current_vita_time       ;
    wire                                get_lastpps_vita_time       ;
    localparam [31:0] DEEPFIFO_PAUSE_HIGH = 32'd3670016;
    localparam [31:0] DEEPFIFO_PAUSE_LOW  = 32'd2097152;
    // Linux owns 0x0000_0000--0x0FFF_FFFF.  UOE and record/replay are
    // mutually exclusive and may reuse the upper 256 MiB.  Within UOE, TX and
    // RX are simultaneous, so they retain non-overlapping regions.
    localparam [31:0] RECORD_REPLAY_DDR_BASE = 32'h1000_0000;
    localparam [31:0] TX_DEEPFIFO_DDR_BASE   = 32'h1000_0000;
    localparam [31:0] TX_DEEPFIFO_SIZE_BYTES = 32'h0040_0000; // 4 MiB
    localparam [31:0] RX_DEEPFIFO_DDR_BASE   = 32'h1040_0000;
    localparam [31:0] RX_DEEPFIFO_SIZE_BYTES = 32'h0C00_0000; // 192 MiB
    localparam integer RX_DEEPFIFO_ADDR_WIDTH = 28;
    localparam [31:0] RX_DEEPFIFO_PACKET_PAUSE_HIGH = 32'h0BF0_0000; // 191 MiB
    localparam [31:0] RX_DEEPFIFO_INPUT_PAUSE_HIGH  = 32'h0BF8_0000; // 191.5 MiB
    localparam [31:0] RX_DEEPFIFO_PAUSE_LOW         = 32'h0600_0000; // 96 MiB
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
    wire               [   7: 0]        channel_enable              ;
    wire               [  15: 0]        dma_s2mm_pkt_per_burst      ;
    wire               [  31: 0]        tx_samples_per_packet       ;
    wire               [   2: 0]        tx_source_sel               ;
    wire                                ignore_tx_timestamps        ;
    wire               [  31: 0]        tx_dds_freq_ctrl_word       ;
    wire               [  31: 0]        fc_window                   ;
    wire                                sync_in                     ;
    wire               [   1: 0]        iq_frame_sor_sel            ;
    wire                                dma_mode                    ;
    wire               [  31: 0]        replay_len                  ;
    wire                                replay_start                ;
    wire                                replay_stop                 ;
    wire               [  31: 0]        transfered_len_rply         ;
    wire               [  31: 0]        capture_len                 ;
    wire               [  31: 0]        dma_block_size              ;
    wire                                capture_start               ;
    wire                                dma_is_ready                ;
    wire               [  31: 0]        transfered_len_samp         ;
    wire               [  15: 0]        replay_sample_i             ;
    wire               [  15: 0]        replay_sample_q             ;
    wire                                replay_sample_valid         ;
    wire               [  15: 0]        tx_dac0_i                  ;
    wire               [  15: 0]        tx_dac0_q                  ;
    wire                                tx_dac_valid               ;

    wire                                bus_rst_n                   ;
    wire                                rx_path_rst                 ;
    wire                                rx_path_rst_n               ;
    wire                                ctrl_axi_dma_rst_n          ;
    reg                                 dma_mode_d                  ;
    reg                [   3: 0]        rx_path_rst_shift           ;
    reg                [   4: 0]        internal_rx_hold_count       ;
    wire                                internal_rx_dma_valid       ;
    wire                                internal_rx_dma_ready       ;
    wire                                internal_rx_dma_fire        ;
    wire                                radio_clk                   ;
    wire                                radio_rst                   ;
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

    // E200 reference disciplining: ppsloop derives its 200 MHz measurement
    // clock from the board's 40 MHz VCTCXO and drives the LTC2630 DAC.
    assign e200_pll_ref_input = (e200_pll_ref_select_axi == 2'd1) ?
                                CLKIN_10MHz : PPS_IN_EXT;
    assign CLKIN_10MHz_REQ = (e200_pll_ref_select_axi == 2'd1);
    assign e200_pll_ref_valid = (e200_pll_ref_select_axi != 2'd2) &&
                                (e200_pll_ref_is_10mhz || e200_pll_ref_is_pps);

    ppsloop #(
        .DEVICE                             ( "LTC2630"                )
    ) u_e200_ppsloop (
        .reset                              ( bus_rst                   ),
        .dac_enbale                         ( 1'b1                      ),
        .dac_manual_mode                    ( e200_pll_ref_select_axi == 2'd2 ),
        .dac_manual_value                   ( e200_pll_manual_dac_axi   ),
        .xoclk                              ( CLK_40MHz_FPGA            ),
        .ppsgps                             ( e200_pll_ref_input        ),
        .ppsext                             ( e200_pll_ref_input        ),
        // 00=PPS, 11=10 MHz, 01=manual. The two external codes also make
        // ppsloop restart acquisition whenever software changes source.
        .refsel                             ( e200_pll_ref_select_axi == 2'd2 ? 2'b01 :
                                              e200_pll_ref_select_axi == 2'd1 ? 2'b11 : 2'b00 ),
        .lpps                               (                           ),
        .is10meg                            ( e200_pll_ref_is_10mhz     ),
        .ispps                              ( e200_pll_ref_is_pps       ),
        .reflck                             ( e200_pll_locked           ),
        .plllck                             ( e200_pll_clock_locked     ),
        .clk_int40                          (                           ),
        .sclk                               ( CLK_40M_DAC_SCLK          ),
        .mosi                               ( CLK_40M_DAC_DIN           ),
        .sync_n                             ( CLK_40M_DAC_nSYNC         ),
        .dac_stable                         ( e200_pll_dac_value        ),
        .dac_dflt                           ( 16'd42580                 )
    );

    // Return the VCTCXO loop status to the AXI/PS domain.
    always @(posedge eth_clk) begin
        if (bus_rst) begin
            e200_pll_locked_meta <= 1'b0;
            e200_pll_locked_eth <= 1'b0;
            e200_pll_ref_valid_meta <= 1'b0;
            e200_pll_ref_valid_eth <= 1'b0;
            e200_pll_ref_is_10mhz_meta <= 1'b0;
            e200_pll_ref_is_10mhz_eth <= 1'b0;
            e200_pll_ref_is_pps_meta <= 1'b0;
            e200_pll_ref_is_pps_eth <= 1'b0;
            e200_pll_dac_value_meta <= 16'd42580;
            e200_pll_dac_value_eth <= 16'd42580;
        end else begin
            e200_pll_locked_meta <= e200_pll_clock_locked &&
                                    e200_pll_ref_valid && e200_pll_locked;
            e200_pll_locked_eth <= e200_pll_locked_meta;
            e200_pll_ref_valid_meta <= e200_pll_clock_locked && e200_pll_ref_valid;
            e200_pll_ref_valid_eth <= e200_pll_ref_valid_meta;
            e200_pll_ref_is_10mhz_meta <= e200_pll_ref_valid &&
                                           e200_pll_ref_is_10mhz;
            e200_pll_ref_is_10mhz_eth <= e200_pll_ref_is_10mhz_meta;
            e200_pll_ref_is_pps_meta <= e200_pll_ref_valid &&
                                        e200_pll_ref_is_pps;
            e200_pll_ref_is_pps_eth <= e200_pll_ref_is_pps_meta;
            e200_pll_dac_value_meta <= e200_pll_dac_value;
            e200_pll_dac_value_eth <= e200_pll_dac_value_meta;
        end
    end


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
        .rx_deepfifo_clear_req              (rx_deepfifo_clear_req      ),
        .channel_enable                     (channel_enable            ),
        .dma_s2mm_pkt_per_burst             (dma_s2mm_pkt_per_burst    ),
        .axi_dma_rst_n                      (ctrl_axi_dma_rst_n       ),
        .tx_samples_per_packet              (tx_samples_per_packet     ),
        .tx_source_sel                      (tx_source_sel             ),
        .ignore_tx_timestamps               (ignore_tx_timestamps      ),
        .tx_dds_freq_ctrl_word              (tx_dds_freq_ctrl_word     ),
        .fc_window                          (fc_window                 ),
        .sync_in                            (sync_in                   ),
        .pps_select                         (                          ),
        .switch_iq                          (                          ),
        .my_ipv4_addr                       (my_ipv4_addr              ),
        .my_eth_addr                        (my_eth_addr               ),
        .dma_rx_bytes_len                   (                          ),
        .dma_rx_start                       (                          ),
        .iq_frame_sor_sel                   (iq_frame_sor_sel          ),
        .replay_len                         (replay_len                ),
        .replay_start                       (replay_start              ),
        .replay_stop                        (replay_stop               ),
        .transfered_len_rply                (transfered_len_rply       ),
        .capture_len                        (capture_len               ),
        .dma_block_size                     (dma_block_size            ),
        .capture_start                      (capture_start             ),
        .dma_is_ready                       (dma_is_ready              ),
        .transfered_len_samp                (transfered_len_samp       ),
        .pll_ref_select                     (e200_pll_ref_select_axi   ),
        .pll_manual_dac                     (e200_pll_manual_dac_axi   ),
        .pll_locked                         (e200_pll_locked_eth       ),
        .pll_ref_valid                      (e200_pll_ref_valid_eth    ),
        .pll_ref_is_10mhz                   (e200_pll_ref_is_10mhz_eth),
        .pll_ref_is_pps                     (e200_pll_ref_is_pps_eth  ),
        .pll_dac_value                      (e200_pll_dac_value_eth    ),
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
    assign dma_mode = (iq_frame_sor_sel == 2'd1);
    assign rx_path_rst = bus_rst | ~ctrl_axi_dma_rst_n | ~internal_dma_rst_n | (|rx_path_rst_shift);
    assign rx_path_rst_n = bus_rst_n & ctrl_axi_dma_rst_n & internal_dma_rst_n & ~(|rx_path_rst_shift);

    // A stream stop must discard the previous RX session, but AXI-MM must not
    // be reset in the middle of a burst.  Block new traffic, wait for the
    // current DDR transaction to finish, then pulse-reset only the RX deepfifo.
    assign rx_deepfifo_clear = |rx_deepfifo_clear_shift;
    assign rx_deepfifo_local_rst = rx_path_rst | rx_deepfifo_clear;
    assign rx_deepfifo_local_rst_n = rx_path_rst_n & ~rx_deepfifo_clear;
    assign rx_deepfifo_session_block = mode_exit | rx_path_rst |
                                       rx_deepfifo_clear_req |
                                       rx_deepfifo_cleanup_pending | rx_deepfifo_clear;

    always @(posedge bus_clk) begin
        if (bus_rst || rx_path_rst) begin
            rx_deepfifo_cleanup_pending <= 1'b0;
            rx_deepfifo_clear_shift <= 6'd0;
            rx_deepfifo_cleanup_timeout <= 16'd0;
        end else begin
            if (rx_deepfifo_clear_shift != 6'd0) begin
                rx_deepfifo_clear_shift <= {1'b0, rx_deepfifo_clear_shift[5:1]};
            end

            if ((mode_exit || rx_deepfifo_clear_req) && !rx_deepfifo_clear) begin
                rx_deepfifo_cleanup_pending <= 1'b1;
                rx_deepfifo_cleanup_timeout <= 16'd0;
            end else if (rx_deepfifo_cleanup_pending) begin
                if (rx_deepfifo_core_idle || (&rx_deepfifo_cleanup_timeout)) begin
                    rx_deepfifo_cleanup_pending <= 1'b0;
                    rx_deepfifo_clear_shift <= 6'h3F;
                    rx_deepfifo_cleanup_timeout <= 16'd0;
                end else begin
                    rx_deepfifo_cleanup_timeout <= rx_deepfifo_cleanup_timeout + 1'b1;
                end
            end
        end
    end

    always @(posedge bus_clk) begin
        if (bus_rst) begin
            dma_mode_d <= 1'b0;
            rx_path_rst_shift <= 4'hF;
        end else begin
            dma_mode_d <= dma_mode;
            if (dma_mode_d ^ dma_mode) begin
                rx_path_rst_shift <= 4'hF;
            end else begin
                rx_path_rst_shift <= {1'b0, rx_path_rst_shift[3:1]};
            end
        end
    end

    resetn_sync_extend #(
        .MIN_LOW_CYCLES                    ( 32                        )
    ) u_internal_dma_rstn_sync (
        .clk                               ( eth_clk                 ),
        .arstn_in                          ( internal_dma_rst_n_raw  ),
        .srstn_out                         ( internal_dma_rst_n      )
    );

    resetn_sync_extend #(
        .MIN_LOW_CYCLES                    ( 32                        )
    ) u_record_replay_dma_rstn_sync (
        .clk                               ( eth_clk                 ),
        .arstn_in                          ( record_replay_dma_rst_n_raw),
        .srstn_out                         ( record_replay_dma_rst_n   )
    );

    tx_dac0_replay_mux u_tx_dac0_replay_mux (
        .clk                                ( radio_clk                   ),
        .rst                                ( radio_rst | ~record_replay_dma_rst_n),
        .replay_start                       ( replay_start                ),
        .replay_stop                        ( replay_stop                 ),
        .replay_i                           ( replay_sample_i             ),
        .replay_q                           ( replay_sample_q             ),
        .replay_valid                       ( replay_sample_valid         ),
        .uoe_i                              ( ch0_dac_i                   ),
        .uoe_q                              ( ch0_dac_q                   ),
        .uoe_valid                          ( ch0_dac_valid               ),
        .tx_i                               ( tx_dac0_i                   ),
        .tx_q                               ( tx_dac0_q                   ),
        .tx_valid                           ( tx_dac_valid                )
    );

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
        .sample_tx_ext_i0(tx_dac0_i),
        .sample_tx_ext_q0(tx_dac0_q),
        .sample_tx_ext_i1(ch1_dac_i),
        .sample_tx_ext_q1(ch1_dac_q),
        .sample_tx_ext_valid(tx_dac_valid)
    );

    // ch0_dac_valid is produced by the TX deframer/upack chain, following the
    // E100 semantics: it marks valid IQ samples parsed from host packets.
    assign ch0_dac_ready = dac_valid_i0;

    axi_sample_buffer_v1_0 #(
        .C_M00_AXI_TARGET_SLAVE_BASE_ADDR   ( RECORD_REPLAY_DDR_BASE      ),
        .C_M00_AXI_BURST_LEN                ( 256                          ),
        .C_M00_AXI_ID_WIDTH                 ( 3                           ),
        .C_M00_AXI_ADDR_WIDTH               ( 32                          ),
        .C_M00_AXI_DATA_WIDTH               ( 64                          ),
        .C_M00_AXI_AWUSER_WIDTH             ( 1                           ),
        .C_M00_AXI_ARUSER_WIDTH             ( 1                           ),
        .C_M00_AXI_WUSER_WIDTH              ( 1                           ),
        .C_M00_AXI_RUSER_WIDTH              ( 1                           ),
        .C_M00_AXI_BUSER_WIDTH              ( 1                           )
    ) u_axi_sample_buffer (
        .radio_clk                          ( radio_clk                   ),
        .radio_rst                          ( ~record_replay_dma_rst_n    ),
        .sample_valid                       ( sample_ext_valid            ),
        .sample_i                           ( sample_ext_i                ),
        .sample_q                           ( sample_ext_q                ),
        .capture_len                        ( capture_len                 ),
        .dma_block_size                     ( dma_block_size              ),
        .capture_start                      ( capture_start               ),
        .dma_is_ready                       ( dma_is_ready                ),
        .transfered_len                     ( transfered_len_samp         ),
        .dma_clk                            ( bus_clk                     ),
        .dma_rst_n                          ( record_replay_dma_rst_n     ),
        .dma_tready                         ( axis_record_rx_tready       ),
        .dma_tvalid                         ( axis_record_rx_tvalid       ),
        .dma_tdata                          ( axis_record_rx_tdata        ),
        .dma_tkeep                          ( axis_record_rx_tkeep        ),
        .dma_tlast                          ( axis_record_rx_tlast        ),
        .m00_axi_aclk                       ( bus_clk                     ),
        .m00_axi_aresetn                    ( record_replay_dma_rst_n     ),
        .m00_axi_awid                       ( m_axi_record_awid           ),
        .m00_axi_awaddr                     ( m_axi_record_awaddr         ),
        .m00_axi_awlen                      ( m_axi_record_awlen          ),
        .m00_axi_awsize                     ( m_axi_record_awsize         ),
        .m00_axi_awburst                    ( m_axi_record_awburst        ),
        .m00_axi_awlock                     ( m_axi_record_awlock         ),
        .m00_axi_awcache                    ( m_axi_record_awcache        ),
        .m00_axi_awprot                     ( m_axi_record_awprot         ),
        .m00_axi_awqos                      ( m_axi_record_awqos          ),
        .m00_axi_awuser                     (                             ),
        .m00_axi_awvalid                    ( m_axi_record_awvalid        ),
        .m00_axi_awready                    ( m_axi_record_awready        ),
        .m00_axi_wdata                      ( m_axi_record_wdata          ),
        .m00_axi_wstrb                      ( m_axi_record_wstrb          ),
        .m00_axi_wlast                      ( m_axi_record_wlast          ),
        .m00_axi_wuser                      (                             ),
        .m00_axi_wvalid                     ( m_axi_record_wvalid         ),
        .m00_axi_wready                     ( m_axi_record_wready         ),
        .m00_axi_bid                        ( m_axi_record_bid            ),
        .m00_axi_bresp                      ( m_axi_record_bresp          ),
        .m00_axi_buser                      ( 1'b0                        ),
        .m00_axi_bvalid                     ( m_axi_record_bvalid         ),
        .m00_axi_bready                     ( m_axi_record_bready         ),
        .m00_axi_arid                       ( m_axi_record_arid           ),
        .m00_axi_araddr                     ( m_axi_record_araddr         ),
        .m00_axi_arlen                      ( m_axi_record_arlen          ),
        .m00_axi_arsize                     ( m_axi_record_arsize         ),
        .m00_axi_arburst                    ( m_axi_record_arburst        ),
        .m00_axi_arlock                     ( m_axi_record_arlock         ),
        .m00_axi_arcache                    ( m_axi_record_arcache        ),
        .m00_axi_arprot                     ( m_axi_record_arprot         ),
        .m00_axi_arqos                      ( m_axi_record_arqos          ),
        .m00_axi_aruser                     (                             ),
        .m00_axi_arvalid                    ( m_axi_record_arvalid        ),
        .m00_axi_arready                    ( m_axi_record_arready        ),
        .m00_axi_rid                        ( m_axi_record_rid            ),
        .m00_axi_rdata                      ( m_axi_record_rdata          ),
        .m00_axi_rresp                      ( m_axi_record_rresp          ),
        .m00_axi_rlast                      ( m_axi_record_rlast          ),
        .m00_axi_ruser                      ( 1'b0                        ),
        .m00_axi_rvalid                     ( m_axi_record_rvalid         ),
        .m00_axi_rready                     ( m_axi_record_rready         )
    );

// `ifndef SIMULATION
//     wire [255:0] probe0;
//     assign probe0 = {
//         3'd0,
//         radio_rst,
//         bus_rst,
//         m_axi_record_bready,
//         m_axi_record_bvalid,
//         m_axi_record_bresp,
//         m_axi_record_wready,
//         m_axi_record_wvalid,
//         m_axi_record_wlast,
//         m_axi_record_wdata,
//         m_axi_record_awready,
//         m_axi_record_awvalid,
//         m_axi_record_awlen,
//         m_axi_record_awaddr,
//         axis_record_rx_tready,
//         axis_record_rx_tvalid,
//         axis_record_rx_tlast,
//         axis_record_rx_tkeep,
//         axis_record_rx_tdata,
//         transfered_len_samp,
//         dma_block_size,
//         capture_len,
//         dma_is_ready,
//         capture_start,
//         sample_ext_valid,
//         sample_ext_q,
//         sample_ext_i
//     };

//     ila_0 u_ila_record (
//         .clk(bus_clk),
//         .probe0(probe0)
//     );
// `endif

    axi_replay_sample_v1_0 #(
        .C_M00_AXI_TARGET_SLAVE_BASE_ADDR   ( RECORD_REPLAY_DDR_BASE      ),
        .C_M00_AXI_BURST_LEN                ( 256                          ),
        .C_M00_AXI_ID_WIDTH                 ( 3                           ),
        .C_M00_AXI_ADDR_WIDTH               ( 32                          ),
        .C_M00_AXI_DATA_WIDTH               ( 64                          ),
        .C_M00_AXI_AWUSER_WIDTH             ( 1                           ),
        .C_M00_AXI_ARUSER_WIDTH             ( 1                           ),
        .C_M00_AXI_WUSER_WIDTH              ( 1                           ),
        .C_M00_AXI_RUSER_WIDTH              ( 1                           ),
        .C_M00_AXI_BUSER_WIDTH              ( 1                           )
    ) u_axi_replay_sample (
        .dma_clk                            ( bus_clk                     ),
        .dma_tready                         ( axis_replay_tx_tready       ),
        .dma_tvalid                         ( axis_replay_tx_tvalid       ),
        .dma_tlast                          ( axis_replay_tx_tlast        ),
        .dma_tdata                          ( axis_replay_tx_tdata        ),
        .dma_tkeep                          ( axis_replay_tx_tkeep        ),
        .radio_clk                          ( radio_clk                   ),
        .radio_rst                          ( ~record_replay_dma_rst_n    ),
        .tx_i0                              ( replay_sample_i             ),
        .tx_q0                              ( replay_sample_q             ),
        .tx_valid                           ( replay_sample_valid         ),
        .replay_len                         ( replay_len                  ),
        .replay_start                       ( replay_start                ),
        .replay_stop                        ( replay_stop                 ),
        .transfered_len                     ( transfered_len_rply         ),
        .m00_axi_aclk                       ( bus_clk                     ),
        .m00_axi_aresetn                    ( record_replay_dma_rst_n     ),
        .m00_axi_awid                       ( m_axi_replay_awid           ),
        .m00_axi_awaddr                     ( m_axi_replay_awaddr         ),
        .m00_axi_awlen                      ( m_axi_replay_awlen          ),
        .m00_axi_awsize                     ( m_axi_replay_awsize         ),
        .m00_axi_awburst                    ( m_axi_replay_awburst        ),
        .m00_axi_awlock                     ( m_axi_replay_awlock         ),
        .m00_axi_awcache                    ( m_axi_replay_awcache        ),
        .m00_axi_awprot                     ( m_axi_replay_awprot         ),
        .m00_axi_awqos                      ( m_axi_replay_awqos          ),
        .m00_axi_awuser                     (                             ),
        .m00_axi_awvalid                    ( m_axi_replay_awvalid        ),
        .m00_axi_awready                    ( m_axi_replay_awready        ),
        .m00_axi_wdata                      ( m_axi_replay_wdata          ),
        .m00_axi_wstrb                      ( m_axi_replay_wstrb          ),
        .m00_axi_wlast                      ( m_axi_replay_wlast          ),
        .m00_axi_wuser                      (                             ),
        .m00_axi_wvalid                     ( m_axi_replay_wvalid         ),
        .m00_axi_wready                     ( m_axi_replay_wready         ),
        .m00_axi_bid                        ( m_axi_replay_bid            ),
        .m00_axi_bresp                      ( m_axi_replay_bresp          ),
        .m00_axi_buser                      ( 1'b0                        ),
        .m00_axi_bvalid                     ( m_axi_replay_bvalid         ),
        .m00_axi_bready                     ( m_axi_replay_bready         ),
        .m00_axi_arid                       ( m_axi_replay_arid           ),
        .m00_axi_araddr                     ( m_axi_replay_araddr         ),
        .m00_axi_arlen                      ( m_axi_replay_arlen          ),
        .m00_axi_arsize                     ( m_axi_replay_arsize         ),
        .m00_axi_arburst                    ( m_axi_replay_arburst        ),
        .m00_axi_arlock                     ( m_axi_replay_arlock         ),
        .m00_axi_arcache                    ( m_axi_replay_arcache        ),
        .m00_axi_arprot                     ( m_axi_replay_arprot         ),
        .m00_axi_arqos                      ( m_axi_replay_arqos          ),
        .m00_axi_aruser                     (                             ),
        .m00_axi_arvalid                    ( m_axi_replay_arvalid        ),
        .m00_axi_arready                    ( m_axi_replay_arready        ),
        .m00_axi_rid                        ( m_axi_replay_rid            ),
        .m00_axi_rdata                      ( m_axi_replay_rdata          ),
        .m00_axi_rresp                      ( m_axi_replay_rresp          ),
        .m00_axi_rlast                      ( m_axi_replay_rlast          ),
        .m00_axi_ruser                      ( 1'b0                        ),
        .m00_axi_rvalid                     ( m_axi_replay_rvalid         ),
        .m00_axi_rready                     ( m_axi_replay_rready         )
    );

    assign iq_frame_tx_tdata = tx_tdata;
    assign iq_frame_tx_tlast = tx_tlast;
    assign iq_frame_tx_tvalid = tx_tvalid;
    assign tx_tready = iq_frame_tx_tready;

    assign iq_frame_rx_tready = dma_mode ? 1'b0 : rx_iq_tready;
    assign iq_frame_dma_rx_tready = dma_mode ? rx_iq_tready : 1'b0;
    assign rx_iq_tdata = dma_mode ? iq_frame_dma_rx_tdata : iq_frame_rx_tdata;
    assign rx_iq_tlast = dma_mode ? iq_frame_dma_rx_tlast : iq_frame_rx_tlast;
    assign rx_iq_tvalid = dma_mode ? iq_frame_dma_rx_tvalid : iq_frame_rx_tvalid;
    assign rx_iq_tready = rx_deepfifo_input_ready & ~rx_deepfifo_session_block;

    assign internal_rx_dma_valid = dma_mode & rx_path_rst_n & ~rx_deepfifo_session_block &
                                   rx_deepfifo_tvalid & (internal_rx_hold_count == 5'd0);
    assign internal_rx_dma_ready = internal_rx_tready & (internal_rx_hold_count == 5'd0);
    assign internal_rx_dma_fire = internal_rx_dma_valid & internal_rx_tready;

    assign internal_rx_tdata = rx_deepfifo_tdata;
    assign internal_rx_tkeep = internal_rx_dma_valid ? 8'hFF : 8'h00;
    assign internal_rx_tlast = internal_rx_dma_valid & rx_deepfifo_tlast;
    assign internal_rx_tvalid = internal_rx_dma_valid;
    assign rx_deepfifo_tready = dma_mode ? internal_rx_dma_ready : rx_uoe_deepfifo_tready;

    always @(posedge bus_clk) begin
        if (bus_rst || rx_path_rst || !dma_mode) begin
            internal_rx_hold_count <= 5'd0;
        end else if (internal_rx_dma_fire && rx_deepfifo_tlast) begin
            internal_rx_hold_count <= 5'd16;
        end else if (internal_rx_hold_count != 5'd0) begin
            internal_rx_hold_count <= internal_rx_hold_count - 1'b1;
        end
    end

    always @(posedge bus_clk) begin
        if (bus_rst || rx_path_rst || rx_deepfifo_clear) begin
            rx_deepfifo_pause <= 1'b0;
        end else if (rx_deepfifo_buffer_used >= RX_DEEPFIFO_PACKET_PAUSE_HIGH) begin
            rx_deepfifo_pause <= 1'b1;
        end else if (rx_deepfifo_buffer_used <= RX_DEEPFIFO_PAUSE_LOW) begin
            rx_deepfifo_pause <= 1'b0;
        end
    end

// `ifndef SIMULATION
//     wire [255:0] probe0;
//     assign probe0 = {
//         iq_frame_dma_rx_tdata,             // [255:192] DMA framer output data
//         rx_deepfifo_tdata,                 // [191:128] RX deepfifo output data
//         internal_rx_tdata,                 // [127:64]  AXI DMA S2MM input data
//         rx_deepfifo_buffer_used,           // [63:32]   RX deepfifo DDR usage
//         internal_rx_hold_count,            // [31:27]
//         channel_enable[2:0],               // [26:24]
//         rx_mode,                           // [23:22]
//         rx_mode_strobe,                    // [21]
//         mode_exit,                         // [20]
//         stream_start,                      // [19]
//         capture_one_block,                 // [18]
//         rx_deepfifo_pause,                 // [17]
//         bus_rst_n,                         // [16]
//         bus_rst,                           // [15]
//         rx_path_rst,                       // [14]
//         internal_dma_rst_n,                // [13]
//         dma_mode,                          // [12]
//         iq_frame_dma_rx_tvalid,            // [11]
//         iq_frame_dma_rx_tready,            // [10]
//         iq_frame_dma_rx_tlast,             // [9]
//         rx_iq_tvalid,                      // [8]
//         rx_iq_tready,                      // [7]
//         rx_iq_tlast,                       // [6]
//         rx_deepfifo_tvalid,                // [5]
//         rx_deepfifo_tready,                // [4]
//         rx_deepfifo_tlast,                 // [3]
//         internal_rx_tvalid,                // [2]
//         internal_rx_tready,                // [1]
//         internal_rx_tlast                  // [0]
//     };

//     ila_0 u_ila_internal_dma_rx (
//         .clk(bus_clk),
//         .probe0(probe0)
//     );
// `endif

    iq_framework_wrapper u_iq_framework_wrapper(
        .radio_clk                          (radio_clk                 ),
        .bus_clk                            (bus_clk                   ), 
        .radio_rst                          (radio_rst                 ),
        .clear                              (1'b0                      ),
        .pps                                (1'b0                      ),
        .ch0_adc_i                          (sample_ext_i              ),
        .ch0_adc_q                          (sample_ext_q              ),

        .ch0_adc_valid                      (sample_ext_valid          ),
        .ch1_adc_i                          (sample_ext_i1             ),
        .ch1_adc_q                          (sample_ext_q1             ),
        .ch1_adc_valid                      (sample_ext_valid          ),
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
        .rx_packet_pause_b                  (rx_deepfifo_pause | rx_deepfifo_session_block),
        .dma_mode_b                         (dma_mode                  ),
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
        .tx_late_event_b                    (tx_late_event             ),
        .tx_seq_error_event_b               (tx_seq_error_event        ),
        .tx_underrun_event_b                (tx_underrun_event         ),
        .tx_eob_ack_event_b                 (tx_eob_ack_event          ),
        .tx_late_event_time_b               (tx_late_event_time       ),
        .tx_seq_error_event_time_b          (tx_seq_error_event_time  ),
        .tx_underrun_event_time_b           (tx_underrun_event_time   ),
        .tx_eob_ack_event_time_b            (tx_eob_ack_event_time    ),

        .user_bus_clk                       (bus_clk                   ),
        .user_bus_rst                       (bus_rst                   ),
        .user_bus_rx_tdata                  (iq_frame_rx_tdata         ),
        .user_bus_rx_tkeep                  (iq_frame_rx_tkeep         ),
        .user_bus_rx_tlast                  (iq_frame_rx_tlast         ),
        .user_bus_rx_tready                 (iq_frame_rx_tready        ),
        .user_bus_rx_tvalid                 (iq_frame_rx_tvalid        ),
        .user_bus_dma_rx_tdata              (iq_frame_dma_rx_tdata     ),
        .user_bus_dma_rx_tkeep              (iq_frame_dma_rx_tkeep     ),
        .user_bus_dma_rx_tlast              (iq_frame_dma_rx_tlast     ),
        .user_bus_dma_rx_tready             (iq_frame_dma_rx_tready    ),
        .user_bus_dma_rx_tvalid             (iq_frame_dma_rx_tvalid    ),
        .user_bus_tx_tdata                  (iq_frame_tx_tdata         ),
        .user_bus_tx_tkeep                  (8'hff                     ),
        .user_bus_tx_tlast                  (iq_frame_tx_tlast         ),
        .user_bus_tx_tready                 (iq_frame_tx_tready        ),
        .user_bus_tx_tvalid                 (iq_frame_tx_tvalid        ) 
    );

    axi_mux#(
        .PRIO                               (1                         ),
        .WIDTH                              (64                        ),
        .PRE_FIFO_SIZE                      (6                         ),
        .SIZE                               (2                         ) 
    )u_axi_mux(
        .clk                                (bus_clk                   ),
        .reset                              (bus_rst                   ),
        .clear                              (1'b0                      ),
        .i_tdata                            ({rx_deepfifo_tdata, fc_tdata}),
        .i_tlast                            ({rx_deepfifo_tlast, fc_tlast}),
        .i_tvalid                           ({rx_deepfifo_tvalid & ~dma_mode & ~rx_deepfifo_session_block, fc_tvalid}),
        .i_tready                           ({rx_uoe_deepfifo_tready, fc_tready}),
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
        .tx_late_event                      (tx_late_event             ),
        .tx_seq_error_event                 (tx_seq_error_event        ),
        .tx_underrun_event                  (tx_underrun_event         ),
        .tx_eob_ack_event                   (tx_eob_ack_event          ),
        .tx_late_event_time                 (tx_late_event_time        ),
        .tx_seq_error_event_time            (tx_seq_error_event_time   ),
        .tx_underrun_event_time             (tx_underrun_event_time    ),
        .tx_eob_ack_event_time              (tx_eob_ack_event_time     ),
        .fc_tdata                           (fc_tdata                  ),
        .fc_tvalid                          (fc_tvalid                 ),
        .fc_tlast                           (fc_tlast                  ),
        .fc_tready                          (fc_tready                 ) 
    );

`ifndef SIMULATION
    // RX stream/deepfifo diagnostic probe.  Capture on rx_deepfifo_pause == 1
    // after the stream stalls; the mapping keeps all AXI-MM handshakes and
    // both sides of the AXI-stream path in one bus-clock-domain trace.
    wire [255:0] probe0;
    assign probe0 = {
        rx_deepfifo_tdata,                  // [255:192]
        rx_deepfifo_buffer_used,            // [191:160]
        m_axi_vfifo_rx_awaddr,              // [159:128]
        m_axi_vfifo_rx_araddr,              // [127:96]
        rx_deepfifo_pre_wr_count,           // [95:87]
        rx_deepfifo_post_rd_count,          // [86:78]
        internal_rx_hold_count,             // [77:73]
        rx_deepfifo_debug_status,           // [72:57]
        rx_mode,                            // [56:55]
        channel_enable[2:0],                // [54:52]
        m_axi_vfifo_rx_bresp,               // [51:50]
        m_axi_vfifo_rx_rresp,               // [49:48]
        bus_rst,                            // [47]
        bus_rst_n,                          // [46]
        rx_path_rst,                        // [45]
        rx_path_rst_n,                      // [44]
        dma_mode,                           // [43]
        rx_deepfifo_pause,                  // [42]
        mode_exit,                          // [41]
        stream_start,                       // [40]
        rx_mode_strobe,                     // [39]
        capture_one_block,                  // [38]
        rx_iq_tvalid,                       // [37]
        rx_iq_tready,                       // [36]
        rx_iq_tlast,                        // [35]
        rx_deepfifo_tvalid,                 // [34]
        rx_deepfifo_tready,                 // [33]
        rx_deepfifo_tlast,                  // [32]
        rx_tvalid,                          // [31]
        rx_tready,                          // [30]
        rx_tlast,                           // [29]
        rx_v2x_tvalid,                      // [28]
        rx_v2x_tready,                      // [27]
        rx_v2x_tlast,                       // [26]
        iq_frame_rx_tvalid,                 // [25]
        iq_frame_rx_tready,                 // [24]
        iq_frame_rx_tlast,                  // [23]
        fc_tvalid,                          // [22]
        fc_tready,                          // [21]
        fc_tlast,                           // [20]
        m_axi_vfifo_rx_awvalid,             // [19]
        m_axi_vfifo_rx_awready,             // [18]
        m_axi_vfifo_rx_wvalid,              // [17]
        m_axi_vfifo_rx_wready,              // [16]
        m_axi_vfifo_rx_wlast,               // [15]
        m_axi_vfifo_rx_bvalid,              // [14]
        m_axi_vfifo_rx_bready,              // [13]
        m_axi_vfifo_rx_arvalid,             // [12]
        m_axi_vfifo_rx_arready,             // [11]
        m_axi_vfifo_rx_rvalid,              // [10]
        m_axi_vfifo_rx_rready,              // [9]
        m_axi_vfifo_rx_rlast,               // [8]
        internal_rx_tvalid,                 // [7]
        internal_rx_tready,                 // [6]
        internal_rx_tlast,                  // [5]
        rx_deepfifo_cleanup_pending,        // [4]
        rx_deepfifo_clear,                  // [3]
        rx_deepfifo_session_block,          // [2]
        rx_uoe_deepfifo_tready,             // [1]
        eth_rx_rst_n                        // [0]
    };

    ila_0 u_ila_uoe_rx_deepfifo (
        .clk(bus_clk),
        .probe0(probe0)
    );
`endif

// `ifndef SIMULATION
//     generate
//         if (1) begin : gen_ila_uoe_rx_path
//             ila_0 u_ila_uoe_rx_path (
//                 .clk(bus_clk),
//                 .probe0({
//                     eth_rx_rst_n,
//                     capture_one_block,
//                     rx_mode_strobe,
//                     mode_exit,
//                     stream_start,
//                     bus_rst,
//                     fc_tdata[7:0],
//                     buffer_used[15:0],
//                     rx_v2x_tuser,
//                     v2x_tready_x,
//                     v2x_tvalid_x,
//                     v2x_tlast_x,
//                     rx_v2x_tready,
//                     rx_v2x_tvalid,
//                     rx_v2x_tlast,
//                     rx_tready,
//                     rx_tvalid,
//                     rx_tlast,
//                     rx_iq_tready,
//                     rx_iq_tvalid,
//                     rx_iq_tlast,
//                     iq_frame_rx_tready,
//                     iq_frame_rx_tvalid,
//                     iq_frame_rx_tlast,
//                     fc_tready,
//                     fc_tvalid,
//                     fc_tlast,
//                     rx_v2x_tdata,
//                     rx_tdata,
//                     iq_frame_rx_tdata
//                 })
//             );
//         end
//     endgenerate
// `endif

    //====================================================
    //deepfifo
    //====================================================
    deepfifo_module # (
        .log2_ram_size_addr                 (22                        ),
        .RAM_SIZE_BYTES                     (TX_DEEPFIFO_SIZE_BYTES    ),
        .log2_fifo_words                    (9                         ),
        .fifo_pre_threshold                 (256                       ),
        .fifo_post_threshold                (128                       ),
        .FIFO_DATA_WIDTH                    (64                        ),
        .INPUT_PAUSE_ENABLE                 (0                         ),
        .INPUT_PAUSE_LEVEL                  (DEEPFIFO_PAUSE_HIGH       ),
        .INPUT_RESUME_LEVEL                 (DEEPFIFO_PAUSE_LOW        ),
        .C_M_AXI_TARGET_SLAVE_BASE_ADDR     (TX_DEEPFIFO_DDR_BASE      ),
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
        .flush_request                      (1'b0                      ),
        .core_idle                          (                          ),
        .debug_status                       (                          ),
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

    deepfifo_module # (
        .log2_ram_size_addr                 (RX_DEEPFIFO_ADDR_WIDTH    ),
        .RAM_SIZE_BYTES                     (RX_DEEPFIFO_SIZE_BYTES    ),
        .log2_fifo_words                    (9                         ),
        .fifo_pre_threshold                 (256                       ),
        .fifo_post_threshold                (128                       ),
        .FIFO_DATA_WIDTH                    (64                        ),
        .VFIFO_PACKET_TYPE                  (16'h5503                  ),
        .VFIFO_PACKET_SID                   (8'hA0                     ),
        .INPUT_PAUSE_ENABLE                 (1                         ),
        .INPUT_PAUSE_LEVEL                  (RX_DEEPFIFO_INPUT_PAUSE_HIGH),
        .INPUT_RESUME_LEVEL                 (RX_DEEPFIFO_PAUSE_LOW     ),
        .C_M_AXI_TARGET_SLAVE_BASE_ADDR     (RX_DEEPFIFO_DDR_BASE      ),
        .C_M_AXI_BURST_LEN                  (256                       ),
        .C_M_AXI_ID_WIDTH                   (1                         ),
        .C_M_AXI_ADDR_WIDTH                 (32                        ),
        .C_M_AXI_DATA_WIDTH                 (64                        ),
        .C_M_AXI_AWUSER_WIDTH               (1                         ),
        .C_M_AXI_ARUSER_WIDTH               (1                         ),
        .C_M_AXI_WUSER_WIDTH                (1                         ),
        .C_M_AXI_RUSER_WIDTH                (1                         ),
        .C_M_AXI_BUSER_WIDTH                (1                         )
        )
    u_rx_deepfifo_module (
        .fifo_clk                           (bus_clk                   ),
        .fifo_rst                           (rx_deepfifo_local_rst     ),
        .fifo_pre_tvalid                    (rx_iq_tvalid & ~rx_deepfifo_session_block),
        .fifo_pre_tready                    (rx_deepfifo_input_ready   ),
        .fifo_pre_tdata                     (rx_iq_tdata               ),
        .fifo_pre_wr_count                  (rx_deepfifo_pre_wr_count  ),
        .fifo_post_tvalid                   (rx_deepfifo_tvalid        ),
        .fifo_post_tready                   (rx_deepfifo_tready & ~rx_deepfifo_session_block),
        .fifo_post_tdata                    (rx_deepfifo_tdata         ),
        .fifo_post_tlast                    (rx_deepfifo_tlast         ),
        .fifo_post_rd_count                 (rx_deepfifo_post_rd_count ),
        .buffer_used                        (rx_deepfifo_buffer_used   ),
        .flush_request                      (rx_deepfifo_session_block ),
        .core_idle                          (rx_deepfifo_core_idle     ),
        .debug_status                       (rx_deepfifo_debug_status  ),
        .M_AXI_ACLK                         (bus_clk                   ),
        .M_AXI_ARESETN                      (rx_deepfifo_local_rst_n   ),
        .M_AXI_AWID                         (                          ),
        .M_AXI_AWADDR                       (m_axi_vfifo_rx_awaddr     ),
        .M_AXI_AWLEN                        (m_axi_vfifo_rx_awlen      ),
        .M_AXI_AWSIZE                       (m_axi_vfifo_rx_awsize     ),
        .M_AXI_AWBURST                      (m_axi_vfifo_rx_awburst    ),
        .M_AXI_AWLOCK                       (m_axi_vfifo_rx_awlock     ),
        .M_AXI_AWCACHE                      (m_axi_vfifo_rx_awcache    ),
        .M_AXI_AWPROT                       (m_axi_vfifo_rx_awprot     ),
        .M_AXI_AWQOS                        (m_axi_vfifo_rx_awqos      ),
        .M_AXI_AWUSER                       (                          ),
        .M_AXI_AWVALID                      (m_axi_vfifo_rx_awvalid    ),
        .M_AXI_AWREADY                      (m_axi_vfifo_rx_awready    ),
        .M_AXI_WDATA                        (m_axi_vfifo_rx_wdata      ),
        .M_AXI_WSTRB                        (m_axi_vfifo_rx_wstrb      ),
        .M_AXI_WLAST                        (m_axi_vfifo_rx_wlast      ),
        .M_AXI_WUSER                        (                          ),
        .M_AXI_WVALID                       (m_axi_vfifo_rx_wvalid     ),
        .M_AXI_WREADY                       (m_axi_vfifo_rx_wready     ),
        .M_AXI_BID                          (1'b0                      ),
        .M_AXI_BRESP                        (m_axi_vfifo_rx_bresp      ),
        .M_AXI_BUSER                        (1'b0                      ),
        .M_AXI_BVALID                       (m_axi_vfifo_rx_bvalid     ),
        .M_AXI_BREADY                       (m_axi_vfifo_rx_bready     ),
        .M_AXI_ARID                         (                          ),
        .M_AXI_ARADDR                       (m_axi_vfifo_rx_araddr     ),
        .M_AXI_ARLEN                        (m_axi_vfifo_rx_arlen      ),
        .M_AXI_ARSIZE                       (m_axi_vfifo_rx_arsize     ),
        .M_AXI_ARBURST                      (m_axi_vfifo_rx_arburst    ),
        .M_AXI_ARLOCK                       (m_axi_vfifo_rx_arlock     ),
        .M_AXI_ARCACHE                      (m_axi_vfifo_rx_arcache    ),
        .M_AXI_ARPROT                       (m_axi_vfifo_rx_arprot     ),
        .M_AXI_ARQOS                        (m_axi_vfifo_rx_arqos      ),
        .M_AXI_ARUSER                       (                          ),
        .M_AXI_ARVALID                      (m_axi_vfifo_rx_arvalid    ),
        .M_AXI_ARREADY                      (m_axi_vfifo_rx_arready    ),
        .M_AXI_RID                          (1'b0                      ),
        .M_AXI_RDATA                        (m_axi_vfifo_rx_rdata      ),
        .M_AXI_RRESP                        (m_axi_vfifo_rx_rresp      ),
        .M_AXI_RLAST                        (m_axi_vfifo_rx_rlast      ),
        .M_AXI_RUSER                        (1'b0                      ),
        .M_AXI_RVALID                       (m_axi_vfifo_rx_rvalid     ),
        .M_AXI_RREADY                       (m_axi_vfifo_rx_rready     )
    );

// `ifndef SIMULATION
//     wire [255:0] probe0;
//     // [63:0] tx2vfifo_tdata, [80:64] tx2vfifo control,
//     // [147:81] deepfifo output, [179:148] buffer_used,
//     // [191:180] AXI handshake, [255:192] AXI address/len/reset.
//     assign probe0 = {
//         12'd0,
//         bus_rst_n,
//         bus_rst,
//         m_axi_vfifo_us5_arlen,
//         m_axi_vfifo_us5_awlen,
//         m_axi_vfifo_us5_araddr[15:0],
//         m_axi_vfifo_us5_awaddr[15:0],
//         m_axi_vfifo_us5_rlast,
//         m_axi_vfifo_us5_rready,
//         m_axi_vfifo_us5_rvalid,
//         m_axi_vfifo_us5_arready,
//         m_axi_vfifo_us5_arvalid,
//         m_axi_vfifo_us5_bready,
//         m_axi_vfifo_us5_bvalid,
//         m_axi_vfifo_us5_wlast,
//         m_axi_vfifo_us5_wready,
//         m_axi_vfifo_us5_wvalid,
//         m_axi_vfifo_us5_awready,
//         m_axi_vfifo_us5_awvalid,
//         buffer_used,
//         tx_tready,
//         tx_tvalid,
//         tx_tlast,
//         tx_tdata,
//         tx2vfifo_tready,
//         tx2vfifo_tvalid,
//         tx2vfifo_tlast,
//         tx2vfifo_tuser,
//         tx2vfifo_tdata
//     };

//     ila_0 u_ila_tx_bus (
//         .clk(bus_clk),
//         .probe0(probe0)
//     );
// `endif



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
        .txc_x2e_tready  ( txc_x2e_tready  ),
        .my_eth_addr     ( my_eth_addr     ),
        .my_ipv4_addr    ( my_ipv4_addr    )
    );

    


    // bus_clk is currently tied to eth_clk, so the UOE transport and packet
    // processing path are in one clock domain. Keep this path direct and leave
    // clock crossings only at the radio_clk/user_bus_clk boundary.
    assign tx2vfifo_tdata  = dma_mode ? internal_tx_tdata : x2v_tdata_x;
    assign tx2vfifo_tuser  = dma_mode ? 1'b0 : x2v_tuser_x;
    assign tx2vfifo_tlast  = dma_mode ? internal_tx_tlast : x2v_tlast_x;
    assign tx2vfifo_tvalid = dma_mode ? internal_tx_tvalid : x2v_tvalid_x;
    assign x2v_tready_x    = dma_mode ? 1'b0 : tx2vfifo_tready;
    assign internal_tx_tready = dma_mode ? tx2vfifo_tready : 1'b0;

    assign v2x_tdata_x     = rx_v2x_tdata;
    assign v2x_tuser_x     = rx_v2x_tuser;
    assign v2x_tlast_x     = rx_v2x_tlast;
    assign v2x_tvalid_x    = rx_v2x_tvalid;
    assign rx_v2x_tready   = v2x_tready_x;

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
        .FCLK_RESET1_N     (                  ),
        .internal_dma_rst_n (internal_dma_rst_n_raw),
        .record_replay_dma_rst_n (record_replay_dma_rst_n_raw),
        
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

        // .m_axis_dac_tdata   ( m_axis_dac_tdata  ),
        // .m_axis_dac_tdest   ( m_axis_dac_tdest  ),
        // .m_axis_dac_tid     ( m_axis_dac_tid    ),
        // .m_axis_dac_tkeep   ( m_axis_dac_tkeep  ),
        // .m_axis_dac_tlast   ( m_axis_dac_tlast  ),
        // .m_axis_dac_tready  ( m_axis_dac_tready ),
        // .m_axis_dac_tstrb   ( m_axis_dac_tstrb  ),
        // .m_axis_dac_tuser   ( m_axis_dac_tuser  ),
        // .m_axis_dac_tvalid  ( m_axis_dac_tvalid ),

        // .s_axis_adc_tdata   ( s_axis_adc_tdata  ),
        // .s_axis_adc_tdest   ( s_axis_adc_tdest  ),
        // .s_axis_adc_tid     ( s_axis_adc_tid    ),
        // .s_axis_adc_tkeep   ( s_axis_adc_tkeep  ),
        // .s_axis_adc_tlast   ( s_axis_adc_tlast  ),
        // .s_axis_adc_tready  ( s_axis_adc_tready ),
        // .s_axis_adc_tstrb   ( s_axis_adc_tstrb  ),
        // .s_axis_adc_tuser   ( s_axis_adc_tuser  ),
        // .s_axis_adc_tvalid  ( s_axis_adc_tvalid ),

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

        // PS DMA stream paths for record/replay IQ data
        .axis_record_rx_tdata   (axis_record_rx_tdata   ),
        .axis_record_rx_tkeep   (axis_record_rx_tkeep   ),
        .axis_record_rx_tlast   (axis_record_rx_tlast   ),
        .axis_record_rx_tready  (axis_record_rx_tready  ),
        .axis_record_rx_tvalid  (axis_record_rx_tvalid  ),
        .axis_replay_tx_tdata   (axis_replay_tx_tdata   ),
        .axis_replay_tx_tkeep   (axis_replay_tx_tkeep   ),
        .axis_replay_tx_tlast   (axis_replay_tx_tlast   ),
        .axis_replay_tx_tready  (axis_replay_tx_tready  ),
        .axis_replay_tx_tvalid  (axis_replay_tx_tvalid  ),
        .internal_rx_tdata      (internal_rx_tdata      ),
        .internal_rx_tkeep      (internal_rx_tkeep      ),
        .internal_rx_tlast      (internal_rx_tlast      ),
        .internal_rx_tready     (internal_rx_tready     ),
        .internal_rx_tvalid     (internal_rx_tvalid     ),
        .internal_tx_tdata      (internal_tx_tdata      ),
        .internal_tx_tkeep      (internal_tx_tkeep      ),
        .internal_tx_tlast      (internal_tx_tlast      ),
        .internal_tx_tready     (internal_tx_tready     ),
        .internal_tx_tvalid     (internal_tx_tvalid     ),

        // TX DDR-backed deep FIFO through PS HP AXI port
        .s_axi_vfifo_araddr     (m_axi_vfifo_us5_araddr  ),
        .s_axi_vfifo_arburst    (m_axi_vfifo_us5_arburst ),
        .s_axi_vfifo_arcache    (m_axi_vfifo_us5_arcache ),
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
        .s_axi_vfifo_awlen      (m_axi_vfifo_us5_awlen   ),
        .s_axi_vfifo_awlock     (m_axi_vfifo_us5_awlock  ),
        .s_axi_vfifo_awprot     (m_axi_vfifo_us5_awprot  ),
        .s_axi_vfifo_awqos      (m_axi_vfifo_us5_awqos   ),
        .s_axi_vfifo_awready    (m_axi_vfifo_us5_awready ),
        .s_axi_vfifo_awsize     (m_axi_vfifo_us5_awsize  ),
        .s_axi_vfifo_awvalid    (m_axi_vfifo_us5_awvalid ),
        .s_axi_vfifo_bready     (m_axi_vfifo_us5_bready  ),
        .s_axi_vfifo_bresp      (m_axi_vfifo_us5_bresp   ),
        .s_axi_vfifo_bvalid     (m_axi_vfifo_us5_bvalid  ),
        .s_axi_vfifo_rdata      (m_axi_vfifo_us5_rdata   ),
        .s_axi_vfifo_rlast      (m_axi_vfifo_us5_rlast   ),
        .s_axi_vfifo_rready     (m_axi_vfifo_us5_rready  ),
        .s_axi_vfifo_rresp      (m_axi_vfifo_us5_rresp   ),
        .s_axi_vfifo_rvalid     (m_axi_vfifo_us5_rvalid  ),
        .s_axi_vfifo_wdata      (m_axi_vfifo_us5_wdata   ),
        .s_axi_vfifo_wlast      (m_axi_vfifo_us5_wlast   ),
        .s_axi_vfifo_wready     (m_axi_vfifo_us5_wready  ),
        .s_axi_vfifo_wstrb      (m_axi_vfifo_us5_wstrb   ),
        .s_axi_vfifo_wvalid     (m_axi_vfifo_us5_wvalid  ),

        // RX DDR-backed deep FIFO through PS HP AXI port
        .s_axi_vfifo_rx_araddr  (m_axi_vfifo_rx_araddr   ),
        .s_axi_vfifo_rx_arburst (m_axi_vfifo_rx_arburst  ),
        .s_axi_vfifo_rx_arcache (m_axi_vfifo_rx_arcache  ),
        .s_axi_vfifo_rx_arlen   (m_axi_vfifo_rx_arlen    ),
        .s_axi_vfifo_rx_arlock  (m_axi_vfifo_rx_arlock   ),
        .s_axi_vfifo_rx_arprot  (m_axi_vfifo_rx_arprot   ),
        .s_axi_vfifo_rx_arqos   (m_axi_vfifo_rx_arqos    ),
        .s_axi_vfifo_rx_arready (m_axi_vfifo_rx_arready  ),
        .s_axi_vfifo_rx_arsize  (m_axi_vfifo_rx_arsize   ),
        .s_axi_vfifo_rx_arvalid (m_axi_vfifo_rx_arvalid  ),
        .s_axi_vfifo_rx_awaddr  (m_axi_vfifo_rx_awaddr   ),
        .s_axi_vfifo_rx_awburst (m_axi_vfifo_rx_awburst  ),
        .s_axi_vfifo_rx_awcache (m_axi_vfifo_rx_awcache  ),
        .s_axi_vfifo_rx_awlen   (m_axi_vfifo_rx_awlen    ),
        .s_axi_vfifo_rx_awlock  (m_axi_vfifo_rx_awlock   ),
        .s_axi_vfifo_rx_awprot  (m_axi_vfifo_rx_awprot   ),
        .s_axi_vfifo_rx_awqos   (m_axi_vfifo_rx_awqos    ),
        .s_axi_vfifo_rx_awready (m_axi_vfifo_rx_awready  ),
        .s_axi_vfifo_rx_awsize  (m_axi_vfifo_rx_awsize   ),
        .s_axi_vfifo_rx_awvalid (m_axi_vfifo_rx_awvalid  ),
        .s_axi_vfifo_rx_bready  (m_axi_vfifo_rx_bready   ),
        .s_axi_vfifo_rx_bresp   (m_axi_vfifo_rx_bresp    ),
        .s_axi_vfifo_rx_bvalid  (m_axi_vfifo_rx_bvalid   ),
        .s_axi_vfifo_rx_rdata   (m_axi_vfifo_rx_rdata    ),
        .s_axi_vfifo_rx_rlast   (m_axi_vfifo_rx_rlast    ),
        .s_axi_vfifo_rx_rready  (m_axi_vfifo_rx_rready   ),
        .s_axi_vfifo_rx_rresp   (m_axi_vfifo_rx_rresp    ),
        .s_axi_vfifo_rx_rvalid  (m_axi_vfifo_rx_rvalid   ),
        .s_axi_vfifo_rx_wdata   (m_axi_vfifo_rx_wdata    ),
        .s_axi_vfifo_rx_wlast   (m_axi_vfifo_rx_wlast    ),
        .s_axi_vfifo_rx_wready  (m_axi_vfifo_rx_wready   ),
        .s_axi_vfifo_rx_wstrb   (m_axi_vfifo_rx_wstrb    ),
        .s_axi_vfifo_rx_wvalid  (m_axi_vfifo_rx_wvalid   ),

        .s_record_araddr        (m_axi_record_araddr     ),
        .s_record_arburst       (m_axi_record_arburst    ),
        .s_record_arcache       (m_axi_record_arcache    ),
        .s_record_arid          (m_axi_record_arid       ),
        .s_record_arlen         (m_axi_record_arlen      ),
        .s_record_arlock        (m_axi_record_arlock     ),
        .s_record_arprot        (m_axi_record_arprot     ),
        .s_record_arqos         (m_axi_record_arqos      ),
        .s_record_arready       (m_axi_record_arready    ),
        .s_record_arsize        (m_axi_record_arsize     ),
        .s_record_arvalid       (m_axi_record_arvalid    ),
        .s_record_awaddr        (m_axi_record_awaddr     ),
        .s_record_awburst       (m_axi_record_awburst    ),
        .s_record_awcache       (m_axi_record_awcache    ),
        .s_record_awid          (m_axi_record_awid       ),
        .s_record_awlen         (m_axi_record_awlen      ),
        .s_record_awlock        (m_axi_record_awlock     ),
        .s_record_awprot        (m_axi_record_awprot     ),
        .s_record_awqos         (m_axi_record_awqos      ),
        .s_record_awready       (m_axi_record_awready    ),
        .s_record_awsize        (m_axi_record_awsize     ),
        .s_record_awvalid       (m_axi_record_awvalid    ),
        .s_record_bid           (m_axi_record_bid        ),
        .s_record_bready        (m_axi_record_bready     ),
        .s_record_bresp         (m_axi_record_bresp      ),
        .s_record_bvalid        (m_axi_record_bvalid     ),
        .s_record_rdata         (m_axi_record_rdata      ),
        .s_record_rid           (m_axi_record_rid        ),
        .s_record_rlast         (m_axi_record_rlast      ),
        .s_record_rready        (m_axi_record_rready     ),
        .s_record_rresp         (m_axi_record_rresp      ),
        .s_record_rvalid        (m_axi_record_rvalid     ),
        .s_record_wdata         (m_axi_record_wdata      ),
        .s_record_wlast         (m_axi_record_wlast      ),
        .s_record_wready        (m_axi_record_wready     ),
        .s_record_wstrb         (m_axi_record_wstrb      ),
        .s_record_wvalid        (m_axi_record_wvalid     ),
        .s_replay_araddr        (m_axi_replay_araddr     ),
        .s_replay_arburst       (m_axi_replay_arburst    ),
        .s_replay_arcache       (m_axi_replay_arcache    ),
        .s_replay_arid          (m_axi_replay_arid       ),
        .s_replay_arlen         (m_axi_replay_arlen      ),
        .s_replay_arlock        (m_axi_replay_arlock     ),
        .s_replay_arprot        (m_axi_replay_arprot     ),
        .s_replay_arqos         (m_axi_replay_arqos      ),
        .s_replay_arready       (m_axi_replay_arready    ),
        .s_replay_arsize        (m_axi_replay_arsize     ),
        .s_replay_arvalid       (m_axi_replay_arvalid    ),
        .s_replay_awaddr        (m_axi_replay_awaddr     ),
        .s_replay_awburst       (m_axi_replay_awburst    ),
        .s_replay_awcache       (m_axi_replay_awcache    ),
        .s_replay_awid          (m_axi_replay_awid       ),
        .s_replay_awlen         (m_axi_replay_awlen      ),
        .s_replay_awlock        (m_axi_replay_awlock     ),
        .s_replay_awprot        (m_axi_replay_awprot     ),
        .s_replay_awqos         (m_axi_replay_awqos      ),
        .s_replay_awready       (m_axi_replay_awready    ),
        .s_replay_awsize        (m_axi_replay_awsize     ),
        .s_replay_awvalid       (m_axi_replay_awvalid    ),
        .s_replay_bid           (m_axi_replay_bid        ),
        .s_replay_bready        (m_axi_replay_bready     ),
        .s_replay_bresp         (m_axi_replay_bresp      ),
        .s_replay_bvalid        (m_axi_replay_bvalid     ),
        .s_replay_rdata         (m_axi_replay_rdata      ),
        .s_replay_rid           (m_axi_replay_rid        ),
        .s_replay_rlast         (m_axi_replay_rlast      ),
        .s_replay_rready        (m_axi_replay_rready     ),
        .s_replay_rresp         (m_axi_replay_rresp      ),
        .s_replay_rvalid        (m_axi_replay_rvalid     ),
        .s_replay_wdata         (m_axi_replay_wdata      ),
        .s_replay_wlast         (m_axi_replay_wlast      ),
        .s_replay_wready        (m_axi_replay_wready     ),
        .s_replay_wstrb         (m_axi_replay_wstrb      ),
        .s_replay_wvalid        (m_axi_replay_wvalid     ),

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
