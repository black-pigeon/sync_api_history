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
//  xport to user module, generate a key:value map, if this key_value
//  is not store in the kv_map, then write this key:value into kv_map.
//  The tuser signal to the downstream module is the udp port.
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
module xport2user#(
    parameter        CHDR_W       = 64,
    parameter        VAL_W     = 112,
    parameter        KEY_W     = 16
  )(
    input   wire                    clk     ,
    input   wire                    rst     ,
    
    /* input stream */
    input   wire    [CHDR_W-1: 0]       e2x_tdata   ,
    input   wire    [VAL_W-1:0]         e2x_tuser   ,
    input   wire                        e2x_tvalid  ,
    input   wire                        e2x_tlast   ,
    output  wire                        e2x_tready  ,

    /* output stream */
    output  wire    [CHDR_W-1: 0]       x2v_tdata   ,
    output  wire    [KEY_W-1:0]         x2v_tuser   ,
    output  wire                        x2v_tvalid  ,
    output  wire                        x2v_tlast   ,
    input   wire                        x2v_tready  ,

    output  reg     [111:0]             udp_49200_connection_info,
    output  reg     [111:0]             udp_49202_connection_info,
    output  reg     [111:0]             udp_49203_connection_info,
    output  reg     [111:0]             udp_49204_connection_info

    // /* kv map insert and search */
    // output  reg                     insert_key_stb  ,
    // output  wire    [KEY_W-1 :0]    insert_key      ,
    // output  wire    [VAL_W-1 :0]    insert_value    ,

    // output  reg                     find_key_stb    ,
    // output  wire    [KEY_W-1:0]     find_key        ,
    // input   wire                    kv_map_busy   ,
    // input   wire                    find_res_stb    ,
    // input   wire                    find_res_match  ,
    // input   wire    [VAL_W-1:0]     find_res_value  
);

    //====================================================
    // parameter define
    //====================================================
    localparam IDLE         = 5'b00001;
    localparam FIND         = 5'b00010;
    localparam INSERT       = 5'b00100;
    localparam INSERT_WAIT  = 5'b01000;
    localparam SKIP_INSERT  = 5'b10000;

    //====================================================
    //internal signals and registers
    //====================================================
    reg     [4:0]   state;
    wire            key_value_tvalid     ;
    reg             key_value_tready     ;
    reg     [VAL_W-1:0] insert_value_last_time   ;




    
    axi_fifo #(
        .WIDTH(64+32+1),.SIZE(6)
    ) x2v_pipe (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata({e2x_tlast, e2x_tuser[VAL_W-1 -:16], e2x_tdata}),
        .i_tvalid(e2x_tvalid), .i_tready(e2x_tready),
        .o_tdata({x2v_tlast, x2v_tuser, x2v_tdata}),
        .o_tvalid(x2v_tvalid), .o_tready(x2v_tready),
        .space(), .occupied()
    );

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            udp_49200_connection_info <= 'd0;
            udp_49202_connection_info <= 'd0;
            udp_49203_connection_info <= 'd0;
            udp_49204_connection_info <= 'd0;
        end else if (e2x_tvalid) begin
            case (e2x_tuser[VAL_W-1 -:16])
                49200: udp_49200_connection_info <= e2x_tuser;
                49202: udp_49202_connection_info <= e2x_tuser;
                49203: udp_49203_connection_info <= e2x_tuser;
                49204: udp_49204_connection_info <= e2x_tuser;
                default : begin
                    udp_49200_connection_info <= udp_49200_connection_info;
                    udp_49202_connection_info <= udp_49202_connection_info;
                    udp_49203_connection_info <= udp_49203_connection_info;
                    udp_49204_connection_info <= udp_49204_connection_info;
                end
            endcase
        end
    end
    

   

endmodule