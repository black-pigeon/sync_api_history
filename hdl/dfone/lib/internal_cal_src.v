// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : internal_cal_src
// Create 	 : 2026-01-06
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module internal_cal_src(
    input   wire            clk,
    input   wire            rst,
    input   wire            tx_cal_send_en  ,
    input   wire            cal_src_sel     ,
    output  wire    [15:0]  tx_i            ,
    output  wire    [15:0]  tx_q
    );


    localparam SAMPLE_SIZE = 1024;
    wire signed [15:0] dds_i;
    wire signed [15:0] dds_q;
    wire signed [15:0] zc_i;
    wire signed [15:0] zc_q;
    reg [9:0]   rom_addr;
    wire signed [15:0] tx_dds_i;
    wire signed [15:0] tx_dds_q;
    dds_compiler_0 u_dds_compiler_tx (
        .aclk(clk),                                  // input wire aclk
        .s_axis_config_tvalid(tx_cal_send_en),  // input wire s_axis_config_tvalid
        .s_axis_config_tdata(32'd279620266),    // input wire [31 : 0] s_axis_config_tdata
        .m_axis_data_tvalid(),      // output wire m_axis_data_tvalid
        .m_axis_data_tdata({dds_q, dds_i})        // output wire [31 : 0] m_axis_data_tdata
    );

    cal_src_rom_i cal_src_rom_i (
        .clka(clk),    // input wire clka
        .addra(rom_addr),  // input wire [8 : 0] addra
        .douta(zc_i)  // output wire [15 : 0] douta
    );

    cal_src_q cal_src_rom_q (
        .clka(clk),    // input wire clka
        .addra(rom_addr),  // input wire [8 : 0] addra
        .douta(zc_q)  // output wire [15 : 0] douta
    );

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            rom_addr <= 'd0;
        end  else if (tx_cal_send_en & (rom_addr == SAMPLE_SIZE -1'b1)) begin
            rom_addr <= 'd0;
        end else if (tx_cal_send_en) begin
            rom_addr <= rom_addr + 1'b1;
        end
    end

    assign tx_dds_i = tx_cal_send_en ? {{4{dds_i[11]}},dds_i[11:0]} : 'd0;
    assign tx_dds_q = tx_cal_send_en ? {{4{dds_q[11]}},dds_q[11:0]} : 'd0;
    assign tx_i = cal_src_sel ? tx_dds_i : zc_i;
    assign tx_q = cal_src_sel ? tx_dds_q : zc_q;


endmodule
`default_nettype wire