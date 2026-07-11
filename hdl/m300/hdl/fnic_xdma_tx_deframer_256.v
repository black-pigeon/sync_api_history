`timescale 1ns / 1ps
`default_nettype none

module fnic_xdma_tx_deframer_256 #(
    parameter [15:0] XDMA_MAGIC_TX_DATA   = 16'h5504,
    parameter [15:0] AURORA_MAGIC_TX_DATA = 16'h5604,
    parameter [23:0] MAX_PACKET_BYTES     = 24'hfffff0
) (
    input  wire         clk,
    input  wire         rst,
    input  wire         enable,

    input  wire [255:0] s_axis_tdata,
    input  wire [31:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [255:0] m_axis_tdata,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    output reg  [31:0]  frame_count,
    output reg  [31:0]  beat_count,
    output reg  [31:0]  bad_magic_count,
    output reg  [31:0]  bad_length_count,
    output reg  [31:0]  bad_keep_count,
    output reg  [31:0]  short_frame_count,
    output reg  [31:0]  overflow_count,
    output reg  [31:0]  drop_frame_count,
    output reg  [63:0]  last_header,
    output reg  [15:0]  last_seq,
    output reg  [7:0]   last_sid,
    output reg  [23:0]  last_length,
    output reg          frame_active
);

    localparam integer BYTES_PER_BEAT = 32;
    localparam integer PREFIX_BYTES = 16;
    localparam [1:0] S_IDLE = 2'd0;
    localparam [1:0] S_DATA = 2'd1;
    localparam [1:0] S_DROP = 2'd2;

    reg [1:0]   state;
    reg [31:0]  beats_remaining;
    reg [255:0] out_tdata_r;
    reg         out_tvalid_r;

    wire [63:0] header = s_axis_tdata[63:0];
    wire [15:0] magic_type = header[63:48];
    wire [15:0] seq = header[47:32];
    wire [7:0]  sid = header[31:24];
    wire [23:0] length = header[23:0];
    wire [31:0] length_ext = {8'd0, length};
    wire [31:0] packet_beats = (length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire        length_aligned = (length[4:0] == 5'd0);
    wire        length_ok = (length >= PREFIX_BYTES) &&
                            (length <= MAX_PACKET_BYTES) &&
                            (packet_beats != 32'd0) &&
                            length_aligned;
    wire        magic_ok = (magic_type == XDMA_MAGIC_TX_DATA);
    wire        keep_ok = (s_axis_tkeep == 32'hffff_ffff);
    wire        out_slot_ready = !out_tvalid_r || m_axis_tready;
    wire        input_fire = enable && s_axis_tvalid && s_axis_tready;
    wire        output_fire = enable && out_tvalid_r && m_axis_tready;
    wire        frame_accept_ok = magic_ok && length_ok && keep_ok && out_slot_ready;
    wire [255:0] converted_first_beat = {s_axis_tdata[255:64],
                                         AURORA_MAGIC_TX_DATA,
                                         header[47:0]};

    assign s_axis_tready = enable && ((state == S_DROP) || out_slot_ready);
    assign m_axis_tdata = out_tdata_r;
    assign m_axis_tvalid = enable && out_tvalid_r;

    always @(posedge clk) begin
        if (rst || !enable) begin
            out_tdata_r <= 256'd0;
            out_tvalid_r <= 1'b0;
        end else begin
            if (output_fire)
                out_tvalid_r <= 1'b0;

            if (input_fire) begin
                case (state)
                S_IDLE: begin
                    if (frame_accept_ok) begin
                        out_tdata_r <= converted_first_beat;
                        out_tvalid_r <= 1'b1;
                    end
                end

                S_DATA: begin
                    if (out_slot_ready) begin
                        out_tdata_r <= s_axis_tdata;
                        out_tvalid_r <= 1'b1;
                    end
                end

                default: begin
                end
                endcase
            end
        end
    end

    always @(posedge clk) begin
        if (rst || !enable) begin
            state <= S_IDLE;
            beats_remaining <= 32'd0;
            frame_count <= 32'd0;
            beat_count <= 32'd0;
            bad_magic_count <= 32'd0;
            bad_length_count <= 32'd0;
            bad_keep_count <= 32'd0;
            short_frame_count <= 32'd0;
            overflow_count <= 32'd0;
            drop_frame_count <= 32'd0;
            last_header <= 64'd0;
            last_seq <= 16'd0;
            last_sid <= 8'd0;
            last_length <= 24'd0;
            frame_active <= 1'b0;
        end else if (input_fire) begin
            beat_count <= beat_count + 1'b1;

            case (state)
            S_IDLE: begin
                last_header <= header;
                last_seq <= seq;
                last_sid <= sid;
                last_length <= length;

                if (!magic_ok)
                    bad_magic_count <= bad_magic_count + 1'b1;
                if (!length_ok)
                    bad_length_count <= bad_length_count + 1'b1;
                if (!keep_ok)
                    bad_keep_count <= bad_keep_count + 1'b1;
                if (s_axis_tlast && (packet_beats > 32'd1))
                    short_frame_count <= short_frame_count + 1'b1;

                if (frame_accept_ok) begin
                    frame_count <= frame_count + 1'b1;
                    if (packet_beats > 32'd1) begin
                        state <= S_DATA;
                        beats_remaining <= packet_beats - 1'b1;
                        frame_active <= 1'b1;
                    end else begin
                        state <= S_IDLE;
                        beats_remaining <= 32'd0;
                        frame_active <= 1'b0;
                    end
                end else begin
                    drop_frame_count <= drop_frame_count + 1'b1;
                    if (magic_ok && length_ok && keep_ok && !out_slot_ready)
                        overflow_count <= overflow_count + 1'b1;
                    if (length_ok && packet_beats > 32'd1 && !s_axis_tlast) begin
                        state <= S_DROP;
                        beats_remaining <= packet_beats - 1'b1;
                        frame_active <= 1'b1;
                    end else begin
                        state <= S_IDLE;
                        beats_remaining <= 32'd0;
                        frame_active <= 1'b0;
                    end
                end
            end

            S_DATA: begin
                if (!keep_ok)
                    bad_keep_count <= bad_keep_count + 1'b1;
                if (s_axis_tlast && (beats_remaining > 32'd1))
                    short_frame_count <= short_frame_count + 1'b1;

                if (out_slot_ready && keep_ok) begin
                    if (beats_remaining <= 32'd1) begin
                        state <= S_IDLE;
                        beats_remaining <= 32'd0;
                        frame_active <= 1'b0;
                    end else if (s_axis_tlast) begin
                        state <= S_IDLE;
                        beats_remaining <= 32'd0;
                        frame_active <= 1'b0;
                    end else begin
                        beats_remaining <= beats_remaining - 1'b1;
                        frame_active <= 1'b1;
                    end
                end else begin
                    overflow_count <= overflow_count + 1'b1;
                    drop_frame_count <= drop_frame_count + 1'b1;
                    if (beats_remaining <= 32'd1 || s_axis_tlast) begin
                        state <= S_IDLE;
                        beats_remaining <= 32'd0;
                        frame_active <= 1'b0;
                    end else begin
                        state <= S_DROP;
                        beats_remaining <= beats_remaining - 1'b1;
                        frame_active <= 1'b1;
                    end
                end
            end

            S_DROP: begin
                if (beats_remaining <= 32'd1 || s_axis_tlast) begin
                    state <= S_IDLE;
                    beats_remaining <= 32'd0;
                    frame_active <= 1'b0;
                end else begin
                    beats_remaining <= beats_remaining - 1'b1;
                    frame_active <= 1'b1;
                end
            end

            default: begin
                state <= S_IDLE;
                beats_remaining <= 32'd0;
                frame_active <= 1'b0;
            end
            endcase
        end
    end

endmodule

`default_nettype wire
