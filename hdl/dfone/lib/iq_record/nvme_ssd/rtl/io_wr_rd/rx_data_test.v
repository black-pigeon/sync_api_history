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
module rx_data_test #
(
    parameter DATA_WIDTH = 256,
    parameter KEEP_WIDTH = 32,
    parameter [63:0] AXIS_EXPECTED_BYTES = 64'h0000_0000_4000_0000
)
(
    input  wire                   clk,
    input  wire                   rst_n,

    input  wire                   test_enable,
    input  wire                   stat_clear,

    input  wire                   rd_start,
    input  wire                   rd_done,
    input  wire                   rd_error,
    input  wire                   data_check_enable,

    input  wire                   m_axis_tvalid,
    output reg                    m_axis_tready,
    input  wire [DATA_WIDTH-1:0]  m_axis_tdata,
    input  wire [KEEP_WIDTH-1:0]  m_axis_tkeep,
    input  wire                   m_axis_tlast,

    output reg                    measure_active,
    output reg  [63:0]            measure_cycle_count,
    output reg                    axis_data_error
);

reg [DATA_WIDTH-1:0] axis_data_counter;
reg [63:0]           axis_byte_count;
reg                  axis_last_seen;

wire                 axis_fire_w;
wire [5:0]           axis_byte_count_w;
wire [DATA_WIDTH-1:0] axis_keep_mask_w;
wire [63:0]          axis_byte_count_next_w;
wire                 axis_last_seen_next_w;
wire                 axis_beat_data_error_w;
wire                 axis_final_data_error_w;

assign axis_fire_w = m_axis_tready && m_axis_tvalid;
assign axis_byte_count_w = axis_keep_count(m_axis_tkeep);
assign axis_keep_mask_w = axis_mask_from_keep(m_axis_tkeep);
assign axis_byte_count_next_w = axis_byte_count +
                                (axis_fire_w ? {58'd0, axis_byte_count_w} : 64'd0);
assign axis_last_seen_next_w = axis_fire_w ? m_axis_tlast : axis_last_seen;
assign axis_beat_data_error_w = data_check_enable && axis_fire_w &&
                                (m_axis_tkeep != {KEEP_WIDTH{1'b0}}) &&
                                ((m_axis_tdata & axis_keep_mask_w) !=
                                 (axis_data_counter & axis_keep_mask_w));
assign axis_final_data_error_w = data_check_enable && rd_done &&
                                 ((axis_byte_count_next_w != AXIS_EXPECTED_BYTES) ||
                                  !axis_last_seen_next_w);

function [5:0] axis_keep_count;
    input [KEEP_WIDTH-1:0] keep;
    integer i;
    begin
        axis_keep_count = 6'd0;
        for (i = 0; i < KEEP_WIDTH; i = i + 1) begin
            if (keep[i]) begin
                axis_keep_count = axis_keep_count + 1'b1;
            end
        end
    end
endfunction

function [DATA_WIDTH-1:0] axis_mask_from_keep;
    input [KEEP_WIDTH-1:0] keep;
    integer i;
    begin
        axis_mask_from_keep = {DATA_WIDTH{1'b0}};
        for (i = 0; i < KEEP_WIDTH; i = i + 1) begin
            if (keep[i]) begin
                axis_mask_from_keep[(i*8) +: 8] = 8'hFF;
            end
        end
    end
endfunction

always @(posedge clk) begin
    if (!rst_n) begin
        m_axis_tready       <= 1'b0;
        measure_active      <= 1'b0;
        measure_cycle_count <= 64'd0;
        axis_data_error     <= 1'b0;
        axis_data_counter   <= {DATA_WIDTH{1'b0}};
        axis_byte_count     <= 64'd0;
        axis_last_seen      <= 1'b0;
    end
    else begin
        m_axis_tready <= test_enable;

        if (rd_start) begin
            measure_active      <= 1'b1;
            measure_cycle_count <= 64'd0;
            axis_data_error     <= 1'b0;
            axis_data_counter   <= {DATA_WIDTH{1'b0}};
            axis_byte_count     <= 64'd0;
            axis_last_seen      <= 1'b0;
        end
        else begin
            if (rd_done || rd_error) begin
                measure_active <= 1'b0;
            end
            else if (measure_active) begin
                measure_cycle_count <= measure_cycle_count + 64'd1;
            end

            if (stat_clear) begin
                measure_cycle_count <= 64'd0;
                axis_data_error     <= 1'b0;
                axis_data_counter   <= {DATA_WIDTH{1'b0}};
                axis_byte_count     <= 64'd0;
                axis_last_seen      <= 1'b0;
            end
            else begin
                if (axis_fire_w) begin
                    axis_byte_count   <= axis_byte_count_next_w;
                    axis_last_seen    <= m_axis_tlast;
                    axis_data_counter <= axis_data_counter + {{(DATA_WIDTH-1){1'b0}}, 1'b1};
                end

                if (axis_beat_data_error_w || axis_final_data_error_w) begin
                    axis_data_error <= 1'b1;
                end
            end
        end
    end
end
// `ifdef SYNTHESIS
// wire [69:0] probe0;
// ila_1 ila_tx (
//     .clk   (clk),
//     .probe0(probe0)
// );

// assign probe0 = {
//     rd_start,
//     rd_done,
//     rd_error,
//     measure_active,
//     measure_cycle_count
  


// };
// // `endif
endmodule
