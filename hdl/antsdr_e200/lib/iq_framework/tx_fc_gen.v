// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : tx_fc_monitor
// Create 	 : 2025-06-18
// Revise 	 : 2025-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module tx_fc_gen(
    input   wire            clk,
    input   wire            rst,
    input   wire            above_fifo_threshold,
    input   wire            below_fifo_threshold,
    input   wire            tx_late_event,
    input   wire            tx_seq_error_event,
    input   wire            tx_underrun_event,
    input   wire            tx_eob_ack_event,
    input   wire    [63:0]  tx_late_event_time,
    input   wire    [63:0]  tx_seq_error_event_time,
    input   wire    [63:0]  tx_underrun_event_time,
    input   wire    [63:0]  tx_eob_ack_event_time,

    output  wire    [63:0]  fc_tdata       ,
    output  wire            fc_tvalid      ,
    output  wire            fc_tlast        ,
    input   wire            fc_tready       
    );

    //====================================================
    //parameter define
    //====================================================
    localparam  IDLE    = 5'b00001;
    localparam  TD_HEAD = 5'b00010;
    localparam  TD_TIME = 5'b00100;
    localparam  TD_BODY = 5'b01000;
    localparam  TD_PAD  = 5'b10000;

    localparam  MAGIC_HEAD_FC = 16'h5505;
    localparam  MAGIC_STOP  = 16'h5555;
    localparam  MAGIC_START = 16'hAAAA;
    localparam  EVENT_EOB_ACK   = 32'h00000001;
    localparam  EVENT_UNDERRUN  = 32'h00000002;
    localparam  EVENT_SEQ_ERROR = 32'h00000004;
    localparam  EVENT_TIME_ERROR= 32'h00000008;
    //====================================================
    //internal signals and registers
    //====================================================
    reg     [4:0]   state;
    reg     [63:0]  message_body;
    reg     [15:0]  cnt_tx_fc;
    reg     [5:0]   pending_messages;
    reg     [5:0]   selected_message;
    reg     [63:0]  selected_body;
    reg     [63:0]  message_time;
    reg     [63:0]  selected_time;
    reg     [63:0]  pending_late_time;
    reg     [63:0]  pending_seq_error_time;
    reg     [63:0]  pending_underrun_time;
    reg     [63:0]  pending_eob_ack_time;

    reg [1:0] above_fifo_threshold_dd;
    reg [1:0] below_fifo_threshold_dd;

    always @(posedge clk ) begin
        if (rst) begin
            above_fifo_threshold_dd <= 2'b00;
            below_fifo_threshold_dd <= 2'b00;
        end else begin
            above_fifo_threshold_dd <= {above_fifo_threshold_dd[0], above_fifo_threshold};
            below_fifo_threshold_dd <= {below_fifo_threshold_dd[0], below_fifo_threshold};
        end
    end

    wire [5:0] incoming_messages = {
        tx_late_event,
        tx_seq_error_event,
        tx_underrun_event,
        tx_eob_ack_event,
        (above_fifo_threshold_dd == 2'b01),
        (below_fifo_threshold_dd == 2'b01)
    };
    wire [5:0] available_messages = pending_messages | incoming_messages;
    wire       start_message = (state == IDLE) && (|available_messages);

    // Error delivery has priority over normal ACK and FIFO throttling.  All
    // requests are sticky, so an event arriving while a packet is serialized
    // cannot be lost.
    always @(*) begin
        selected_message = 6'b000000;
        selected_body = 64'd0;
        selected_time = 64'd0;
        if (available_messages[5]) begin
            selected_message[5] = 1'b1;
            selected_body = EVENT_TIME_ERROR;
            selected_time = incoming_messages[5] ? tx_late_event_time : pending_late_time;
        end else if (available_messages[3]) begin
            selected_message[3] = 1'b1;
            selected_body = EVENT_UNDERRUN;
            selected_time = incoming_messages[3] ? tx_underrun_event_time : pending_underrun_time;
        end else if (available_messages[4]) begin
            selected_message[4] = 1'b1;
            selected_body = EVENT_SEQ_ERROR;
            selected_time = incoming_messages[4] ? tx_seq_error_event_time : pending_seq_error_time;
        end else if (available_messages[2]) begin
            selected_message[2] = 1'b1;
            selected_body = EVENT_EOB_ACK;
            selected_time = incoming_messages[2] ? tx_eob_ack_event_time : pending_eob_ack_time;
        end else if (available_messages[1]) begin
            selected_message[1] = 1'b1;
            selected_body = MAGIC_STOP;
        end else if (available_messages[0]) begin
            selected_message[0] = 1'b1;
            selected_body = MAGIC_START;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            pending_messages <= 6'd0;
            message_body <= 64'd0;
            message_time <= 64'd0;
        end else if (start_message) begin
            pending_messages <= available_messages & ~selected_message;
            message_body <= selected_body;
            message_time <= selected_time;
        end else begin
            pending_messages <= available_messages;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            pending_late_time <= 64'd0;
            pending_seq_error_time <= 64'd0;
            pending_underrun_time <= 64'd0;
            pending_eob_ack_time <= 64'd0;
        end else begin
            if (tx_late_event)
                pending_late_time <= tx_late_event_time;
            if (tx_seq_error_event)
                pending_seq_error_time <= tx_seq_error_event_time;
            if (tx_underrun_event)
                pending_underrun_time <= tx_underrun_event_time;
            if (tx_eob_ack_event)
                pending_eob_ack_time <= tx_eob_ack_event_time;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state  <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    if (start_message) begin
                        state <= TD_HEAD;
                    end
                end

                TD_HEAD : begin
                    if (fc_tvalid & fc_tready) begin
                        state <= TD_TIME;
                    end
                end

                TD_TIME : begin
                    if (fc_tvalid & fc_tready) begin
                        state <= TD_BODY;
                    end
                end 

                TD_BODY : begin
                    if (fc_tvalid & fc_tready) begin
                        state <= TD_PAD;
                    end
                end

                TD_PAD : begin
                    if (fc_tvalid & fc_tready & fc_tlast) begin
                        state <= IDLE;
                    end
                end

                default : state <= IDLE;
            endcase
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_tx_fc <= 'd0;
        end else if (fc_tvalid & fc_tready & fc_tlast) begin
            cnt_tx_fc <= cnt_tx_fc + 1'b1;
        end
    end

    assign fc_tlast =   (state == TD_PAD);
    assign fc_tvalid=   (state == TD_HEAD) | (state == TD_TIME) | (state == TD_BODY) | (state == TD_PAD);
    assign fc_tdata =   (state == TD_HEAD) ? {MAGIC_HEAD_FC, cnt_tx_fc, 8'h50, 24'd32} :
                        (state == TD_TIME) ? message_time :
                        (state == TD_BODY) ? message_body :
                        (state == TD_PAD) ? 'd0 : 'd0;

endmodule
`default_nettype wire
