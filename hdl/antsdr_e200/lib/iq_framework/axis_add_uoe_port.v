// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : axis_add_uoe_port
// Create 	 : 2025-06-18
// Revise 	 : 2025-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : add tuser info to axi-stream
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module axis_add_uoe_port(
    input   wire            clk,
    input   wire            rst,
    input   wire    [63:0]  i_tdata     ,
    input   wire    [7:0]   i_tkeep     ,
    input   wire            i_tvalid    ,
    input   wire            i_tlast     ,
    output  wire            i_tready    ,

    output  wire    [63:0]  o_tdata     ,
    output  wire    [7:0]   o_tkeep     ,
    output  wire    [15:0]  o_tuser     ,
    output  wire            o_tvalid    ,
    output  wire            o_tlast     ,
    input   wire            o_tready    
    );


    localparam MX_IDLE = 4'b0001;
    localparam MX_0    = 4'b0010;
    localparam MX_1    = 4'b0100;
    localparam MX_DUMP = 4'b1000;


    localparam  PACKET_TYPE_CTRL    = 16'h5501;
    localparam  PACKET_TYPE_RESP    = 16'h5502;
    localparam  PACKET_TYPE_RX_IQ   = 16'h5503;
    localparam  PACKET_TYPE_TX_IQ   = 16'h5504;
    localparam  PACKET_TYPE_TX_FC   = 16'h5505;


    reg [3:0] 	  mx_state;


    always @(posedge clk ) begin
        if (rst==1'b1) begin
            mx_state <= MX_IDLE;
        end else begin
            case (mx_state)
                MX_IDLE : begin
                    if (i_tvalid & i_tdata[63:48] == PACKET_TYPE_TX_FC) begin
                        //如果是Flow control包进入mx_0
                        mx_state <= MX_0;
                    end else if (i_tvalid & i_tdata[63:48] == PACKET_TYPE_RX_IQ) begin
                        // 如果是RX数据进入mx_1
                        mx_state <= MX_1;
                    end else if (i_tvalid) begin
                        mx_state <= MX_DUMP;
                    end
                end 

                MX_0 : begin
                    if (i_tvalid & i_tready & i_tlast) begin
                        mx_state <= MX_IDLE;
                    end
                end

                MX_1 : begin
                    if (i_tvalid & i_tready & i_tlast) begin
                        mx_state <= MX_IDLE;
                    end
                end

                MX_DUMP : begin
                    if (i_tvalid & i_tready & i_tlast) begin
                        mx_state <= MX_IDLE;
                    end
                end

                default : begin
                    mx_state <= MX_IDLE;
                end
            endcase
        end
    end

    reg [15:0]  o_tuser_int;

    always @(*) begin
        case(mx_state)
            MX_0 : begin
                o_tuser_int = 49202;
            end

            MX_1 : begin
                o_tuser_int = 49200;
            end

            default : begin
                o_tuser_int = 49200;
            end
        endcase
    end

    assign i_tready = ((mx_state == MX_0) | (mx_state == MX_1) | (mx_state == MX_DUMP)) & o_tready;
    assign o_tvalid = ((mx_state == MX_0) | (mx_state == MX_1)) & i_tvalid;
    assign o_tlast = i_tlast;
    assign o_tdata = i_tdata;
    assign o_tuser = o_tuser_int;
    assign o_tkeep = i_tkeep;

    
    // wire [255:0] probe0;
    // assign probe0 = {
    //     i_tdata,
    //     i_tkeep,
    //     i_tvalid,
    //     i_tlast,
    //     i_tready,
    //     o_tdata,
    //     o_tkeep,
    //     o_tuser,
    //     o_tvalid,
    //     o_tlast,
    //     o_tready,
    //     mx_state
    // };
    // ila_256 u_ila_tx (
    //     .clk(clk), // input wire clk


    //     .probe0(probe0) // input wire [255:0] probe0
    // );

endmodule
`default_nettype wire