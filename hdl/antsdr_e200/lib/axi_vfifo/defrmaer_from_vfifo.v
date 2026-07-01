// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : defrmaer_from_vfifo
// Create 	 : 2025-07-03
// Revise 	 : 2025-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module defrmaer_from_vfifo #(
    parameter [15:0] PACKET_TYPE_DATA = 16'h5504,
    parameter [7:0]  DATA_SID         = 8'h50
) (
    input   wire            clk     ,
    input   wire            rst     ,

    //data stream from deep_fifo
    input   wire    [63:0]  i_tdata     ,
    input   wire            i_tvalid    ,
    output  reg             i_tready    ,

    // data stream to host
    output  wire    [63:0]  tx_tdata    ,  
    output  wire            tx_tlast    ,  
    output  reg             tx_tvalid   , 
    input   wire            tx_tready      

    );


    //====================================================
    // parameter define
    //====================================================
    localparam IDLE         = 3'b001;
    localparam CHECK_HEAD   = 3'b010;
    localparam DATA_PKT     = 3'b100;

    localparam PACKET_TYPE_CTRL         = 16'h5501;
    localparam PACKET_TYPE_RESP         = 16'h5502;
    localparam PACKET_TYPE_RX_IQ        = 16'h5503;
    localparam PACKET_TYPE_TX_IQ        = 16'h5504;
    localparam PACKET_TYPE_TX_FC        = 16'h5505;

    //====================================================
    // internal signals and registers
    //====================================================

    reg     [2:0]   state;
    reg     [2:0]   state_dly   ;

    reg     [15:0]  pkt_len         ;
    reg     [15:0]  cnt_tx_data     ;
    wire    [23:0]  pkt_length_in_bytes     ;
    wire    [20:0]  pkt_len_words           ;
    wire    [7:0]   pkt_sid                 ;
    wire            pkt_is_resp_packet      ;
    wire            pkt_is_resp_err_packet  ;
    wire            pkt_is_data_packet      ;
    wire            pkt_is_data_samp_packet ;
    wire            pkt_is_data_eob_packet  ;
    wire            pkt_is_data_fc_packet   ;

    wire    [15:0]   packet_type             ;
    wire            sending_ctrl_packet     ;
    wire            sending_data_packet     ;

    assign packet_type = {i_tdata[63:48]};
    assign pkt_length_in_bytes =  i_tdata[23:0];
    assign pkt_sid = i_tdata[31:24];
    assign pkt_len_words = i_tdata[23:3] + {20'd0, |i_tdata[2:0]};



    assign pkt_is_data_packet = (packet_type == PACKET_TYPE_DATA) &
        (pkt_sid == DATA_SID) ;

    assign sending_data_packet = tx_tready & tx_tvalid;

    //----------------state------------------
    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end
        else  begin
            case (state)
                IDLE: begin
                    if (i_tvalid) begin
                        state <= CHECK_HEAD;
                    end
                end

                CHECK_HEAD : begin
                    // the packet is data packet and this packet is send to radio core
                    if (pkt_is_data_packet == 1'b1 ) begin
                        state <= DATA_PKT;
                    end
                end

                DATA_PKT : begin
                    if (sending_data_packet && cnt_tx_data == pkt_len-1) begin
                        state <= IDLE;
                    end
                end

                default: state <= IDLE;
            endcase
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state_dly <= IDLE;
        end
        else  begin
            state_dly <= state;
        end
    end

    //----------------pkt_len------------------
    // packet length in QWORD(8 bytes)
    always @(posedge clk ) begin
        if (rst==1'b1) begin
            pkt_len <= 'd0;
        end
        else if (state == CHECK_HEAD &&  pkt_is_data_packet) begin
            pkt_len <= pkt_len_words[15:0];
        end
    end

    //----------------i_tready------------------
    always @(*) begin
        case(state)
            CHECK_HEAD: i_tready = pkt_is_data_packet ? 1'b0 : 1'b1;
            DATA_PKT : i_tready = tx_tready ;
            default  : i_tready = 1'b0;
        endcase
    end

    //----------------cnt_tx_data------------------
    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_tx_data <= 'd0;
        end
        else if ( sending_data_packet && cnt_tx_data == pkt_len-1) begin
            cnt_tx_data <= 'd0;
        end
        else if (sending_data_packet) begin
            cnt_tx_data <=  cnt_tx_data + 1'b1;
        end
    end



    always @(*) begin
        if (state == DATA_PKT) begin
            tx_tvalid = i_tvalid;
        end
        else begin
            tx_tvalid = 1'b0;
        end
    end


    assign tx_tlast     = (state == DATA_PKT) && sending_data_packet && (cnt_tx_data == pkt_len-1);
    assign tx_tdata     =  i_tdata ;

endmodule

`default_nettype wire
