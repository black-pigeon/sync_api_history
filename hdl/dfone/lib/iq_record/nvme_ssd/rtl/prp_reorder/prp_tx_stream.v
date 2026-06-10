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
module prp_tx_stream #
(
    parameter DATA_WIDTH = 256,
    parameter KEEP_WIDTH = 32
)
(
    input  wire                  clk,
    input  wire                  rst_n,

    input  wire                  enable,
    input  wire                  stat_clear,

    input  wire                  wr_prp_tx_req_valid,
    input  wire [63:0]           wr_prp_tx_req_addr,
    input  wire [9:0]            wr_prp_tx_req_len_dw,
    output reg                   wr_prp_tx_valid,
    output reg  [DATA_WIDTH-1:0] wr_prp_tx_data,
    input  wire                  wr_prp_tx_ready,

    input  wire                  s_axis_tvalid,
    output wire                  s_axis_tready,
    input  wire [DATA_WIDTH-1:0] s_axis_tdata,
    input  wire [KEEP_WIDTH-1:0] s_axis_tkeep,
    input  wire                  s_axis_tlast,

    output reg                   busy,
    output reg                   error,
    output reg  [31:0]           req_count,
    output reg  [31:0]           done_count,
    output reg  [63:0]           beat_count,
    output reg  [63:0]           byte_count,
    output reg  [63:0]           last_req_addr,
    output reg  [9:0]            last_req_len_dw,
    output reg  [DATA_WIDTH-1:0] last_stream_data,
    output reg  [KEEP_WIDTH-1:0] last_stream_keep,
    output reg                   last_stream_last
);

localparam ST_IDLE          = 3'd0;
localparam ST_SEND          = 3'd1;
localparam ST_WAIT_REQ_DROP = 3'd2;
localparam ST_ERR           = 3'd3;

localparam integer DW_PER_BEAT = DATA_WIDTH / 32;
localparam [9:0] DW_PER_BEAT_10 = DW_PER_BEAT[9:0];

reg  [2:0]            state;
reg  [9:0]            req_dw_remaining;
reg  [DATA_WIDTH-1:0] stream_buf_data;
reg  [KEEP_WIDTH-1:0] stream_buf_keep;
reg                   stream_buf_last;
reg                   stream_buf_valid;

wire                  stream_buf_ready_w;
wire                  stream_take_w;
wire                  prp_fire_w;
wire [9:0]            send_dw_w;
wire [9:0]            rem_after_fire_w;
wire [9:0]            accept_dw_w;
wire [5:0]            send_byte_count_w;
wire [5:0]            stream_keep_count_w;
wire [5:0]            accept_keep_count_w;
wire                  keep_short_w;
wire                  req_done_fire_w;

assign stream_buf_ready_w = !wr_prp_tx_valid || wr_prp_tx_ready;
assign req_done_fire_w = prp_fire_w && (req_dw_remaining <= DW_PER_BEAT_10);
assign s_axis_tready = enable && (state == ST_SEND) &&
                       stream_buf_ready_w && !req_done_fire_w;
assign stream_take_w = s_axis_tvalid && s_axis_tready;
assign prp_fire_w    = wr_prp_tx_valid && wr_prp_tx_ready;
assign send_dw_w     = (req_dw_remaining >= DW_PER_BEAT_10) ?
                       DW_PER_BEAT_10 : req_dw_remaining;
assign rem_after_fire_w = (req_dw_remaining > DW_PER_BEAT_10) ?
                          (req_dw_remaining - DW_PER_BEAT_10) : 10'd0;
assign accept_dw_w = prp_fire_w ?
                     ((rem_after_fire_w >= DW_PER_BEAT_10) ?
                      DW_PER_BEAT_10 : rem_after_fire_w) :
                     send_dw_w;
assign send_byte_count_w = {send_dw_w, 2'b00};
assign stream_keep_count_w = keep_count(stream_buf_keep);
assign accept_keep_count_w = stream_take_w ? keep_count(s_axis_tkeep) :
                             stream_keep_count_w;
assign keep_short_w = stream_take_w &&
                      (accept_keep_count_w < {accept_dw_w, 2'b00});

function [5:0] keep_count;
    input [KEEP_WIDTH-1:0] keep;
    integer i;
    begin
        keep_count = 6'd0;
        for (i = 0; i < KEEP_WIDTH; i = i + 1) begin
            if (keep[i]) begin
                keep_count = keep_count + 1'b1;
            end
        end
    end
endfunction

//--------------------state machine describe--------------------
always @(posedge clk or negedge rst_n) begin
    if (rst_n == 1'b0) begin
        state <= ST_IDLE;
    end
    else begin
        case (state)
            ST_IDLE: begin
                if (enable == 1'b1 && wr_prp_tx_req_valid == 1'b1 &&
                    wr_prp_tx_req_len_dw != 10'd0)
                    state <= ST_SEND;
                else
                    state <= ST_IDLE;
            end

            ST_SEND: begin
                if (enable == 1'b0)
                    state <= ST_IDLE;
                else if (stream_take_w == 1'b1 && keep_short_w == 1'b1)
                    state <= ST_ERR;
                else if (prp_fire_w == 1'b1 && req_dw_remaining <= DW_PER_BEAT_10)
                    state <= ST_WAIT_REQ_DROP;
                else
                    state <= ST_SEND;
            end

            ST_WAIT_REQ_DROP: begin
                if (wr_prp_tx_req_valid == 1'b0)
                    state <= ST_IDLE;
                else
                    state <= ST_WAIT_REQ_DROP;
            end

            ST_ERR: begin
                if (wr_prp_tx_req_valid == 1'b0)
                    state <= ST_IDLE;
                else
                    state <= ST_ERR;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

//--------------------stream registers--------------------
always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        req_dw_remaining  <= 10'd0;
        stream_buf_data   <= {DATA_WIDTH{1'b0}};
        stream_buf_keep   <= {KEEP_WIDTH{1'b0}};
        stream_buf_last   <= 1'b0;
        stream_buf_valid  <= 1'b0;
        wr_prp_tx_valid   <= 1'b0;
        wr_prp_tx_data    <= {DATA_WIDTH{1'b0}};
        busy              <= 1'b0;
        error             <= 1'b0;
        req_count         <= 32'd0;
        done_count        <= 32'd0;
        beat_count        <= 64'd0;
        byte_count        <= 64'd0;
        last_req_addr     <= 64'd0;
        last_req_len_dw   <= 10'd0;
        last_stream_data  <= {DATA_WIDTH{1'b0}};
        last_stream_keep  <= {KEEP_WIDTH{1'b0}};
        last_stream_last  <= 1'b0;
    end
    else begin

        if (stat_clear) begin
            error      <= 1'b0;
            req_count  <= 32'd0;
            done_count <= 32'd0;
            beat_count <= 64'd0;
            byte_count <= 64'd0;
        end

        if (stream_take_w) begin
            last_stream_data <= s_axis_tdata;
            last_stream_keep <= s_axis_tkeep;
            last_stream_last <= s_axis_tlast;
        end

        case (state)
            ST_IDLE: begin
                busy            <= 1'b0;
                wr_prp_tx_valid <= 1'b0;
                wr_prp_tx_data  <= {DATA_WIDTH{1'b0}};
                stream_buf_valid <= 1'b0;

                if (enable && wr_prp_tx_req_valid &&
                    (wr_prp_tx_req_len_dw != 10'd0)) begin
                    busy             <= 1'b1;
                    req_dw_remaining <= wr_prp_tx_req_len_dw;
                    last_req_addr    <= wr_prp_tx_req_addr;
                    last_req_len_dw  <= wr_prp_tx_req_len_dw;
                    req_count        <= req_count + 32'd1;
                end
            end

            ST_SEND: begin
                busy <= 1'b1;

                if (!enable) begin
                    wr_prp_tx_valid <= 1'b0;
                end
                else if (stream_take_w && keep_short_w) begin
                    error            <= 1'b1;
                    wr_prp_tx_valid  <= 1'b0;
                    stream_buf_valid <= 1'b0;
                end
                else begin
                    if (stream_take_w) begin
                        wr_prp_tx_valid  <= 1'b1;
                        wr_prp_tx_data   <= s_axis_tdata;
                        stream_buf_data  <= s_axis_tdata;
                        stream_buf_keep  <= s_axis_tkeep;
                        stream_buf_last  <= s_axis_tlast;
                        stream_buf_valid <= 1'b1;
                    end
                    else if (prp_fire_w) begin
                        wr_prp_tx_valid  <= 1'b0;
                        stream_buf_valid <= 1'b0;
                    end

                    if (prp_fire_w) begin
                        beat_count <= beat_count + 64'd1;
                        byte_count <= byte_count + {58'd0, send_byte_count_w};

                        if (req_dw_remaining <= DW_PER_BEAT_10) begin
                            req_dw_remaining <= 10'd0;
                            done_count       <= done_count + 32'd1;
                            wr_prp_tx_valid  <= 1'b0;
                            stream_buf_valid <= 1'b0;
                        end
                        else begin
                            req_dw_remaining <= req_dw_remaining - DW_PER_BEAT_10;
                        end
                    end
                end
            end

            ST_WAIT_REQ_DROP: begin
                busy            <= 1'b0;
                wr_prp_tx_valid <= 1'b0;
                stream_buf_valid <= 1'b0;

                if (!wr_prp_tx_req_valid) begin
                end
            end

            ST_ERR: begin
                busy            <= 1'b0;
                wr_prp_tx_valid <= 1'b0;
                stream_buf_valid <= 1'b0;

                if (!wr_prp_tx_req_valid) begin
                end
            end

            default: begin
                busy            <= 1'b0;
                wr_prp_tx_valid <= 1'b0;
                stream_buf_valid <= 1'b0;
            end
        endcase
    end
end

endmodule
