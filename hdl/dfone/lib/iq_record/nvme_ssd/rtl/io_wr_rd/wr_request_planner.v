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
module wr_request_planner #
(
    parameter          [7:0]  OPCODE_WRITE  = 8'h01,
    parameter          [31:0] DESIGN_MAX_CMD_BYTES = 32'd131072,
    parameter          [63:0] SQ_BASE_ADDR = 64'h0000_0001_3000_0000,
    parameter          [63:0] CQ_BASE_ADDR = 64'h0000_0001_2000_0000,
    parameter          [63:0] SQ_TAIL_DB_ADDR = 64'h0000_0000_6000_1008,
    parameter          [63:0] CQ_HEAD_DB_ADDR = 64'h0000_0000_6000_100C,
    parameter          [63:0] WR_PRP_LIST_BASE_ADDR = 64'h0000_0001_5000_0000
)
(
    input  wire         clk,
    input  wire         rst_n,

    input  wire         wr_start,
    input  wire [63:0]  wr_start_lba,
    input  wire [63:0]  wr_byte_len,
    input  wire [63:0]  wr_buf_base,
    input  wire         wr_cmd_data_ready,
    output reg          wr_busy,
    output reg          wr_done,
    output reg          wr_error,

    input  wire [31:0]  nsid,
    input  wire [7:0]   nvme_mdts,
    input  wire [63:0]  nvme_namespace_size,
    input  wire [7:0]   nvme_lbads,
    input  wire [31:0]  nvme_lba_size_bytes,
    input  wire [15:0]  io_queue_size,

    output reg          cmd_valid,
    input  wire         cmd_ready,
    output reg  [7:0]   cmd_cid,
    output reg  [63:0]  cmd_sq_addr,
    output reg  [31:0]  cmd_data_bytes,
    output reg          cmd_use_prp_list,
    output reg  [31:0]  cmd_prp_list_entry_count,
    output reg  [63:0]  sq_tail_db_addr,
    output reg  [31:0]  sq_tail_db_data,
    output reg  [63:0]  cq_head_db_addr,
    output reg  [31:0]  cq_head_db_data,
    output reg  [511:0] cmd_context,

    input  wire         txn_cmd_done,
    input  wire         txn_cmd_error

);

localparam [1:0] ST_IDLE = 2'd0;
localparam [1:0] ST_SEND = 2'd1;
localparam [1:0] ST_WAIT = 2'd2;
localparam [1:0] ST_WAIT_DATA = 2'd3;

localparam [31:0] PAGE_BYTES = 32'd4096;

reg  [1:0]  state;
reg  [15:0] sq_tail_reg;
reg  [15:0] cq_head_reg;
reg  [7:0]  cid_alloc_reg;
reg  [63:0] next_lba_reg;
reg  [63:0] next_buf_reg;
reg  [63:0] remain_bytes_reg;
reg  [31:0] current_cmd_bytes_reg;
reg         sticky_error_reg;

wire [7:0]  lbads_w;
wire [31:0] lba_size_w;
wire [31:0] mdts_max_bytes_w;
wire [31:0] max_cmd_bytes_w;
wire [31:0] raw_max_cmd_bytes_w;
wire [63:0] total_lba_count_w;
wire [15:0] sq_tail_next_w;
wire [15:0] cq_head_next_w;
wire [31:0] start_cmd_bytes_w;
wire [31:0] start_lba_count_w;
wire [31:0] next_cmd_bytes_w;
wire [31:0] next_lba_count_w;
wire [15:0] start_nlb_w;
wire [15:0] next_nlb_w;
wire [63:0] start_prp2_w;
wire [63:0] next_prp2_w;
wire [63:0] start_prp_list_base_w;
wire [63:0] next_prp_list_base_w;
wire [31:0] start_page_count_w;
wire [31:0] next_page_count_w;
wire [31:0] start_prp_list_entry_count_w;
wire [31:0] next_prp_list_entry_count_w;
wire        start_use_prp_list_w;
wire        next_use_prp_list_w;
wire [15:0] cq_head_after_next_w;
wire        len_zero_w;
wire        len_lba_aligned_w;
wire        addr_4k_aligned_w;
wire        ns_range_ok_w;
wire        lba_info_valid_w;
wire        queue_size_valid_w;
wire        request_error_w;

assign lbads_w           = nvme_lbads;
assign lba_size_w        = (nvme_lba_size_bytes != 32'd0) ? nvme_lba_size_bytes :
                           (32'd1 << lbads_w[4:0]);
assign mdts_max_bytes_w  = (nvme_mdts == 8'd0) ? DESIGN_MAX_CMD_BYTES :
                           (PAGE_BYTES << nvme_mdts[4:0]);
assign raw_max_cmd_bytes_w = (mdts_max_bytes_w < DESIGN_MAX_CMD_BYTES) ?
                             mdts_max_bytes_w : DESIGN_MAX_CMD_BYTES;
assign max_cmd_bytes_w   = raw_max_cmd_bytes_w & ~(lba_size_w - 32'd1);
assign total_lba_count_w = wr_byte_len >> lbads_w[4:0];
assign sq_tail_next_w    = (sq_tail_reg == (io_queue_size - 16'd1)) ? 16'd0 :
                           (sq_tail_reg + 16'd1);
assign cq_head_next_w    = (cq_head_reg == (io_queue_size - 16'd1)) ? 16'd0 :
                           (cq_head_reg + 16'd1);
assign cq_head_after_next_w = (cq_head_next_w == (io_queue_size - 16'd1)) ? 16'd0 :
                              (cq_head_next_w + 16'd1);
assign start_cmd_bytes_w = (wr_byte_len > {32'd0, max_cmd_bytes_w}) ? max_cmd_bytes_w : wr_byte_len[31:0];
assign next_cmd_bytes_w  = (remain_bytes_reg > {32'd0, max_cmd_bytes_w}) ? max_cmd_bytes_w : remain_bytes_reg[31:0];
assign start_lba_count_w = start_cmd_bytes_w >> lbads_w[4:0];
assign next_lba_count_w  = next_cmd_bytes_w >> lbads_w[4:0];
assign start_nlb_w       = (start_lba_count_w == 32'd0) ? 16'd0 : (start_lba_count_w[15:0] - 16'd1);
assign next_nlb_w        = (next_lba_count_w == 32'd0) ? 16'd0 : (next_lba_count_w[15:0] - 16'd1);
assign start_page_count_w = (start_cmd_bytes_w + PAGE_BYTES - 32'd1) >> 12;
assign next_page_count_w  = (next_cmd_bytes_w + PAGE_BYTES - 32'd1) >> 12;
assign start_use_prp_list_w = (start_page_count_w > 32'd2);
assign next_use_prp_list_w  = (next_page_count_w > 32'd2);
assign start_prp_list_entry_count_w = (start_page_count_w == 32'd0) ? 32'd0 :
                                      (start_page_count_w - 32'd1);
assign next_prp_list_entry_count_w  = (next_page_count_w == 32'd0) ? 32'd0 :
                                      (next_page_count_w - 32'd1);
assign start_prp_list_base_w = WR_PRP_LIST_BASE_ADDR + ({48'd0, sq_tail_reg} << 12);
assign next_prp_list_base_w  = WR_PRP_LIST_BASE_ADDR + ({48'd0, sq_tail_reg} << 12);
assign start_prp2_w      = (start_cmd_bytes_w <= PAGE_BYTES) ? 64'd0 :
                           start_use_prp_list_w ? start_prp_list_base_w :
                           (wr_buf_base + 64'd4096);
assign next_prp2_w       = (next_cmd_bytes_w <= PAGE_BYTES) ? 64'd0 :
                           next_use_prp_list_w ? next_prp_list_base_w :
                           (next_buf_reg + 64'd4096);
assign len_zero_w        = (wr_byte_len == 64'd0);
assign len_lba_aligned_w = ((wr_byte_len & {32'd0, (lba_size_w - 32'd1)}) == 64'd0);
assign addr_4k_aligned_w = (wr_buf_base[11:0] == 12'd0);
assign ns_range_ok_w     = (nvme_namespace_size == 64'd0) ||
                           ((wr_start_lba + total_lba_count_w) <= nvme_namespace_size);
assign lba_info_valid_w  = (nvme_lbads != 8'd0) && (lba_size_w != 32'd0);
assign queue_size_valid_w = (io_queue_size != 16'd0);
assign request_error_w   = len_zero_w || !len_lba_aligned_w || !addr_4k_aligned_w ||
                           !ns_range_ok_w || !lba_info_valid_w || !queue_size_valid_w ||
                           (max_cmd_bytes_w == 32'd0);

function [511:0] build_io_context;
    input [7:0]   opcode;
    input [15:0]  cid;
    input [31:0]  nsid_i;
    input [63:0]  prp1_i;
    input [63:0]  prp2_i;
    input [63:0]  slba_i;
    input [15:0]  nlb_i;
    begin
        build_io_context            = 512'd0;
        build_io_context[7:0]       = opcode;
        build_io_context[31:16]     = cid;
        build_io_context[63:32]     = nsid_i;
        build_io_context[255:192]   = prp1_i;
        build_io_context[319:256]   = prp2_i;
        build_io_context[351:320]   = slba_i[31:0];
        build_io_context[383:352]   = slba_i[63:32];
        build_io_context[399:384]   = nlb_i;
    end
endfunction

//--------------------state machine describe--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        state <= ST_IDLE;
    end
    else begin
        case (state)
            ST_IDLE: begin
                if (wr_start == 1'b1 && request_error_w == 1'b0) begin
                    if (wr_cmd_data_ready == 1'b1)
                        state <= ST_SEND;
                    else
                        state <= ST_WAIT_DATA;
                end
                else begin
                    state <= ST_IDLE;
                end
            end

            ST_SEND: begin
                if (cmd_valid == 1'b1 && cmd_ready == 1'b1)
                    state <= ST_WAIT;
                else
                    state <= ST_SEND;
            end

            ST_WAIT: begin
                if (txn_cmd_done == 1'b1) begin
                    if (txn_cmd_error == 1'b1 || remain_bytes_reg == 64'd0)
                        state <= ST_IDLE;
                    else if (wr_cmd_data_ready == 1'b1)
                        state <= ST_SEND;
                    else
                        state <= ST_WAIT_DATA;
                end
                else begin
                    state <= ST_WAIT;
                end
            end

            ST_WAIT_DATA: begin
                if (wr_cmd_data_ready == 1'b1)
                    state <= ST_SEND;
                else
                    state <= ST_WAIT_DATA;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

//--------------------request registers--------------------
always @(posedge clk) begin
    if (!rst_n) begin
        sq_tail_reg      <= 16'd0;
        cq_head_reg      <= 16'd0;
        cid_alloc_reg    <= 8'd0;
        next_lba_reg     <= 64'd0;
        next_buf_reg     <= 64'd0;
        remain_bytes_reg <= 64'd0;
        current_cmd_bytes_reg <= 32'd0;
        sticky_error_reg <= 1'b0;
        wr_busy          <= 1'b0;
        wr_done          <= 1'b0;
        wr_error         <= 1'b0;
        cmd_valid        <= 1'b0;
        cmd_cid          <= 8'd0;
        cmd_sq_addr      <= 64'd0;
        cmd_data_bytes   <= 32'd0;
        cmd_use_prp_list <= 1'b0;
        cmd_prp_list_entry_count <= 32'd0;
        sq_tail_db_addr  <= 64'd0;
        sq_tail_db_data  <= 32'd0;
        cq_head_db_addr  <= 64'd0;
        cq_head_db_data  <= 32'd0;
        cmd_context      <= 512'd0;
    end
    else begin
        wr_done       <= 1'b0;
        wr_error      <= 1'b0;

        case (state)
            ST_IDLE: begin
                cmd_valid <= 1'b0;
                wr_busy   <= 1'b0;

                if (wr_start) begin
                    wr_busy <= 1'b1;

                    if (request_error_w) begin
                        wr_done  <= 1'b1;
                        wr_error <= 1'b1;
                    end
                    else if (wr_cmd_data_ready == 1'b1) begin
                        cmd_valid       <= 1'b1;
                        cmd_cid         <= cid_alloc_reg;
                        cmd_sq_addr     <= SQ_BASE_ADDR + ({48'd0, sq_tail_reg} << 6);
                        cmd_data_bytes  <= start_cmd_bytes_w;
                        cmd_use_prp_list <= start_use_prp_list_w;
                        cmd_prp_list_entry_count <= start_prp_list_entry_count_w;
                        sq_tail_db_addr <= SQ_TAIL_DB_ADDR;
                        sq_tail_db_data <= {16'd0, sq_tail_next_w};
                        cq_head_db_addr <= CQ_HEAD_DB_ADDR;
                        cq_head_db_data <= {16'd0, cq_head_next_w};
                        cmd_context     <= build_io_context(OPCODE_WRITE, {8'd0, cid_alloc_reg},
                                                            nsid, wr_buf_base, start_prp2_w,
                                                            wr_start_lba, start_nlb_w);
                        next_lba_reg     <= wr_start_lba + {32'd0, start_lba_count_w};
                        next_buf_reg     <= wr_buf_base + {32'd0, start_cmd_bytes_w};
                        remain_bytes_reg <= wr_byte_len - start_cmd_bytes_w;
                        current_cmd_bytes_reg <= start_cmd_bytes_w;
                        sticky_error_reg <= 1'b0;
                    end
                    else begin
                        cmd_valid       <= 1'b0;
                        next_lba_reg     <= wr_start_lba;
                        next_buf_reg     <= wr_buf_base;
                        remain_bytes_reg <= wr_byte_len;
                        current_cmd_bytes_reg <= 32'd0;
                        sticky_error_reg <= 1'b0;
                    end
                end
            end

            ST_SEND: begin
                wr_busy <= 1'b1;

                if (cmd_valid && cmd_ready) begin
                    cmd_valid     <= 1'b0;
                    sq_tail_reg   <= sq_tail_next_w;
                    cid_alloc_reg <= cid_alloc_reg + 8'd1;
                end
            end

            ST_WAIT: begin
                wr_busy <= 1'b1;

                if (txn_cmd_done) begin
                    cq_head_reg      <= cq_head_next_w;
                    sticky_error_reg <= sticky_error_reg || txn_cmd_error;

                    if (txn_cmd_error) begin
                        wr_done  <= 1'b1;
                        wr_error <= 1'b1;
                        wr_busy  <= 1'b0;
                    end
                    else if (remain_bytes_reg == 64'd0) begin
                        wr_done  <= 1'b1;
                        wr_error <= sticky_error_reg;
                        wr_busy  <= 1'b0;
                    end
                    else if (wr_cmd_data_ready == 1'b1) begin
                        cmd_valid       <= 1'b1;
                        cmd_cid         <= cid_alloc_reg;
                        cmd_sq_addr     <= SQ_BASE_ADDR + ({48'd0, sq_tail_reg} << 6);
                        cmd_data_bytes  <= next_cmd_bytes_w;
                        cmd_use_prp_list <= next_use_prp_list_w;
                        cmd_prp_list_entry_count <= next_prp_list_entry_count_w;
                        sq_tail_db_addr <= SQ_TAIL_DB_ADDR;
                        sq_tail_db_data <= {16'd0, sq_tail_next_w};
                        cq_head_db_addr <= CQ_HEAD_DB_ADDR;
                        cq_head_db_data <= {16'd0, cq_head_after_next_w};
                        cmd_context     <= build_io_context(OPCODE_WRITE, {8'd0, cid_alloc_reg},
                                                            nsid, next_buf_reg, next_prp2_w,
                                                            next_lba_reg, next_nlb_w);
                        next_lba_reg     <= next_lba_reg + {32'd0, next_lba_count_w};
                        next_buf_reg     <= next_buf_reg + {32'd0, next_cmd_bytes_w};
                        remain_bytes_reg <= remain_bytes_reg - next_cmd_bytes_w;
                        current_cmd_bytes_reg <= next_cmd_bytes_w;
                    end
                    else begin
                        cmd_valid <= 1'b0;
                    end
                end
            end

            ST_WAIT_DATA: begin
                wr_busy   <= 1'b1;
                cmd_valid <= 1'b0;

                if (wr_cmd_data_ready == 1'b1) begin
                    cmd_valid       <= 1'b1;
                    cmd_cid         <= cid_alloc_reg;
                    cmd_sq_addr     <= SQ_BASE_ADDR + ({48'd0, sq_tail_reg} << 6);
                    cmd_data_bytes  <= next_cmd_bytes_w;
                    cmd_use_prp_list <= next_use_prp_list_w;
                    cmd_prp_list_entry_count <= next_prp_list_entry_count_w;
                    sq_tail_db_addr <= SQ_TAIL_DB_ADDR;
                    sq_tail_db_data <= {16'd0, sq_tail_next_w};
                    cq_head_db_addr <= CQ_HEAD_DB_ADDR;
                    cq_head_db_data <= {16'd0, cq_head_next_w};
                    cmd_context     <= build_io_context(OPCODE_WRITE, {8'd0, cid_alloc_reg},
                                                        nsid, next_buf_reg, next_prp2_w,
                                                        next_lba_reg, next_nlb_w);
                    next_lba_reg     <= next_lba_reg + {32'd0, next_lba_count_w};
                    next_buf_reg     <= next_buf_reg + {32'd0, next_cmd_bytes_w};
                    remain_bytes_reg <= remain_bytes_reg - next_cmd_bytes_w;
                    current_cmd_bytes_reg <= next_cmd_bytes_w;
                end
            end

            default: begin
            end
        endcase
    end
end


endmodule
