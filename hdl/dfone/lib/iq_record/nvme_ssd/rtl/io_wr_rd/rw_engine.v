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
module rw_engine #
(
    parameter          [15:0] RC_BDF_ID            = 16'h0000,
    parameter          [15:0] EP_BDF_ID            = 16'h0100,
    parameter          [31:0] DESIGN_MAX_CMD_BYTES = 32'd65536,//32'd131072,
    parameter integer         REORDER_ADDR_WIDTH    = $clog2(DESIGN_MAX_CMD_BYTES / 32),
    parameter          [63:0] WR_SQ_BASE_ADDR      = 64'h0000_0001_3000_0000,
    parameter          [63:0] WR_CQ_BASE_ADDR      = 64'h0000_0001_2000_0000,
    parameter          [63:0] WR_SQ_TAIL_DB_ADDR   = 64'h0000_0000_6000_1008,
    parameter          [63:0] WR_CQ_HEAD_DB_ADDR   = 64'h0000_0000_6000_100C,
    parameter          [63:0] WR_PRP_LIST_BASE_ADDR = 64'h0000_0001_5000_0000,
    parameter          [63:0] RD_SQ_BASE_ADDR      = 64'h0000_0001_3000_0000,
    parameter          [63:0] RD_CQ_BASE_ADDR      = 64'h0000_0001_2000_0000,
    parameter          [63:0] RD_SQ_TAIL_DB_ADDR   = 64'h0000_0000_6000_1008,
    parameter          [63:0] RD_CQ_HEAD_DB_ADDR   = 64'h0000_0000_6000_100C,
    parameter          [63:0] RD_PRP_LIST_BASE_ADDR = 64'h0000_0001_6000_0000
)
(
    input  wire         clk,
    input  wire         rst_n,

    input  wire         rd_start,
    input  wire [63:0]  rd_start_lba,
    input  wire [63:0]  rd_byte_len,
    input  wire [63:0]  rd_buf_base,
    output wire         rd_busy,
    output wire         rd_done,
    output wire         rd_error,

    input  wire         wr_start,
    input  wire [63:0]  wr_start_lba,
    input  wire [63:0]  wr_byte_len,
    input  wire [63:0]  wr_buf_base,
    input  wire         wr_cmd_data_ready,
    output wire         wr_busy,
    output wire         wr_done,
    output wire         wr_error,

    input  wire         mode_multi,

    input  wire [31:0]  nsid,
    input  wire [7:0]   nvme_mdts,
    input  wire [63:0]  nvme_namespace_size,
    input  wire [7:0]   nvme_lbads,
    input  wire [31:0]  nvme_lba_size_bytes,
    input  wire [15:0]  io_queue_size,

    output wire                         m_axis_tvalid  ,
    input                               m_axis_tready  ,
    output wire          [ 255: 0]      m_axis_tdata   ,
    output wire          [  31: 0]      m_axis_tkeep   ,
    output wire                         m_axis_tlast   ,
 

    input  wire                         s_axis_tvalid  ,
    output wire                         s_axis_tready  ,
    input  wire          [ 255: 0]      s_axis_tdata   ,
    input  wire          [  31: 0]      s_axis_tkeep   ,
    input  wire                         s_axis_tlast   ,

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

wire         wr_cmd_valid;
wire         wr_cmd_ready;
wire [7:0]   wr_cmd_cid;
wire [63:0]  wr_cmd_sq_addr;
wire [31:0]  wr_cmd_data_bytes;
wire         wr_cmd_use_prp_list;
wire [31:0]  wr_cmd_prp_list_entry_count;
wire [63:0]  wr_txn_sq_tail_db_addr;
wire [31:0]  wr_txn_sq_tail_db_data;
wire [63:0]  wr_txn_cq_head_db_addr;
wire [31:0]  wr_txn_cq_head_db_data;
wire [511:0] wr_cmd_context;
wire         wr_prp_tx_valid;
wire [255:0] wr_prp_tx_data;
wire         wr_prp_tx_ready;
wire         wr_prp_tx_req_valid;
wire [63:0]  wr_prp_tx_req_addr;
wire [9:0]   wr_prp_tx_req_len_dw;
wire         prp_tx_stream_busy;
wire         prp_tx_stream_error;
wire [31:0]  prp_tx_stream_req_count;
wire [31:0]  prp_tx_stream_done_count;
wire [63:0]  prp_tx_stream_beat_count;
wire [63:0]  prp_tx_stream_byte_count;
wire [63:0]  prp_tx_stream_last_req_addr;
wire [9:0]   prp_tx_stream_last_req_len_dw;
wire [255:0] prp_tx_stream_last_stream_data;
wire [31:0]  prp_tx_stream_last_stream_keep;
wire         prp_tx_stream_last_stream_last;

wire         wr_txn_done;
wire         wr_txn_error;
wire [15:0]  wr_cpl_sq_head;
wire [15:0]  wr_cpl_status;
wire [15:0]  wr_cpl_cid;

wire         rd_cmd_valid;
wire         rd_cmd_ready;
wire [7:0]   rd_cmd_cid;
wire [63:0]  rd_cmd_sq_addr;
wire [63:0]  rd_cmd_prp1_addr;
wire [31:0]  rd_cmd_prp1_len;
wire [63:0]  rd_txn_sq_tail_db_addr;
wire [31:0]  rd_txn_sq_tail_db_data;
wire [63:0]  rd_txn_cq_head_db_addr;
wire [31:0]  rd_txn_cq_head_db_data;
wire [511:0] rd_cmd_context;

wire         rd_txn_done;
wire         rd_txn_error;
wire [15:0]  rd_cpl_sq_head;
wire [15:0]  rd_cpl_status;
wire [15:0]  rd_cpl_cid;
reg          rd_txn_done_hold;
reg          rd_txn_error_hold;
wire         rd_cmd_fire;
wire         rd_planner_cmd_ready;
wire         rd_planner_done;
wire         rd_planner_error;
wire         rd_prp_valid;
wire [63:0]  rd_prp_addr;
wire [255:0] rd_prp_data;
wire [31:0]  rd_prp_keep;
wire         rd_prp_last;

wire         rd_reorder_cmd_start;
wire         rd_reorder_cmd_ready;
wire         rd_reorder_cmd_recv_done;
wire         rd_reorder_cmd_out_done;
wire         rd_reorder_busy;
wire         rd_reorder_error;

wire [255:0] wr_s_axis_rq_tdata;
wire [61:0]  wr_s_axis_rq_tuser;
wire         wr_s_axis_rq_tlast;
wire [7:0]   wr_s_axis_rq_tkeep;
wire         wr_s_axis_rq_tvalid;
wire [3:0]   wr_s_axis_rq_tready;
wire [255:0] wr_s_axis_cc_tdata;
wire [7:0]   wr_s_axis_cc_tkeep;
wire         wr_s_axis_cc_tlast;
wire         wr_s_axis_cc_tvalid;
wire [32:0]  wr_s_axis_cc_tuser;
wire         wr_s_axis_cc_tready;
wire         wr_m_axis_cq_tready;

wire [255:0] rd_s_axis_rq_tdata;
wire [61:0]  rd_s_axis_rq_tuser;
wire         rd_s_axis_rq_tlast;
wire [7:0]   rd_s_axis_rq_tkeep;
wire         rd_s_axis_rq_tvalid;
wire [3:0]   rd_s_axis_rq_tready;
wire [255:0] rd_s_axis_cc_tdata;
wire [7:0]   rd_s_axis_cc_tkeep;
wire         rd_s_axis_cc_tlast;
wire         rd_s_axis_cc_tvalid;
wire [32:0]  rd_s_axis_cc_tuser;
wire         rd_s_axis_cc_tready;
wire         rd_m_axis_cq_tready;

wire         rd_axis_sel;

assign rd_axis_sel = rd_busy || rd_cmd_valid;
assign rd_planner_cmd_ready = rd_cmd_ready && rd_reorder_cmd_ready && !wr_busy && !mode_multi;
assign rd_cmd_fire = rd_cmd_valid && rd_planner_cmd_ready;
assign rd_reorder_cmd_start = rd_cmd_fire;
assign rd_planner_done = ((rd_txn_done_hold || rd_txn_done) &&
                          (rd_reorder_cmd_out_done || rd_reorder_error)) ||
                         (rd_txn_done && rd_txn_error);
assign rd_planner_error = rd_txn_error_hold || rd_txn_error || rd_reorder_error;

//--------------------read transaction done hold--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        rd_txn_done_hold <= 1'b0;
    end
    else if (rd_cmd_fire == 1'b1) begin
        rd_txn_done_hold <= 1'b0;
    end
    else if (rd_txn_done == 1'b1) begin
        rd_txn_done_hold <= 1'b1;
    end
end

//--------------------read transaction error hold--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        rd_txn_error_hold <= 1'b0;
    end
    else if (rd_cmd_fire == 1'b1) begin
        rd_txn_error_hold <= 1'b0;
    end
    else begin
        if (rd_txn_done == 1'b1 && rd_txn_error == 1'b1)
            rd_txn_error_hold <= 1'b1;

        if (rd_reorder_error == 1'b1)
            rd_txn_error_hold <= 1'b1;
    end
end

assign s_axis_rq_tdata  = rd_axis_sel ? rd_s_axis_rq_tdata  : wr_s_axis_rq_tdata;
assign s_axis_rq_tuser  = rd_axis_sel ? rd_s_axis_rq_tuser  : wr_s_axis_rq_tuser;
assign s_axis_rq_tlast  = rd_axis_sel ? rd_s_axis_rq_tlast  : wr_s_axis_rq_tlast;
assign s_axis_rq_tkeep  = rd_axis_sel ? rd_s_axis_rq_tkeep  : wr_s_axis_rq_tkeep;
assign s_axis_rq_tvalid = rd_axis_sel ? rd_s_axis_rq_tvalid : wr_s_axis_rq_tvalid;
assign rd_s_axis_rq_tready = rd_axis_sel ? s_axis_rq_tready : 4'd0;
assign wr_s_axis_rq_tready = rd_axis_sel ? 4'd0 : s_axis_rq_tready;

assign s_axis_cc_tdata  = rd_axis_sel ? rd_s_axis_cc_tdata  : wr_s_axis_cc_tdata;
assign s_axis_cc_tuser  = rd_axis_sel ? rd_s_axis_cc_tuser  : wr_s_axis_cc_tuser;
assign s_axis_cc_tlast  = rd_axis_sel ? rd_s_axis_cc_tlast  : wr_s_axis_cc_tlast;
assign s_axis_cc_tkeep  = rd_axis_sel ? rd_s_axis_cc_tkeep  : wr_s_axis_cc_tkeep;
assign s_axis_cc_tvalid = rd_axis_sel ? rd_s_axis_cc_tvalid : wr_s_axis_cc_tvalid;
assign rd_s_axis_cc_tready = rd_axis_sel ? s_axis_cc_tready : 1'b0;
assign wr_s_axis_cc_tready = rd_axis_sel ? 1'b0 : s_axis_cc_tready;

assign m_axis_cq_tready = rd_axis_sel ? rd_m_axis_cq_tready : wr_m_axis_cq_tready;

wr_request_planner #(
    .DESIGN_MAX_CMD_BYTES (DESIGN_MAX_CMD_BYTES),
    .SQ_BASE_ADDR         (WR_SQ_BASE_ADDR),
    .CQ_BASE_ADDR         (WR_CQ_BASE_ADDR),
    .SQ_TAIL_DB_ADDR      (WR_SQ_TAIL_DB_ADDR),
    .CQ_HEAD_DB_ADDR      (WR_CQ_HEAD_DB_ADDR),
    .WR_PRP_LIST_BASE_ADDR(WR_PRP_LIST_BASE_ADDR)
) u_wr_request_planner (
    .clk                  (clk),
    .rst_n                (rst_n),
    .wr_start             (wr_start),
    .wr_start_lba         (wr_start_lba),
    .wr_byte_len          (wr_byte_len),
    .wr_buf_base          (wr_buf_base),
    .wr_cmd_data_ready    (wr_cmd_data_ready),
    .wr_busy              (wr_busy),
    .wr_done              (wr_done),
    .wr_error             (wr_error),
    .nsid                 (nsid),
    .nvme_mdts            (nvme_mdts),
    .nvme_namespace_size  (nvme_namespace_size),
    .nvme_lbads           (nvme_lbads),
    .nvme_lba_size_bytes  (nvme_lba_size_bytes),
    .io_queue_size        (io_queue_size),
    .cmd_valid            (wr_cmd_valid),
    .cmd_ready            (wr_cmd_ready && !rd_axis_sel),
    .cmd_cid              (wr_cmd_cid),
    .cmd_sq_addr          (wr_cmd_sq_addr),
    .cmd_data_bytes       (wr_cmd_data_bytes),
    .cmd_use_prp_list     (wr_cmd_use_prp_list),
    .cmd_prp_list_entry_count(wr_cmd_prp_list_entry_count),
    .sq_tail_db_addr      (wr_txn_sq_tail_db_addr),
    .sq_tail_db_data      (wr_txn_sq_tail_db_data),
    .cq_head_db_addr      (wr_txn_cq_head_db_addr),
    .cq_head_db_data      (wr_txn_cq_head_db_data),
    .cmd_context          (wr_cmd_context),
    .txn_cmd_done         (wr_txn_done),
    .txn_cmd_error        (wr_txn_error)
);

cmd_transaction_one_wr #(
    .RC_BDF_ID            (RC_BDF_ID),
    .EP_BDF_ID            (EP_BDF_ID)
) u_cmd_transaction_one_wr (
    .clk                  (clk),
    .rst_n                (rst_n),
    .cmd_valid            (wr_cmd_valid && !mode_multi && !rd_axis_sel),
    .cmd_ready            (wr_cmd_ready),
    .cmd_cid              (wr_cmd_cid),
    .cmd_sq_addr          (wr_cmd_sq_addr),
    .cmd_data_bytes       (wr_cmd_data_bytes),
    .cmd_use_prp_list     (wr_cmd_use_prp_list),
    .cmd_prp_list_entry_count(wr_cmd_prp_list_entry_count),
    .sq_tail_db_addr      (wr_txn_sq_tail_db_addr),
    .sq_tail_db_data      (wr_txn_sq_tail_db_data),
    .cq_head_db_addr      (wr_txn_cq_head_db_addr),
    .cq_head_db_data      (wr_txn_cq_head_db_data),
    .cmd_context          (wr_cmd_context),
    .cmd_done             (wr_txn_done),
    .cmd_error            (wr_txn_error),
    .cpl_sq_head          (wr_cpl_sq_head),
    .cpl_status           (wr_cpl_status),
    .cpl_cid              (wr_cpl_cid),
    .prp_tx_req_valid     (wr_prp_tx_req_valid),
    .prp_tx_req_addr      (wr_prp_tx_req_addr),
    .prp_tx_req_len_dw    (wr_prp_tx_req_len_dw),
    .prp_tx_valid         (wr_prp_tx_valid),
    .prp_tx_data          (wr_prp_tx_data),
    .prp_tx_ready         (wr_prp_tx_ready),
    .s_axis_rq_tdata      (wr_s_axis_rq_tdata),
    .s_axis_rq_tuser      (wr_s_axis_rq_tuser),
    .s_axis_rq_tlast      (wr_s_axis_rq_tlast),
    .s_axis_rq_tkeep      (wr_s_axis_rq_tkeep),
    .s_axis_rq_tvalid     (wr_s_axis_rq_tvalid),
    .s_axis_rq_tready     (wr_s_axis_rq_tready),
    .m_axis_cq_tdata      (m_axis_cq_tdata),
    .m_axis_cq_tlast      (m_axis_cq_tlast),
    .m_axis_cq_tvalid     (m_axis_cq_tvalid),
    .m_axis_cq_tuser      (m_axis_cq_tuser),
    .m_axis_cq_tkeep      (m_axis_cq_tkeep),
    .m_axis_cq_tready     (wr_m_axis_cq_tready),
    .s_axis_cc_tdata      (wr_s_axis_cc_tdata),
    .s_axis_cc_tkeep      (wr_s_axis_cc_tkeep),
    .s_axis_cc_tlast      (wr_s_axis_cc_tlast),
    .s_axis_cc_tvalid     (wr_s_axis_cc_tvalid),
    .s_axis_cc_tuser      (wr_s_axis_cc_tuser),
    .s_axis_cc_tready     (wr_s_axis_cc_tready)
);

rd_request_planner #(
    .DESIGN_MAX_CMD_BYTES (DESIGN_MAX_CMD_BYTES),
    .SQ_BASE_ADDR         (RD_SQ_BASE_ADDR),
    .CQ_BASE_ADDR         (RD_CQ_BASE_ADDR),
    .SQ_TAIL_DB_ADDR      (RD_SQ_TAIL_DB_ADDR),
    .CQ_HEAD_DB_ADDR      (RD_CQ_HEAD_DB_ADDR),
    .RD_PRP_LIST_BASE_ADDR(RD_PRP_LIST_BASE_ADDR)
) u_rd_request_planner (
    .clk                  (clk),
    .rst_n                (rst_n),
    .rd_start             (rd_start),
    .rd_start_lba         (rd_start_lba),
    .rd_byte_len          (rd_byte_len),
    .rd_buf_base          (rd_buf_base),
    .rd_busy              (rd_busy),
    .rd_done              (rd_done),
    .rd_error             (rd_error),
    .nsid                 (nsid),
    .nvme_mdts            (nvme_mdts),
    .nvme_namespace_size  (nvme_namespace_size),
    .nvme_lbads           (nvme_lbads),
    .nvme_lba_size_bytes  (nvme_lba_size_bytes),
    .io_queue_size        (io_queue_size),
    .cmd_valid            (rd_cmd_valid),
    .cmd_ready            (rd_planner_cmd_ready),
    .cmd_cid              (rd_cmd_cid),
    .cmd_sq_addr          (rd_cmd_sq_addr),
    .cmd_prp1_addr        (rd_cmd_prp1_addr),
    .cmd_prp1_len         (rd_cmd_prp1_len),
    .sq_tail_db_addr      (rd_txn_sq_tail_db_addr),
    .sq_tail_db_data      (rd_txn_sq_tail_db_data),
    .cq_head_db_addr      (rd_txn_cq_head_db_addr),
    .cq_head_db_data      (rd_txn_cq_head_db_data),
    .cmd_context          (rd_cmd_context),
    .txn_cmd_done         (rd_planner_done),
    .txn_cmd_error        (rd_planner_error)
);

cmd_transaction_one_rd #(
    .RC_BDF_ID            (RC_BDF_ID),
    .EP_BDF_ID            (EP_BDF_ID)
) u_cmd_transaction_one_rd (
    .clk                  (clk),
    .rst_n                (rst_n),
    .cmd_valid            (rd_cmd_valid && !mode_multi && !wr_busy),
    .cmd_ready            (rd_cmd_ready),
    .cmd_cid              (rd_cmd_cid),
    .cmd_sq_addr          (rd_cmd_sq_addr),
    .cmd_prp1_addr        (rd_cmd_prp1_addr),
    .cmd_prp1_len         (rd_cmd_prp1_len),
    .sq_tail_db_addr      (rd_txn_sq_tail_db_addr),
    .sq_tail_db_data      (rd_txn_sq_tail_db_data),
    .cq_head_db_addr      (rd_txn_cq_head_db_addr),
    .cq_head_db_data      (rd_txn_cq_head_db_data),
    .cmd_context          (rd_cmd_context),
    .cmd_done             (rd_txn_done),
    .cmd_error            (rd_txn_error),
    .cpl_sq_head          (rd_cpl_sq_head),
    .cpl_status           (rd_cpl_status),
    .cpl_cid              (rd_cpl_cid),
    .prp_valid            (rd_prp_valid),
    .prp_addr             (rd_prp_addr),
    .prp_data             (rd_prp_data),
    .prp_keep             (rd_prp_keep),
    .prp_last             (rd_prp_last),
    .s_axis_rq_tdata      (rd_s_axis_rq_tdata),
    .s_axis_rq_tuser      (rd_s_axis_rq_tuser),
    .s_axis_rq_tlast      (rd_s_axis_rq_tlast),
    .s_axis_rq_tkeep      (rd_s_axis_rq_tkeep),
    .s_axis_rq_tvalid     (rd_s_axis_rq_tvalid),
    .s_axis_rq_tready     (rd_s_axis_rq_tready),
    .m_axis_cq_tdata      (m_axis_cq_tdata),
    .m_axis_cq_tlast      (m_axis_cq_tlast),
    .m_axis_cq_tvalid     (m_axis_cq_tvalid),
    .m_axis_cq_tuser      (m_axis_cq_tuser),
    .m_axis_cq_tkeep      (m_axis_cq_tkeep),
    .m_axis_cq_tready     (rd_m_axis_cq_tready),
    .s_axis_cc_tdata      (rd_s_axis_cc_tdata),
    .s_axis_cc_tkeep      (rd_s_axis_cc_tkeep),
    .s_axis_cc_tlast      (rd_s_axis_cc_tlast),
    .s_axis_cc_tvalid     (rd_s_axis_cc_tvalid),
    .s_axis_cc_tuser      (rd_s_axis_cc_tuser),
    .s_axis_cc_tready     (rd_s_axis_cc_tready)
);


`ifdef USE_PRP_REORDER_SINGLE
prp_reorder#(
   .DATA_WIDTH     (256            ),
   .KEEP_WIDTH     (32             ),
   .MAX_CMD_BYTES  (DESIGN_MAX_CMD_BYTES),
   .ADDR_WIDTH     (REORDER_ADDR_WIDTH )
)
 u_prp_reorder(
    .clk                                (clk                       ),
    .rst_n                              (rst_n                     ),
    .cmd_start                          (rd_reorder_cmd_start      ),
    .cmd_ready                          (rd_reorder_cmd_ready      ),
    .cmd_prp_base                       (rd_cmd_prp1_addr          ),
    .cmd_bytes                          (rd_cmd_prp1_len           ),
    .prp_valid                          (rd_prp_valid              ),
    .prp_addr                           (rd_prp_addr               ),
    .prp_data                           (rd_prp_data               ),
    .prp_keep                           (rd_prp_keep               ),
    .prp_last                           (rd_prp_last               ),
    .m_axis_tvalid                      (m_axis_tvalid             ),
    .m_axis_tready                      (m_axis_tready             ),
    .m_axis_tdata                       (m_axis_tdata              ),
    .m_axis_tkeep                       (m_axis_tkeep              ),
    .m_axis_tlast                       (m_axis_tlast              ),
    .cmd_recv_done                      (rd_reorder_cmd_recv_done  ),
    .cmd_out_done                       (rd_reorder_cmd_out_done   ),
    .busy                               (rd_reorder_busy           ),
    .reorder_error                      (rd_reorder_error          )
);
`else
prp_reorder_pingpong#(
   .DATA_WIDTH     (256            ),
   .KEEP_WIDTH     (32             ),
   .MAX_CMD_BYTES  (DESIGN_MAX_CMD_BYTES),
   .ADDR_WIDTH     (REORDER_ADDR_WIDTH )
)
 u_prp_reorder(
    .clk                                (clk                       ),
    .rst_n                              (rst_n                     ),
    .cmd_start                          (rd_reorder_cmd_start      ),
    .cmd_ready                          (rd_reorder_cmd_ready      ),
    .cmd_prp_base                       (rd_cmd_prp1_addr          ),
    .cmd_bytes                          (rd_cmd_prp1_len           ),
    .prp_valid                          (rd_prp_valid              ),
    .prp_addr                           (rd_prp_addr               ),
    .prp_data                           (rd_prp_data               ),
    .prp_keep                           (rd_prp_keep               ),
    .prp_last                           (rd_prp_last               ),
    .m_axis_tvalid                      (m_axis_tvalid             ),
    .m_axis_tready                      (m_axis_tready             ),
    .m_axis_tdata                       (m_axis_tdata              ),
    .m_axis_tkeep                       (m_axis_tkeep              ),
    .m_axis_tlast                       (m_axis_tlast              ),
    .cmd_recv_done                      (rd_reorder_cmd_recv_done  ),
    .cmd_out_done                       (rd_reorder_cmd_out_done   ),
    .busy                               (rd_reorder_busy           ),
    .reorder_error                      (rd_reorder_error          )
);
`endif



prp_tx_stream#(
   .DATA_WIDTH     (256            ),
   .KEEP_WIDTH     (32             )
)
 u_prp_tx_stream(
    .clk                                (clk                       ),
    .rst_n                              (rst_n                     ),
    .enable                             (1'b1                      ),
    .stat_clear                         (1'b0                      ),
    .wr_prp_tx_req_valid                (wr_prp_tx_req_valid       ),
    .wr_prp_tx_req_addr                 (wr_prp_tx_req_addr        ),
    .wr_prp_tx_req_len_dw               (wr_prp_tx_req_len_dw      ),
    .wr_prp_tx_valid                    (wr_prp_tx_valid           ),
    .wr_prp_tx_data                     (wr_prp_tx_data            ),
    .wr_prp_tx_ready                    (wr_prp_tx_ready           ),
    .s_axis_tvalid                      (s_axis_tvalid             ),
    .s_axis_tready                      (s_axis_tready             ),
    .s_axis_tdata                       (s_axis_tdata              ),
    .s_axis_tkeep                       (s_axis_tkeep              ),
    .s_axis_tlast                       (s_axis_tlast              ),
    .busy                               (prp_tx_stream_busy        ),
    .error                              (prp_tx_stream_error       ),
    .req_count                          (prp_tx_stream_req_count   ),
    .done_count                         (prp_tx_stream_done_count  ),
    .beat_count                         (prp_tx_stream_beat_count  ),
    .byte_count                         (prp_tx_stream_byte_count  ),
    .last_req_addr                      (prp_tx_stream_last_req_addr),
    .last_req_len_dw                    (prp_tx_stream_last_req_len_dw),
    .last_stream_data                   (prp_tx_stream_last_stream_data),
    .last_stream_keep                   (prp_tx_stream_last_stream_keep),
    .last_stream_last                   (prp_tx_stream_last_stream_last)
);


endmodule


