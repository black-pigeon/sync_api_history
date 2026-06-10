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
module admin_cmds #
(
    parameter          [  15: 0]      RC_BDF_ID      = 16'h0000  ,//rc
    parameter          [  15: 0]      EP_BDF_ID      = 16'h0100  ,
    parameter          [  63: 0]      ADMIN_SQ_BASE_ADDR        = 64'h0000_0001_0001_0000,
    parameter          [  63: 0]      ADMIN_CQ_BASE_ADDR        = 64'h0000_0001_0002_0000,
    parameter          [  63: 0]      ADMIN_SQ_TAIL_DB_ADDR     = 64'h0000_0000_6000_1000,
    parameter          [  63: 0]      ADMIN_CQ_HEAD_DB_ADDR     = 64'h0000_0000_6000_1004,
    parameter          [  63: 0]      IDENTIFY_CTRL_PRP_ADDR    = 64'h0000_0001_1000_0000,
    parameter          [  63: 0]      IDENTIFY_NS_LIST_PRP_ADDR = 64'h0000_0001_1100_0000,
    parameter          [  63: 0]      IDENTIFY_NS_PRP_ADDR      = 64'h0000_0001_1200_0000,
    parameter          [  63: 0]      IO_CQ_BASE_ADDR           = 64'h0000_0001_2000_0000,
    parameter          [  63: 0]      IO_SQ_BASE_ADDR           = 64'h0000_0001_3000_0000,
    parameter          [  15: 0]      IO_QID                    = 16'd1,
    parameter          [  15: 0]      IO_QUEUE_SIZE             = 16'd64
)
(
    input  wire         clk,
    input  wire         rst_n,

    input  wire         admin_start,
    output wire         admin_busy,
    output reg          admin_done,
    output reg          admin_error,

    output reg  [7:0]   mdts,
    output reg  [31:0]  namespace_count,
    output reg  [63:0]  active_namespace_id,
    output reg  [63:0]  namespace_size,
    output reg  [7:0]   formatted_lba_size,
    output reg  [7:0]   lbads,
    output reg  [31:0]  lba_size_bytes,
    output reg  [15:0]  last_cpl_status,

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

//opcode id
localparam [7:0] NVME_ADMIN_CREATE_IO_SQ = 8'h01;
localparam [7:0] NVME_ADMIN_CREATE_IO_CQ = 8'h05;
localparam [7:0] NVME_ADMIN_IDENTIFY     = 8'h06;
localparam [7:0] NVME_ADMIN_SET_FEATURES = 8'h09;
//second id
localparam [7:0] CNS_IDENTIFY_NS         = 8'h00;
localparam [7:0] CNS_IDENTIFY_CTRL       = 8'h01;
localparam [7:0] CNS_IDENTIFY_NS_LIST    = 8'h02;
localparam [7:0] FID_NUM_QUEUES          = 8'h07;

localparam [3:0] ST_IDLE                 = 4'd0;
localparam [3:0] ST_PREPARE              = 4'd1;
localparam [3:0] ST_ISSUE                = 4'd2;
localparam [3:0] ST_WAIT                 = 4'd3;
localparam [3:0] ST_NEXT                 = 4'd4;
localparam [3:0] ST_DONE                 = 4'd5;
localparam [3:0] ST_ERROR                = 4'd6;

localparam [7:0] CMD_IDENTIFY_CTRL       = 8'd0;
localparam [7:0] CMD_IDENTIFY_NS_LIST    = 8'd1;
localparam [7:0] CMD_IDENTIFY_NS         = 8'd2;
localparam [7:0] CMD_SET_FEATURE_QCNT    = 8'd3;
localparam [7:0] CMD_CREATE_IO_CQ        = 8'd4;
localparam [7:0] CMD_CREATE_IO_SQ        = 8'd5;
localparam [7:0] CMD_LAST                = CMD_CREATE_IO_SQ;

reg  [3:0]   state;
reg          txn_cmd_valid;
wire         txn_cmd_ready;
reg  [7:0]   txn_cmd_cid;
reg  [63:0]  txn_cmd_sq_addr;
reg  [63:0]  txn_cmd_prp1_addr;
reg  [31:0]  txn_cmd_prp1_len;
reg  [63:0]  txn_sq_tail_db_addr;
reg  [31:0]  txn_sq_tail_db_data;
reg  [63:0]  txn_cq_head_db_addr;
reg  [31:0]  txn_cq_head_db_data;
reg  [511:0] txn_cmd_context;

wire         txn_cmd_done;
wire         txn_cmd_error;
wire [15:0]  txn_cpl_status;
wire         txn_prp_valid;
wire [255:0] txn_prp_data;
wire [31:0]  txn_prp_keep;
wire         txn_prp_last;

reg  [15:0]  admin_sq_tail;
reg  [15:0]  admin_cq_head;
reg  [31:0]  prp_byte_offset;
reg  [7:0]   current_cmd_index;
reg  [7:0]   current_cns;
reg  [7:0]   lbaf0_lbads;
reg  [7:0]   selected_lbads;

wire [15:0] io_qsize_zero_based;
wire [15:0] io_qcnt_zero_based;

assign admin_busy          = (state != ST_IDLE) && (state != ST_DONE) && (state != ST_ERROR);
assign io_qsize_zero_based = (IO_QUEUE_SIZE == 16'd0) ? 16'd0 : (IO_QUEUE_SIZE - 1'b1);
assign io_qcnt_zero_based  = (IO_QID == 16'd0) ? 16'd0 : (IO_QID - 1'b1);

cmd_transaction_admin #(
    .RC_BDF_ID(RC_BDF_ID),
    .EP_BDF_ID(EP_BDF_ID)
) u_cmd_transaction_admin (
    .clk              (clk),
    .rst_n            (rst_n),
    .cmd_valid        (txn_cmd_valid),
    .cmd_ready        (txn_cmd_ready),
    .cmd_cid          (txn_cmd_cid),
    .cmd_sq_addr      (txn_cmd_sq_addr),
    .cmd_prp1_addr    (txn_cmd_prp1_addr),
    .cmd_prp1_len     (txn_cmd_prp1_len),
    .sq_tail_db_addr  (txn_sq_tail_db_addr),
    .sq_tail_db_data  (txn_sq_tail_db_data),
    .cq_head_db_addr  (txn_cq_head_db_addr),
    .cq_head_db_data  (txn_cq_head_db_data),
    .cmd_context      (txn_cmd_context),
    .cmd_done         (txn_cmd_done),
    .cmd_error        (txn_cmd_error),
    .cpl_sq_head      (),
    .cpl_status       (txn_cpl_status),
    .cpl_cid          (),
    .prp_valid        (txn_prp_valid),
    .prp_addr         (),
    .prp_data         (txn_prp_data),
    .prp_keep         (txn_prp_keep),
    .prp_last         (txn_prp_last),
    .s_axis_rq_tdata  (s_axis_rq_tdata),
    .s_axis_rq_tuser  (s_axis_rq_tuser),
    .s_axis_rq_tlast  (s_axis_rq_tlast),
    .s_axis_rq_tkeep  (s_axis_rq_tkeep),
    .s_axis_rq_tvalid (s_axis_rq_tvalid),
    .s_axis_rq_tready (s_axis_rq_tready),
    .m_axis_cq_tdata  (m_axis_cq_tdata),
    .m_axis_cq_tlast  (m_axis_cq_tlast),
    .m_axis_cq_tvalid (m_axis_cq_tvalid),
    .m_axis_cq_tuser  (m_axis_cq_tuser),
    .m_axis_cq_tkeep  (m_axis_cq_tkeep),
    .m_axis_cq_tready (m_axis_cq_tready),
    .s_axis_cc_tdata  (s_axis_cc_tdata),
    .s_axis_cc_tkeep  (s_axis_cc_tkeep),
    .s_axis_cc_tlast  (s_axis_cc_tlast),
    .s_axis_cc_tvalid (s_axis_cc_tvalid),
    .s_axis_cc_tuser  (s_axis_cc_tuser),
    .s_axis_cc_tready (s_axis_cc_tready)
);

function [511:0] build_cmd_context;
    input [7:0]   opcode;
    input [15:0]  cid;
    input [31:0]  nsid;
    input [63:0]  prp1;
    input [31:0]  cdw10;
    input [31:0]  cdw11;
    input [31:0]  cdw12;
    input [31:0]  cdw13;
    input [31:0]  cdw14;
    input [31:0]  cdw15;
    begin
        build_cmd_context = {
            cdw15,
            cdw14,
            cdw13,
            cdw12,
            cdw11,
            cdw10,
            64'd0,
            prp1[63:32],
            prp1[31:0],
            64'd0,
            64'd0,
            nsid,
            cid,
            8'd0,
            opcode
        };
    end
endfunction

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

task prepare_identify;
    input [7:0]  cns;
    input [31:0] nsid;
    input [63:0] prp_addr;
    begin
        current_cns          <= cns;
        txn_cmd_prp1_addr    <= prp_addr;
        txn_cmd_prp1_len     <= 32'd4096;
        txn_cmd_context      <= build_cmd_context(NVME_ADMIN_IDENTIFY, {8'd0, current_cmd_index},
                                                  nsid, prp_addr, {24'd0, cns},
                                                  32'd0, 32'd0, 32'd0, 32'd0, 32'd0);
    end
endtask

task prepare_no_data_cmd;
    input [7:0]  opcode;
    input [31:0] nsid;
    input [31:0] cdw10;
    input [31:0] cdw11;
    input [31:0] cdw12;
    input [31:0] cdw13;
    input [31:0] cdw14;
    input [31:0] cdw15;
    begin
        current_cns          <= 8'd0;
        txn_cmd_prp1_addr    <= 64'd0;
        txn_cmd_prp1_len     <= 32'd0;
        txn_cmd_context      <= build_cmd_context(opcode, {8'd0, current_cmd_index}, nsid, 64'd0,
                                                  cdw10, cdw11, cdw12, cdw13, cdw14, cdw15);
    end
endtask

task prepare_queue_cmd;
    input [7:0]  opcode;
    input [63:0] queue_addr;
    input [31:0] cdw10;
    input [31:0] cdw11;
    begin
        current_cns          <= 8'd0;
        txn_cmd_prp1_addr    <= queue_addr;
        txn_cmd_prp1_len     <= 32'd0;
        txn_cmd_context      <= build_cmd_context(opcode, {8'd0, current_cmd_index}, 32'd0,
                                                  queue_addr, cdw10, cdw11,
                                                  32'd0, 32'd0, 32'd0, 32'd0);
    end
endtask

//--------------------state machine describe--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        state <= ST_IDLE;
    end
    else begin
        case (state)
            ST_IDLE: begin
                if (admin_start == 1'b1)
                    state <= ST_PREPARE;
                else
                    state <= ST_IDLE;
            end

            ST_PREPARE: begin
                state <= ST_ISSUE;
            end

            ST_ISSUE: begin
                if (txn_cmd_ready == 1'b1)
                    state <= ST_WAIT;
                else
                    state <= ST_ISSUE;
            end

            ST_WAIT: begin
                if (txn_cmd_done == 1'b1) begin
                    if (txn_cmd_error == 1'b1 || txn_cpl_status != 16'd0)
                        state <= ST_ERROR;
                    else
                        state <= ST_NEXT;
                end
                else begin
                    state <= ST_WAIT;
                end
            end

            ST_NEXT: begin
                if (current_cmd_index == CMD_LAST)
                    state <= ST_DONE;
                else
                    state <= ST_PREPARE;
            end

            ST_DONE: begin
                if (admin_start == 1'b0)
                    state <= ST_IDLE;
                else
                    state <= ST_DONE;
            end

            ST_ERROR: begin
                if (admin_start == 1'b0)
                    state <= ST_IDLE;
                else
                    state <= ST_ERROR;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

//--------------------command valid pulse--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        txn_cmd_valid <= 1'b0;
    end
    else begin
        txn_cmd_valid <= (state == ST_ISSUE) && (txn_cmd_ready == 1'b1);
    end
end

//--------------------command prepare--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        txn_cmd_cid         <= 8'd0;
        txn_cmd_sq_addr     <= 64'd0;
        txn_cmd_prp1_addr   <= 64'd0;
        txn_cmd_prp1_len    <= 32'd0;
        txn_sq_tail_db_addr <= 64'd0;
        txn_sq_tail_db_data <= 32'd0;
        txn_cq_head_db_addr <= 64'd0;
        txn_cq_head_db_data <= 32'd0;
        txn_cmd_context     <= 512'd0;
        current_cns         <= 8'd0;
    end
    else if (state == ST_PREPARE) begin
        txn_cmd_cid         <= current_cmd_index;
        txn_cmd_sq_addr     <= ADMIN_SQ_BASE_ADDR + ({48'd0, admin_sq_tail} << 6);
        txn_sq_tail_db_addr <= ADMIN_SQ_TAIL_DB_ADDR;
        txn_sq_tail_db_data <= {16'd0, admin_sq_tail + 1'b1};
        txn_cq_head_db_addr <= ADMIN_CQ_HEAD_DB_ADDR;
        txn_cq_head_db_data <= {16'd0, admin_cq_head + 1'b1};

        case (current_cmd_index)
            CMD_IDENTIFY_CTRL: begin
                prepare_identify(CNS_IDENTIFY_CTRL, 32'd0, IDENTIFY_CTRL_PRP_ADDR);
            end
            CMD_IDENTIFY_NS_LIST: begin
                prepare_identify(CNS_IDENTIFY_NS_LIST, 32'd0, IDENTIFY_NS_LIST_PRP_ADDR);
            end
            CMD_IDENTIFY_NS: begin
                prepare_identify(CNS_IDENTIFY_NS, 32'd1, IDENTIFY_NS_PRP_ADDR);
            end
            CMD_SET_FEATURE_QCNT: begin
                prepare_no_data_cmd(NVME_ADMIN_SET_FEATURES, 32'd0,
                                    {24'd0, FID_NUM_QUEUES},
                                    {io_qcnt_zero_based, io_qcnt_zero_based},
                                    32'd0, 32'd0, 32'd0, 32'd0);
            end
            CMD_CREATE_IO_CQ: begin
                prepare_queue_cmd(NVME_ADMIN_CREATE_IO_CQ, IO_CQ_BASE_ADDR,
                                  {io_qsize_zero_based, IO_QID},
                                  {16'd0, 14'd0, 1'b0, 1'b1});
            end
            CMD_CREATE_IO_SQ: begin
                prepare_queue_cmd(NVME_ADMIN_CREATE_IO_SQ, IO_SQ_BASE_ADDR,
                                  {io_qsize_zero_based, IO_QID},
                                  {IO_QID, 13'd0, 2'b00, 1'b1});
            end
            default: begin
                prepare_no_data_cmd(8'd0, 32'd0, 32'd0, 32'd0, 32'd0, 32'd0, 32'd0, 32'd0);
            end
        endcase
    end
end

//--------------------admin queue pointer--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        admin_sq_tail     <= 16'd0;
        admin_cq_head     <= 16'd0;
        current_cmd_index <= CMD_IDENTIFY_CTRL;
    end
    else if (state == ST_IDLE && admin_start == 1'b1) begin
        admin_sq_tail     <= 16'd0;
        admin_cq_head     <= 16'd0;
        current_cmd_index <= CMD_IDENTIFY_CTRL;
    end
    else if (state == ST_NEXT) begin
        admin_sq_tail <= admin_sq_tail + 1'b1;
        admin_cq_head <= admin_cq_head + 1'b1;

        if (current_cmd_index != CMD_LAST)
            current_cmd_index <= current_cmd_index + 1'b1;
    end
end

//--------------------admin status--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        admin_done      <= 1'b0;
        admin_error     <= 1'b0;
        last_cpl_status <= 16'd0;
    end
    else begin
        admin_done <= 1'b0;

        if (state == ST_IDLE && admin_start == 1'b1)
            admin_error <= 1'b0;

        if (state == ST_WAIT && txn_cmd_done == 1'b1) begin
            last_cpl_status <= txn_cpl_status;

            if (txn_cmd_error == 1'b1 || txn_cpl_status != 16'd0)
                admin_error <= 1'b1;
        end

        if (state == ST_DONE)
            admin_done <= 1'b1;
    end
end

//--------------------prp byte offset--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        prp_byte_offset <= 32'd0;
    end
    else if (state == ST_IDLE && admin_start == 1'b1) begin
        prp_byte_offset <= 32'd0;
    end
    else if (state == ST_PREPARE) begin
        prp_byte_offset <= 32'd0;
    end
    else if (txn_prp_valid == 1'b1) begin
        prp_byte_offset <= prp_byte_offset + byte_keep_count(txn_prp_keep);
    end
end

//--------------------identify controller data--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        mdts            <= 8'd0;
        namespace_count <= 32'd0;
    end
    else if (txn_prp_valid == 1'b1 && current_cmd_index == CMD_IDENTIFY_CTRL) begin
        case (prp_byte_offset)
            32'd64: begin
                mdts <= txn_prp_data[111:104];
            end
            32'd512: begin
                namespace_count <= txn_prp_data[63:32];
            end
            default: begin
            end
        endcase
    end
end

//--------------------identify namespace list data--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        active_namespace_id <= 64'd0;
    end
    else if (state == ST_IDLE && admin_start == 1'b1) begin
        active_namespace_id <= 64'd0;
    end
    else if (txn_prp_valid == 1'b1 && current_cmd_index == CMD_IDENTIFY_NS_LIST) begin
        case (prp_byte_offset)
            32'd0: begin
                active_namespace_id    <= 64'd0;
                active_namespace_id[0] <= (txn_prp_data[31:0]    != 32'd0);
                active_namespace_id[1] <= (txn_prp_data[63:32]   != 32'd0);
                active_namespace_id[2] <= (txn_prp_data[95:64]   != 32'd0);
                active_namespace_id[3] <= (txn_prp_data[127:96]  != 32'd0);
                active_namespace_id[4] <= (txn_prp_data[159:128] != 32'd0);
                active_namespace_id[5] <= (txn_prp_data[191:160] != 32'd0);
                active_namespace_id[6] <= (txn_prp_data[223:192] != 32'd0);
                active_namespace_id[7] <= (txn_prp_data[255:224] != 32'd0);
            end
            default: begin
            end
        endcase
    end
end

//--------------------identify namespace data--------------------
always @(posedge clk) begin
    if (rst_n == 1'b0) begin
        namespace_size     <= 64'd0;
        formatted_lba_size <= 8'd0;
        lbads              <= 8'd0;
        lba_size_bytes     <= 32'd0;
        lbaf0_lbads        <= 8'd0;
        selected_lbads     <= 8'd0;
    end
    else if (txn_prp_valid == 1'b1 && current_cmd_index == CMD_IDENTIFY_NS) begin
        case (prp_byte_offset)
            32'd0: begin
                namespace_size     <= txn_prp_data[63:0];
                formatted_lba_size <= txn_prp_data[215:208];
            end
            32'd128: begin
                lbaf0_lbads <= txn_prp_data[23:16];
                case (formatted_lba_size[3:0])
                    4'd0:  selected_lbads <= txn_prp_data[23:16];
                    4'd1:  selected_lbads <= txn_prp_data[55:48];
                    4'd2:  selected_lbads <= txn_prp_data[87:80];
                    4'd3:  selected_lbads <= txn_prp_data[119:112];
                    4'd4:  selected_lbads <= txn_prp_data[151:144];
                    4'd5:  selected_lbads <= txn_prp_data[183:176];
                    4'd6:  selected_lbads <= txn_prp_data[215:208];
                    4'd7:  selected_lbads <= txn_prp_data[247:240];
                    default: selected_lbads <= txn_prp_data[23:16];
                endcase
            end
            default: begin
            end
        endcase

        if (txn_prp_last == 1'b1) begin
            lbads          <= (selected_lbads == 8'd0) ? lbaf0_lbads : selected_lbads;
            lba_size_bytes <= 32'd1 << ((selected_lbads == 8'd0) ? lbaf0_lbads[4:0] :
                                                                  selected_lbads[4:0]);
            //example: cal LBADS = 9  -> 2^9  = 512 bytes
        end
    end
end
// wire [310:0] probe0;
// ila_1 ila_cmds (
//     .clk   (clk),
//     .probe0(probe0)
// );

// assign probe0 = {
// state,
// current_cmd_index,
// txn_cmd_done,
// admin_sq_tail,
// admin_cq_head,  
// current_cns,
// lbaf0_lbads ,
// selected_lbads ,
// admin_start,
// admin_busy,
// admin_done,
// admin_error,
// mdts,
// namespace_count,
// active_namespace_id,
// namespace_size,
// formatted_lba_size,
// lbads,
// lba_size_bytes,
// last_cpl_status
// };
endmodule
