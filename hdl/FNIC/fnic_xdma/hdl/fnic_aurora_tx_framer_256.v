`timescale 1ns / 1ps
`default_nettype none

module fnic_aurora_tx_framer_256 #(
    parameter [15:0] AURORA_MAGIC_TX_DATA = 16'h5604,
    parameter [23:0] MAX_PACKET_BYTES     = 24'hfffff0
) (
    input  wire         clk,
    input  wire         rst,
    input  wire         enable,
    input  wire         aurora_channel_up,

    input  wire [255:0] s_axis_tdata,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [255:0] m_axis_tdata,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    output reg  [31:0]  frame_count,
    output reg  [31:0]  beat_count,
    output reg  [31:0]  bad_magic_count,
    output reg  [31:0]  bad_length_count,
    output reg  [31:0]  backpressure_count,
    output reg  [63:0]  last_header,
    output reg  [15:0]  last_seq,
    output reg  [7:0]   last_sid,
    output reg  [23:0]  last_length
);

    localparam integer BYTES_PER_BEAT = 32;
    localparam integer PREFIX_BYTES = 16;

    reg [31:0] frame_beats_r;
    reg [31:0] beat_index_r;
    reg        in_frame;
    reg [255:0] out_tdata_r;
    reg         out_tvalid_r;

    wire bridge_enable = enable && aurora_channel_up;
    wire [63:0] header = s_axis_tdata[63:0];
    wire [15:0] magic_type = header[63:48];
    wire [15:0] seq = header[47:32];
    wire [7:0]  sid = header[31:24];
    wire [23:0] length = header[23:0];
    wire [31:0] length_ext = {8'd0, length};
    wire [31:0] packet_beats = (length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire        magic_ok = (magic_type == AURORA_MAGIC_TX_DATA);
    wire        length_ok = (length >= PREFIX_BYTES) &&
                            (length <= MAX_PACKET_BYTES) &&
                            (packet_beats != 32'd0);
    wire        output_ready = !out_tvalid_r || m_axis_tready;
    wire        input_fire = bridge_enable && s_axis_tvalid && s_axis_tready;
    wire        output_fire = bridge_enable && out_tvalid_r && m_axis_tready;
    wire [31:0] current_beats_left = frame_beats_r - beat_index_r;

    assign s_axis_tready = bridge_enable && output_ready;
    assign m_axis_tdata = out_tdata_r;
    assign m_axis_tvalid = bridge_enable && out_tvalid_r;

    always @(posedge clk) begin
        if (rst || !bridge_enable) begin
            out_tdata_r <= 256'd0;
            out_tvalid_r <= 1'b0;
            frame_beats_r <= 32'd0;
            beat_index_r <= 32'd0;
            in_frame <= 1'b0;
            frame_count <= 32'd0;
            beat_count <= 32'd0;
            bad_magic_count <= 32'd0;
            bad_length_count <= 32'd0;
            backpressure_count <= 32'd0;
            last_header <= 64'd0;
            last_seq <= 16'd0;
            last_sid <= 8'd0;
            last_length <= 24'd0;
        end else begin
            if (m_axis_tvalid && !m_axis_tready)
                backpressure_count <= backpressure_count + 1'b1;

            if (output_fire) begin
                out_tvalid_r <= 1'b0;
                if (in_frame && current_beats_left <= 32'd1)
                    in_frame <= 1'b0;
            end

            if (input_fire) begin
                beat_count <= beat_count + 1'b1;
                out_tdata_r <= s_axis_tdata;
                out_tvalid_r <= 1'b1;

                if (!in_frame) begin
                    last_header <= header;
                    last_seq <= seq;
                    last_sid <= sid;
                    last_length <= length;
                    if (!magic_ok)
                        bad_magic_count <= bad_magic_count + 1'b1;
                    if (!length_ok)
                        bad_length_count <= bad_length_count + 1'b1;
                    frame_count <= frame_count + 1'b1;
                    frame_beats_r <= packet_beats;
                    beat_index_r <= 32'd1;
                    in_frame <= (packet_beats > 32'd1);
                end else begin
                    if (current_beats_left <= 32'd1)
                        in_frame <= 1'b0;
                    else
                        beat_index_r <= beat_index_r + 1'b1;
                end
            end
        end
    end

endmodule

`default_nettype wire
