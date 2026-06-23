`timescale 1ns / 1ps
`default_nettype none
module sfp_chdr_cpu_xport_axi_1g(
    input   wire        clk     ,
    input   wire        rst     ,

    //====================================================
    // sfp eth rx and distribute
    //====================================================
    // 10g sfp to xport
    input   wire [31:0]     m_eth_rx_tdata,
    input   wire [3:0]      m_eth_rx_tkeep,
    input   wire            m_eth_rx_tlast,
    input   wire            m_eth_rx_tvalid,
    output  wire            m_eth_rx_tready,

    input   wire [31:0]     rxc_e2x_tdata,
    input   wire [3:0]      rxc_e2x_tkeep,
    input   wire            rxc_e2x_tlast,
    input   wire            rxc_e2x_tvalid,
    output  wire            rxc_e2x_tready,


    // xport to chdr vita
    output  wire [63:0]     x2v_tdata,
    output  wire            x2v_tlast,
    output  wire [15:0]     x2v_tuser,
    output  wire            x2v_tvalid,
    input   wire            x2v_tready,

    // xport to arm cpu
    output  wire [31:0]     x2c_tdata,
    output  wire [3:0]      x2c_tkeep,
    output  wire            x2c_tlast,
    input   wire            x2c_tready,
    output  wire            x2c_tvalid,

    output  wire [31:0]     rxc_x2c_tdata,
    output  wire [3:0]      rxc_x2c_tkeep,
    output  wire            rxc_x2c_tlast,
    output  wire            rxc_x2c_tvalid,
    input   wire            rxc_x2c_tready,


    //====================================================
    // sfp eth aggregation and tx
    //====================================================
    // arm cpu to xport
    input   wire [31:0]     c2x_tdata,
    input   wire [3:0]      c2x_tkeep,
    input   wire            c2x_tlast,
    output  wire            c2x_tready,
    input   wire            c2x_tvalid,

    input   wire [31:0]     txc_c2x_tdata,
    input   wire [3:0]      txc_c2x_tkeep,
    input   wire            txc_c2x_tlast,
    input   wire            txc_c2x_tvalid,
    output  wire            txc_c2x_tready,

    // chdr vita to xport
    input   wire [63:0]     v2x_tdata,
    input   wire            v2x_tlast,
    input   wire [15:0]     v2x_tuser,
    output  wire            v2x_tready,
    input   wire            v2x_tvalid,


    // xport to 10g sfp
    output  wire [31:0]     s_eth_tx_tdata,
    output  wire [3:0]      s_eth_tx_tkeep,
    output  wire            s_eth_tx_tlast,
    input   wire            s_eth_tx_tready,
    output  wire            s_eth_tx_tvalid,

    output  wire [31:0]     txc_x2e_tdata,
    output  wire [3:0]      txc_x2e_tkeep,
    output  wire            txc_x2e_tlast,
    output  wire            txc_x2e_tvalid,
    input   wire            txc_x2e_tready

);

    localparam  MAC_ADDR = 48'h000A35000122;
    localparam  IP_ADDR = {8'd192, 8'd168, 8'd1, 8'd10} ;

    wire [63:0]     e2x_tdata;
    wire [111:0]    e2x_tuser;
    wire            e2x_tlast, e2x_tvalid, e2x_tready;


    wire [63:0]     x2e_tdata;
    wire [111:0]    x2e_tuser;
    wire            x2e_tlast, x2e_tvalid, x2e_tready;

    wire [31:0]     x2b_tdata;
    wire [3:0]      x2b_tkeep;
    wire            x2b_tlast;
    wire            x2b_tvalid;
    wire            x2b_tready;

    wire [31:0]     rxc_x2b_tdata;
    wire [3:0]      rxc_x2b_tkeep;
    wire            rxc_x2b_tlast;
    wire            rxc_x2b_tready;
    wire            rxc_x2b_tvalid;

    wire [31:0]     e2b_tdata   ;
    wire [3:0]      e2b_tkeep   ;
    wire [111:0]    e2b_tuser   ;
    wire            e2b_tlast   ;
    wire            e2b_tvalid  ;
    wire            e2b_tready  ;

    eth_ipv4_chdr64_dispatch_axi_1g_32bit u_eth_ipv4_chdr64_dispatch_axi_1g_32bit(
        .clk                ( clk                   ),
        .rst                ( rst                   ),
        .s_mac_tdata        ( m_eth_rx_tdata        ),
        .s_mac_tkeep        ( m_eth_rx_tkeep        ),
        .s_mac_tlast        ( m_eth_rx_tlast        ),
        .s_mac_tvalid       ( m_eth_rx_tvalid       ),
        .s_mac_tready       ( m_eth_rx_tready       ),
        .rxc_e2x_tdata      ( rxc_e2x_tdata         ),
        .rxc_e2x_tkeep      ( rxc_e2x_tkeep         ),
        .rxc_e2x_tlast      ( rxc_e2x_tlast         ),
        .rxc_e2x_tvalid     ( rxc_e2x_tvalid        ),
        .rxc_e2x_tready     ( rxc_e2x_tready        ),
        .m_uoe_tdata        ( e2b_tdata             ),
        .m_uoe_tuser        ( e2b_tuser             ),
        .m_uoe_tlast        ( e2b_tlast             ),
        .m_uoe_tvalid       ( e2b_tvalid            ),
        .m_uoe_tready       ( e2b_tready            ),
        .m_cpu_tdata        ( x2b_tdata             ),
        .m_cpu_tkeep        ( x2b_tkeep             ),
        .m_cpu_tlast        ( x2b_tlast             ),
        .m_cpu_tvalid       ( x2b_tvalid            ),
        .m_cpu_tready       ( x2b_tready            ),
        .rxc_x2c_tdata      ( rxc_x2b_tdata         ),
        .rxc_x2c_tkeep      ( rxc_x2b_tkeep         ),
        .rxc_x2c_tlast      ( rxc_x2b_tlast         ),
        .rxc_x2c_tvalid     ( rxc_x2b_tvalid        ),
        .rxc_x2c_tready     ( rxc_x2b_tready        ),
        .my_eth_addr        ( MAC_ADDR              ),
        .my_ipv4_addr       ( IP_ADDR               ),
        .my_udp_chdr_port   ( 49153                 )
    );


    xport_to_axidma u_xport_to_axidma(
        .clk            ( clk            ),
        .rst            ( rst            ),
        .x2b_tdata      ( x2b_tdata      ),
        .x2b_tkeep      ( x2b_tkeep      ),
        .x2b_tlast      ( x2b_tlast      ),
        .x2b_tvalid     ( x2b_tvalid     ),
        .x2b_tready     ( x2b_tready     ),
        .rxc_x2b_tdata  ( rxc_x2b_tdata  ),
        .rxc_x2b_tkeep  ( rxc_x2b_tkeep  ),
        .rxc_x2b_tlast  ( rxc_x2b_tlast  ),
        .rxc_x2b_tvalid ( rxc_x2b_tvalid ),
        .rxc_x2b_tready ( rxc_x2b_tready ),
        .x2c_tdata      ( x2c_tdata      ),
        .x2c_tkeep      ( x2c_tkeep      ),
        .x2c_tlast      ( x2c_tlast      ),
        .x2c_tready     ( x2c_tready     ),
        .x2c_tvalid     ( x2c_tvalid     ),
        .rxc_x2c_tdata  ( rxc_x2c_tdata  ),
        .rxc_x2c_tkeep  ( rxc_x2c_tkeep  ),
        .rxc_x2c_tlast  ( rxc_x2c_tlast  ),
        .rxc_x2c_tvalid ( rxc_x2c_tvalid ),
        .rxc_x2c_tready  ( rxc_x2c_tready  )
    );





  axis32_to_axis64 u_axis32_to_axis64_mac(
      .clk           ( clk           ),
      .rst           ( rst           ),
      .s_axis_tdata  ( e2b_tdata  ),
      .s_axis_tkeep  ( e2b_tkeep  ),
      .s_axis_tuser  ( e2b_tuser  ),
      .s_axis_tvalid ( e2b_tvalid ),
      .s_axis_tlast  ( e2b_tlast  ),
      .s_axis_tready ( e2b_tready ),
      .m_axis_tdata  ( e2x_tdata  ),
      .m_axis_tkeep  (   ),
      .m_axis_tuser  ( e2x_tuser  ),
      .m_axis_tvalid ( e2x_tvalid ),
      .m_axis_tlast  ( e2x_tlast  ),
      .m_axis_tready ( e2x_tready  )
  );




    xport_route#(
      .CHDR_W      ( 64 ),
      .KEY_W       ( 16 ),
      .VAL_W       ( 112 ),
      .TBL_SIZE    ( 6 )
    )uoe_xport_route(
        .clk         ( clk         ),
        .rst         ( rst         ),
        .e2x_tdata   ( e2x_tdata   ),
        .e2x_tuser   ( e2x_tuser   ),
        .e2x_tvalid  ( e2x_tvalid  ),
        .e2x_tlast   ( e2x_tlast   ),
        .e2x_tready  ( e2x_tready  ),

        .x2v_tdata   ( x2v_tdata   ),
        .x2v_tuser   ( x2v_tuser   ),
        .x2v_tvalid  ( x2v_tvalid  ),
        .x2v_tlast   ( x2v_tlast   ),
        .x2v_tready  ( x2v_tready  ),

        .v2x_tdata   ( v2x_tdata   ),
        .v2x_tuser   ( v2x_tuser   ),
        .v2x_tvalid  ( v2x_tvalid  ),
        .v2x_tlast   ( v2x_tlast   ),
        .v2x_tready  ( v2x_tready  ),

        .x2e_tdata   ( x2e_tdata   ),
        .x2e_tuser   ( x2e_tuser   ),
        .x2e_tvalid  ( x2e_tvalid  ),
        .x2e_tlast   ( x2e_tlast   ),
        .x2e_tready  ( x2e_tready  )
    );



    wire [63:0] x2e_framed_tdata  ;
    wire [7:0]  x2e_framed_tkeep  ;
    wire        x2e_framed_tlast  ;
    wire        x2e_framed_tvalid ;
    wire        x2e_framed_tready ;


    wire [31:0] x2e_32_tdata  ;
    wire [3:0]  x2e_32_tkeep  ;
    wire        x2e_32_tlast  ;
    wire        x2e_32_tvalid ;
    wire        x2e_32_tready ;

    uoe_packet_gen_ultrascale u_uoe_packet_gen(
        .clk               ( clk               ),
        .rst               ( rst               ),
        .my_eth_addr       ( MAC_ADDR          ),
        .my_ipv4_addr      ( IP_ADDR           ),

        .x2e_tdata         ( x2e_tdata         ),
        .x2e_tuser         ( x2e_tuser         ),
        .x2e_tlast         ( x2e_tlast         ),
        .x2e_tvalid        ( x2e_tvalid        ),
        .x2e_tready        ( x2e_tready        ),

        .x2e_framed_tdata  ( x2e_framed_tdata  ),
        .x2e_framed_tkeep  ( x2e_framed_tkeep  ),
        .x2e_framed_tlast  ( x2e_framed_tlast  ),
        .x2e_framed_tvalid ( x2e_framed_tvalid ),
        .x2e_framed_tready ( x2e_framed_tready )
    );


    axis64_to_axis32 u_axis64_to_axis32_mac(
        .clk           ( clk           ),
        .rst           ( rst           ),
        .s_axis_tdata  ( x2e_framed_tdata  ),
        .s_axis_tkeep  ( x2e_framed_tkeep  ),
        .s_axis_tvalid ( x2e_framed_tvalid ),
        .s_axis_tlast  ( x2e_framed_tlast  ),
        .s_axis_tready ( x2e_framed_tready ),
        .m_axis_tdata  ( x2e_32_tdata  ),
        .m_axis_tkeep  ( x2e_32_tkeep  ),
        .m_axis_tvalid ( x2e_32_tvalid ),
        .m_axis_tlast  ( x2e_32_tlast  ),
        .m_axis_tready ( x2e_32_tready  )
    );


    //  axi_mux #(
    //     .SIZE(2), .PRIO(0), .WIDTH(32+4), .PRE_FIFO_SIZE(0), .POST_FIFO_SIZE(1)
    //   ) eth_mux_i (
    //     .clk(clk), .reset(rst), .clear(1'b0),
    //     .i_tdata({c2x_tkeep, c2x_tdata, x2e_32_tkeep, x2e_32_tdata}), .i_tlast({c2x_tlast, x2e_32_tlast}),
    //     .i_tvalid({c2x_tvalid, x2e_32_tvalid}), .i_tready({c2x_tready, x2e_32_tready}),
    //     .o_tdata({s_eth_tx_tkeep, s_eth_tx_tdata}), .o_tlast(s_eth_tx_tlast),
    //     .o_tvalid(s_eth_tx_tvalid), .o_tready(s_eth_tx_tready)
    //   );

    tx_uoe_c2x_mux u_tx_uoe_c2x_mux(
        .clk             ( clk             ),
        .rst             ( rst             ),
        .txc_c2x_tdata   ( txc_c2x_tdata   ),
        .txc_c2x_tkeep   ( txc_c2x_tkeep   ),
        .txc_c2x_tlast   ( txc_c2x_tlast   ),
        .txc_c2x_tvalid  ( txc_c2x_tvalid  ),
        .txc_c2x_tready  ( txc_c2x_tready  ),
        .c2x_tdata       ( c2x_tdata       ),
        .c2x_tkeep       ( c2x_tkeep       ),
        .c2x_tlast       ( c2x_tlast       ),
        .c2x_tready      ( c2x_tready      ),
        .c2x_tvalid      ( c2x_tvalid      ),
        .uoe_tdata       ( x2e_32_tdata    ),
        .uoe_tkeep       ( x2e_32_tkeep    ),
        .uoe_tlast       ( x2e_32_tlast    ),
        .uoe_tready      ( x2e_32_tready   ),
        .uoe_tvalid      ( x2e_32_tvalid   ),
        .txc_x2e_tdata   ( txc_x2e_tdata   ),
        .txc_x2e_tkeep   ( txc_x2e_tkeep   ),
        .txc_x2e_tlast   ( txc_x2e_tlast   ),
        .txc_x2e_tvalid  ( txc_x2e_tvalid  ),
        .txc_x2e_tready  ( txc_x2e_tready  ),
        .x2e_tdata       ( s_eth_tx_tdata  ),
        .x2e_tkeep       ( s_eth_tx_tkeep  ),
        .x2e_tlast       ( s_eth_tx_tlast  ),
        .x2e_tvalid      ( s_eth_tx_tvalid ),
        .x2e_tready      ( s_eth_tx_tready )
    );

     

    // wire [255:0] probe0;
    // assign probe0 = {
    //     m_eth_rx_tdata,
    //     m_eth_rx_tkeep,
    //     m_eth_rx_tlast,
    //     m_eth_rx_tvalid,
    //     m_eth_rx_tready,
    //     rxc_e2x_tdata,
    //     rxc_e2x_tkeep,
    //     rxc_e2x_tlast,
    //     rxc_e2x_tvalid,
    //     rxc_e2x_tready,
    //     x2c_tdata,
    //     x2c_tkeep,
    //     x2c_tlast,
    //     x2c_tready,
    //     x2c_tvalid,
    //     rxc_x2c_tdata,
    //     rxc_x2c_tkeep,
    //     rxc_x2c_tlast,
    //     rxc_x2c_tvalid,
    //     rxc_x2c_tready,

    //     c2x_tdata,
    //     c2x_tkeep,
    //     c2x_tlast,
    //     c2x_tready,
    //     c2x_tvalid,

    //     txc_c2x_tdata,
    //     txc_c2x_tkeep,
    //     txc_c2x_tlast,
    //     txc_c2x_tvalid,
    //     txc_c2x_tready


    // };
    // ila_eth u_ila_eth (
    //     .clk(clk), // input wire clk


    //     .probe0(probe0) // input wire [255:0] probe0
    // );
endmodule
`default_nettype wire