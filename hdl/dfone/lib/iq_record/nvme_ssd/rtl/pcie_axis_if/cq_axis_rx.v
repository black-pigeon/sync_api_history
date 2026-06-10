`timescale 1ps/1ps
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
module axis_cq (
    input  wire                           clk,
    input  wire                           rst_n,

    // Completer Request Interface
    input  wire [255:0]                   m_axis_cq_tdata,
    input  wire                           m_axis_cq_tlast,
    input  wire                           m_axis_cq_tvalid,
    input  wire [87:0]                    m_axis_cq_tuser,
    input  wire [7:0]                     m_axis_cq_tkeep,
    output reg                            m_axis_cq_tready,

    // Endpoint sent Memory Read
    output wire                           cq_mrd_valid,
    output wire [63:0]                    cq_mrd_addr,
    output wire [9:0]                     cq_mrd_len_dw,
    output wire [7:0]                     cq_mrd_tag,

    // Endpoint sent Memory Write. Data is payload-only, TLP header removed.
    output wire                           cq_mwr_valid,
    output wire [63:0]                    cq_mwr_addr,
    output wire [9:0]                     cq_mwr_len_dw,
    output wire [255:0]                   cq_mwr_data,
    output wire [31:0]                    cq_mwr_keep,
    output wire                           cq_mwr_last
);

localparam [1:0] ST_IDLE  = 2'd0;
localparam [1:0] ST_MWR   = 2'd1;
localparam [1:0] ST_FLUSH = 2'd2;

localparam [3:0] CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0] CQ_TYPE_MEM_WR = 4'b0001;

reg  [1:0]   state;

reg          cq_mrd_valid_reg;
reg  [63:0] cq_mrd_addr_reg;
reg  [9:0]  cq_mrd_len_dw_reg;
reg  [7:0]  cq_mrd_tag_reg;

reg          cq_mwr_valid_reg;
reg  [63:0] cq_mwr_addr_reg;
reg  [9:0]  cq_mwr_len_dw_reg;
reg  [255:0] cq_mwr_data_reg;
reg  [31:0] cq_mwr_keep_reg;
reg          cq_mwr_last_reg;

reg  [127:0] payload_hi_hold;
reg  [3:0]   payload_hi_keep_hold;
reg  [63:0]  mwr_addr_hold;
reg  [9:0]   mwr_len_dw_hold;

wire         cq_handshake;
wire         cq_sof;
wire [63:0] cq_desc_addr;
wire [10:0] cq_desc_len_dw;
wire [3:0]  cq_desc_type;
wire [7:0]  cq_desc_tag;
wire [3:0]  first_payload_keep_dw;
wire [3:0]  low_payload_keep_dw;
wire [3:0]  high_payload_keep_dw;

assign cq_handshake          = m_axis_cq_tvalid && m_axis_cq_tready;
assign cq_sof                = m_axis_cq_tuser[40];
assign cq_desc_addr          = {m_axis_cq_tdata[63:2], 2'b00};
assign cq_desc_len_dw        = m_axis_cq_tdata[74:64];
assign cq_desc_type          = m_axis_cq_tdata[78:75];
assign cq_desc_tag           = m_axis_cq_tdata[103:96];
assign first_payload_keep_dw = m_axis_cq_tkeep[7:4];
assign low_payload_keep_dw   = m_axis_cq_tkeep[3:0];
assign high_payload_keep_dw  = m_axis_cq_tkeep[7:4];

assign cq_mrd_valid          = cq_mrd_valid_reg;
assign cq_mrd_addr           = cq_mrd_addr_reg;
assign cq_mrd_len_dw         = cq_mrd_len_dw_reg;
assign cq_mrd_tag            = cq_mrd_tag_reg;

assign cq_mwr_valid          = cq_mwr_valid_reg;
assign cq_mwr_addr           = cq_mwr_addr_reg;
assign cq_mwr_len_dw         = cq_mwr_len_dw_reg;
assign cq_mwr_data           = cq_mwr_data_reg;
assign cq_mwr_keep           = cq_mwr_keep_reg;
assign cq_mwr_last           = cq_mwr_last_reg;

function [31:0] dw_keep_to_byte_keep;
    input [7:0] dw_keep;
    integer i;
    begin
        dw_keep_to_byte_keep = 32'd0;
        for (i = 0; i < 8; i = i + 1) begin
            if (dw_keep[i]) begin
                dw_keep_to_byte_keep[i*4 +: 4] = 4'hF;
            end
        end
    end
endfunction

always @(posedge clk) begin
    if (!rst_n) begin
        state                <= ST_IDLE;
        m_axis_cq_tready     <= 1'b0;
        cq_mrd_valid_reg     <= 1'b0;
        cq_mrd_addr_reg      <= 64'd0;
        cq_mrd_len_dw_reg    <= 10'd0;
        cq_mrd_tag_reg       <= 8'd0;
        cq_mwr_valid_reg     <= 1'b0;
        cq_mwr_addr_reg      <= 64'd0;
        cq_mwr_len_dw_reg    <= 10'd0;
        cq_mwr_data_reg      <= 256'd0;
        cq_mwr_keep_reg      <= 32'd0;
        cq_mwr_last_reg      <= 1'b0;
        payload_hi_hold      <= 128'd0;
        payload_hi_keep_hold <= 4'd0;
        mwr_addr_hold        <= 64'd0;
        mwr_len_dw_hold      <= 10'd0;
    end
    else begin
        m_axis_cq_tready <= (state != ST_FLUSH);
        cq_mrd_valid_reg <= 1'b0;
        cq_mwr_valid_reg <= 1'b0;
        cq_mwr_last_reg  <= 1'b0;

        case (state)
            ST_IDLE: begin
                if (cq_handshake && cq_sof) begin
                    if (cq_desc_type == CQ_TYPE_MEM_RD) begin
                        cq_mrd_valid_reg  <= 1'b1;
                        cq_mrd_addr_reg   <= cq_desc_addr;
                        cq_mrd_len_dw_reg <= cq_desc_len_dw[9:0];
                        cq_mrd_tag_reg    <= cq_desc_tag;
                    end
                    else if (cq_desc_type == CQ_TYPE_MEM_WR) begin
                        cq_mwr_addr_reg   <= cq_desc_addr;
                        cq_mwr_len_dw_reg <= cq_desc_len_dw[9:0];
                        mwr_addr_hold     <= cq_desc_addr;
                        mwr_len_dw_hold   <= cq_desc_len_dw[9:0];

                        if (m_axis_cq_tlast) begin
                            if (|first_payload_keep_dw) begin
                                cq_mwr_valid_reg <= 1'b1;
                                cq_mwr_data_reg  <= {128'd0, m_axis_cq_tdata[255:128]};
                                cq_mwr_keep_reg  <= dw_keep_to_byte_keep({4'd0, first_payload_keep_dw});
                                cq_mwr_last_reg  <= 1'b1;
                            end
                            state <= ST_IDLE;
                        end
                        else begin
                            payload_hi_hold      <= m_axis_cq_tdata[255:128];
                            payload_hi_keep_hold <= first_payload_keep_dw;
                            state                <= ST_MWR;
                        end
                    end
                end
            end

            ST_MWR: begin
                if (cq_handshake) begin
                    cq_mwr_valid_reg  <= |{low_payload_keep_dw, payload_hi_keep_hold};
                    cq_mwr_addr_reg   <= mwr_addr_hold;
                    cq_mwr_len_dw_reg <= mwr_len_dw_hold;
                    cq_mwr_data_reg   <= {m_axis_cq_tdata[127:0], payload_hi_hold};
                    cq_mwr_keep_reg   <= dw_keep_to_byte_keep({low_payload_keep_dw, payload_hi_keep_hold});
                    cq_mwr_last_reg   <= m_axis_cq_tlast && !(|high_payload_keep_dw);

                    if (m_axis_cq_tlast) begin
                        if (|high_payload_keep_dw) begin
                            payload_hi_hold      <= m_axis_cq_tdata[255:128];
                            payload_hi_keep_hold <= high_payload_keep_dw;
                            state                <= ST_FLUSH;
                        end
                        else begin
                            payload_hi_hold      <= 128'd0;
                            payload_hi_keep_hold <= 4'd0;
                            state                <= ST_IDLE;
                        end
                    end
                    else begin
                        payload_hi_hold      <= m_axis_cq_tdata[255:128];
                        payload_hi_keep_hold <= high_payload_keep_dw;
                    end
                end
            end

            ST_FLUSH: begin
                m_axis_cq_tready     <= 1'b0;
                cq_mwr_valid_reg     <= |payload_hi_keep_hold;
                cq_mwr_addr_reg      <= mwr_addr_hold;
                cq_mwr_len_dw_reg    <= mwr_len_dw_hold;
                cq_mwr_data_reg      <= {128'd0, payload_hi_hold};
                cq_mwr_keep_reg      <= dw_keep_to_byte_keep({4'd0, payload_hi_keep_hold});
                cq_mwr_last_reg      <= 1'b1;
                payload_hi_hold      <= 128'd0;
                payload_hi_keep_hold <= 4'd0;
                state                <= ST_IDLE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end
endmodule
