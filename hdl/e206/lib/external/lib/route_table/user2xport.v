// --------------------------------------------------------------------------------
// Copyright (c) 2019 ~ 2022 by MicroPhase Technologies Inc. 
// --------------------------------------------------------------------------------
//
// Disclaimer:
//
//  This VHDL/Verilog or C/C++ source code is intended as a design reference
//  which illustrates how these types of functions can be implemented.
//  It is the user's responsibility to verify their design for
//  consistency and functionality through the use of formal
//  verification methods.  MicroPhase provides no warranty regarding the use 
//  or functionality of this code.
//
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//           
//                     MicroPhase Technologies Inc
//                     Shanghai, China
//
//                     web: http://www.microphase.cn/   
//                     email: support@microphase.cn
//
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//
// Major Functions:	
//  user to xport module, read the kv_map for current stream to get
//  the route information.
//
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//
// License: LGPL-3.0-or-later
// 
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//
// Revision History:
// Date          By            Revision    Change Description
//---------------------------------------------------------------------
// 2022-10-09     Chaochen Wei  1.0         Original
// 
// 
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
module user2xport#(
    parameter        CHDR_W    = 64,
    parameter        KEY_W     = 16,
    parameter        VAL_W     = 112
)(
    input   wire                    clk     ,
    input   wire                    rst     ,
    
    /* input stream */
    input   wire    [CHDR_W-1: 0]       v2x_tdata   ,
    input   wire    [KEY_W-1:0]         v2x_tuser   ,
    input   wire                        v2x_tvalid  ,
    input   wire                        v2x_tlast   ,
    output  wire                        v2x_tready  ,

    /* output stream */
    output  wire    [CHDR_W-1: 0]       x2e_tdata   ,
    output  reg     [VAL_W-1:0]         x2e_tuser   ,
    output  wire                        x2e_tvalid  ,
    output  wire                        x2e_tlast   ,
    input   wire                        x2e_tready  ,

    /* kv map search */
    input   wire     [111:0]             udp_49200_connection_info,
    input   wire     [111:0]             udp_49202_connection_info,
    input   wire     [111:0]             udp_49203_connection_info,
    input   wire     [111:0]             udp_49204_connection_info

);

    //====================================================
    //parameter define
    //====================================================
    localparam IDLE = 2'b01;
    localparam FRAME = 2'b10;


    //====================================================
    //insternal signals 
    //====================================================
    reg     [1:0]   state;


    wire        o_x2e_data_tvalid, o_x2e_user_tvalid;
    wire        o_x2e_data_tready, o_x2e_user_tready;
  
    // axi_fifo #(
    //   .WIDTH(VAL_W),.SIZE(8)
    // ) route_info_fifo_i (
    //   .clk(clk), .reset(rst), .clear(1'b0),
    //   .i_tdata(find_res_value),
    //   .i_tvalid(find_res_stb & find_res_match ), .i_tready(/* Always ready */),
    //   .o_tdata(x2e_tuser),
    //   .o_tvalid(o_x2e_user_tvalid), .o_tready(o_x2e_user_tready),
    //   .space(), .occupied()
    // );

    
    wire [15:0] v2x_tuser_tmp;
    axi_packet_gate #(
      .WIDTH(CHDR_W+KEY_W), .SIZE(11), .USE_AS_BUFF(1), .MIN_PKT_SIZE(1)
    ) packet_gate_fifo_i (
      .clk(clk), .reset(rst), .clear(1'b0),
      .i_tdata({v2x_tdata, v2x_tuser}), .i_tlast(v2x_tlast), .i_terror(1'b0 /* this should zero*/ ),
      .i_tvalid(v2x_tvalid), .i_tready(v2x_tready),
      .o_tdata({x2e_tdata, v2x_tuser_tmp}), .o_tlast(x2e_tlast),
      .o_tvalid(x2e_tvalid), .o_tready(x2e_tready)
    );

    always @(*) begin
        case(v2x_tuser_tmp) 
            49200: x2e_tuser = udp_49200_connection_info;
            49202: x2e_tuser = udp_49202_connection_info;
            49203: x2e_tuser = udp_49203_connection_info;
            49204: x2e_tuser = udp_49204_connection_info;
            default : begin
                x2e_tuser = 'd0;
            end
        endcase
    end




    
endmodule