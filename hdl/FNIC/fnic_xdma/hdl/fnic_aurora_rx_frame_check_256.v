`timescale 1ns / 1ps
`default_nettype none

module fnic_aurora_rx_frame_check_256 #(
    parameter [15:0] MAGIC_TYPE_RX_DATA = 16'h5603
) (
    input  wire         clk,
    input  wire         rst,
    input  wire         enable,

    input  wire [255:0] s_axis_tdata,
    input  wire         s_axis_tvalid,

    output reg  [31:0]  frame_count,
    output reg  [31:0]  beat_count,
    output reg  [31:0]  bad_magic_count,
    output reg  [31:0]  bad_length_count,
    output reg  [31:0]  seq_jump_count,
    output reg  [31:0]  short_frame_count,

    output reg  [63:0]  last_header,
    output reg  [63:0]  last_timestamp,
    output reg  [15:0]  last_seq,
    output reg  [7:0]   last_sid,
    output reg  [23:0]  last_length,
    output reg          frame_active,
    output reg          frame_good
);

    localparam integer BYTES_PER_BEAT = 32;
    localparam integer PREFIX_BYTES = 16;

    reg [31:0] beats_remaining;
    reg [15:0] expected_seq;
    reg        have_expected_seq;

    wire [63:0] header = s_axis_tdata[63:0];
    wire [15:0] magic_type = header[63:48];
    wire [15:0] seq = header[47:32];
    wire [7:0]  sid = header[31:24];
    wire [23:0] length = header[23:0];
    wire [31:0] length_ext = {8'd0, length};
    wire [31:0] packet_beats = (length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire        length_ok = (length >= PREFIX_BYTES) && (packet_beats != 32'd0);
    wire        magic_ok = (magic_type == MAGIC_TYPE_RX_DATA);
    wire        seq_ok = !have_expected_seq || (seq == expected_seq);

    always @(posedge clk) begin
        if (rst || !enable) begin
            frame_count <= 32'd0;
            beat_count <= 32'd0;
            bad_magic_count <= 32'd0;
            bad_length_count <= 32'd0;
            seq_jump_count <= 32'd0;
            short_frame_count <= 32'd0;
            last_header <= 64'd0;
            last_timestamp <= 64'd0;
            last_seq <= 16'd0;
            last_sid <= 8'd0;
            last_length <= 24'd0;
            frame_active <= 1'b0;
            frame_good <= 1'b0;
            beats_remaining <= 32'd0;
            expected_seq <= 16'd0;
            have_expected_seq <= 1'b0;
        end else if (s_axis_tvalid) begin
            beat_count <= beat_count + 1'b1;

            if (!frame_active) begin
                last_header <= header;
                last_timestamp <= s_axis_tdata[127:64];
                last_seq <= seq;
                last_sid <= sid;
                last_length <= length;

                if (!magic_ok)
                    bad_magic_count <= bad_magic_count + 1'b1;
                if (!length_ok)
                    bad_length_count <= bad_length_count + 1'b1;
                if (!seq_ok)
                    seq_jump_count <= seq_jump_count + 1'b1;

                frame_good <= magic_ok && length_ok && seq_ok;
                frame_count <= frame_count + 1'b1;
                expected_seq <= seq + 1'b1;
                have_expected_seq <= 1'b1;

                if (length_ok && packet_beats > 32'd1) begin
                    frame_active <= 1'b1;
                    beats_remaining <= packet_beats - 1'b1;
                end else begin
                    frame_active <= 1'b0;
                    beats_remaining <= 32'd0;
                end
            end else begin
                if (beats_remaining <= 32'd1) begin
                    frame_active <= 1'b0;
                    beats_remaining <= 32'd0;
                end else begin
                    beats_remaining <= beats_remaining - 1'b1;
                end
            end
        end
    end

endmodule

`default_nettype wire
