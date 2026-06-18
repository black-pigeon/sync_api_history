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
    inout wire [14:0]DDR_addr,
    inout wire [2:0]DDR_ba,
    inout wire DDR_cas_n,
    inout wire DDR_ck_n,
    inout wire DDR_ck_p,
    inout wire DDR_cke,
    inout wire DDR_cs_n,
    inout wire [3:0]DDR_dm,
    inout wire [31:0]DDR_dq,
    inout wire [3:0]DDR_dqs_n,
    inout wire [3:0]DDR_dqs_p,
    inout wire DDR_odt,
    inout wire DDR_ras_n,
    inout wire DDR_reset_n,
    inout wire DDR_we_n,
    inout wire FIXED_IO_ddr_vrn,
    inout wire FIXED_IO_ddr_vrp,
    inout wire [53:0]FIXED_IO_mio,
    inout wire FIXED_IO_ps_clk,
    inout wire FIXED_IO_ps_porb,
    inout wire FIXED_IO_ps_srstb,

    // AD936x - SPI Interface:
    input wire           rx_clk_in_p,
    input wire           rx_clk_in_n,
    input wire           rx_frame_in_p,
    input wire           rx_frame_in_n,
    input wire   [ 5:0]  rx_data_in_p,
    input wire   [ 5:0]  rx_data_in_n,
    output wire          tx_clk_out_p,
    output wire          tx_clk_out_n,
    output wire          tx_frame_out_p,
    output wire          tx_frame_out_n,
    output wire  [ 5:0]  tx_data_out_p,
    output wire  [ 5:0]  tx_data_out_n,

    output wire          enable,
    output wire          txnrx,

    inout wire           gpio_resetb,
    inout wire           gpio_sync,
    inout wire           gpio_en_agc,
    inout wire   [ 3:0]  gpio_ctl,
    inout wire   [ 7:0]  gpio_status,

    output wire          spi_csn,
    output wire          spi_clk,
    output wire          spi_mosi,
    input wire           spi_miso,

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

    wire [63:0]  h2c_fifo_post_tdata     ;
    wire         h2c_fifo_post_tready    ;
    wire         h2c_fifo_post_tvalid    ;
    wire [63:0]  h2c_fifo_pre_tdata      ;
    wire         h2c_fifo_pre_tready     ;
    wire         h2c_fifo_pre_tvalid     ;

    wire [63:0]  c2h_fifo_post_tdata     ;
    wire         c2h_fifo_post_tready    ;
    wire         c2h_fifo_post_tvalid    ;
    wire [63:0]  c2h_fifo_pre_tdata      ;
    wire         c2h_fifo_pre_tready     ;
    wire         c2h_fifo_pre_tvalid     ;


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
    wire    locked;
    wire    global_rst;
    wire    eth_rst;

    reset_sync bus_reset_gen (
        .clk(bus_clk),
        .reset_in(~locked),
        .reset_out(bus_rst)
    );

    assign global_rst = bus_rst;

    reset_sync eth_reset_gen (
        .clk(eth_clk),
        .reset_in(~FCLK_RESET1_N),
        .reset_out(eth_rst)
    );

    /////////////////////////////////////////////////////////////////////
    //
    // Clocks and PPS
    //
    /////////////////////////////////////////////////////////////////////
    wire clk_int40;
    wire [1:0] pps_select;
    wire pps_fpga_int;

    reg [15:0] clocks_ready_count;
    reg clocks_ready;
    always @(posedge bus_clk or posedge global_rst or negedge locked) begin
        if (global_rst | !locked) begin
            clocks_ready_count <= 16'b0;
            clocks_ready <= 1'b0;
        end
        else if (!clocks_ready) begin
            clocks_ready_count <= clocks_ready_count + 1'b1;
            clocks_ready <= (clocks_ready_count == 16'hffff);
        end
    end

    ///////////////////////////////////////////////////////////////////////
    // Create sync reset signals
    ///////////////////////////////////////////////////////////////////////
    assign eth_phy_rst_n = 1'b1;


    ///////////////////////////////////////////////////////////////////////
    // bus signals
    ///////////////////////////////////////////////////////////////////////
    wire [63:0] ctrl_tdata, resp_tdata, rx_tdata, tx_tdata;
    wire ctrl_tlast, resp_tlast, rx_tlast, tx_tlast;
    wire ctrl_tvalid, resp_tvalid, rx_tvalid, tx_tvalid;
    wire ctrl_tready, resp_tready, rx_tready, tx_tready;

    //====================================================
    // chdr stream control
    //====================================================
    eth_radio_stream_control#(
        .CHDR_W                    ( 64 ),
        .USER_W                    ( 16 ),
        .BYPASS_RX_DEEP_FIFO       ( 1 )
    )u_eth_radio_stream_control(
        .clk                       ( bus_clk                   ),
        .rst                       ( bus_rst                   ),
        .e2v_tdata                 ( x2v_tdata                 ),
        .e2v_tuser                 ( x2v_tuser                 ),
        .e2v_tlast                 ( x2v_tlast                 ),
        .e2v_tvalid                ( x2v_tvalid                ),
        .e2v_tready                ( x2v_tready                ),
        .ctrl_tdata                ( ctrl_tdata                ),
        .ctrl_tlast                ( ctrl_tlast                ),
        .ctrl_tvalid               ( ctrl_tvalid               ),
        .ctrl_tready               ( ctrl_tready               ),
        
        .h2c_fifo_pre_tdata        ( h2c_fifo_pre_tdata        ),
        .h2c_fifo_pre_tvalid       ( h2c_fifo_pre_tvalid       ),
        .h2c_fifo_pre_tready       ( h2c_fifo_pre_tready       ),
        .h2c_fifo_post_tdata       ( h2c_fifo_post_tdata       ),
        .h2c_fifo_post_tvalid      ( h2c_fifo_post_tvalid      ),
        .h2c_fifo_post_tready      ( h2c_fifo_post_tready      ),
        .c2h_fifo_pre_tdata        ( c2h_fifo_pre_tdata        ),
        .c2h_fifo_pre_tvalid       ( c2h_fifo_pre_tvalid       ),
        .c2h_fifo_pre_tready       ( c2h_fifo_pre_tready       ),
        .c2h_fifo_post_tdata       ( c2h_fifo_post_tdata       ),
        .c2h_fifo_post_tvalid      ( c2h_fifo_post_tvalid      ),
        .c2h_fifo_post_tready      ( c2h_fifo_post_tready      ),
        .tx_tdata                  ( tx_tdata                  ),
        .tx_tlast                  ( tx_tlast                  ),
        .tx_tvalid                 ( tx_tvalid                 ),
        .tx_tready                 ( tx_tready                 ),
        .resp_tdata                ( resp_tdata                ),
        .resp_tlast                ( resp_tlast                ),
        .resp_tvalid               ( resp_tvalid               ),
        .resp_tready               ( resp_tready               ),
        .rx_tdata                  ( rx_tdata                  ),
        .rx_tlast                  ( rx_tlast                  ),
        .rx_tvalid                 ( rx_tvalid                 ),
        .rx_tready                 ( rx_tready                 ),
        .v2e_tdata                 ( v2x_tdata                 ),
        .v2e_tuser                 ( v2x_tuser                 ),
        .v2e_tlast                 ( v2x_tlast                 ),
        .v2e_tvalid                ( v2x_tvalid                ),
        .v2e_tready                ( v2x_tready                )
    );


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
    axi_fifo_2clk #(.WIDTH(1+16+64), .SIZE(5)) x2v_fifo_2clk_i (
        .reset(eth_rst),
        .i_aclk(eth_clk),
        .i_tdata({x2v_tlast_x, x2v_tuser_x, x2v_tdata_x}),
        .i_tvalid(x2v_tvalid_x),
        .i_tready(x2v_tready_x),
        .o_aclk(bus_clk),
        .o_tdata({x2v_tlast, x2v_tuser, x2v_tdata}),
        .o_tvalid(x2v_tvalid),
        .o_tready(x2v_tready)
    );

    // Clock crossing fifo from sfp(bus_clk) to dma(clk40)
    axi_fifo_2clk #(.WIDTH(1+16+64), .SIZE(5)) v2x_fifo_2clk_i (
        .reset(bus_rst),
        .i_aclk(bus_clk),
        .i_tdata({v2x_tlast, v2x_tuser, v2x_tdata}),
        .i_tvalid(v2x_tvalid),
        .i_tready(v2x_tready),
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