`timescale 1ns / 1ps
//****************************************VSCODE PLUG-IN**********************************//
//----------------------------------------------------------------------------------------
// IDE :                   VSCODE     
// VSCODE plug-in version: Verilog-Hdl-Format-4.3.20260413
// VSCODE plug-in author : Jiang Percy
//----------------------------------------------------------------------------------------
//****************************************Copyright (c)***********************************//
// Copyright(C)            MicroPhase
// All rights reserved     
// File name:              
// Last modified Date:     2026/05/19 02:21:04
// Last Version:           V1.0
// Descriptions:           
//----------------------------------------------------------------------------------------
// Created by:             Lee
// Created date:           2026/05/19 02:21:04
// mail      :             gegege@microphase.cn
// Version:                V1.0
// TEXT NAME:              nvme_top_rd.v
// PATH:                   D:\A4_Temp_Code_AI\rtl\self\top\nvme_top_rd.v
// Descriptions:           
//----------------------------------------------------------------------------------------
//****************************************************************************************//
module axis_rc
(
    input  wire                           clk,
    input  wire                           rst_n,

    input  wire          [ 255: 0]      m_axis_rc_tdata,
    input  wire          [   7: 0]      m_axis_rc_tkeep,
    input  wire                         m_axis_rc_tlast,
    input  wire                         m_axis_rc_tvalid,
    output wire                         m_axis_rc_tready,
    input  wire          [  74: 0]      m_axis_rc_tuser,

    output wire                         cpl_valid      ,
    output wire          [   7: 0]      cpl_tag        ,
    output wire          [   2: 0]      cpl_status     ,
    output wire                         cpl_succeed    ,
    output wire          [  63: 0]      cpl_data       

);

localparam integer DESC_DW = 3;

reg                         cpl_valid_reg ;
reg          [   7: 0]      cpl_tag_reg   ;
reg          [   2: 0]      cpl_status_reg;
reg                         cpl_succeed_reg;
reg          [  63: 0]      cpl_data_reg  ;

wire                        rc_handshake  ;
wire                        rc_sof        ;
wire                        rc_discontinue;
wire         [  10: 0]      cpl_len_dw    ;
wire                        cpld_32b      ;
wire                        cpld_64b      ;
wire                        cpld_valid_w  ;
wire         [  63: 0]      cpld_data_w   ;

assign m_axis_rc_tready = 1'b1;
assign rc_handshake     = m_axis_rc_tvalid && m_axis_rc_tready;
assign rc_sof           = m_axis_rc_tuser[32];
assign rc_discontinue   = m_axis_rc_tuser[42];

assign cpl_len_dw       = m_axis_rc_tdata[42:32];
assign cpld_32b         = (cpl_len_dw == 11'd1);
assign cpld_64b         = (cpl_len_dw == 11'd2);
assign cpld_valid_w     = rc_handshake && rc_sof && !rc_discontinue &&
                          m_axis_rc_tlast && (cpld_32b || cpld_64b);
assign cpld_data_w      = m_axis_rc_tdata[(DESC_DW*32)+63:(DESC_DW*32)];

assign cpl_valid        = cpl_valid_reg;
assign cpl_tag          = cpl_tag_reg;
assign cpl_status       = cpl_status_reg;
assign cpl_succeed      = cpl_succeed_reg;
assign cpl_data         = cpl_data_reg;

always @(posedge clk) begin
    if (!rst_n) begin
        cpl_valid_reg  <= 1'b0;
        cpl_tag_reg    <= 8'd0;
        cpl_status_reg <= 3'd0;
        cpl_succeed_reg <= 1'b0;
        cpl_data_reg   <= 64'd0;
    end
    else begin
        cpl_valid_reg   <= 1'b0;
        cpl_succeed_reg <= 1'b0;

        if (cpld_valid_w) begin
            cpl_valid_reg  <= 1'b1;
            cpl_tag_reg    <= m_axis_rc_tdata[71:64];
            cpl_status_reg <= m_axis_rc_tdata[45:43];
            cpl_succeed_reg <= (m_axis_rc_tdata[45:43] == 3'b000);
            cpl_data_reg   <= cpld_64b ? cpld_data_w :
                              {32'd0, cpld_data_w[31:0]};
        end
    end
end

endmodule
