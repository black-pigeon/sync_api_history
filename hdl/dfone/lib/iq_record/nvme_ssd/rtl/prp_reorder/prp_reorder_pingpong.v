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
module prp_reorder_pingpong #
(
    parameter DATA_WIDTH    = 256,
    parameter KEEP_WIDTH    = 32,
    parameter MAX_CMD_BYTES = 32'd131072,
    parameter ADDR_WIDTH    = 12
)
(
    input  wire                  clk,
    input  wire                  rst_n,

    input  wire                  cmd_start,
    output wire                  cmd_ready,
    input  wire [63:0]           cmd_prp_base,
    input  wire [31:0]           cmd_bytes,

    input  wire                  prp_valid,
    input  wire [63:0]           prp_addr,
    input  wire [DATA_WIDTH-1:0] prp_data,
    input  wire [KEEP_WIDTH-1:0] prp_keep,
    input  wire                  prp_last,

    output wire                  m_axis_tvalid,
    input  wire                  m_axis_tready,
    output wire [DATA_WIDTH-1:0] m_axis_tdata,
    output wire [KEEP_WIDTH-1:0] m_axis_tkeep,
    output wire                  m_axis_tlast,

    output reg                   cmd_recv_done,
    output reg                   cmd_out_done,
    output wire                  busy,
    output reg                   reorder_error

);

localparam integer BRAM_ADDR_WIDTH = 14;
localparam [31:0] BEAT_BYTES       = KEEP_WIDTH;
localparam [31:0] BUFFER_BYTES     = (32'd1 << ADDR_WIDTH) * BEAT_BYTES;
localparam [5:0]  KEEP_WIDTH_6     = KEEP_WIDTH;

reg                  wr_active_reg;
reg                  wr_bank_reg;
reg                  next_wr_bank_reg;
reg [63:0]           wr_base_reg;
reg [31:0]           wr_bytes_reg;
reg [31:0]           wr_recv_bytes_reg;

reg [1:0]            bank_full_reg;
reg [31:0]           bank_bytes_reg [0:1];

reg                  rd_active_reg;
reg                  rd_bank_reg;
reg                  next_rd_bank_reg;
reg [31:0]           rd_bytes_reg;
reg [31:0]           rd_issued_bytes_reg;
reg [ADDR_WIDTH-1:0] rd_issue_addr_reg;
reg [ADDR_WIDTH-1:0] rd_last_issue_addr_reg;

reg                  rd_pipe0_valid_reg;
reg [5:0]            rd_pipe0_bytes_reg;
reg [KEEP_WIDTH-1:0] rd_pipe0_keep_reg;
reg                  rd_pipe0_last_reg;
reg                  rd_pipe1_valid_reg;
reg [5:0]            rd_pipe1_bytes_reg;
reg [KEEP_WIDTH-1:0] rd_pipe1_keep_reg;
reg                  rd_pipe1_last_reg;

reg [2:0]            rd_fifo_count_reg;
reg [DATA_WIDTH-1:0] rd_fifo_data_reg [0:3];
reg [KEEP_WIDTH-1:0] rd_fifo_keep_reg [0:3];
reg                  rd_fifo_last_reg [0:3];
reg [5:0]            rd_fifo_bytes_reg [0:3];
integer              fifo_i;
wire                 bank0_free_w;
wire                 bank1_free_w;
wire                 selected_wr_bank_w;
wire                 selected_wr_bank_free_w;
wire                 any_full_w;
wire                 start_output_w;
wire                 start_output_bank_w;

wire [5:0]           prp_valid_bytes_w;
wire [63:0]          prp_end_addr_w;
wire [63:0]          cmd_end_addr_w;
wire [63:0]          offset_byte_w;
wire [ADDR_WIDTH-1:0] wr_addr_w;
wire                 wr_addr_overflow_w;
wire [31:0]          recv_bytes_next_w;
wire                 prp_addr_ok_w;
wire                 prp_aligned_w;
wire                 prp_len_ok_w;
wire                 prp_keep_contiguous_w;
wire                 prp_final_beat_w;
wire                 prp_keep_ok_w;
wire                 prp_count_ok_w;
wire                 prp_write_error_w;
wire                 cmd_size_error_w;

wire [31:0]          rd_remain_bytes_w;
wire [5:0]           rd_issue_bytes_w;
wire [KEEP_WIDTH-1:0] rd_issue_keep_w;
wire                 rd_issue_last_w;
wire [2:0]           rd_buffered_beats_w;
wire                 rd_can_issue_w;
wire                 rd_fifo_push_w;
wire                 rd_fifo_pop_w;
wire [2:0]           rd_fifo_push_index_w;
wire [ADDR_WIDTH-1:0] rd_bram_addr_w;
wire                 axis_fire_w;
wire                 bram_write_w;
wire                 bram_read_w;
wire                 ping_ena_w;
wire [0:0]           ping_wea_w;
wire [ADDR_WIDTH-1:0] ping_addr_w;
wire [BRAM_ADDR_WIDTH-1:0] ping_bram_addr_w;
wire [DATA_WIDTH-1:0] ping_dout_w;
wire                 pong_ena_w;
wire [0:0]           pong_wea_w;
wire [ADDR_WIDTH-1:0] pong_addr_w;
wire [BRAM_ADDR_WIDTH-1:0] pong_bram_addr_w;
wire [DATA_WIDTH-1:0] pong_dout_w;
wire [DATA_WIDTH-1:0] rd_bram_dout_w;

assign bank0_free_w = !bank_full_reg[0] &&
                      !(wr_active_reg && (wr_bank_reg == 1'b0)) &&
                      !((rd_active_reg || (rd_fifo_count_reg != 3'd0)) && (rd_bank_reg == 1'b0));
assign bank1_free_w = !bank_full_reg[1] &&
                      !(wr_active_reg && (wr_bank_reg == 1'b1)) &&
                      !((rd_active_reg || (rd_fifo_count_reg != 3'd0)) && (rd_bank_reg == 1'b1));
assign selected_wr_bank_w = (next_wr_bank_reg == 1'b0) ?
                            (bank0_free_w ? 1'b0 : 1'b1) :
                            (bank1_free_w ? 1'b1 : 1'b0);
assign selected_wr_bank_free_w = selected_wr_bank_w ? bank1_free_w : bank0_free_w;
assign cmd_ready = !wr_active_reg && selected_wr_bank_free_w && !reorder_error;

assign any_full_w = |bank_full_reg;
assign start_output_bank_w = bank_full_reg[next_rd_bank_reg] ? next_rd_bank_reg :
                             ~next_rd_bank_reg;
assign start_output_w = !rd_active_reg && (rd_fifo_count_reg == 3'd0) && any_full_w && !reorder_error;
assign busy = wr_active_reg || rd_active_reg || (rd_fifo_count_reg != 3'd0) || any_full_w;

assign prp_valid_bytes_w = byte_keep_count(prp_keep);
assign prp_end_addr_w    = prp_addr + {58'd0, prp_valid_bytes_w};
assign cmd_end_addr_w    = wr_base_reg + {32'd0, wr_bytes_reg};
assign offset_byte_w     = prp_addr - wr_base_reg;
assign wr_addr_w         = offset_byte_w[ADDR_WIDTH+4:5];
assign wr_addr_overflow_w = |offset_byte_w[63:ADDR_WIDTH+5];
assign recv_bytes_next_w = wr_recv_bytes_reg + {26'd0, prp_valid_bytes_w};

assign prp_addr_ok_w = (prp_addr >= wr_base_reg) &&
                       (prp_end_addr_w <= cmd_end_addr_w);
assign prp_aligned_w = (offset_byte_w[4:0] == 5'd0);
assign prp_len_ok_w = (prp_valid_bytes_w != 6'd0) &&
                      (prp_valid_bytes_w <= KEEP_WIDTH_6);
assign prp_keep_contiguous_w = (prp_keep == keep_from_byte_count(prp_valid_bytes_w));
assign prp_final_beat_w = (prp_end_addr_w == cmd_end_addr_w);
assign prp_keep_ok_w = prp_keep_contiguous_w &&
                       (prp_final_beat_w || (prp_valid_bytes_w == KEEP_WIDTH_6));
assign prp_count_ok_w = (recv_bytes_next_w <= wr_bytes_reg);
assign prp_write_error_w = !wr_active_reg || !prp_addr_ok_w || !prp_aligned_w ||
                           !prp_len_ok_w || !prp_keep_ok_w ||
                           !prp_count_ok_w || wr_addr_overflow_w;
assign cmd_size_error_w = (cmd_bytes == 32'd0) ||
                          (cmd_bytes > MAX_CMD_BYTES) ||
                          (cmd_bytes > BUFFER_BYTES);

assign rd_remain_bytes_w = rd_bytes_reg - rd_issued_bytes_reg;
assign rd_issue_bytes_w = (rd_remain_bytes_w >= BEAT_BYTES) ?
                          KEEP_WIDTH_6 : rd_remain_bytes_w[5:0];
assign rd_issue_keep_w = keep_from_byte_count(rd_issue_bytes_w);
assign rd_issue_last_w = (rd_issued_bytes_reg + {26'd0, rd_issue_bytes_w}) == rd_bytes_reg;
assign rd_buffered_beats_w = rd_fifo_count_reg +
                             {2'd0, rd_pipe0_valid_reg} +
                             {2'd0, rd_pipe1_valid_reg};
assign rd_can_issue_w = rd_active_reg &&
                        (rd_issued_bytes_reg < rd_bytes_reg) &&
                        (rd_buffered_beats_w < 3'd4);
assign rd_fifo_push_w = rd_pipe1_valid_reg;
assign rd_fifo_push_index_w = rd_fifo_count_reg - {2'd0, rd_fifo_pop_w};
assign rd_bram_addr_w = rd_can_issue_w ? rd_issue_addr_reg : rd_last_issue_addr_reg;

assign m_axis_tvalid = (rd_fifo_count_reg != 3'd0);
assign m_axis_tdata  = rd_fifo_data_reg[0];
assign m_axis_tkeep  = rd_fifo_keep_reg[0];
assign m_axis_tlast  = rd_fifo_last_reg[0];
assign axis_fire_w   = m_axis_tvalid && m_axis_tready;
assign rd_fifo_pop_w = axis_fire_w;

assign bram_write_w = wr_active_reg && prp_valid && !prp_write_error_w;
assign bram_read_w  = rd_can_issue_w || rd_pipe0_valid_reg || rd_pipe1_valid_reg;
assign ping_ena_w = (bram_write_w && (wr_bank_reg == 1'b0)) ||
                    (bram_read_w && (rd_bank_reg == 1'b0));
assign ping_wea_w = {bram_write_w && (wr_bank_reg == 1'b0)};
assign ping_addr_w = ping_wea_w[0] ? wr_addr_w : rd_bram_addr_w;
assign ping_bram_addr_w = ping_addr_w;

assign pong_ena_w = (bram_write_w && (wr_bank_reg == 1'b1)) ||
                    (bram_read_w && (rd_bank_reg == 1'b1));
assign pong_wea_w = {bram_write_w && (wr_bank_reg == 1'b1)};
assign pong_addr_w = pong_wea_w[0] ? wr_addr_w : rd_bram_addr_w;
assign pong_bram_addr_w = pong_addr_w;

assign rd_bram_dout_w = rd_bank_reg ? pong_dout_w : ping_dout_w;

function [5:0] byte_keep_count;
    input [KEEP_WIDTH-1:0] keep;
    integer i;
    begin
        byte_keep_count = 6'd0;
        for (i = 0; i < KEEP_WIDTH; i = i + 1) begin
            if (keep[i]) begin
                byte_keep_count = byte_keep_count + 1'b1;
            end
        end
    end
endfunction

function [KEEP_WIDTH-1:0] keep_from_byte_count;
    input [5:0] byte_count;
    integer i;
    begin
        keep_from_byte_count = {KEEP_WIDTH{1'b0}};
        for (i = 0; i < KEEP_WIDTH; i = i + 1) begin
            if (i < byte_count) begin
                keep_from_byte_count[i] = 1'b1;
            end
        end
    end
endfunction

bram_pingpong u_prp_reorder_bram_ping (
    .clka  (clk),
    .ena   (ping_ena_w),
    .wea   (ping_wea_w),
    .addra (ping_bram_addr_w),
    .dina  (prp_data),
    .douta (ping_dout_w)
);

bram_pingpong u_prp_reorder_bram_pong (
    .clka  (clk),
    .ena   (pong_ena_w),
    .wea   (pong_wea_w),
    .addra (pong_bram_addr_w),
    .dina  (prp_data),
    .douta (pong_dout_w)
);

//--------------------write side reorder--------------------
always @(posedge clk) begin
    if (!rst_n) begin
        wr_active_reg     <= 1'b0;
        wr_bank_reg       <= 1'b0;
        next_wr_bank_reg  <= 1'b0;
        wr_base_reg       <= 64'd0;
        wr_bytes_reg      <= 32'd0;
        wr_recv_bytes_reg <= 32'd0;
        bank_full_reg     <= 2'b00;
        bank_bytes_reg[0] <= 32'd0;
        bank_bytes_reg[1] <= 32'd0;
        cmd_recv_done     <= 1'b0;
        reorder_error     <= 1'b0;
    end
    else begin
        cmd_recv_done <= 1'b0;

        if (cmd_start) begin
            if (!cmd_ready || cmd_size_error_w) begin
                reorder_error <= 1'b1;
            end
            else begin
                wr_active_reg     <= 1'b1;
                wr_bank_reg       <= selected_wr_bank_w;
                next_wr_bank_reg  <= ~selected_wr_bank_w;
                wr_base_reg       <= cmd_prp_base;
                wr_bytes_reg      <= cmd_bytes;
                wr_recv_bytes_reg <= 32'd0;
                bank_bytes_reg[selected_wr_bank_w] <= cmd_bytes;
            end
        end

        if (prp_valid) begin
            if (prp_write_error_w) begin
                reorder_error <= 1'b1;
            end
            else begin
                wr_recv_bytes_reg <= recv_bytes_next_w;

                if (recv_bytes_next_w == wr_bytes_reg) begin
                    cmd_recv_done              <= 1'b1;
                    wr_active_reg              <= 1'b0;
                    bank_full_reg[wr_bank_reg] <= 1'b1;
                end
            end
        end

        if (axis_fire_w && m_axis_tlast) begin
            bank_full_reg[rd_bank_reg] <= 1'b0;
        end
    end
end

//--------------------read side reorder--------------------
always @(posedge clk) begin
    if (!rst_n) begin
        rd_active_reg        <= 1'b0;
        rd_bank_reg          <= 1'b0;
        next_rd_bank_reg     <= 1'b0;
        rd_bytes_reg         <= 32'd0;
        rd_issued_bytes_reg  <= 32'd0;
        rd_issue_addr_reg    <= {ADDR_WIDTH{1'b0}};
        rd_last_issue_addr_reg <= {ADDR_WIDTH{1'b0}};
        rd_pipe0_valid_reg   <= 1'b0;
        rd_pipe0_bytes_reg   <= 6'd0;
        rd_pipe0_keep_reg    <= {KEEP_WIDTH{1'b0}};
        rd_pipe0_last_reg    <= 1'b0;
        rd_pipe1_valid_reg   <= 1'b0;
        rd_pipe1_bytes_reg   <= 6'd0;
        rd_pipe1_keep_reg    <= {KEEP_WIDTH{1'b0}};
        rd_pipe1_last_reg    <= 1'b0;
        rd_fifo_count_reg    <= 3'd0;
        cmd_out_done         <= 1'b0;

        for (fifo_i = 0; fifo_i < 4; fifo_i = fifo_i + 1) begin
            rd_fifo_data_reg[fifo_i]  <= {DATA_WIDTH{1'b0}};
            rd_fifo_keep_reg[fifo_i]  <= {KEEP_WIDTH{1'b0}};
            rd_fifo_last_reg[fifo_i]  <= 1'b0;
            rd_fifo_bytes_reg[fifo_i] <= 6'd0;
        end
    end
    else begin
        cmd_out_done <= 1'b0;

        if (rd_fifo_pop_w && m_axis_tlast) begin
            cmd_out_done     <= 1'b1;
            next_rd_bank_reg <= ~rd_bank_reg;
            rd_active_reg    <= 1'b0;
        end
        else if (start_output_w) begin
            rd_active_reg       <= 1'b1;
            rd_bank_reg         <= start_output_bank_w;
            next_rd_bank_reg    <= ~start_output_bank_w;
            rd_bytes_reg        <= bank_bytes_reg[start_output_bank_w];
            rd_issued_bytes_reg <= 32'd0;
            rd_issue_addr_reg   <= {ADDR_WIDTH{1'b0}};
            rd_last_issue_addr_reg <= {ADDR_WIDTH{1'b0}};
        end

        if (rd_fifo_pop_w) begin
            rd_fifo_data_reg[0]  <= rd_fifo_data_reg[1];
            rd_fifo_keep_reg[0]  <= rd_fifo_keep_reg[1];
            rd_fifo_last_reg[0]  <= rd_fifo_last_reg[1];
            rd_fifo_bytes_reg[0] <= rd_fifo_bytes_reg[1];
            rd_fifo_data_reg[1]  <= rd_fifo_data_reg[2];
            rd_fifo_keep_reg[1]  <= rd_fifo_keep_reg[2];
            rd_fifo_last_reg[1]  <= rd_fifo_last_reg[2];
            rd_fifo_bytes_reg[1] <= rd_fifo_bytes_reg[2];
            rd_fifo_data_reg[2]  <= rd_fifo_data_reg[3];
            rd_fifo_keep_reg[2]  <= rd_fifo_keep_reg[3];
            rd_fifo_last_reg[2]  <= rd_fifo_last_reg[3];
            rd_fifo_bytes_reg[2] <= rd_fifo_bytes_reg[3];
        end

        if (rd_fifo_push_w) begin
            rd_fifo_data_reg[rd_fifo_push_index_w]  <= rd_bram_dout_w;
            rd_fifo_keep_reg[rd_fifo_push_index_w]  <= rd_pipe1_keep_reg;
            rd_fifo_last_reg[rd_fifo_push_index_w]  <= rd_pipe1_last_reg;
            rd_fifo_bytes_reg[rd_fifo_push_index_w] <= rd_pipe1_bytes_reg;
        end

        case ({rd_fifo_pop_w, rd_fifo_push_w})
            2'b01: rd_fifo_count_reg <= rd_fifo_count_reg + 3'd1;
            2'b10: rd_fifo_count_reg <= rd_fifo_count_reg - 3'd1;
            default: rd_fifo_count_reg <= rd_fifo_count_reg;
        endcase

        rd_pipe1_valid_reg <= rd_pipe0_valid_reg;
        rd_pipe1_bytes_reg <= rd_pipe0_bytes_reg;
        rd_pipe1_keep_reg  <= rd_pipe0_keep_reg;
        rd_pipe1_last_reg  <= rd_pipe0_last_reg;

        if (rd_can_issue_w) begin
            rd_pipe0_valid_reg   <= 1'b1;
            rd_pipe0_bytes_reg   <= rd_issue_bytes_w;
            rd_pipe0_keep_reg    <= rd_issue_keep_w;
            rd_pipe0_last_reg    <= rd_issue_last_w;
            rd_last_issue_addr_reg <= rd_issue_addr_reg;
            rd_issue_addr_reg    <= rd_issue_addr_reg + 1'b1;
            rd_issued_bytes_reg  <= rd_issued_bytes_reg + {26'd0, rd_issue_bytes_w};
        end
        else begin
            rd_pipe0_valid_reg <= 1'b0;
        end
    end
end

endmodule
