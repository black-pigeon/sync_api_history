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
module prp_reorder #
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

    output reg                   m_axis_tvalid,
    input  wire                  m_axis_tready,
    output reg  [DATA_WIDTH-1:0] m_axis_tdata,
    output reg  [KEEP_WIDTH-1:0] m_axis_tkeep,
    output reg                   m_axis_tlast,

    output reg                   cmd_recv_done,
    output reg                   cmd_out_done,
    output reg                   busy,
    output reg                   reorder_error

);

localparam ST_IDLE     = 4'd0;
localparam ST_RECV     = 4'd1;
localparam ST_WAIT_OUT = 4'd2;
localparam ST_OUT      = 4'd3;
localparam ST_DONE     = 4'd4;
localparam ST_ERR      = 4'd5;

localparam integer BRAM_ADDR_WIDTH = 14;
localparam [31:0] BEAT_BYTES    = KEEP_WIDTH;
localparam [31:0] BUFFER_BYTES  = (32'd1 << ADDR_WIDTH) * BEAT_BYTES;
localparam [5:0]  KEEP_WIDTH_6  = KEEP_WIDTH;

reg  [3:0]            state;
reg  [63:0]           cmd_prp_base_reg;
reg  [31:0]           cmd_bytes_reg;
reg  [31:0]           recv_bytes_reg;
reg  [31:0]           out_bytes_reg;
reg  [ADDR_WIDTH-1:0] rd_addr_reg;
reg  [ADDR_WIDTH-1:0] rd_data_addr_reg;
reg                   rd_data_valid_reg;
reg  [2:0]            rd_wait_count_reg;

wire                  bram_ena;
wire [0:0]            bram_wea;
wire [ADDR_WIDTH-1:0] bram_addr;
wire [BRAM_ADDR_WIDTH-1:0] bram_addr_ext;
wire [DATA_WIDTH-1:0] bram_din;
wire [DATA_WIDTH-1:0] bram_dout;

wire [5:0]  prp_valid_bytes_w;
wire [63:0] prp_end_addr_w;
wire [63:0] cmd_end_addr_w;
wire [63:0] offset_byte_w;
wire [ADDR_WIDTH-1:0] wr_addr_w;
wire        wr_addr_overflow_w;
wire        prp_addr_ok_w;
wire        prp_aligned_w;
wire        prp_len_ok_w;
wire        prp_count_ok_w;
wire        prp_write_error_w;
wire        cmd_size_error_w;
wire [31:0] recv_bytes_next_w;

wire [31:0] out_remain_bytes_w;
wire [31:0] out_valid_bytes_w;
wire [KEEP_WIDTH-1:0] out_keep_w;
wire        out_last_w;
wire        bram_write_w;
wire        bram_read_first_w;
wire        bram_read_next_w;
wire        bram_read_hold_w;

assign cmd_ready         = ((state == ST_IDLE) || (state == ST_DONE) ||
                            (state == ST_ERR)) && !cmd_start;
assign prp_valid_bytes_w = byte_keep_count(prp_keep);
assign prp_end_addr_w    = prp_addr + {58'd0, prp_valid_bytes_w};
assign cmd_end_addr_w    = cmd_prp_base_reg + {32'd0, cmd_bytes_reg};
assign offset_byte_w     = prp_addr - cmd_prp_base_reg;
assign wr_addr_w         = offset_byte_w[ADDR_WIDTH+4:5];
assign wr_addr_overflow_w = |offset_byte_w[63:ADDR_WIDTH+5];
assign recv_bytes_next_w = recv_bytes_reg + {26'd0, prp_valid_bytes_w};

assign prp_addr_ok_w    = (prp_addr >= cmd_prp_base_reg) &&
                          (prp_end_addr_w <= cmd_end_addr_w);
assign prp_aligned_w    = (offset_byte_w[4:0] == 5'd0);
assign prp_len_ok_w     = (prp_valid_bytes_w != 6'd0) &&
                          (prp_valid_bytes_w <= KEEP_WIDTH_6);
assign prp_count_ok_w   = (recv_bytes_next_w <= cmd_bytes_reg);
assign cmd_size_error_w = (cmd_bytes == 32'd0) ||
                          (cmd_bytes > MAX_CMD_BYTES) ||
                          (cmd_bytes > BUFFER_BYTES);
assign prp_write_error_w = !prp_addr_ok_w || !prp_aligned_w || !prp_len_ok_w ||
                           !prp_count_ok_w || wr_addr_overflow_w;

assign out_remain_bytes_w = cmd_bytes_reg - out_bytes_reg;
assign out_valid_bytes_w  = (out_remain_bytes_w >= BEAT_BYTES) ?
                            BEAT_BYTES : out_remain_bytes_w;
assign out_keep_w         = keep_from_byte_count(out_valid_bytes_w[5:0]);
assign out_last_w         = (out_bytes_reg + out_valid_bytes_w) == cmd_bytes_reg;
assign bram_write_w       = (state == ST_RECV) && prp_valid && !cmd_start &&
                            !prp_write_error_w;
assign bram_read_first_w  = (state == ST_WAIT_OUT) && !cmd_start && !prp_valid;
assign bram_read_next_w   = (state == ST_OUT) && m_axis_tvalid &&
                            m_axis_tready && !out_last_w &&
                            !cmd_start && !prp_valid;
assign bram_read_hold_w   = (state == ST_OUT) &&
                            (rd_wait_count_reg != 3'd0) &&
                            !cmd_start && !prp_valid;
assign bram_ena           = bram_write_w || bram_read_first_w ||
                            bram_read_next_w || bram_read_hold_w;
assign bram_wea           = {bram_write_w};
assign bram_addr          = bram_write_w ? wr_addr_w :
                            bram_read_first_w ? {ADDR_WIDTH{1'b0}} :
                            bram_read_next_w ? rd_addr_reg :
                            rd_data_addr_reg;
assign bram_addr_ext      = bram_addr;
assign bram_din           = prp_data;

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

bram_pingpong u_prp_reorder_bram (
  .clka  (clk),
  .ena   (bram_ena),
  .wea   (bram_wea),
  .addra (bram_addr_ext),
  .dina  (bram_din),
  .douta (bram_dout)
);

//--------------------state machine describe--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        state <= ST_IDLE;
    end
    else begin
        case (state)
            ST_IDLE: begin
                if (cmd_start == 1'b1) begin
                    if (cmd_size_error_w == 1'b1)
                        state <= ST_ERR;
                    else
                        state <= ST_RECV;
                end
                else begin
                    state <= ST_IDLE;
                end
            end

            ST_RECV: begin
                if (cmd_start == 1'b1)
                    state <= ST_ERR;
                else if (prp_valid == 1'b1 && prp_write_error_w == 1'b1)
                    state <= ST_ERR;
                else if (prp_valid == 1'b1 && recv_bytes_next_w == cmd_bytes_reg)
                    state <= ST_WAIT_OUT;
                else
                    state <= ST_RECV;
            end

            ST_WAIT_OUT: begin
                if (cmd_start == 1'b1 || prp_valid == 1'b1)
                    state <= ST_ERR;
                else
                    state <= ST_OUT;
            end

            ST_OUT: begin
                if (cmd_start == 1'b1 || prp_valid == 1'b1)
                    state <= ST_ERR;
                else if (m_axis_tvalid == 1'b1 && m_axis_tready == 1'b1 && out_last_w == 1'b1)
                    state <= ST_DONE;
                else
                    state <= ST_OUT;
            end

            ST_DONE: begin
                if (cmd_start == 1'b1) begin
                    if (cmd_size_error_w == 1'b1)
                        state <= ST_ERR;
                    else
                        state <= ST_RECV;
                end
                else begin
                    state <= ST_DONE;
                end
            end

            ST_ERR: begin
                if (cmd_start == 1'b1) begin
                    if (cmd_size_error_w == 1'b1)
                        state <= ST_ERR;
                    else
                        state <= ST_RECV;
                end
                else begin
                    state <= ST_ERR;
                end
            end

            default: begin
                state <= ST_ERR;
            end
        endcase
    end
end

//--------------------reorder registers--------------------
always @(posedge clk) begin
    if (!rst_n) begin
        cmd_prp_base_reg <= 64'd0;
        cmd_bytes_reg    <= 32'd0;
        recv_bytes_reg   <= 32'd0;
        out_bytes_reg    <= 32'd0;
        rd_addr_reg      <= {ADDR_WIDTH{1'b0}};
        rd_data_addr_reg <= {ADDR_WIDTH{1'b0}};
        rd_data_valid_reg <= 1'b0;
        rd_wait_count_reg <= 3'd0;
        m_axis_tvalid    <= 1'b0;
        m_axis_tdata     <= {DATA_WIDTH{1'b0}};
        m_axis_tkeep     <= {KEEP_WIDTH{1'b0}};
        m_axis_tlast     <= 1'b0;
        cmd_recv_done    <= 1'b0;
        cmd_out_done     <= 1'b0;
        busy             <= 1'b0;
        reorder_error    <= 1'b0;
    end
    else begin
        cmd_recv_done <= 1'b0;
        cmd_out_done  <= 1'b0;

        case (state)
            ST_IDLE: begin
                busy          <= 1'b0;
                m_axis_tvalid <= 1'b0;
                m_axis_tlast  <= 1'b0;

                if (cmd_start) begin
                    cmd_prp_base_reg  <= cmd_prp_base;
                    cmd_bytes_reg     <= cmd_bytes;
                    recv_bytes_reg    <= 32'd0;
                    out_bytes_reg     <= 32'd0;
                    rd_addr_reg       <= {ADDR_WIDTH{1'b0}};
                    rd_data_addr_reg  <= {ADDR_WIDTH{1'b0}};
                    rd_data_valid_reg <= 1'b0;
                    rd_wait_count_reg <= 3'd0;
                    reorder_error     <= cmd_size_error_w;
                    busy              <= 1'b1;

                    if (cmd_size_error_w) begin
                    end
                    else begin
                    end
                end
            end

            ST_RECV: begin
                busy <= 1'b1;

                if (cmd_start) begin
                    reorder_error <= 1'b1;
                end
                else if (prp_valid) begin
                    if (prp_write_error_w) begin
                        reorder_error <= 1'b1;
                    end
                    else begin
                        recv_bytes_reg        <= recv_bytes_next_w;

                        if (recv_bytes_next_w == cmd_bytes_reg) begin
                            cmd_recv_done <= 1'b1;
                        end
                    end
                end
            end

            ST_WAIT_OUT: begin
                busy              <= 1'b1;
                m_axis_tvalid     <= 1'b0;
                m_axis_tlast      <= 1'b0;
                rd_data_valid_reg <= 1'b0;
                rd_wait_count_reg <= 3'd0;

                if (cmd_start || prp_valid) begin
                    reorder_error <= 1'b1;
                end
                else begin
                    rd_addr_reg      <= {{(ADDR_WIDTH-1){1'b0}}, 1'b1};
                    rd_data_addr_reg <= {ADDR_WIDTH{1'b0}};
                    rd_data_valid_reg <= 1'b0;
                    rd_wait_count_reg <= 3'd3;
                end
            end

            ST_OUT: begin
                busy <= 1'b1;

                if (cmd_start || prp_valid) begin
                    reorder_error <= 1'b1;
                    m_axis_tvalid <= 1'b0;
                    m_axis_tlast  <= 1'b0;
                end
                else if (rd_wait_count_reg != 3'd0) begin
                    rd_wait_count_reg <= rd_wait_count_reg - 1'b1;
                    rd_data_valid_reg <= (rd_wait_count_reg == 3'd1);
                end
                else if (!m_axis_tvalid && rd_data_valid_reg) begin
                    m_axis_tvalid <= 1'b1;
                    m_axis_tdata  <= bram_dout;
                    m_axis_tkeep  <= out_keep_w;
                    m_axis_tlast  <= out_last_w;
                end
                else if (m_axis_tvalid && m_axis_tready) begin
                    m_axis_tvalid <= 1'b0;
                    m_axis_tlast  <= 1'b0;
                    out_bytes_reg <= out_bytes_reg + out_valid_bytes_w;

                    if (out_last_w) begin
                        cmd_out_done      <= 1'b1;
                        rd_data_valid_reg <= 1'b0;
                        rd_wait_count_reg <= 3'd0;
                    end
                    else begin
                        rd_data_addr_reg <= rd_addr_reg;
                        rd_addr_reg      <= rd_addr_reg + 1'b1;
                        rd_data_valid_reg <= 1'b0;
                        rd_wait_count_reg <= 3'd3;
                    end
                end
            end

            ST_DONE: begin
                busy          <= 1'b0;
                m_axis_tvalid <= 1'b0;
                m_axis_tlast  <= 1'b0;
                cmd_out_done  <= 1'b1;

                if (cmd_start) begin
                    cmd_prp_base_reg  <= cmd_prp_base;
                    cmd_bytes_reg     <= cmd_bytes;
                    recv_bytes_reg    <= 32'd0;
                    out_bytes_reg     <= 32'd0;
                    rd_addr_reg       <= {ADDR_WIDTH{1'b0}};
                    rd_data_addr_reg  <= {ADDR_WIDTH{1'b0}};
                    rd_data_valid_reg <= 1'b0;
                    rd_wait_count_reg <= 3'd0;
                    reorder_error     <= cmd_size_error_w;
                    busy              <= 1'b1;

                    if (cmd_size_error_w) begin
                    end
                    else begin
                    end
                end
            end

            ST_ERR: begin
                busy          <= 1'b0;
                reorder_error <= 1'b1;
                m_axis_tvalid <= 1'b0;
                m_axis_tlast  <= 1'b0;

                if (cmd_start) begin
                    cmd_prp_base_reg  <= cmd_prp_base;
                    cmd_bytes_reg     <= cmd_bytes;
                    recv_bytes_reg    <= 32'd0;
                    out_bytes_reg     <= 32'd0;
                    rd_addr_reg       <= {ADDR_WIDTH{1'b0}};
                    rd_data_addr_reg  <= {ADDR_WIDTH{1'b0}};
                    rd_data_valid_reg <= 1'b0;
                    rd_wait_count_reg <= 3'd0;
                    reorder_error     <= cmd_size_error_w;
                    busy              <= 1'b1;

                    if (cmd_size_error_w) begin
                    end
                    else begin
                    end
                end
            end

            default: begin
                reorder_error <= 1'b1;
            end
        endcase
    end
end


// wire  [310:0] probe0;
// ila_1 bram (
//     .clk   (clk),
//     .probe0(probe0)
// );

// assign probe0 = {

//     state,
//     prp_valid,
//     prp_addr,
//     prp_data[15:0],
//     prp_last,

//     m_axis_tvalid,
//     m_axis_tready,
//     m_axis_tdata[15:0],
//     m_axis_tlast,

//     cmd_recv_done,
//     cmd_out_done,
//     busy,
//     reorder_error

// };

endmodule
