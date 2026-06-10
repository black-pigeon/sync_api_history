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
module axis_rq #
(
    parameter          [  15: 0]      REQUESTER_ID   = 16'h0000,
    parameter          [  15: 0]      COMPLETER_ID   = 16'h0100 
)
(
    input  wire                         clk            ,
    input  wire                         rst_n          ,

    output reg           [ 255: 0]      s_axis_rq_tdata,
    output reg           [  61: 0]      s_axis_rq_tuser,
    output reg                          s_axis_rq_tlast,
    output reg           [   7: 0]      s_axis_rq_tkeep,
    output reg                          s_axis_rq_tvalid,
    input  wire          [   3: 0]      s_axis_rq_tready,

    input  wire                         req_valid      ,
    input  wire          [   2: 0]      req_type       ,// CFG_RD / CFG_WR / MRD / MWR
    input  wire          [  63: 0]      req_addr       ,
    input  wire          [   9: 0]      req_len_dw     ,
    input  wire          [   7: 0]      req_tag        ,
    input  wire          [  63: 0]      req_data

);

localparam [1:0] ST_IDLE = 2'd0;
localparam [1:0] ST_SEND = 2'd1;

localparam [2:0] REQ_CFG_RD = 3'd0;
localparam [2:0] REQ_CFG_WR = 3'd1;
localparam [2:0] REQ_MRD    = 3'd2;
localparam [2:0] REQ_MWR    = 3'd3;

localparam [3:0] RQ_TYPE_MEM_RD     = 4'b0000;
localparam [3:0] RQ_TYPE_MEM_WR     = 4'b0001;
localparam [3:0] RQ_TYPE0_CFG_RD    = 4'b1000;
localparam [3:0] RQ_TYPE0_CFG_WR    = 4'b1010;


wire             req_is_64b_reg;
wire             req_is_write;
wire [   3:0]    req_first_be;
wire [   3:0]    req_last_be;
wire [  10:0]    req_len_dw_tmpl;
wire             rq_handshake;

reg  [   1:0]    state;
wire [   3:0]    req_rq_type;

assign req_is_64b_reg  = (req_len_dw == 10'd2);
assign req_len_dw_tmpl = req_is_64b_reg ? 11'd2 : 11'd1;
assign req_first_be    = 4'hF;
assign req_last_be     = req_is_64b_reg ? 4'hF : 4'h0;
assign req_is_write    = (req_type == REQ_CFG_WR) || (req_type == REQ_MWR);
assign rq_handshake    = s_axis_rq_tvalid && s_axis_rq_tready[0];
assign req_rq_type     = (req_type == REQ_CFG_RD) ? RQ_TYPE0_CFG_RD :
                         (req_type == REQ_CFG_WR) ? RQ_TYPE0_CFG_WR :
                         (req_type == REQ_MWR)    ? RQ_TYPE_MEM_WR  :
                                                    RQ_TYPE_MEM_RD;

always @(posedge clk) begin
    if (!rst_n) begin
        state            <= ST_IDLE;
        s_axis_rq_tdata  <= 256'd0;
        s_axis_rq_tuser  <= 62'd0;
        s_axis_rq_tlast  <= 1'b0;
        s_axis_rq_tkeep  <= 8'd0;
        s_axis_rq_tvalid <= 1'b0;
    end
    else begin
        case (state)
            ST_IDLE: begin
                s_axis_rq_tdata  <= 256'd0;
                s_axis_rq_tuser  <= 62'd0;
                s_axis_rq_tlast  <= 1'b0;
                s_axis_rq_tkeep  <= 8'd0;
                s_axis_rq_tvalid <= 1'b0;

                if (req_valid&&s_axis_rq_tready[0]) begin
                    s_axis_rq_tlast       <= 1'b1;
                    s_axis_rq_tvalid      <= 1'b1;
                    s_axis_rq_tuser[3:0]  <= req_first_be;
                    s_axis_rq_tuser[7:4]  <= req_last_be;

                    s_axis_rq_tdata[63:0]    <= {req_addr[63:2], 2'b00};
                    s_axis_rq_tdata[74:64]   <= req_len_dw_tmpl;
                    s_axis_rq_tdata[78:75]   <= req_rq_type;
                    s_axis_rq_tdata[79]      <= 1'b0;
                    s_axis_rq_tdata[95:80]   <= REQUESTER_ID;
                    s_axis_rq_tdata[103:96]  <= req_tag;
                    s_axis_rq_tdata[119:104] <= COMPLETER_ID;
                    s_axis_rq_tdata[120]     <= 1'b1;
                    s_axis_rq_tdata[123:121] <= 3'b000;
                    s_axis_rq_tdata[126:124] <= 3'b000;
                    s_axis_rq_tdata[127]     <= 1'b0;

                    if (req_is_write) begin
                        s_axis_rq_tdata[191:128] <= req_is_64b_reg ? req_data :
                                                    {32'd0, req_data[31:0]};
                        s_axis_rq_tkeep          <= req_is_64b_reg ? 8'h3F : 8'h1F;
                    end
                    else begin
                        s_axis_rq_tkeep[3:0]     <= 4'hF;
                    end

                    state <= ST_SEND;
                end
            end

            ST_SEND: begin
                if (rq_handshake) begin
                    if (req_valid) begin
                        s_axis_rq_tlast       <= 1'b1;
                        s_axis_rq_tvalid      <= 1'b1;
                        s_axis_rq_tuser       <= 62'd0;
                        s_axis_rq_tuser[3:0]  <= req_first_be;
                        s_axis_rq_tuser[7:4]  <= req_last_be;

                        s_axis_rq_tdata           <= 256'd0;
                        s_axis_rq_tdata[63:0]     <= {req_addr[63:2], 2'b00};
                        s_axis_rq_tdata[74:64]    <= req_len_dw_tmpl;
                        s_axis_rq_tdata[78:75]    <= req_rq_type;
                        s_axis_rq_tdata[79]       <= 1'b0;
                        s_axis_rq_tdata[95:80]    <= REQUESTER_ID;
                        s_axis_rq_tdata[103:96]   <= req_tag;
                        s_axis_rq_tdata[119:104]  <= COMPLETER_ID;
                        s_axis_rq_tdata[120]      <= 1'b1;
                        s_axis_rq_tdata[123:121]  <= 3'b000;
                        s_axis_rq_tdata[126:124]  <= 3'b000;
                        s_axis_rq_tdata[127]      <= 1'b0;

                        if (req_is_write) begin
                            s_axis_rq_tdata[191:128] <= req_is_64b_reg ? req_data :
                                                        {32'd0, req_data[31:0]};
                            s_axis_rq_tkeep          <= req_is_64b_reg ? 8'h3F : 8'h1F;
                        end
                        else begin
                            s_axis_rq_tkeep          <= 8'd0;
                            s_axis_rq_tkeep[3:0]     <= 4'hF;
                        end

                        state <= ST_SEND;
                    end
                    else begin
                        s_axis_rq_tvalid <= 1'b0;
                        s_axis_rq_tlast  <= 1'b0;
                        s_axis_rq_tdata  <= 256'd0;
                        s_axis_rq_tuser  <= 62'd0;
                        s_axis_rq_tkeep  <= 8'd0;
                        state            <= ST_IDLE;
                    end
                end
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end



endmodule
