`timescale 1ns / 1ps
module axis_gen(
    input   wire            clk,
    input   wire            rst,
    input   wire            user_lnk_up,
    output  wire [255:0]    c2h_rx_tdata,
    output  wire [31:0]     c2h_rx_tkeep,
    output  wire            c2h_rx_tlast,
    output  wire            c2h_rx_tvalid,
    input   wire            c2h_rx_tready

    );

    localparam  IDLE        = 2'd0;
    localparam  GEN_DATA    = 2'd1;
    localparam  GAP         = 2'd2;

    localparam  GAP_TIME = 5;
    localparam  PACKET_BYTES = 17024;
    localparam  BYTES_PER_BEAT = 32;
    localparam [23:0] PACKET_LENGTH = PACKET_BYTES;

    localparam  HEADER_BYTES = 8;
    localparam  TIMESTAMP_BYTES = 8;
    localparam  PAYLOAD_BYTES = PACKET_BYTES - HEADER_BYTES - TIMESTAMP_BYTES;
    localparam  PACKET_BEATS = PACKET_BYTES / BYTES_PER_BEAT;
    localparam  LAST_BEAT = PACKET_BEATS - 1;

    localparam  MAGIC_TYPE_RX_DATA = 16'h5503;
    localparam  DEFAULT_SID = 8'h00;
    localparam  DEFAULT_TIMESTAMP = 64'd0;

    reg [31:0]  beat_cnt;
    reg [31:0]  cnt_gap;

    reg [1:0]   state;
    reg [1:0]   tready_dd;
    reg [15:0]  seq;

    wire        axis_fire;
    wire        last_fire;
    wire [31:0] packet_byte_base;
    wire [31:0] payload_byte_base;
    wire [63:0] packet_header;
    wire [255:0] packet_tdata;
    wire [511:0] ila_probe0;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            tready_dd <= 2'd0;
        end else begin
            tready_dd <=  {tready_dd[0], c2h_rx_tready};
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    state <= GEN_DATA;
                end

                GEN_DATA : begin
                    if (last_fire) begin
                        state <= GAP;
                    end
                end

                GAP : begin
                    if (cnt_gap == GAP_TIME - 1'b1) begin
                        state <= GEN_DATA;
                    end
                end

                default : state <= IDLE;
            endcase
        end
    end


    assign c2h_rx_tvalid = (state == GEN_DATA);
    assign axis_fire = c2h_rx_tready & c2h_rx_tvalid;
    assign last_fire = axis_fire & (beat_cnt == LAST_BEAT);

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            beat_cnt <= 'd0;
        end else if (last_fire) begin
            beat_cnt <= 'd0;
        end else if (axis_fire) begin
            beat_cnt <= beat_cnt + 1'b1;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            seq <= 'd0;
        end else if (last_fire) begin
            seq <= seq + 1'b1;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_gap <= 'd0;
        end else if (state == GAP && cnt_gap == GAP_TIME - 1'b1) begin
            cnt_gap <= 'd0;
        end else if(state == GAP)begin
            cnt_gap <=  cnt_gap + 1'b1;
        end
    end

    // tdata[63:0] carries {MAGIC_TYPE, SEQ, SID, LENGTH}.
    // tdata[127:64] carries the mandatory timestamp field.
    assign packet_header = {MAGIC_TYPE_RX_DATA, seq, DEFAULT_SID, PACKET_LENGTH};
    assign packet_byte_base = beat_cnt << 5;
    assign payload_byte_base = packet_byte_base - HEADER_BYTES - TIMESTAMP_BYTES;
    assign packet_tdata = (beat_cnt == 32'd0) ?
                          {32'd12, 32'd8, 32'd4, 32'd0,
                           DEFAULT_TIMESTAMP, packet_header} :
                          {payload_byte_base + 32'd28, payload_byte_base + 32'd24,
                           payload_byte_base + 32'd20, payload_byte_base + 32'd16,
                           payload_byte_base + 32'd12, payload_byte_base + 32'd8,
                           payload_byte_base + 32'd4,  payload_byte_base};

    assign c2h_rx_tdata = packet_tdata;
    assign c2h_rx_tkeep = c2h_rx_tvalid ? 32'hFFFFFFFF : 32'h0;
    assign c2h_rx_tlast = c2h_rx_tvalid & (beat_cnt == LAST_BEAT);

    ila_0 u_ila_0 (
        .clk(clk), // input wire clk


        .probe0({

            state,
            user_lnk_up,
            tready_dd,
            seq,
            beat_cnt,
            cnt_gap,
            packet_header,
            c2h_rx_tdata,
            c2h_rx_tkeep,
            c2h_rx_tlast,
            c2h_rx_tvalid,
            c2h_rx_tready
        }) // input wire [511:0] probe0
    );

endmodule
