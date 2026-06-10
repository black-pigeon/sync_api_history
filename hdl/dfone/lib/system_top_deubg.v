// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : system_top
// Create 	 : 2025-12-26
// Revise 	 : 2025-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
`define SAMPLE_BIG_RECORD_ONLY
// Define SAMPLE_BIG_RECORD_ONLY to keep only center_control_v1_0_S00_AXI,
// sample_big_record, dfone_ps_bd_wrapper and required wiring.
module system_top(
    inout   wire [14:0]     DDR_addr,
    inout   wire [2:0]      DDR_ba,
    inout   wire            DDR_cas_n,
    inout   wire            DDR_ck_n,
    inout   wire            DDR_ck_p,
    inout   wire            DDR_cke,
    inout   wire            DDR_cs_n,
    inout   wire [3:0]      DDR_dm,
    inout   wire [31:0]     DDR_dq,
    inout   wire [3:0]      DDR_dqs_n,
    inout   wire [3:0]      DDR_dqs_p,
    inout   wire            DDR_odt,
    inout   wire            DDR_ras_n,
    inout   wire            DDR_reset_n,
    inout   wire            DDR_we_n,
    inout   wire            FIXED_IO_ddr_vrn,
    inout   wire            FIXED_IO_ddr_vrp,
    inout   wire [53:0]     FIXED_IO_mio,
    inout   wire            FIXED_IO_ps_clk,
    inout   wire            FIXED_IO_ps_porb,
    inout   wire            FIXED_IO_ps_srstb,
    
    input   wire            clk_50m,
    output  wire            pl_led0,
    output  wire            pl_led1,
    output  wire            pl_led2,
    output  wire            pl_led3,
    input   wire            gps_uart_rxd,
    output  wire            gps_uart_txd,
    output  wire            gps_rst_n   ,
    input   wire            gps_pps     ,

    output  wire [11:0]     user_gpio   ,

    output  wire            adf4002_spi_le ,
    output  wire            adf4002_spi_clk ,
    output  wire            adf4002_spi_mosi,
    input   wire            adf4002_mux_out ,
    input   wire            fpga_gclk       ,
    input   wire            clk_ref_raw     ,
    input   wire            pps_in          ,
    output  wire            ref_clk_sel0    ,
    output  wire            ref_clk_sel1    ,

    input   wire            ch0_rx_clk_in_n,
    input   wire            ch0_rx_clk_in_p,
    input   wire [5:0]      ch0_rx_data_in_n,
    input   wire [5:0]      ch0_rx_data_in_p,
    input   wire            ch0_rx_frame_in_n,
    input   wire            ch0_rx_frame_in_p,

    output  wire            ch2_tx_clk_out_n,
    output  wire            ch2_tx_clk_out_p,
    output  wire [5:0]      ch2_tx_data_out_n,
    output  wire [5:0]      ch2_tx_data_out_p,
    output  wire            ch2_tx_frame_out_n,
    output  wire            ch2_tx_frame_out_p,

    input   wire            ch1_rx_clk_in_n,
    input   wire            ch1_rx_clk_in_p,
    input   wire [5:0]      ch1_rx_data_in_n,
    input   wire [5:0]      ch1_rx_data_in_p,
    input   wire            ch1_rx_frame_in_n,
    input   wire            ch1_rx_frame_in_p,

    input   wire            ch2_rx_clk_in_n,
    input   wire            ch2_rx_clk_in_p,
    input   wire [5:0]      ch2_rx_data_in_n,
    input   wire [5:0]      ch2_rx_data_in_p,
    input   wire            ch2_rx_frame_in_n,
    input   wire            ch2_rx_frame_in_p,

    input   wire            ch3_rx_clk_in_n,
    input   wire            ch3_rx_clk_in_p,
    input   wire [5:0]      ch3_rx_data_in_n,
    input   wire [5:0]      ch3_rx_data_in_p,
    input   wire            ch3_rx_frame_in_n,
    input   wire            ch3_rx_frame_in_p,

    output  wire            ch0_enable,
    output  wire            ch0_txnrx,
    output  wire            ch1_enable,
    output  wire            ch1_txnrx,
    output  wire            ch2_enable,
    output  wire            ch2_txnrx,
    output  wire            ch3_enable,
    output  wire            ch3_txnrx,
    inout   wire            ch0_gpio_resetb,
    inout   wire            ch1_gpio_resetb,
    inout   wire            ch2_gpio_resetb,
    inout   wire            ch3_gpio_resetb,
    output  reg             mcs_sync,

    output  wire            trx_sel0,
    output  wire            trx_sel1,
    output  wire            trx_sel2,
    output  wire            trx_sel3,
    output  wire            trx_sel4,
    output  wire            trx_sel5,
    output  wire            trx_sel6,
    output  wire            trx_sel7,
    output  wire            trx_sel8,
    output  wire            tx_pa_en,
    // output  wire            CAL_SW1_SEL1    ,
    // output  wire            CAL_SW1_SEL2    , 

    // output  wire            CAL_SW2_SEL1    ,
    // output  wire            CAL_SW2_SEL2    , 
    // output  wire            CH0_TX_AMP_EN   ,

    output  wire            ch0_ad9361_cs_n     ,
    output  wire            ch1_ad9361_cs_n     ,
    output  wire            ch2_ad9361_cs_n     ,
    output  wire            ch3_ad9361_cs_n     ,
    output  wire            ch0_spi_clk         ,
    output  wire            ch1_spi_clk         ,
    output  wire            ch2_spi_clk         ,
    output  wire            ch3_spi_clk         ,
    output  wire            ch0_spi_mosi        ,
    output  wire            ch1_spi_mosi        ,
    output  wire            ch2_spi_mosi        ,
    output  wire            ch3_spi_mosi        ,
    input   wire            ch0_spi_miso        ,
    input   wire            ch1_spi_miso        ,
    input   wire            ch2_spi_miso        ,
    input   wire            ch3_spi_miso,

    output  wire            perstn,
    output  wire            ssd_en,
    input   wire            pcie_sys_clk_p,
    input   wire            pcie_sys_clk_n,
    input   wire            pcie_sys_rst_n,
    output  wire [3:0]      pci_exp_txp,
    output  wire [3:0]      pci_exp_txn,
    input   wire [3:0]      pci_exp_rxp,
    input   wire [3:0]      pci_exp_rxn
    );

    wire ch0_ad9361_clk;
    wire ch0_ad9361_rst;
    wire ch0_adc_valid;
    wire [15:0]ch0_adc_data_i0;
    wire [15:0]ch0_adc_data_i1;
    wire [15:0]ch0_adc_data_q0;
    wire [15:0]ch0_adc_data_q1;
    
    wire ch2_dac_valid;
    wire [15:0]ch2_dac_data_i0;
    wire [15:0]ch2_dac_data_i1;
    wire [15:0]ch2_dac_data_q0;
    wire [15:0]ch2_dac_data_q1;
    
   
    wire ch1_ad9361_clk;
    wire ch1_ad9361_rst;
    wire ch1_adc_valid;
    wire [15:0]ch1_adc_data_i0;
    wire [15:0]ch1_adc_data_i1;
    wire [15:0]ch1_adc_data_q0;
    wire [15:0]ch1_adc_data_q1;
    
    
    wire ch2_ad9361_clk;
    wire ch2_ad9361_rst;
    wire ch2_adc_valid;
    wire [15:0]ch2_adc_data_i0;
    wire [15:0]ch2_adc_data_i1;
    wire [15:0]ch2_adc_data_q0;
    wire [15:0]ch2_adc_data_q1;
    
    wire ch3_ad9361_clk;
    wire ch3_ad9361_rst;
    wire ch3_adc_valid;
    wire [15:0]ch3_adc_data_i0;
    wire [15:0]ch3_adc_data_i1;
    wire [15:0]ch3_adc_data_q0;
    wire [15:0]ch3_adc_data_q1;


    wire            radio_clk               ;
    wire            radio_rst               ;
    wire            baseband_adc_sync_rst   ;
    wire            multi_channle_sync_en   ;
    wire    [2:0]   phase_cal_channel       ;
    wire            tx_cal_send_en          ;
    wire            cal_src_sel             ;
    wire            sample_capture_en       ;
    wire            sample_dram_ready       ;
    wire    [31:0]  capture_sample_len      ;
    wire    [15:0]  ch0_sample_rx_ext_i0    ;
    wire    [15:0]  ch0_sample_rx_ext_q0    ;
    wire    [15:0]  ch0_sample_rx_ext_i1    ;
    wire    [15:0]  ch0_sample_rx_ext_q1    ;
    wire    [15:0]  ch0_sample_tx_ext_i0    ;
    wire    [15:0]  ch0_sample_tx_ext_q0    ;
    wire    [15:0]  ch0_sample_tx_ext_i1    ;
    wire    [15:0]  ch0_sample_tx_ext_q1    ;
    wire    [15:0]  ch1_sample_rx_ext_i0    ;
    wire    [15:0]  ch1_sample_rx_ext_q0    ;
    wire    [15:0]  ch1_sample_rx_ext_i1    ;
    wire    [15:0]  ch1_sample_rx_ext_q1    ;
    wire    [15:0]  ch2_sample_rx_ext_i0    ;
    wire    [15:0]  ch2_sample_rx_ext_q0    ;
    wire    [15:0]  ch2_sample_rx_ext_i1    ;
    wire    [15:0]  ch2_sample_rx_ext_q1    ;
    wire    [15:0]  ch3_sample_rx_ext_i0    ;
    wire    [15:0]  ch3_sample_rx_ext_q0    ;
    wire    [15:0]  ch3_sample_rx_ext_i1    ;
    wire    [15:0]  ch3_sample_rx_ext_q1    ;

    wire            adc_comp_stage1_valid          ;
    wire    [15:0]  ch0_adc_comp_stage1_i          ;
    wire    [15:0]  ch0_adc_comp_stage1_q          ;
    wire    [15:0]  ch1_adc_comp_stage1_i          ;
    wire    [15:0]  ch1_adc_comp_stage1_q          ;
    wire    [15:0]  ch2_adc_comp_stage1_i          ;
    wire    [15:0]  ch2_adc_comp_stage1_q          ;
    wire    [15:0]  ch3_adc_comp_stage1_i          ;
    wire    [15:0]  ch3_adc_comp_stage1_q          ;
    wire    [15:0]  ch4_adc_comp_stage1_i          ;
    wire    [15:0]  ch4_adc_comp_stage1_q          ;
    wire    [15:0]  ch5_adc_comp_stage1_i          ;
    wire    [15:0]  ch5_adc_comp_stage1_q          ;
    wire    [15:0]  ch6_adc_comp_stage1_i          ;
    wire    [15:0]  ch6_adc_comp_stage1_q          ;
    wire    [15:0]  ch7_adc_comp_stage1_i          ;
    wire    [15:0]  ch7_adc_comp_stage1_q          ;
    wire            phase_cal_done_stage1          ;

    wire            adc_comp_valid          ;
    wire    [15:0]  ch0_adc_comp_i          ;
    wire    [15:0]  ch0_adc_comp_q          ;
    wire    [15:0]  ch1_adc_comp_i          ;
    wire    [15:0]  ch1_adc_comp_q          ;
    wire    [15:0]  ch2_adc_comp_i          ;
    wire    [15:0]  ch2_adc_comp_q          ;
    wire    [15:0]  ch3_adc_comp_i          ;
    wire    [15:0]  ch3_adc_comp_q          ;
    wire    [15:0]  ch4_adc_comp_i          ;
    wire    [15:0]  ch4_adc_comp_q          ;
    wire    [15:0]  ch5_adc_comp_i          ;
    wire    [15:0]  ch5_adc_comp_q          ;
    wire    [15:0]  ch6_adc_comp_i          ;
    wire    [15:0]  ch6_adc_comp_q          ;
    wire    [15:0]  ch7_adc_comp_i          ;
    wire    [15:0]  ch7_adc_comp_q          ;
    wire            phase_cal_done_stage2   ;
    wire            phase_cal_done          ;


    wire            buffer_valid          ;
    wire    [15:0]  ch0_buffer_i          ;
    wire    [15:0]  ch0_buffer_q          ;
    wire    [15:0]  ch1_buffer_i          ;
    wire    [15:0]  ch1_buffer_q          ;
    wire    [15:0]  ch2_buffer_i          ;
    wire    [15:0]  ch2_buffer_q          ;
    wire    [15:0]  ch3_buffer_i          ;
    wire    [15:0]  ch3_buffer_q          ;
    wire    [15:0]  ch4_buffer_i          ;
    wire    [15:0]  ch4_buffer_q          ;
    wire    [15:0]  ch5_buffer_i          ;
    wire    [15:0]  ch5_buffer_q          ;
    wire    [15:0]  ch6_buffer_i          ;
    wire    [15:0]  ch6_buffer_q          ;
    wire    [15:0]  ch7_buffer_i          ;
    wire    [15:0]  ch7_buffer_q          ;
    
    wire bus_clk;
    wire axil_clk;
    wire axil_rst_n;
    wire s2mm_rst_n;
    wire dma1_s2mm_rst_n;
    wire axi_sample_rst_n;

    wire spi0_clk;
    wire [2:0]  spi0_cs_n;
    wire spi0_miso;
    wire spi0_mosi;

    wire [94:0]gpio_i;
    wire [94:0]gpio_o;
    wire [94:0]gpio_t;

    wire [39:0] m_sdr_ctrl_araddr;
    wire [2:0]  m_sdr_ctrl_arprot;
    wire [0:0]  m_sdr_ctrl_arready;
    wire [0:0]  m_sdr_ctrl_arvalid;
    wire [39:0] m_sdr_ctrl_awaddr;
    wire [2:0]  m_sdr_ctrl_awprot;
    wire [0:0]  m_sdr_ctrl_awready;
    wire [0:0]  m_sdr_ctrl_awvalid;
    wire [0:0]  m_sdr_ctrl_bready;
    wire [1:0]  m_sdr_ctrl_bresp;
    wire [0:0]  m_sdr_ctrl_bvalid;
    wire [31:0] m_sdr_ctrl_rdata;
    wire [0:0]  m_sdr_ctrl_rready;
    wire [1:0]  m_sdr_ctrl_rresp;
    wire [0:0]  m_sdr_ctrl_rvalid;
    wire [31:0] m_sdr_ctrl_wdata;
    wire [0:0]  m_sdr_ctrl_wready;
    wire [3:0]  m_sdr_ctrl_wstrb;
    wire [0:0]  m_sdr_ctrl_wvalid;

    wire 	[15:0]	ch1_switch_phase ;
    wire 	[15:0]	ch2_switch_phase ;
    wire 	[15:0]	ch3_switch_phase ;
    wire 	[15:0]	ch4_switch_phase ;
    wire 	[15:0]	ch5_switch_phase ;
    wire 	[15:0]	ch6_switch_phase ;
    wire 	[15:0]	ch7_switch_phase ;

    wire 	[15:0]	ch01_cal_phase ;
    wire 	[15:0]	ch02_cal_phase ;
    wire 	[15:0]	ch03_cal_phase ;
    wire 	[15:0]	ch04_cal_phase ;
    wire 	[15:0]	ch05_cal_phase ;
    wire 	[15:0]	ch06_cal_phase ;
    wire 	[15:0]	ch07_cal_phase ;

    wire            ssd_exist           ;
    wire            ssd_linkup_led      ;
    wire 	[3:0]	record_enable_chan 	;
    wire 	[63:0]	record_byte_len 	;
    wire 			record_start 		;
    wire 			record_done 		;
    wire 	[31:0]	dma_block_size		;

    wire 	[3:0]	rf_switch_sel 		;
    wire            dma_src_sel         ;
    wire            tx_pa_enable        ;

    

    wire [255:0]multi_ch_rx_tdata;
    wire [31:0] multi_ch_rx_tkeep;
    wire        multi_ch_rx_tlast;
    wire        multi_ch_rx_tready;
    wire        multi_ch_rx_tvalid;


    wire [127:0] signle_chan_rx_tdata;
    wire [15:0]  signle_chan_rx_tkeep;
    wire        signle_chan_rx_tlast;
    wire        signle_chan_rx_tready;
    wire        signle_chan_rx_tvalid;


    




    wire [0:0]   record_axi_awid;
    wire [31:0]  record_axi_awaddr;
    wire [7:0]   record_axi_awlen;
    wire [2:0]   record_axi_awsize;
    wire [1:0]   record_axi_awburst;
    wire         record_axi_awlock;
    wire [3:0]   record_axi_awcache;
    wire [2:0]   record_axi_awprot;
    wire [3:0]   record_axi_awqos;
    wire [0:0]   record_axi_awuser;
    wire         record_axi_awvalid;
    wire         record_axi_awready;
    wire [127:0] record_axi_wdata;
    wire [15:0]  record_axi_wstrb;
    wire         record_axi_wlast;
    wire [0:0]   record_axi_wuser;
    wire         record_axi_wvalid;
    wire         record_axi_wready;
    wire [5:0]   record_axi_bid_full;
    wire [0:0]   record_axi_bid;
    wire [1:0]   record_axi_bresp;
    wire [0:0]   record_axi_buser;
    wire         record_axi_bvalid;
    wire         record_axi_bready;
    wire [0:0]   record_axi_arid;
    wire [31:0]  record_axi_araddr;
    wire [7:0]   record_axi_arlen;
    wire [2:0]   record_axi_arsize;
    wire [1:0]   record_axi_arburst;
    wire         record_axi_arlock;
    wire [3:0]   record_axi_arcache;
    wire [2:0]   record_axi_arprot;
    wire [3:0]   record_axi_arqos;
    wire [0:0]   record_axi_aruser;
    wire         record_axi_arvalid;
    wire         record_axi_arready;
    wire [5:0]   record_axi_rid_full;
    wire [0:0]   record_axi_rid;
    wire [127:0] record_axi_rdata;
    wire [1:0]   record_axi_rresp;
    wire         record_axi_rlast;
    wire [0:0]   record_axi_ruser;
    wire         record_axi_rvalid;
    wire         record_axi_rready;
    assign record_axi_bid = record_axi_bid_full[0];
    assign record_axi_buser = 1'b0;
    assign record_axi_rid = record_axi_rid_full[0];
    assign record_axi_ruser = 1'b0;

    assign ch0_spi_clk      = (spi0_cs_n == 3'd0) ? spi0_clk : 1'b0;
    assign ch1_spi_clk      = (spi0_cs_n == 3'd1) ? spi0_clk : 1'b0;
    assign ch2_spi_clk      = (spi0_cs_n == 3'd2) ? spi0_clk : 1'b0;
    assign ch3_spi_clk      = (spi0_cs_n == 3'd3) ? spi0_clk : 1'b0;
    assign adf4002_spi_clk  = (spi0_cs_n == 3'd4) ? spi0_clk : 1'b0;

    assign ch0_spi_mosi     = (spi0_cs_n == 3'd0) ? spi0_mosi : 1'b0;
    assign ch1_spi_mosi     = (spi0_cs_n == 3'd1) ? spi0_mosi : 1'b0;
    assign ch2_spi_mosi     = (spi0_cs_n == 3'd2) ? spi0_mosi : 1'b0;
    assign ch3_spi_mosi     = (spi0_cs_n == 3'd3) ? spi0_mosi : 1'b0;
    assign adf4002_spi_mosi = (spi0_cs_n == 3'd4) ? spi0_mosi : 1'b0;



    assign ch0_ad9361_cs_n = (spi0_cs_n == 3'd0) ? 1'b0 : 1'b1;
    assign ch1_ad9361_cs_n = (spi0_cs_n == 3'd1) ? 1'b0 : 1'b1;
    assign ch2_ad9361_cs_n = (spi0_cs_n == 3'd2) ? 1'b0 : 1'b1;
    assign ch3_ad9361_cs_n = (spi0_cs_n == 3'd3) ? 1'b0 : 1'b1;
    assign adf4002_spi_le = (spi0_cs_n == 3'd4) ? 1'b0 : 1'b1;


    assign spi0_miso =  (spi0_cs_n == 3'd0) ? ch0_spi_miso :
                        (spi0_cs_n == 3'd1) ? ch1_spi_miso : 
                        (spi0_cs_n == 3'd2) ? ch2_spi_miso : 
                        (spi0_cs_n == 3'd3) ? ch3_spi_miso :1'b0;

    assign ch0_enable   = 1'b1;
    assign ch0_txnrx    = 1'b0;
    assign ch1_enable   = 1'b1;
    assign ch1_txnrx    = 1'b0;
    assign ch2_enable   = 1'b1;
    assign ch2_txnrx    = 1'b0;
    assign ch3_enable   = 1'b1;
    assign ch3_txnrx    = 1'b0;

    // ssd_exist is driven by sample_big_record after NVMe admin init is latched done.

    // assign gps_rst_n = 1'b1;
    // assign adf4002_spi_csn = 1'b0;
    // assign ref_clk_sel0 = 1'b0;
    // assign ref_clk_sel1 = 1'b0;



    // assign CH0_TX_AMP_EN = 1'b1;
    wire test_ch3_gpio_resetb;
    wire test_ch2_gpio_resetb;
    wire test_ch1_gpio_resetb;
    wire test_ch0_gpio_resetb;
    wire test_gpio_sync;
    wire gpio_sync;


    // wire gpio_sync;
    wire test_rst_n;
    ad_iobuf #(
        .DATA_WIDTH(5)
    ) i_iobuf (
        .dio_t (gpio_t[4:0]),
        .dio_i (gpio_o[4:0]),
        .dio_o (gpio_i[4:0]),
        .dio_p ({
                ch3_gpio_resetb,
                ch2_gpio_resetb,
                ch1_gpio_resetb,
                ch0_gpio_resetb,      //14
                gpio_sync          //0
                }));
    assign gpio_i[94:5] = 90'd0;

    assign test_rst_n = gpio_o[14];

    assign test_ch3_gpio_resetb = gpio_o[4];
    assign test_ch2_gpio_resetb = gpio_o[3];
    assign test_ch1_gpio_resetb = gpio_o[2];
    assign test_ch0_gpio_resetb = gpio_o[1];
    assign test_gpio_sync       = gpio_o[0];


    reg     [  2:0] mcs_sync_m = 'd0;
    always @(posedge fpga_gclk) begin
    if (axil_rst_n == 1'b0) begin
            mcs_sync_m <= 3'd0;
            mcs_sync <= 1'd0;
        end else begin
            mcs_sync_m <= {mcs_sync_m[1:0], test_gpio_sync};
            mcs_sync <= mcs_sync_m[2] & ~mcs_sync_m[1];
        end
    end
`ifndef SAMPLE_BIG_RECORD_ONLY

    wire [15:0] tx_i;
    wire [15:0] tx_q;
    internal_cal_src  internal_cal_src_inst (
        .clk(radio_clk),
        .rst(radio_rst),
        .tx_cal_send_en(tx_cal_send_en),
        .cal_src_sel(cal_src_sel),
        .tx_i(tx_i),
        .tx_q(tx_q)
    );
    
    assign ch0_sample_tx_ext_i0 = tx_i;
    assign ch0_sample_tx_ext_q0 = tx_q;
    assign ch0_sample_tx_ext_i1 = 16'd0;
    assign ch0_sample_tx_ext_q1 = 16'd0;

    ad9361_clock_convert ad9361_clock_convert_inst (
        .ch0_ad9361_clk(ch0_ad9361_clk),
        .ch1_ad9361_clk(ch1_ad9361_clk),
        .ch2_ad9361_clk(ch2_ad9361_clk),
        .ch3_ad9361_clk(ch3_ad9361_clk),
        .ch0_ad9361_rst(baseband_adc_sync_rst),
        .ch1_ad9361_rst(baseband_adc_sync_rst),
        .ch2_ad9361_rst(baseband_adc_sync_rst),
        .ch3_ad9361_rst(baseband_adc_sync_rst),
        .ch0_adc_data_i0(ch0_adc_data_i0),
        .ch0_adc_data_q0(ch0_adc_data_q0),
        .ch0_adc_data_i1(ch0_adc_data_i1),
        .ch0_adc_data_q1(ch0_adc_data_q1),
        .ch0_adc_valid(ch0_adc_valid),
        .ch0_dac_data_i0(ch2_dac_data_i0),
        .ch0_dac_data_q0(ch2_dac_data_q0),
        .ch0_dac_data_i1(ch2_dac_data_i1),
        .ch0_dac_data_q1(ch2_dac_data_q1),
        .ch0_dac_valid(ch2_dac_valid),
        .ch1_adc_data_i0(ch1_adc_data_i0),
        .ch1_adc_data_q0(ch1_adc_data_q0),
        .ch1_adc_data_i1(ch1_adc_data_i1),
        .ch1_adc_data_q1(ch1_adc_data_q1),
        .ch1_adc_valid(ch1_adc_valid),
        .ch2_adc_data_i0(ch2_adc_data_i0),
        .ch2_adc_data_q0(ch2_adc_data_q0),
        .ch2_adc_data_i1(ch2_adc_data_i1),
        .ch2_adc_data_q1(ch2_adc_data_q1),
        .ch2_adc_valid(ch2_adc_valid),
        .ch3_adc_data_i0(ch3_adc_data_i0),
        .ch3_adc_data_q0(ch3_adc_data_q0),
        .ch3_adc_data_i1(ch3_adc_data_i1),
        .ch3_adc_data_q1(ch3_adc_data_q1),
        .ch3_adc_valid(ch3_adc_valid),
        .radio_clk(radio_clk),
        .radio_rst(radio_rst),
        .ch0_sample_rx_ext_i0(ch0_sample_rx_ext_i0),
        .ch0_sample_rx_ext_q0(ch0_sample_rx_ext_q0),
        .ch0_sample_rx_ext_i1(ch0_sample_rx_ext_i1),
        .ch0_sample_rx_ext_q1(ch0_sample_rx_ext_q1),
        .ch0_sample_tx_ext_i0(ch0_sample_tx_ext_i0),
        .ch0_sample_tx_ext_q0(ch0_sample_tx_ext_q0),
        .ch0_sample_tx_ext_i1(ch0_sample_tx_ext_i1),
        .ch0_sample_tx_ext_q1(ch0_sample_tx_ext_q1),
        .ch1_sample_rx_ext_i0(ch1_sample_rx_ext_i0),
        .ch1_sample_rx_ext_q0(ch1_sample_rx_ext_q0),
        .ch1_sample_rx_ext_i1(ch1_sample_rx_ext_i1),
        .ch1_sample_rx_ext_q1(ch1_sample_rx_ext_q1),
        .ch2_sample_rx_ext_i0(ch2_sample_rx_ext_i0),
        .ch2_sample_rx_ext_q0(ch2_sample_rx_ext_q0),
        .ch2_sample_rx_ext_i1(ch2_sample_rx_ext_i1),
        .ch2_sample_rx_ext_q1(ch2_sample_rx_ext_q1),
        .ch3_sample_rx_ext_i0(ch3_sample_rx_ext_i0),
        .ch3_sample_rx_ext_q0(ch3_sample_rx_ext_q0),
        .ch3_sample_rx_ext_i1(ch3_sample_rx_ext_i1),
        .ch3_sample_rx_ext_q1(ch3_sample_rx_ext_q1)
    );
`endif

    center_control_v1_0_S00_AXI center_control_v1_0_inst (
        .baseband_adc_sync_rst(baseband_adc_sync_rst),
        .multi_channle_sync_en(multi_channle_sync_en),
        .phase_cal_done(phase_cal_done),
        .tx_cal_send_en(tx_cal_send_en),
        .cal_src_sel(cal_src_sel),
        .sample_capture_en(sample_capture_en),
        .sample_dram_ready(sample_dram_ready),
        .capture_sample_len(capture_sample_len),
        .ch1_switch_phase(ch1_switch_phase),
        .ch2_switch_phase(ch2_switch_phase),
        .ch3_switch_phase(ch3_switch_phase),
        .ch4_switch_phase(ch4_switch_phase),
        .ch5_switch_phase(ch5_switch_phase),
        .ch6_switch_phase(ch6_switch_phase),
        .ch7_switch_phase(ch7_switch_phase),
        .ch01_cal_phase(ch01_cal_phase),
        .ch02_cal_phase(ch02_cal_phase),
        .ch03_cal_phase(ch03_cal_phase),
        .ch04_cal_phase(ch04_cal_phase),
        .ch05_cal_phase(ch05_cal_phase),
        .ch06_cal_phase(ch06_cal_phase),
        .ch07_cal_phase(ch07_cal_phase),
        .ref_clk_sel({ref_clk_sel1, ref_clk_sel0}),
        .ssd_exist(ssd_exist),
        .record_enable_chan(record_enable_chan),
        .record_byte_len(record_byte_len),
        .record_start(record_start),
        .record_done(record_done),
        .dma_block_size(dma_block_size),
        // .ch1_user_phase(ch1_user_phase),
        // .ch2_user_phase(ch2_user_phase),
        // .ch3_user_phase(ch3_user_phase),
        // .ch4_user_phase(ch4_user_phase),
        // .ch5_user_phase(ch5_user_phase),
        // .ch6_user_phase(ch6_user_phase),
        // .ch7_user_phase(ch7_user_phase),
        .rf_switch_sel(rf_switch_sel),
        .adf4002_ref_locked(adf4002_mux_out),
        .dma_src_sel(dma_src_sel),
        .tx_pa_en(tx_pa_enable),
        .user_gpio(user_gpio),
        .S_AXI_ACLK(axil_clk),
		.S_AXI_ARESETN(axil_rst_n),
		.S_AXI_AWADDR(m_sdr_ctrl_awaddr),
		.S_AXI_AWPROT(m_sdr_ctrl_awprot),
		.S_AXI_AWVALID(m_sdr_ctrl_awvalid),
		.S_AXI_AWREADY(m_sdr_ctrl_awready),
		.S_AXI_WDATA(m_sdr_ctrl_wdata),
		.S_AXI_WSTRB(m_sdr_ctrl_wstrb),
		.S_AXI_WVALID(m_sdr_ctrl_wvalid),
		.S_AXI_WREADY(m_sdr_ctrl_wready),
		.S_AXI_BRESP(m_sdr_ctrl_bresp),
		.S_AXI_BVALID(m_sdr_ctrl_bvalid),
		.S_AXI_BREADY(m_sdr_ctrl_bready),
		.S_AXI_ARADDR(m_sdr_ctrl_araddr),
		.S_AXI_ARPROT(m_sdr_ctrl_arprot),
		.S_AXI_ARVALID(m_sdr_ctrl_arvalid),
		.S_AXI_ARREADY(m_sdr_ctrl_arready),
		.S_AXI_RDATA(m_sdr_ctrl_rdata),
		.S_AXI_RRESP(m_sdr_ctrl_rresp),
		.S_AXI_RVALID(m_sdr_ctrl_rvalid),
		.S_AXI_RREADY(m_sdr_ctrl_rready)
    );
    

    // rx rf_switch_sel 选择方式�??? 0：内部校准， 1：外部校�???

    // 下面的开关�?�择�???要根据原理图进行选择
    // trx_sel0 对应TX的开关�?�择，内部校准的时�?�开关为L�??? 外部校准的时候开关为H
    // trx_sel1 对应CH0_RX1 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel2 对应CH0_RX2 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel3 对应CH1_RX1 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel4 对应CH1_RX2 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel5 对应CH2_RX1 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel6 对应CH2_RX2 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel7 对应CH3_RX1 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L
    // trx_sel8 对应CH3_RX2 的开关�?�择，内部校准的时�?�开关为H, 外部校准的时候开关为L

    assign trx_sel0 = (rf_switch_sel == 1'b0) ? 1'b0 : 1'b1;
    assign trx_sel1 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel2 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel3 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel4 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel5 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel6 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel7 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign trx_sel8 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
    assign tx_pa_en = tx_pa_enable ? 1'b1 : 1'b0;
`ifdef SAMPLE_BIG_RECORD_ONLY
    assign phase_cal_done      = 1'b0;
    assign sample_dram_ready   = 1'b0;
    assign multi_ch_rx_tdata   = 256'd0;
    assign multi_ch_rx_tkeep   = 32'd0;
    assign multi_ch_rx_tlast   = 1'b0;
    assign multi_ch_rx_tvalid  = 1'b0;

    sys_rst_gen  sys_rst_gen_inst (
        .clk(axil_clk),
        .rst(~axil_rst_n),
        .rst_n_i(s2mm_rst_n),
        .rst_sync_o(axi_sample_rst_n)
    );
`else


    multi_channel_phase_compensation  multi_channel_phase_cal_comp_stage1_inst (
        .clk(radio_clk),
        .rst(radio_rst),
        .adc_valid(1'b1),
        .ch0_adc_i(ch0_sample_rx_ext_i0),
        .ch0_adc_q(ch0_sample_rx_ext_q0),
        .ch1_adc_i(ch0_sample_rx_ext_i1),
        .ch1_adc_q(ch0_sample_rx_ext_q1),
        .ch2_adc_i(ch1_sample_rx_ext_i0),
        .ch2_adc_q(ch1_sample_rx_ext_q0),
        .ch3_adc_i(ch1_sample_rx_ext_i1),
        .ch3_adc_q(ch1_sample_rx_ext_q1),
        .ch4_adc_i(ch2_sample_rx_ext_i0),
        .ch4_adc_q(ch2_sample_rx_ext_q0),
        .ch5_adc_i(ch2_sample_rx_ext_i1),
        .ch5_adc_q(ch2_sample_rx_ext_q1),
        .ch6_adc_i(ch3_sample_rx_ext_i0),
        .ch6_adc_q(ch3_sample_rx_ext_q0),
        .ch7_adc_i(ch3_sample_rx_ext_i1),
        .ch7_adc_q(ch3_sample_rx_ext_q1),

        .ch1_switch_phase(ch1_switch_phase),
        .ch2_switch_phase(ch2_switch_phase),
        .ch3_switch_phase(ch3_switch_phase),
        .ch4_switch_phase(ch4_switch_phase),
        .ch5_switch_phase(ch5_switch_phase),
        .ch6_switch_phase(ch6_switch_phase),
        .ch7_switch_phase(ch7_switch_phase),

        .ch01_cal_phase(ch01_cal_phase),
        .ch02_cal_phase(ch02_cal_phase),
        .ch03_cal_phase(ch03_cal_phase),
        .ch04_cal_phase(ch04_cal_phase),
        .ch05_cal_phase(ch05_cal_phase),
        .ch06_cal_phase(ch06_cal_phase),
        .ch07_cal_phase(ch07_cal_phase),

        .adc_comp_valid(adc_comp_valid),
        .ch0_adc_comp_i(ch0_adc_comp_i),
        .ch0_adc_comp_q(ch0_adc_comp_q),
        .ch1_adc_comp_i(ch1_adc_comp_i),
        .ch1_adc_comp_q(ch1_adc_comp_q),
        .ch2_adc_comp_i(ch2_adc_comp_i),
        .ch2_adc_comp_q(ch2_adc_comp_q),
        .ch3_adc_comp_i(ch3_adc_comp_i),
        .ch3_adc_comp_q(ch3_adc_comp_q),
        .ch4_adc_comp_i(ch4_adc_comp_i),
        .ch4_adc_comp_q(ch4_adc_comp_q),
        .ch5_adc_comp_i(ch5_adc_comp_i),
        .ch5_adc_comp_q(ch5_adc_comp_q),
        .ch6_adc_comp_i(ch6_adc_comp_i),
        .ch6_adc_comp_q(ch6_adc_comp_q),
        .ch7_adc_comp_i(ch7_adc_comp_i),
        .ch7_adc_comp_q(ch7_adc_comp_q)
    );
    

    sys_rst_gen  sys_rst_gen_inst (
        .clk(axil_clk),
        .rst(~axil_rst_n),
        .rst_n_i(s2mm_rst_n),
        .rst_sync_o(axi_sample_rst_n)
    );
    // assign gps_rst_n = axi_sample_rst_n;

    assign buffer_valid = dma_src_sel ? adc_comp_valid : 1'b1;
    assign ch0_buffer_i = dma_src_sel ? ch0_adc_comp_i : ch0_sample_rx_ext_i0;
    assign ch0_buffer_q = dma_src_sel ? ch0_adc_comp_q : ch0_sample_rx_ext_q0;
    assign ch1_buffer_i = dma_src_sel ? ch1_adc_comp_i : ch0_sample_rx_ext_i1;
    assign ch1_buffer_q = dma_src_sel ? ch1_adc_comp_q : ch0_sample_rx_ext_q1;
    assign ch2_buffer_i = dma_src_sel ? ch2_adc_comp_i : ch1_sample_rx_ext_i0;
    assign ch2_buffer_q = dma_src_sel ? ch2_adc_comp_q : ch1_sample_rx_ext_q0;
    assign ch3_buffer_i = dma_src_sel ? ch3_adc_comp_i : ch1_sample_rx_ext_i1;
    assign ch3_buffer_q = dma_src_sel ? ch3_adc_comp_q : ch1_sample_rx_ext_q1;
    assign ch4_buffer_i = dma_src_sel ? ch4_adc_comp_i : ch2_sample_rx_ext_i0;
    assign ch4_buffer_q = dma_src_sel ? ch4_adc_comp_q : ch2_sample_rx_ext_q0;
    assign ch5_buffer_i = dma_src_sel ? ch5_adc_comp_i : ch2_sample_rx_ext_i1;
    assign ch5_buffer_q = dma_src_sel ? ch5_adc_comp_q : ch2_sample_rx_ext_q1;
    assign ch6_buffer_i = dma_src_sel ? ch6_adc_comp_i : ch3_sample_rx_ext_i0;
    assign ch6_buffer_q = dma_src_sel ? ch6_adc_comp_q : ch3_sample_rx_ext_q0;
    assign ch7_buffer_i = dma_src_sel ? ch7_adc_comp_i : ch3_sample_rx_ext_i1;
    assign ch7_buffer_q = dma_src_sel ? ch7_adc_comp_q : ch3_sample_rx_ext_q1;

    pingpong_fifo_wrapper  pingpong_fifo_wrapper_inst (
        .radio_clk(radio_clk),
        .rst(~axi_sample_rst_n),
        .sample_capture_en(sample_capture_en),
        .capture_sample_len(capture_sample_len),
        .adc_valid(buffer_valid),
        .ch0_adc_i(ch0_buffer_i),
        .ch0_adc_q(ch0_buffer_q),
        .ch1_adc_i(ch1_buffer_i),
        .ch1_adc_q(ch1_buffer_q),
        .ch2_adc_i(ch2_buffer_i),
        .ch2_adc_q(ch2_buffer_q),
        .ch3_adc_i(ch3_buffer_i),
        .ch3_adc_q(ch3_buffer_q),
        .ch4_adc_i(ch4_buffer_i),
        .ch4_adc_q(ch4_buffer_q),
        .ch5_adc_i(ch5_buffer_i),
        .ch5_adc_q(ch5_buffer_q),
        .ch6_adc_i(ch6_buffer_i),
        .ch6_adc_q(ch6_buffer_q),
        .ch7_adc_i(ch7_buffer_i),
        .ch7_adc_q(ch7_buffer_q),
        .bus_clk(bus_clk),
        .adc_tdata(multi_ch_rx_tdata),
        .adc_tkeep(multi_ch_rx_tkeep),
        .adc_tvalid(multi_ch_rx_tvalid),
        .adc_tlast(multi_ch_rx_tlast),
        .adc_tready(multi_ch_rx_tready)
    );
`endif
wire [63:0] record_byte_len_vio;
wire [3:0] record_enable_chan_vio;
wire [0:0] record_start_vio;
    vio vio0 (
        .clk       (bus_clk),
        .probe_out0(record_byte_len_vio),
        .probe_out1(record_enable_chan_vio),
        .probe_out2(record_start_vio)
    );
    sample_big_record  sample_record_inst (
        `ifdef SAMPLE_BIG_RECORD_ONLY
        .radio_clk(ch0_ad9361_clk),
`else
        .radio_clk(radio_clk),
`endif
        .rst(~dma1_s2mm_rst_n),
`ifdef SAMPLE_BIG_RECORD_ONLY
        .ch0_adc_i(ch0_adc_data_i0),
        .ch0_adc_q(ch0_adc_data_q0),
        .ch2_adc_i(ch1_adc_data_i0),
        .ch2_adc_q(ch1_adc_data_q0),
        .ch4_adc_i(ch2_adc_data_i0),
        .ch4_adc_q(ch2_adc_data_q0),
        .ch6_adc_i(ch3_adc_data_i0),
        .ch6_adc_q(ch3_adc_data_q0),
`else
        .ch0_adc_i(ch0_sample_rx_ext_i0),
        .ch0_adc_q(ch0_sample_rx_ext_q0),
        .ch2_adc_i(ch1_sample_rx_ext_i0),
        .ch2_adc_q(ch1_sample_rx_ext_q0),
        .ch4_adc_i(ch2_sample_rx_ext_i0),
        .ch4_adc_q(ch2_sample_rx_ext_q0),
        .ch6_adc_i(ch3_sample_rx_ext_i0),
        .ch6_adc_q(ch3_sample_rx_ext_q0),
`endif
        .ssd_exist(ssd_exist),
        .record_enable_chan(record_enable_chan_vio),
        .record_byte_len(record_byte_len_vio),
        .record_start(record_start_vio),
        .record_done(record_done),
        .dma_block_size(dma_block_size),
        .led(ssd_linkup_led),
        .perstn(perstn),
        .ssd_en(ssd_en),
        .pcie_sys_clk_p(pcie_sys_clk_p),
        .pcie_sys_clk_n(pcie_sys_clk_n),
        .pcie_sys_rst_n(~pcie_sys_rst_n),
        .pci_exp_txp(pci_exp_txp),
        .pci_exp_txn(pci_exp_txn),
        .pci_exp_rxp(pci_exp_rxp),
        .pci_exp_rxn(pci_exp_rxn),
        .m_axi_awid(record_axi_awid),
        .m_axi_awaddr(record_axi_awaddr),
        .m_axi_awlen(record_axi_awlen),
        .m_axi_awsize(record_axi_awsize),
        .m_axi_awburst(record_axi_awburst),
        .m_axi_awlock(record_axi_awlock),
        .m_axi_awcache(record_axi_awcache),
        .m_axi_awprot(record_axi_awprot),
        .m_axi_awqos(record_axi_awqos),
        .m_axi_awuser(record_axi_awuser),
        .m_axi_awvalid(record_axi_awvalid),
        .m_axi_awready(record_axi_awready),
        .m_axi_wdata(record_axi_wdata),
        .m_axi_wstrb(record_axi_wstrb),
        .m_axi_wlast(record_axi_wlast),
        .m_axi_wuser(record_axi_wuser),
        .m_axi_wvalid(record_axi_wvalid),
        .m_axi_wready(record_axi_wready),
        .m_axi_bid(record_axi_bid),
        .m_axi_bresp(record_axi_bresp),
        .m_axi_buser(record_axi_buser),
        .m_axi_bvalid(record_axi_bvalid),
        .m_axi_bready(record_axi_bready),
        .m_axi_arid(record_axi_arid),
        .m_axi_araddr(record_axi_araddr),
        .m_axi_arlen(record_axi_arlen),
        .m_axi_arsize(record_axi_arsize),
        .m_axi_arburst(record_axi_arburst),
        .m_axi_arlock(record_axi_arlock),
        .m_axi_arcache(record_axi_arcache),
        .m_axi_arprot(record_axi_arprot),
        .m_axi_arqos(record_axi_arqos),
        .m_axi_aruser(record_axi_aruser),
        .m_axi_arvalid(record_axi_arvalid),
        .m_axi_arready(record_axi_arready),
        .m_axi_rid(record_axi_rid),
        .m_axi_rdata(record_axi_rdata),
        .m_axi_rresp(record_axi_rresp),
        .m_axi_rlast(record_axi_rlast),
        .m_axi_ruser(record_axi_ruser),
        .m_axi_rvalid(record_axi_rvalid),
        .m_axi_rready(record_axi_rready),
        .bus_clk(bus_clk),
        .dma_tready(signle_chan_rx_tready),
        .dma_tvalid(signle_chan_rx_tvalid),
        .dma_tdata(signle_chan_rx_tdata),
        .dma_tkeep(signle_chan_rx_tkeep),
        .dma_tlast(signle_chan_rx_tlast)
    );
    dfone_ps_bd_wrapper  dfone_ps_bd_wrapper_inst (
        .gpio_i(gpio_i),
        .gpio_o(gpio_o),
        .gpio_t(gpio_t),
        // .clk_50m(clk_50m),
        .axil_clk(axil_clk),
        .axil_rst_n(axil_rst_n),
        .s2mm_rst_n(s2mm_rst_n),
        .dma1_s2mm_rst_n(dma1_s2mm_rst_n),
        .bus_clk(bus_clk),
        .gps_uart_rxd(gps_uart_rxd),
        .gps_uart_txd(gps_uart_txd),

        .ch0_ad9361_clk(ch0_ad9361_clk),
        .ch0_ad9361_rst(ch0_ad9361_rst),
        .ch0_adc_data_i0(ch0_adc_data_i0),
        .ch0_adc_data_i1(ch0_adc_data_i1),
        .ch0_adc_data_q0(ch0_adc_data_q0),
        .ch0_adc_data_q1(ch0_adc_data_q1),
        .ch0_adc_valid(ch0_adc_valid),
        .ch0_rx_clk_in_n(ch0_rx_clk_in_n),
        .ch0_rx_clk_in_p(ch0_rx_clk_in_p),
        .ch0_rx_data_in_n(ch0_rx_data_in_n),
        .ch0_rx_data_in_p(ch0_rx_data_in_p),
        .ch0_rx_frame_in_n(ch0_rx_frame_in_n),
        .ch0_rx_frame_in_p(ch0_rx_frame_in_p),

        .ch1_ad9361_clk(ch1_ad9361_clk),
        // .ch1_ad9361_rst(ch1_ad9361_rst),
        .ch1_adc_data_i0(ch1_adc_data_i0),
        .ch1_adc_data_i1(ch1_adc_data_i1),
        .ch1_adc_data_q0(ch1_adc_data_q0),
        .ch1_adc_data_q1(ch1_adc_data_q1),
        .ch1_adc_valid(ch1_adc_valid),
        .ch1_rx_clk_in_n(ch1_rx_clk_in_n),
        .ch1_rx_clk_in_p(ch1_rx_clk_in_p),
        .ch1_rx_data_in_n(ch1_rx_data_in_n),
        .ch1_rx_data_in_p(ch1_rx_data_in_p),
        .ch1_rx_frame_in_n(ch1_rx_frame_in_n),
        .ch1_rx_frame_in_p(ch1_rx_frame_in_p),

        .ch2_ad9361_clk(ch2_ad9361_clk),
        // .ch2_ad9361_rst(ch2_ad9361_rst),
        .ch2_adc_data_i0(ch2_adc_data_i0),
        .ch2_adc_data_i1(ch2_adc_data_i1),
        .ch2_adc_data_q0(ch2_adc_data_q0),
        .ch2_adc_data_q1(ch2_adc_data_q1),
        .ch2_adc_valid(ch2_adc_valid),
        .ch2_dac_data_i0(ch2_dac_data_i0),
        .ch2_dac_data_i1(ch2_dac_data_i1),
        .ch2_dac_data_q0(ch2_dac_data_q0),
        .ch2_dac_data_q1(ch2_dac_data_q1),
        .ch2_dac_valid(ch2_dac_valid),
        .ch2_rx_clk_in_n(ch2_rx_clk_in_n),
        .ch2_rx_clk_in_p(ch2_rx_clk_in_p),
        .ch2_rx_data_in_n(ch2_rx_data_in_n),
        .ch2_rx_data_in_p(ch2_rx_data_in_p),
        .ch2_rx_frame_in_n(ch2_rx_frame_in_n),
        .ch2_rx_frame_in_p(ch2_rx_frame_in_p),
        .ch2_tx_clk_out_n(ch2_tx_clk_out_n),
        .ch2_tx_clk_out_p(ch2_tx_clk_out_p),
        .ch2_tx_data_out_n(ch2_tx_data_out_n),
        .ch2_tx_data_out_p(ch2_tx_data_out_p),
        .ch2_tx_frame_out_n(ch2_tx_frame_out_n),
        .ch2_tx_frame_out_p(ch2_tx_frame_out_p),
        
        .ch3_ad9361_clk(ch3_ad9361_clk),
        // .ch3_ad9361_rst(ch3_ad9361_rst),
        .ch3_adc_data_i0(ch3_adc_data_i0),
        .ch3_adc_data_i1(ch3_adc_data_i1),
        .ch3_adc_data_q0(ch3_adc_data_q0),
        .ch3_adc_data_q1(ch3_adc_data_q1),
        .ch3_adc_valid(ch3_adc_valid),
        .ch3_rx_clk_in_n(ch3_rx_clk_in_n),
        .ch3_rx_clk_in_p(ch3_rx_clk_in_p),
        .ch3_rx_data_in_n(ch3_rx_data_in_n),
        .ch3_rx_data_in_p(ch3_rx_data_in_p),
        .ch3_rx_frame_in_n(ch3_rx_frame_in_n),
        .ch3_rx_frame_in_p(ch3_rx_frame_in_p),

        .m_sdr_ctrl_araddr(m_sdr_ctrl_araddr),
        .m_sdr_ctrl_arprot(m_sdr_ctrl_arprot),
        .m_sdr_ctrl_arready(m_sdr_ctrl_arready),
        .m_sdr_ctrl_arvalid(m_sdr_ctrl_arvalid),
        .m_sdr_ctrl_awaddr(m_sdr_ctrl_awaddr),
        .m_sdr_ctrl_awprot(m_sdr_ctrl_awprot),
        .m_sdr_ctrl_awready(m_sdr_ctrl_awready),
        .m_sdr_ctrl_awvalid(m_sdr_ctrl_awvalid),
        .m_sdr_ctrl_bready(m_sdr_ctrl_bready),
        .m_sdr_ctrl_bresp(m_sdr_ctrl_bresp),
        .m_sdr_ctrl_bvalid(m_sdr_ctrl_bvalid),
        .m_sdr_ctrl_rdata(m_sdr_ctrl_rdata),
        .m_sdr_ctrl_rready(m_sdr_ctrl_rready),
        .m_sdr_ctrl_rresp(m_sdr_ctrl_rresp),
        .m_sdr_ctrl_rvalid(m_sdr_ctrl_rvalid),
        .m_sdr_ctrl_wdata(m_sdr_ctrl_wdata),
        .m_sdr_ctrl_wready(m_sdr_ctrl_wready),
        .m_sdr_ctrl_wstrb(m_sdr_ctrl_wstrb),
        .m_sdr_ctrl_wvalid(m_sdr_ctrl_wvalid),
            
        
        .multi_chan_rx_tdata(multi_ch_rx_tdata),
        .multi_chan_rx_tkeep(multi_ch_rx_tkeep),
        .multi_chan_rx_tlast(multi_ch_rx_tlast),
        .multi_chan_rx_tready(multi_ch_rx_tready),
        .multi_chan_rx_tvalid(multi_ch_rx_tvalid),

        .signle_chan_rx_tdata(signle_chan_rx_tdata),
        .signle_chan_rx_tkeep(signle_chan_rx_tkeep),
        .signle_chan_rx_tlast(signle_chan_rx_tlast),
        .signle_chan_rx_tready(signle_chan_rx_tready),
        .signle_chan_rx_tvalid(signle_chan_rx_tvalid),
        
        .s_axi_araddr({17'd0, record_axi_araddr}),
        .s_axi_arburst(record_axi_arburst),
        .s_axi_arcache(record_axi_arcache),
        .s_axi_arid({5'd0, record_axi_arid}),
        .s_axi_arlen(record_axi_arlen),
        .s_axi_arlock(record_axi_arlock),
        .s_axi_arprot(record_axi_arprot),
        .s_axi_arqos(record_axi_arqos),
        .s_axi_arready(record_axi_arready),
        .s_axi_arsize(record_axi_arsize),
        .s_axi_aruser(record_axi_aruser[0]),
        .s_axi_arvalid(record_axi_arvalid),
        .s_axi_awaddr({17'd0, record_axi_awaddr}),
        .s_axi_awburst(record_axi_awburst),
        .s_axi_awcache(record_axi_awcache),
        .s_axi_awid({5'd0, record_axi_awid}),
        .s_axi_awlen(record_axi_awlen),
        .s_axi_awlock(record_axi_awlock),
        .s_axi_awprot(record_axi_awprot),
        .s_axi_awqos(record_axi_awqos),
        .s_axi_awready(record_axi_awready),
        .s_axi_awsize(record_axi_awsize),
        .s_axi_awuser(record_axi_awuser[0]),
        .s_axi_awvalid(record_axi_awvalid),
        .s_axi_bid(record_axi_bid_full),
        .s_axi_bready(record_axi_bready),
        .s_axi_bresp(record_axi_bresp),
        .s_axi_bvalid(record_axi_bvalid),
        .s_axi_rdata(record_axi_rdata),
        .s_axi_rid(record_axi_rid_full),
        .s_axi_rlast(record_axi_rlast),
        .s_axi_rready(record_axi_rready),
        .s_axi_rresp(record_axi_rresp),
        .s_axi_rvalid(record_axi_rvalid),
        .s_axi_wdata(record_axi_wdata),
        .s_axi_wlast(record_axi_wlast),
        .s_axi_wready(record_axi_wready),
        .s_axi_wstrb(record_axi_wstrb),
        .s_axi_wvalid(record_axi_wvalid),
                .spi_csn_0(spi0_cs_n[0]),
        .spi_csn_1(spi0_cs_n[1]),
        .spi_csn_2(spi0_cs_n[2]),
        .spi_miso(spi0_miso),
        .spi_mosi(spi0_mosi),
        .spi_sclk(spi0_clk)
    );


    reg [31:0]  counter ;
    reg [31:0]  gps_rst_cnt ;
    localparam  ONE_SEC = 50000000;
    localparam  HALF_SEC= 25000000;
    localparam  RESET_CNT_MAX = 100000;
    always @(posedge clk_50m ) begin
        if (axil_rst_n==1'b0) begin
            counter <= 'd0;
        end else if (counter == ONE_SEC -1'b1) begin
            counter <= 'd0;
        end else begin
            counter <=  counter + 1'b1;
        end
    end
    assign pl_led0 = adf4002_mux_out;
    assign pl_led1 = ssd_linkup_led ;
    assign pl_led2 = 1'b0;
    assign pl_led3 = 1'b0;

    always @(posedge clk_50m ) begin
        if (axil_rst_n==1'b0) begin
            gps_rst_cnt <= 'd0;
        end else if (gps_rst_cnt == RESET_CNT_MAX) begin
            gps_rst_cnt <= gps_rst_cnt;
        end else begin
            gps_rst_cnt <=  gps_rst_cnt + 1'b1;
        end
    end

    assign gps_rst_n =  ~(gps_rst_cnt < RESET_CNT_MAX);


    // ila_0 u_ila_0 (
    //     .clk(axil_clk), // input wire clk


    //     .probe0({
    //         adf4002_mux_out,
    //         pps_in,
    //         gps_pps,
    //         test_ch3_gpio_resetb,
    //         test_ch2_gpio_resetb,
    //         test_ch1_gpio_resetb,
    //         test_ch0_gpio_resetb,
    //         test_gpio_sync,
    //         ch0_ad9361_cs_n,
    //         ch1_ad9361_cs_n,
    //         ch2_ad9361_cs_n,
    //         ch3_ad9361_cs_n,
    //         adf4002_spi_le,
    //         adf4002_spi_clk,
    //         adf4002_spi_mosi,
    //         ref_clk_sel0,
    //         ref_clk_sel1,
    //         ch0_spi_clk,
    //         ch1_spi_clk,
    //         ch2_spi_clk,
    //         ch3_spi_clk,
    //         ch0_spi_mosi,
    //         ch1_spi_mosi,
    //         ch2_spi_mosi,
    //         ch3_spi_mosi,
    //         ch0_spi_miso,
    //         ch1_spi_miso,
    //         ch2_spi_miso,
    //         ch3_spi_miso,
    //         spi0_cs_n,
    //         spi0_clk,
    //         spi0_mosi,
    //         spi0_miso,
    //         dma_src_sel,
    //         rf_switch_sel,
    //         trx_sel0,
    //         trx_sel1,
    //         trx_sel2,
    //         trx_sel3,
    //         trx_sel4,
    //         trx_sel5,
    //         trx_sel6,
    //         trx_sel7,
    //         trx_sel8,
    //         tx_pa_en,
    //         tx_pa_enable,
    //         gps_rst_n,
    //         gps_uart_rxd,
    //         gps_uart_txd
    //     }) // input wire [127:0] probe0
    // );

endmodule
`default_nettype wire







