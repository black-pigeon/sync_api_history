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
module axis_cc #
(
    parameter          [  15: 0]      REQUESTER_ID   = 16'h0000,
    parameter          [  15: 0]      COMPLETER_ID   = 16'h0100 
)(
    input  wire                           clk,
    input  wire                           rst_n,

    output reg  [255:0]                   s_axis_cc_tdata,
    output reg  [7:0]                     s_axis_cc_tkeep,
    output reg                            s_axis_cc_tlast,
    output reg                            s_axis_cc_tvalid,
    output wire [32:0]                    s_axis_cc_tuser,
    input  wire                           s_axis_cc_tready,

    input  wire                           cpld_valid,
    input  wire [7:0]                     cpld_tag,
    input  wire [9:0]                     cpld_len_dw,
    input  wire [255:0]                   cpld_data
);

localparam [1:0] ST_IDLE  = 2'd0;
localparam [1:0] ST_DATA  = 2'd1;
localparam [1:0] ST_FLUSH = 2'd2;

localparam integer DESC_DW          = 3;
localparam integer FIRST_PAYLOAD_DW = 8 - DESC_DW;

reg  [1:0]   state;
reg  [10:0]  input_dw_rem_reg;
reg  [95:0]  carry_data_reg;
reg  [1:0]   carry_dw_reg;
reg          pending_valid_reg;
reg  [7:0]   pending_tag_reg;
reg  [9:0]   pending_len_dw_reg;
reg  [255:0] pending_data_reg;

wire         cc_advance;
wire         start_valid_w;
wire [7:0]   start_tag_w;
wire [9:0]   start_len_dw_w;
wire [255:0] start_data_w;
wire [3:0]   first_input_dw_w;
wire [2:0]   first_low_dw_w;
wire [1:0]   first_high_dw_w;
wire [10:0]  first_rem_dw_w;
wire [3:0]   next_input_dw_w;
wire [2:0]   next_low_dw_w;
wire [1:0]   next_high_dw_w;
wire [10:0]  next_rem_dw_w;

assign s_axis_cc_tuser = 33'd0;
assign cc_advance      = !s_axis_cc_tvalid || s_axis_cc_tready;
assign start_valid_w   = pending_valid_reg || cpld_valid;
assign start_tag_w     = pending_valid_reg ? pending_tag_reg    : cpld_tag;
assign start_len_dw_w  = pending_valid_reg ? pending_len_dw_reg : cpld_len_dw;
assign start_data_w    = pending_valid_reg ? pending_data_reg   : cpld_data;

assign first_input_dw_w = (start_len_dw_w >= 10'd8) ? 4'd8 :
                          {1'b0, start_len_dw_w[2:0]};
assign first_low_dw_w   = (first_input_dw_w >= FIRST_PAYLOAD_DW) ? FIRST_PAYLOAD_DW[2:0] :
                          first_input_dw_w[2:0];
assign first_high_dw_w  = first_input_dw_w - first_low_dw_w;
assign first_rem_dw_w   = {1'b0, start_len_dw_w} - first_input_dw_w;

assign next_input_dw_w  = (input_dw_rem_reg >= 11'd8) ? 4'd8 :
                          input_dw_rem_reg[3:0];
assign next_low_dw_w    = (next_input_dw_w >= FIRST_PAYLOAD_DW) ? FIRST_PAYLOAD_DW[2:0] :
                          next_input_dw_w[2:0];
assign next_high_dw_w   = next_input_dw_w - next_low_dw_w;
assign next_rem_dw_w    = input_dw_rem_reg - next_input_dw_w;

function [4:0] dw_count_to_keep5;
    input [2:0] dw_count;
    begin
        case (dw_count)
            3'd0: dw_count_to_keep5 = 5'b00000;
            3'd1: dw_count_to_keep5 = 5'b00001;
            3'd2: dw_count_to_keep5 = 5'b00011;
            3'd3: dw_count_to_keep5 = 5'b00111;
            3'd4: dw_count_to_keep5 = 5'b01111;
            default: dw_count_to_keep5 = 5'b11111;
        endcase
    end
endfunction

function [2:0] dw_count_to_keep3;
    input [1:0] dw_count;
    begin
        case (dw_count)
            2'd0: dw_count_to_keep3 = 3'b000;
            2'd1: dw_count_to_keep3 = 3'b001;
            2'd2: dw_count_to_keep3 = 3'b011;
            default: dw_count_to_keep3 = 3'b111;
        endcase
    end
endfunction

always @(posedge clk) begin
    if (!rst_n) begin
        state            <= ST_IDLE;
        input_dw_rem_reg <= 11'd0;
        carry_data_reg   <= 96'd0;
        carry_dw_reg     <= 2'd0;
        pending_valid_reg <= 1'b0;
        pending_tag_reg   <= 8'd0;
        pending_len_dw_reg <= 10'd0;
        pending_data_reg  <= 256'd0;
        s_axis_cc_tdata  <= 256'd0;
        s_axis_cc_tkeep  <= 8'd0;
        s_axis_cc_tlast  <= 1'b0;
        s_axis_cc_tvalid <= 1'b0;
    end
    else if (cc_advance) begin
        s_axis_cc_tdata  <= 256'd0;
        s_axis_cc_tkeep  <= 8'd0;
        s_axis_cc_tlast  <= 1'b0;
        s_axis_cc_tvalid <= 1'b0;

        case (state)
            ST_IDLE: begin
                if (start_valid_w) begin
                    pending_valid_reg       <= 1'b0;
                    s_axis_cc_tdata[11:0]    <= 12'd0;
                    s_axis_cc_tdata[28:16]   <= {1'b0, start_len_dw_w, 2'b00};
                    s_axis_cc_tdata[29]      <= 1'b0;
                    s_axis_cc_tdata[30]      <= 1'b1;
                    s_axis_cc_tdata[42:32]   <= {1'b0, start_len_dw_w};
                    s_axis_cc_tdata[45:43]   <= 3'b000;
                    s_axis_cc_tdata[46]      <= 1'b0;
                    s_axis_cc_tdata[47]      <= 1'b0;
                    s_axis_cc_tdata[63:48]   <= REQUESTER_ID;
                    s_axis_cc_tdata[71:64]   <= start_tag_w;
                    s_axis_cc_tdata[87:72]   <= COMPLETER_ID;
                    s_axis_cc_tdata[91:89]   <= 3'b000;
                    s_axis_cc_tdata[94:92]   <= 3'b000;
                    s_axis_cc_tdata[95]      <= 1'b0;
                    s_axis_cc_tdata[255:96]  <= start_data_w[159:0];
                    s_axis_cc_tkeep          <= {dw_count_to_keep5(first_low_dw_w), 3'b111};
                    s_axis_cc_tlast          <= (first_rem_dw_w == 11'd0) && (first_high_dw_w == 2'd0);
                    s_axis_cc_tvalid         <= 1'b1;

                    input_dw_rem_reg         <= first_rem_dw_w;
                    carry_data_reg           <= start_data_w[255:160];
                    carry_dw_reg             <= first_high_dw_w;

                    if ((first_rem_dw_w == 11'd0) && (first_high_dw_w != 2'd0)) begin
                        state <= ST_FLUSH;
                    end
                    else if (first_rem_dw_w != 11'd0) begin
                        state <= ST_DATA;
                    end
                    else begin
                        state <= ST_IDLE;
                    end
                end
            end

            ST_DATA: begin
                if (cpld_valid) begin
                    s_axis_cc_tdata         <= {cpld_data[159:0], carry_data_reg};
                    s_axis_cc_tkeep         <= {dw_count_to_keep5(next_low_dw_w), dw_count_to_keep3(carry_dw_reg)};
                    s_axis_cc_tlast         <= (next_rem_dw_w == 11'd0) && (next_high_dw_w == 2'd0);
                    s_axis_cc_tvalid        <= 1'b1;

                    input_dw_rem_reg        <= next_rem_dw_w;
                    carry_data_reg          <= cpld_data[255:160];
                    carry_dw_reg            <= next_high_dw_w;

                    if ((next_rem_dw_w == 11'd0) && (next_high_dw_w != 2'd0)) begin
                        state <= ST_FLUSH;
                    end
                    else if (next_rem_dw_w != 11'd0) begin
                        state <= ST_DATA;
                    end
                    else begin
                        state <= ST_IDLE;
                    end
                end
            end

            ST_FLUSH: begin
                s_axis_cc_tdata  <= {160'd0, carry_data_reg};
                s_axis_cc_tkeep  <= {5'd0, dw_count_to_keep3(carry_dw_reg)};
                s_axis_cc_tlast  <= 1'b1;
                s_axis_cc_tvalid <= 1'b1;
                carry_data_reg   <= 96'd0;
                carry_dw_reg     <= 2'd0;
                state            <= ST_IDLE;

                if (cpld_valid) begin
                    pending_valid_reg  <= 1'b1;
                    pending_tag_reg    <= cpld_tag;
                    pending_len_dw_reg <= cpld_len_dw;
                    pending_data_reg   <= cpld_data;
                end
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

endmodule
