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
module cmd_transaction_admin #
(
    parameter          [  15: 0]      RC_BDF_ID      = 16'h0000  ,//rc
    parameter          [  15: 0]      EP_BDF_ID      = 16'h0100  
)
(
    input  wire         clk,
    input  wire         rst_n,

    input  wire         cmd_valid,
    output wire         cmd_ready,
    input  wire [7:0]   cmd_cid,
    input  wire [63:0]  cmd_sq_addr,
    input  wire [63:0]  cmd_prp1_addr,
    input  wire [31:0]  cmd_prp1_len,
    input  wire [63:0]  sq_tail_db_addr,
    input  wire [31:0]  sq_tail_db_data,
    input  wire [63:0]  cq_head_db_addr,
    input  wire [31:0]  cq_head_db_data,
    input  wire [511:0] cmd_context,

    output reg          cmd_done,
    output reg          cmd_error,
    output reg  [15:0]  cpl_sq_head,
    output reg  [15:0]  cpl_status,
    output reg  [15:0]  cpl_cid,

    output reg          prp_valid,
    output reg  [63:0]  prp_addr,
    output reg  [255:0] prp_data,
    output reg  [31:0]  prp_keep,
    output reg          prp_last,

    output wire [255:0] s_axis_rq_tdata,
    output wire [61:0]  s_axis_rq_tuser,
    output wire         s_axis_rq_tlast,
    output wire [7:0]   s_axis_rq_tkeep,
    output wire         s_axis_rq_tvalid,
    input  wire [3:0]   s_axis_rq_tready,

    input  wire [255:0] m_axis_cq_tdata,
    input  wire         m_axis_cq_tlast,
    input  wire         m_axis_cq_tvalid,
    input  wire [87:0]  m_axis_cq_tuser,
    input  wire [7:0]   m_axis_cq_tkeep,
    output wire         m_axis_cq_tready,

    output wire [255:0] s_axis_cc_tdata,
    output wire [7:0]   s_axis_cc_tkeep,
    output wire         s_axis_cc_tlast,
    output wire         s_axis_cc_tvalid,
    output wire [32:0]  s_axis_cc_tuser,
    input  wire         s_axis_cc_tready

);

localparam [3:0] ST_IDLE                 = 4'd0;
localparam [3:0] ST_SEND_MWR_DB_NEW      = 4'd1;
localparam [3:0] ST_RECV_MRD_SQ          = 4'd2;
localparam [3:0] ST_SEND_CPLD            = 4'd3;
localparam [3:0] ST_RECV_MWR_PRP_1       = 4'd4;
localparam [3:0] ST_RECV_MWR_COMPLETION  = 4'd5;
localparam [3:0] ST_SEND_MWR_DB_RELEASE  = 4'd6;

localparam [2:0] REQ_MWR = 3'd3;

reg  [3:0]   state;
reg  [7:0]   cid_reg;
reg  [63:0]  sq_addr_reg;
reg  [63:0]  prp1_addr_reg;
reg  [31:0]  prp1_len_reg;
reg  [63:0]  sq_tail_db_addr_reg;
reg  [31:0]  sq_tail_db_data_reg;
reg  [63:0]  cq_head_db_addr_reg;
reg  [31:0]  cq_head_db_data_reg;
reg  [511:0] cmd_context_reg;

reg          rq_req_valid_reg;
reg  [2:0]   rq_req_type_reg;
reg  [63:0]  rq_req_addr_reg;
reg  [9:0]   rq_req_len_dw_reg;
reg  [7:0]   rq_req_tag_reg;
reg  [63:0]  rq_req_data_reg;
reg          rq_issue_started_reg;

wire         rq_done_w;
wire         rq_can_start_w;

wire         cq_mrd_valid;
wire [63:0]  cq_mrd_addr;
wire [9:0]   cq_mrd_len_dw;
wire [7:0]   cq_mrd_tag;
wire         cq_mwr_valid;
wire [63:0]  cq_mwr_addr;
wire [9:0]   cq_mwr_len_dw;
wire [255:0] cq_mwr_data;
wire [31:0]  cq_mwr_keep;
wire         cq_mwr_last;

reg          cc_cpld_valid_reg;
reg  [7:0]   cc_cpld_tag_reg;
reg  [9:0]   cc_cpld_len_dw_reg;
reg  [255:0] cc_cpld_data_reg;
reg  [1:0]   cc_beat_idx_reg;

reg  [31:0]  prp_byte_count_reg;
reg          completion_seen_reg;


assign cmd_ready      = (state == ST_IDLE);
assign rq_done_w      = s_axis_rq_tvalid && s_axis_rq_tready[0];
assign rq_can_start_w = s_axis_rq_tready[0] && !s_axis_rq_tvalid && !rq_issue_started_reg;

axis_rq #(
    .REQUESTER_ID                  (RC_BDF_ID                   ),
    .COMPLETER_ID                  (EP_BDF_ID                   )
) u_axis_rq (
    .clk             (clk),
    .rst_n           (rst_n),
    .s_axis_rq_tdata (s_axis_rq_tdata),
    .s_axis_rq_tuser (s_axis_rq_tuser),
    .s_axis_rq_tlast (s_axis_rq_tlast),
    .s_axis_rq_tkeep (s_axis_rq_tkeep),
    .s_axis_rq_tvalid(s_axis_rq_tvalid),
    .s_axis_rq_tready(s_axis_rq_tready),
    .req_valid       (rq_req_valid_reg),
    .req_type        (rq_req_type_reg),
    .req_addr        (rq_req_addr_reg),
    .req_len_dw      (rq_req_len_dw_reg),
    .req_tag         (rq_req_tag_reg),
    .req_data        (rq_req_data_reg)
);

axis_cq u_axis_cq (
    .clk             (clk),
    .rst_n           (rst_n),
    .m_axis_cq_tdata (m_axis_cq_tdata),
    .m_axis_cq_tlast (m_axis_cq_tlast),
    .m_axis_cq_tvalid(m_axis_cq_tvalid),
    .m_axis_cq_tuser (m_axis_cq_tuser),
    .m_axis_cq_tkeep (m_axis_cq_tkeep),
    .m_axis_cq_tready(m_axis_cq_tready),
    .cq_mrd_valid    (cq_mrd_valid),
    .cq_mrd_addr     (cq_mrd_addr),
    .cq_mrd_len_dw   (cq_mrd_len_dw),
    .cq_mrd_tag      (cq_mrd_tag),
    .cq_mwr_valid    (cq_mwr_valid),
    .cq_mwr_addr     (cq_mwr_addr),
    .cq_mwr_len_dw   (cq_mwr_len_dw),
    .cq_mwr_data     (cq_mwr_data),
    .cq_mwr_keep     (cq_mwr_keep),
    .cq_mwr_last     (cq_mwr_last)
);

axis_cc #(
    .REQUESTER_ID                  (EP_BDF_ID                    ),
    .COMPLETER_ID                  (RC_BDF_ID                    )
)u_axis_cc (
    .clk             (clk),
    .rst_n           (rst_n),
    .s_axis_cc_tdata (s_axis_cc_tdata),
    .s_axis_cc_tkeep (s_axis_cc_tkeep),
    .s_axis_cc_tlast (s_axis_cc_tlast),
    .s_axis_cc_tvalid(s_axis_cc_tvalid),
    .s_axis_cc_tuser (s_axis_cc_tuser),
    .s_axis_cc_tready(s_axis_cc_tready),
    .cpld_valid      (cc_cpld_valid_reg),
    .cpld_tag        (cc_cpld_tag_reg),
    .cpld_len_dw     (cc_cpld_len_dw_reg),
    .cpld_data       (cc_cpld_data_reg)
);

function [5:0] byte_keep_count;
    input [31:0] keep;
    integer i;
    begin
        byte_keep_count = 6'd0;
        for (i = 0; i < 32; i = i + 1) begin
            if (keep[i]) begin
                byte_keep_count = byte_keep_count + 1'b1;
            end
        end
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
                if (cmd_valid == 1'b1)
                    state <= ST_SEND_MWR_DB_NEW;
                else
                    state <= ST_IDLE;
            end

            ST_SEND_MWR_DB_NEW: begin
                if (rq_done_w == 1'b1)
                    state <= ST_RECV_MRD_SQ;
                else
                    state <= ST_SEND_MWR_DB_NEW;
            end

            ST_RECV_MRD_SQ: begin
                if (cq_mrd_valid == 1'b1)
                    state <= ST_SEND_CPLD;
                else
                    state <= ST_RECV_MRD_SQ;
            end

            ST_SEND_CPLD: begin
                if (cc_beat_idx_reg == 2'd1) begin
                    if (prp1_len_reg == 32'd0)
                        state <= ST_RECV_MWR_COMPLETION;
                    else
                        state <= ST_RECV_MWR_PRP_1;
                end
                else begin
                    state <= ST_SEND_CPLD;
                end
            end

            ST_RECV_MWR_PRP_1: begin
                if (cq_mwr_valid == 1'b1) begin
                    if ((cq_mwr_addr >= prp1_addr_reg) &&
                        (cq_mwr_addr < (prp1_addr_reg + {32'd0, prp1_len_reg})) &&
                        cq_mwr_last &&
                        ((prp_byte_count_reg + byte_keep_count(cq_mwr_keep)) >= prp1_len_reg))
                        state <= ST_RECV_MWR_COMPLETION;
                    else if ((cq_mwr_addr >= prp1_addr_reg) &&
                             (cq_mwr_addr < (prp1_addr_reg + {32'd0, prp1_len_reg})))
                        state <= ST_RECV_MWR_PRP_1;
                    else
                        state <= ST_RECV_MWR_COMPLETION;
                end
                else begin
                    state <= ST_RECV_MWR_PRP_1;
                end
            end

            ST_RECV_MWR_COMPLETION: begin
                if (cq_mwr_valid == 1'b1 && cq_mwr_last == 1'b1)
                    state <= ST_SEND_MWR_DB_RELEASE;
                else
                    state <= ST_RECV_MWR_COMPLETION;
            end

            ST_SEND_MWR_DB_RELEASE: begin
                if (rq_done_w == 1'b1)
                    state <= ST_IDLE;
                else
                    state <= ST_SEND_MWR_DB_RELEASE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

//--------------------transaction registers--------------------
always @(posedge clk) begin
    if (!rst_n) begin
        cid_reg              <= 8'd0;
        sq_addr_reg          <= 64'd0;
        prp1_addr_reg        <= 64'd0;
        prp1_len_reg         <= 32'd0;
        sq_tail_db_addr_reg  <= 64'd0;
        sq_tail_db_data_reg  <= 32'd0;
        cq_head_db_addr_reg  <= 64'd0;
        cq_head_db_data_reg  <= 32'd0;
        cmd_context_reg      <= 512'd0;
        rq_req_valid_reg     <= 1'b0;
        rq_req_type_reg      <= REQ_MWR;
        rq_req_addr_reg      <= 64'd0;
        rq_req_len_dw_reg    <= 10'd1;
        rq_req_tag_reg       <= 8'd0;
        rq_req_data_reg      <= 64'd0;
        rq_issue_started_reg <= 1'b0;
        cc_cpld_valid_reg    <= 1'b0;
        cc_cpld_tag_reg      <= 8'd0;
        cc_cpld_len_dw_reg   <= 10'd0;
        cc_cpld_data_reg     <= 256'd0;
        cc_beat_idx_reg      <= 2'd0;
        prp_byte_count_reg   <= 32'd0;
        completion_seen_reg  <= 1'b0;
        cmd_done             <= 1'b0;
        cmd_error            <= 1'b0;
        cpl_sq_head          <= 16'd0;
        cpl_status           <= 16'd0;
        cpl_cid              <= 16'd0;
        prp_valid            <= 1'b0;
        prp_addr             <= 64'd0;
        prp_data             <= 256'd0;
        prp_keep             <= 32'd0;
        prp_last             <= 1'b0;
    end
    else begin
        rq_req_valid_reg  <= 1'b0;
        cc_cpld_valid_reg <= 1'b0;
        cmd_done          <= 1'b0;
        prp_valid         <= 1'b0;
        prp_last          <= 1'b0;

        case (state)
            ST_IDLE: begin
                rq_issue_started_reg <= 1'b0;
                cc_beat_idx_reg      <= 2'd0;
                prp_byte_count_reg   <= 32'd0;
                completion_seen_reg  <= 1'b0;
                cmd_error            <= 1'b0;

                if (cmd_valid) begin
                    cid_reg             <= cmd_cid;
                    sq_addr_reg         <= cmd_sq_addr;
                    prp1_addr_reg       <= cmd_prp1_addr;
                    prp1_len_reg        <= cmd_prp1_len;
                    sq_tail_db_addr_reg <= sq_tail_db_addr;
                    sq_tail_db_data_reg <= sq_tail_db_data;
                    cq_head_db_addr_reg <= cq_head_db_addr;
                    cq_head_db_data_reg <= cq_head_db_data;
                    cmd_context_reg     <= cmd_context;
                end
            end

            ST_SEND_MWR_DB_NEW: begin
                if (rq_can_start_w) begin
                    rq_req_valid_reg     <= 1'b1;
                    rq_req_type_reg      <= REQ_MWR;
                    rq_req_addr_reg      <= sq_tail_db_addr_reg;
                    rq_req_len_dw_reg    <= 10'd1;
                    rq_req_tag_reg       <= cid_reg;
                    rq_req_data_reg      <= {32'd0, sq_tail_db_data_reg};
                    rq_issue_started_reg <= 1'b1;
                end
                else if (rq_done_w) begin
                    rq_issue_started_reg <= 1'b0;
                end
            end

            ST_RECV_MRD_SQ: begin
                if (cq_mrd_valid) begin
                    cc_cpld_tag_reg    <= cq_mrd_tag;
                    cc_cpld_len_dw_reg <= 10'd16;
                    cc_beat_idx_reg    <= 2'd0;

                    if ((cq_mrd_addr != sq_addr_reg) || (cq_mrd_len_dw != 10'd16)) begin
                        cmd_error <= 1'b1;
                    end

                end
            end

            ST_SEND_CPLD: begin
                if (cc_beat_idx_reg == 2'd0) begin
                    cc_cpld_valid_reg <= 1'b1;
                    cc_cpld_data_reg  <= cmd_context_reg[255:0];
                    cc_beat_idx_reg   <= 2'd1;
                end
                else if (cc_beat_idx_reg == 2'd1) begin
                    cc_cpld_valid_reg <= 1'b1;
                    cc_cpld_data_reg  <= cmd_context_reg[511:256];
                    cc_beat_idx_reg   <= 2'd2;
                end
            end

            ST_RECV_MWR_PRP_1: begin
                if (cq_mwr_valid) begin
                    if ((cq_mwr_addr >= prp1_addr_reg) &&
                        (cq_mwr_addr < (prp1_addr_reg + {32'd0, prp1_len_reg}))) begin
                        prp_valid          <= 1'b1;
                        prp_addr           <= cq_mwr_addr;
                        prp_data           <= cq_mwr_data;
                        prp_keep           <= cq_mwr_keep;
                        prp_byte_count_reg <= prp_byte_count_reg + byte_keep_count(cq_mwr_keep);
                        prp_last           <= cq_mwr_last &&
                                              ((prp_byte_count_reg + byte_keep_count(cq_mwr_keep)) >= prp1_len_reg);

                        if (cq_mwr_last &&
                            ((prp_byte_count_reg + byte_keep_count(cq_mwr_keep)) >= prp1_len_reg)) begin
                        end
                    end
                    else begin
                    end
                end
            end

            ST_RECV_MWR_COMPLETION: begin
                if (cq_mwr_valid) begin
                    cpl_sq_head         <= cq_mwr_data[79:64];
                    cpl_cid             <= cq_mwr_data[111:96];
                    cpl_status          <= {1'b0, cq_mwr_data[127:113]};
                    completion_seen_reg <= 1'b1;

                    if (cq_mwr_data[111:96] != {8'd0, cid_reg}) begin
                        cmd_error <= 1'b1;
                    end

                    if (cq_mwr_last) begin
                    end
                end
            end

            ST_SEND_MWR_DB_RELEASE: begin
                if (rq_can_start_w) begin
                    rq_req_valid_reg     <= 1'b1;
                    rq_req_type_reg      <= REQ_MWR;
                    rq_req_addr_reg      <= cq_head_db_addr_reg;
                    rq_req_len_dw_reg    <= 10'd1;
                    rq_req_tag_reg       <= cid_reg;
                    rq_req_data_reg      <= {32'd0, cq_head_db_data_reg};
                    rq_issue_started_reg <= 1'b1;
                end
                else if (rq_done_w) begin
                    rq_issue_started_reg <= 1'b0;
                    cmd_done             <= 1'b1;
                    if (!completion_seen_reg) begin
                        cmd_error <= 1'b1;
                    end
                end
            end

            default: begin
            end
        endcase
    end
end
// wire [2288:0] probe0;
// ila_0 ila_cmd_transaction_one (
//     .clk   (clk),
//     .probe0(probe0)
// );

// assign probe0 = {
//     rst_n,
//     state,

//     cmd_valid,
//     cmd_ready,
//     cmd_done,
//     cmd_error,
//     cmd_cid,
//     cmd_sq_addr,
//     cmd_prp1_addr,
//     cmd_prp1_len,
//     sq_tail_db_addr[5:0],
//     sq_tail_db_data[2:0],
//     cq_head_db_addr[5:0],
//     cq_head_db_data[2:0],

//     rq_req_valid_reg,
//     rq_req_type_reg,
//     rq_req_addr_reg,
//     rq_req_len_dw_reg,
//     rq_req_tag_reg,
//     rq_req_data_reg,
//     rq_issue_started_reg,
//     rq_can_start_w,
//     rq_done_w,
//     s_axis_rq_tdata,
//     s_axis_rq_tlast,
//     s_axis_rq_tkeep,
//     s_axis_rq_tvalid,
//     s_axis_rq_tready,

//     m_axis_cq_tdata,
//     m_axis_cq_tlast,
//     m_axis_cq_tvalid,
//     m_axis_cq_tkeep,
//     m_axis_cq_tready,
//     cq_mrd_valid,
//     cq_mrd_addr,
//     cq_mrd_len_dw,
//     cq_mrd_tag,
//     cq_mwr_valid,
//     cq_mwr_addr,
//     cq_mwr_len_dw,
//     cq_mwr_data,
//     cq_mwr_keep,
//     cq_mwr_last,

//     cc_cpld_valid_reg,
//     cc_cpld_tag_reg,
//     cc_cpld_len_dw_reg,
//     cc_cpld_data_reg,
//     cc_beat_idx_reg,
//     s_axis_cc_tdata,
//     s_axis_cc_tkeep,
//     s_axis_cc_tlast,
//     s_axis_cc_tvalid,
//     s_axis_cc_tready,

//     prp_valid,
//     prp_addr,
//     prp_data,
//     prp_keep,
//     prp_last,


//     completion_seen_reg,
//     cpl_sq_head,
//     cpl_cid,
//     cpl_status
// };
endmodule
