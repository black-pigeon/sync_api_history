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
module nvme_init #
(
    parameter          [  15: 0]      RC_BDF_ID      = 16'h0000  ,//rc
    parameter          [  15: 0]      EP_BDF_ID      = 16'h0100  ,
    parameter          [  31: 0]      EP_BAR0_ADDR   = 32'h6000_0004,
    parameter          [  31: 0]      EP_BAR1_ADDR   = 32'h0000_0000,
    parameter          [  63: 0]      ASQ_BASE_ADDR  = 64'h0000_0001_0001_0000,
    parameter          [  63: 0]      ACQ_BASE_ADDR  = 64'h0000_0001_0002_0000,
    parameter          [  31: 0]      POLL_TIMEOUT   = 32'd1000000
)
(
    input  wire                         clk,
    input  wire                         rst_n,
    input  wire                         init_start,
    output reg                          init_done,
    output reg                          init_busy,
    output reg                          init_error,

    output wire          [ 255: 0]      s_axis_rq_tdata,
    output wire          [  61: 0]      s_axis_rq_tuser,
    output wire                         s_axis_rq_tlast,
    output wire          [   7: 0]      s_axis_rq_tkeep,
    output wire                         s_axis_rq_tvalid,
    input  wire          [   3: 0]      s_axis_rq_tready,

    input  wire          [ 255: 0]      m_axis_rc_tdata,
    input  wire          [   7: 0]      m_axis_rc_tkeep,
    input  wire                         m_axis_rc_tlast,
    input  wire                         m_axis_rc_tvalid,
    output wire                         m_axis_rc_tready,
    input  wire          [  74: 0]      m_axis_rc_tuser,

    output reg           [  15: 0]      nvme_mqes,
    output reg           [   3: 0]      nvme_mpsmin
);

localparam [ 63:0] NVME_BAR_BASE = {EP_BAR1_ADDR, (EP_BAR0_ADDR & 32'hFFFF_FFF0)};

localparam [ 7:0] REG_CAP   = 8'h00;
localparam [ 7:0] REG_VS    = 8'h08;
localparam [ 7:0] REG_CC    = 8'h14;
localparam [ 7:0] REG_CSTS  = 8'h1C;
localparam [ 7:0] REG_AQA   = 8'h24;
localparam [ 7:0] REG_ASQ   = 8'h28;
localparam [ 7:0] REG_ACQ   = 8'h30;
localparam [ 7:0] REG_CMBSZ = 8'h3C;

localparam [31:0] CC_DISABLE = 32'h0000_0000;
localparam [31:0] AQA_VALUE  = 32'h003F_003F;
localparam [31:0] CC_ENABLE  = 32'h0046_0001;

localparam [2:0] REQ_MRD = 3'd2;
localparam [2:0] REQ_MWR = 3'd3;
localparam [7:0] REQ_TAG = 8'hA0;

localparam [5:0] ST_IDLE            = 6'd0; 
localparam [5:0] ST_RD_CAP          = 6'd1; 
localparam [5:0] ST_WAIT_CAP        = 6'd2; 
localparam [5:0] ST_RD_CMBSZ        = 6'd3; 
localparam [5:0] ST_WAIT_CMBSZ      = 6'd4; 
localparam [5:0] ST_RD_VS           = 6'd5; 
localparam [5:0] ST_WAIT_VS         = 6'd6; 
localparam [5:0] ST_RD_CSTS_FIRST   = 6'd7; 
localparam [5:0] ST_WAIT_CSTS_FIRST = 6'd8; 
localparam [5:0] ST_WR_CC_DISABLE   = 6'd9; 
localparam [5:0] ST_POLL_RDY0       = 6'd10;
localparam [5:0] ST_WAIT_RDY0       = 6'd11;
localparam [5:0] ST_WR_AQA          = 6'd12;
localparam [5:0] ST_WR_ASQ          = 6'd13;
localparam [5:0] ST_WR_ACQ          = 6'd14;
localparam [5:0] ST_WR_CC_ENABLE    = 6'd15;
localparam [5:0] ST_POLL_RDY1       = 6'd16;
localparam [5:0] ST_WAIT_RDY1       = 6'd17;
localparam [5:0] ST_DONE            = 6'd18;
localparam [5:0] ST_ERR             = 6'd19;
localparam [5:0] ST_RD_CC_FIRST     = 6'd20;
localparam [5:0] ST_WAIT_CC_FIRST   = 6'd21;

reg          [   5: 0]      state;
reg                         rq_req_valid_reg;
reg          [   2: 0]      rq_req_type_reg;
reg          [  63: 0]      rq_req_addr_reg;
reg          [   9: 0]      rq_req_len_dw_reg;
reg          [   7: 0]      rq_req_tag_reg;
reg          [  63: 0]      rq_req_data_reg;
reg          [  31: 0]      poll_timer_reg;

wire                        rq_can_issue;
wire                        cpl_valid;
wire         [   7: 0]      cpl_tag;
wire         [   2: 0]      cpl_status;
wire                        cpl_succeed;
wire         [  63: 0]      cpl_data;
wire                        cpl_match;

assign rq_can_issue = s_axis_rq_tready[0] && !s_axis_rq_tvalid;
assign cpl_match    = cpl_valid && (cpl_tag == REQ_TAG) && cpl_succeed;

always @(posedge clk) begin
    if (!rst_n) begin
        state             <= ST_IDLE;
        rq_req_valid_reg  <= 1'b0;
        rq_req_type_reg   <= REQ_MRD;
        rq_req_addr_reg   <= 64'd0;
        rq_req_len_dw_reg <= 10'd1;
        rq_req_tag_reg    <= REQ_TAG;
        rq_req_data_reg   <= 64'd0;
        poll_timer_reg    <= 32'd0;
        init_done         <= 1'b0;
        init_busy         <= 1'b0;
        init_error        <= 1'b0;
        nvme_mqes         <= 16'd0;
        nvme_mpsmin       <= 4'd0;
    end
    else begin
        rq_req_valid_reg <= 1'b0;
        init_done        <= 1'b0;
        init_busy        <= (state != ST_IDLE) && (state != ST_DONE) && (state != ST_ERR);

        case (state)
            ST_IDLE: begin
                init_busy      <= 1'b0;
                poll_timer_reg <= 32'd0;

                if (init_start) begin
                    init_error <= 1'b0;
                    nvme_mqes   <= 16'd0;
                    nvme_mpsmin <= 4'd0;
                    init_busy  <= 1'b1;
                    state      <= ST_RD_CAP;
                end
            end

            ST_RD_CAP: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CAP;
                    rq_req_len_dw_reg <= 10'd2;
                    rq_req_tag_reg    <= REQ_TAG;
                    rq_req_data_reg   <= 64'd0;
                    state             <= ST_WAIT_CAP;
                end
            end

            ST_WAIT_CAP: begin
                if (cpl_match) begin
                    nvme_mqes   <= cpl_data[15:0];
                    nvme_mpsmin <= cpl_data[51:48];
                    state       <= ST_RD_CMBSZ;
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_RD_CMBSZ: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CMBSZ;
                    rq_req_len_dw_reg <= 10'd1;
                    state             <= ST_WAIT_CMBSZ;
                end
            end

            ST_WAIT_CMBSZ: begin
                if (cpl_match) begin
                    state      <= ST_RD_VS;
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_RD_VS: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_VS;
                    rq_req_len_dw_reg <= 10'd1;
                    state             <= ST_WAIT_VS;
                end
            end

            ST_WAIT_VS: begin
                if (cpl_match) begin
                    state   <= ST_RD_CSTS_FIRST;
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_RD_CSTS_FIRST: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CSTS;
                    rq_req_len_dw_reg <= 10'd1;
                    poll_timer_reg    <= 32'd0;
                    state             <= ST_WAIT_CSTS_FIRST;
                end
            end

            ST_WAIT_CSTS_FIRST: begin
                if (cpl_match) begin
                    state     <= cpl_data[0] ? ST_WR_CC_DISABLE : ST_RD_CC_FIRST;
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_RD_CC_FIRST: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CC;
                    rq_req_len_dw_reg <= 10'd1;
                    rq_req_data_reg   <= 64'd0;
                    state             <= ST_WAIT_CC_FIRST;
                end
            end

            ST_WAIT_CC_FIRST: begin
                if (cpl_match) begin
                    state <= cpl_data[0] ? ST_WR_CC_DISABLE : ST_WR_AQA;
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_WR_CC_DISABLE: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MWR;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CC;
                    rq_req_len_dw_reg <= 10'd1;
                    rq_req_data_reg   <= {32'd0, CC_DISABLE};
                    state             <= ST_POLL_RDY0;
                end
            end

            ST_POLL_RDY0: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CSTS;
                    rq_req_len_dw_reg <= 10'd1;
                    rq_req_data_reg   <= 64'd0;
                    state             <= ST_WAIT_RDY0;
                end
            end

            ST_WAIT_RDY0: begin
                if (cpl_match) begin
                    if (!cpl_data[0]) begin
                        poll_timer_reg <= 32'd0;
                        state          <= ST_WR_AQA;
                    end
                    else if (poll_timer_reg >= POLL_TIMEOUT) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        poll_timer_reg <= poll_timer_reg + 1'b1;
                        state          <= ST_POLL_RDY0;
                    end
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_WR_AQA: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MWR;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_AQA;
                    rq_req_len_dw_reg <= 10'd1;
                    rq_req_data_reg   <= {32'd0, AQA_VALUE};
                    state             <= ST_WR_ASQ;
                end
            end

            ST_WR_ASQ: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MWR;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_ASQ;
                    rq_req_len_dw_reg <= 10'd2;
                    rq_req_data_reg   <= ASQ_BASE_ADDR;
                    state             <= ST_WR_ACQ;
                end
            end

            ST_WR_ACQ: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MWR;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_ACQ;
                    rq_req_len_dw_reg <= 10'd2;
                    rq_req_data_reg   <= ACQ_BASE_ADDR;
                    state             <= ST_WR_CC_ENABLE;
                end
            end

            ST_WR_CC_ENABLE: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MWR;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CC;
                    rq_req_len_dw_reg <= 10'd1;
                    rq_req_data_reg   <= {32'd0, CC_ENABLE};
                    poll_timer_reg    <= 32'd0;
                    state             <= ST_POLL_RDY1;
                end
            end

            ST_POLL_RDY1: begin
                if (rq_can_issue) begin
                    rq_req_valid_reg  <= 1'b1;
                    rq_req_type_reg   <= REQ_MRD;
                    rq_req_addr_reg   <= NVME_BAR_BASE + REG_CSTS;
                    rq_req_len_dw_reg <= 10'd1;
                    rq_req_data_reg   <= 64'd0;
                    state             <= ST_WAIT_RDY1;
                end
            end

            ST_WAIT_RDY1: begin
                if (cpl_match) begin
                    if (cpl_data[0]) begin
                        state <= ST_DONE;
                    end
                    else if (poll_timer_reg >= POLL_TIMEOUT) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        poll_timer_reg <= poll_timer_reg + 1'b1;
                        state          <= ST_POLL_RDY1;
                    end
                end
                else if (cpl_valid) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_DONE: begin
                init_done <= 1'b1;
                init_busy <= 1'b0;
                state     <= ST_IDLE;
            end

            ST_ERR: begin
                init_error <= 1'b1;
                init_busy  <= 1'b0;
                state      <= ST_IDLE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

axis_rq #(
    .REQUESTER_ID                  (RC_BDF_ID                   ),
    .COMPLETER_ID                  (EP_BDF_ID                   )
) u_axis_rq (
    .clk                           (clk                           ),
    .rst_n                         (rst_n                         ),
    .s_axis_rq_tdata               (s_axis_rq_tdata               ),
    .s_axis_rq_tuser               (s_axis_rq_tuser               ),
    .s_axis_rq_tlast               (s_axis_rq_tlast               ),
    .s_axis_rq_tkeep               (s_axis_rq_tkeep               ),
    .s_axis_rq_tvalid              (s_axis_rq_tvalid              ),
    .s_axis_rq_tready              (s_axis_rq_tready              ),
    .req_valid                     (rq_req_valid_reg              ),
    .req_type                      (rq_req_type_reg               ),
    .req_addr                      (rq_req_addr_reg               ),
    .req_len_dw                    (rq_req_len_dw_reg             ),
    .req_tag                       (rq_req_tag_reg                ),
    .req_data                      (rq_req_data_reg               )
);

axis_rc u_axis_rc (
    .clk                           (clk                           ),
    .rst_n                         (rst_n                         ),
    .m_axis_rc_tdata               (m_axis_rc_tdata               ),
    .m_axis_rc_tkeep               (m_axis_rc_tkeep               ),
    .m_axis_rc_tlast               (m_axis_rc_tlast               ),
    .m_axis_rc_tvalid              (m_axis_rc_tvalid              ),
    .m_axis_rc_tready              (m_axis_rc_tready              ),
    .m_axis_rc_tuser               (m_axis_rc_tuser               ),
    .cpl_valid                     (cpl_valid                     ),
    .cpl_tag                       (cpl_tag                       ),
    .cpl_status                    (cpl_status                    ),
    .cpl_succeed                   (cpl_succeed                   ),
    .cpl_data                      (cpl_data                      )
);
// wire [1023:0] probe0;
// ila_0 ila_init (
// 	.clk(clk), // input wire clk
// 	.probe0(probe0) // input wire [699:0] probe0
// );
// assign probe0 = {
// rst_n,
// m_axis_rc_tdata    ,
// m_axis_rc_tkeep  ,
// m_axis_rc_tlast   ,
// m_axis_rc_tvalid   ,
// m_axis_rc_tready    ,
// m_axis_rc_tuser      ,
// cpl_valid             ,
// cpl_tag               ,
// cpl_status            ,
// cpl_succeed           ,
// cpl_data              ,
// s_axis_rq_tdata     ,
// s_axis_rq_tuser     ,
// s_axis_rq_tlast     ,
// s_axis_rq_tkeep     ,
// s_axis_rq_tvalid    ,
// s_axis_rq_tready    ,
// rq_req_valid_reg    ,
// rq_req_type_reg     ,
// rq_req_addr_reg     ,
// rq_req_len_dw_reg   ,
// rq_req_tag_reg      ,
// rq_req_data_reg     ,
// state,
// nvme_mqes,
// nvme_mpsmin,
// init_start,
// init_done ,
// init_busy ,
// init_error


// };
endmodule
