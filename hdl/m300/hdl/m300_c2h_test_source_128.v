`timescale 1ns / 1ps
`default_nettype none

module m300_c2h_test_source_128(
    input  wire         clk,
    input  wire         rst,
    input  wire         enable,
    input  wire         restart,
    input  wire         user_lnk_up,
    input  wire [23:0]  packet_bytes,
    input  wire [7:0]   sid,
    input  wire [63:0]  timestamp,

    output wire [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    input  wire         m_axis_tready,
    output wire         m_axis_tvalid
    );

    localparam [1:0] S_IDLE = 2'd0;
    localparam [1:0] S_DATA = 2'd1;

    localparam integer BYTES_PER_BEAT = 16;
    localparam [15:0] MAGIC_TYPE_RX_DATA = 16'h5503;
    localparam [23:0] DEFAULT_PACKET_BYTES = 24'd16384;

    reg [1:0]  state = S_IDLE;
    reg [31:0] beat_cnt = 32'd0;
    reg [15:0] seq = 16'd0;
    reg [23:0] packet_length = DEFAULT_PACKET_BYTES;
    reg [7:0]  packet_sid = 8'd0;
    reg [63:0] packet_timestamp = 64'd0;

    wire [23:0] start_packet_length;
    wire [31:0] packet_length_ext;
    wire [31:0] packet_beats;
    wire [31:0] last_beat;
    wire [4:0]  last_bytes;
    wire [31:0] packet_byte_base;
    wire [31:0] payload_byte_base;
    wire [63:0] packet_header;
    wire [127:0] packet_tdata;
    wire axis_fire;
    wire last_fire;

    assign start_packet_length =
        (packet_bytes >= 24'd16 && packet_bytes[3:0] == 4'd0) ?
        packet_bytes : DEFAULT_PACKET_BYTES;
    assign packet_length_ext = {8'd0, packet_length};
    assign packet_beats = (packet_length_ext + BYTES_PER_BEAT - 1) >> 4;
    assign last_beat = packet_beats - 1'b1;
    assign last_bytes = (packet_length[3:0] == 4'd0) ? 5'd16 :
                        {1'b0, packet_length[3:0]};
    assign packet_header = {MAGIC_TYPE_RX_DATA, seq, packet_sid, packet_length};
    assign packet_byte_base = beat_cnt << 4;
    assign payload_byte_base = packet_byte_base - 32'd16;

    assign m_axis_tvalid = (state == S_DATA);
    assign axis_fire = m_axis_tvalid && m_axis_tready;
    assign last_fire = axis_fire && (beat_cnt == last_beat);

    assign packet_tdata = (beat_cnt == 32'd0) ?
                          {packet_timestamp, packet_header} :
                          {payload_byte_base + 32'd12, payload_byte_base + 32'd8,
                           payload_byte_base + 32'd4, payload_byte_base};

    assign m_axis_tdata = packet_tdata;
    assign m_axis_tkeep = m_axis_tvalid ?
                          ((beat_cnt == last_beat) ? keep_mask(last_bytes) : 16'hffff) :
                          16'd0;
    assign m_axis_tlast = m_axis_tvalid && (beat_cnt == last_beat);

    function [15:0] keep_mask;
        input [4:0] valid_bytes;
        begin
            case (valid_bytes)
            5'd1:  keep_mask = 16'h0001;
            5'd2:  keep_mask = 16'h0003;
            5'd3:  keep_mask = 16'h0007;
            5'd4:  keep_mask = 16'h000f;
            5'd5:  keep_mask = 16'h001f;
            5'd6:  keep_mask = 16'h003f;
            5'd7:  keep_mask = 16'h007f;
            5'd8:  keep_mask = 16'h00ff;
            5'd9:  keep_mask = 16'h01ff;
            5'd10: keep_mask = 16'h03ff;
            5'd11: keep_mask = 16'h07ff;
            5'd12: keep_mask = 16'h0fff;
            5'd13: keep_mask = 16'h1fff;
            5'd14: keep_mask = 16'h3fff;
            5'd15: keep_mask = 16'h7fff;
            default: keep_mask = 16'hffff;
            endcase
        end
    endfunction

    always @(posedge clk) begin
        if (rst || restart) begin
            state <= S_IDLE;
            packet_length <= start_packet_length;
            packet_sid <= sid;
            packet_timestamp <= timestamp;
        end else begin
            case (state)
            S_IDLE: begin
                if (enable && user_lnk_up) begin
                    packet_length <= start_packet_length;
                    packet_sid <= sid;
                    packet_timestamp <= timestamp;
                    state <= S_DATA;
                end
            end
            S_DATA: begin
                if (last_fire) begin
                    if (enable && user_lnk_up) begin
                        packet_length <= start_packet_length;
                        packet_sid <= sid;
                        packet_timestamp <= timestamp;
                        state <= S_DATA;
                    end else begin
                        state <= S_IDLE;
                    end
                end
            end
            default: begin
                state <= S_IDLE;
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || restart || last_fire) begin
            beat_cnt <= 32'd0;
        end else if (axis_fire) begin
            beat_cnt <= beat_cnt + 1'b1;
        end
    end

    always @(posedge clk) begin
        if (rst || restart) begin
            seq <= 16'd0;
        end else if (last_fire) begin
            seq <= seq + 1'b1;
        end
    end

endmodule

`default_nettype wire
