`timescale 1ns / 1ps
`default_nettype none

module fnic_xdma_rx_framer_256 #(
    parameter [15:0] XDMA_MAGIC_RX_DATA = 16'h5503,
    parameter [23:0] MAX_PACKET_BYTES   = 24'hfffff0
) (
    input  wire         clk,
    input  wire         rst,
    input  wire         enable,

    input  wire [255:0] s_axis_tdata,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [255:0] m_axis_tdata,
    output wire [31:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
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

    reg [255:0] out_tdata_r;
    reg [31:0]  out_tkeep_r;
    reg         out_tlast_r;
    reg         out_tvalid_r;

    reg [31:0]  frame_beats_r;
    reg [31:0]  beat_index_r;
    reg [31:0]  last_keep_r;
    reg         in_frame;

    wire [63:0] header = s_axis_tdata[63:0];
    wire [15:0] magic_type = header[63:48];
    wire [15:0] seq = header[47:32];
    wire [7:0]  sid = header[31:24];
    wire [23:0] length = header[23:0];
    wire [31:0] length_ext = {8'd0, length};
    wire [31:0] packet_beats = (length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire [31:0] first_last_bytes = (length[4:0] == 5'd0) ? 32'd32 :
                                   {27'd0, length[4:0]};
    wire        magic_ok = (magic_type == XDMA_MAGIC_RX_DATA);
    wire        length_ok = (length >= PREFIX_BYTES) &&
                            (length <= MAX_PACKET_BYTES) &&
                            (packet_beats != 32'd0);
    wire        output_ready = !out_tvalid_r || m_axis_tready;
    wire        input_fire = enable && s_axis_tvalid && s_axis_tready;
    wire        output_fire = enable && out_tvalid_r && m_axis_tready;
    wire [31:0] current_first_keep = keep_mask(first_last_bytes[5:0]);
    wire [31:0] packet_last_keep = keep_mask(first_last_bytes[5:0]);
    wire [31:0] current_last_keep = last_keep_r;
    wire [31:0] current_beats_left = frame_beats_r - beat_index_r;
    wire        current_is_first = !in_frame;
    wire        current_is_last = (frame_beats_r != 32'd0) && (current_beats_left == 32'd1);
    wire [31:0] current_keep = current_is_first ?
                               ((packet_beats <= 32'd1) ? current_first_keep : 32'hffff_ffff) :
                               (current_is_last ? current_last_keep : 32'hffff_ffff);
    wire        current_last = current_is_first ?
                               (packet_beats <= 32'd1) :
                               current_is_last;

    assign s_axis_tready = enable && output_ready;
    assign m_axis_tdata = out_tdata_r;
    assign m_axis_tkeep = out_tkeep_r;
    assign m_axis_tlast = out_tlast_r;
    assign m_axis_tvalid = enable && out_tvalid_r;

    always @(posedge clk) begin
        if (rst || !enable) begin
            out_tdata_r <= 256'd0;
            out_tkeep_r <= 32'd0;
            out_tlast_r <= 1'b0;
            out_tvalid_r <= 1'b0;
            frame_beats_r <= 32'd0;
            beat_index_r <= 32'd0;
            last_keep_r <= 32'hffff_ffff;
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
                if (out_tlast_r)
                    in_frame <= 1'b0;
            end

            if (input_fire) begin
                beat_count <= beat_count + 1'b1;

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
                    in_frame <= (packet_beats > 32'd1);
                    frame_beats_r <= packet_beats;
                    beat_index_r <= 32'd1;
                    last_keep_r <= packet_last_keep;
                end else if (in_frame) begin
                    if (current_beats_left <= 32'd1)
                        in_frame <= 1'b0;
                    else
                        beat_index_r <= beat_index_r + 1'b1;
                end

                out_tdata_r <= s_axis_tdata;
                out_tkeep_r <= current_keep;
                out_tlast_r <= current_last;
                out_tvalid_r <= 1'b1;
            end
        end
    end

    function [31:0] keep_mask;
        input [5:0] valid_bytes;
        begin
            case (valid_bytes)
            6'd1:  keep_mask = 32'h0000_0001;
            6'd2:  keep_mask = 32'h0000_0003;
            6'd3:  keep_mask = 32'h0000_0007;
            6'd4:  keep_mask = 32'h0000_000f;
            6'd5:  keep_mask = 32'h0000_001f;
            6'd6:  keep_mask = 32'h0000_003f;
            6'd7:  keep_mask = 32'h0000_007f;
            6'd8:  keep_mask = 32'h0000_00ff;
            6'd9:  keep_mask = 32'h0000_01ff;
            6'd10: keep_mask = 32'h0000_03ff;
            6'd11: keep_mask = 32'h0000_07ff;
            6'd12: keep_mask = 32'h0000_0fff;
            6'd13: keep_mask = 32'h0000_1fff;
            6'd14: keep_mask = 32'h0000_3fff;
            6'd15: keep_mask = 32'h0000_7fff;
            6'd16: keep_mask = 32'h0000_ffff;
            6'd17: keep_mask = 32'h0001_ffff;
            6'd18: keep_mask = 32'h0003_ffff;
            6'd19: keep_mask = 32'h0007_ffff;
            6'd20: keep_mask = 32'h000f_ffff;
            6'd21: keep_mask = 32'h001f_ffff;
            6'd22: keep_mask = 32'h003f_ffff;
            6'd23: keep_mask = 32'h007f_ffff;
            6'd24: keep_mask = 32'h00ff_ffff;
            6'd25: keep_mask = 32'h01ff_ffff;
            6'd26: keep_mask = 32'h03ff_ffff;
            6'd27: keep_mask = 32'h07ff_ffff;
            6'd28: keep_mask = 32'h0fff_ffff;
            6'd29: keep_mask = 32'h1fff_ffff;
            6'd30: keep_mask = 32'h3fff_ffff;
            6'd31: keep_mask = 32'h7fff_ffff;
            default: keep_mask = 32'hffff_ffff;
            endcase
        end
    endfunction

endmodule

`default_nettype wire
