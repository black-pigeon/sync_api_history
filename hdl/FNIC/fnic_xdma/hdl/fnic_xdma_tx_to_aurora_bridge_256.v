`timescale 1ns / 1ps
`default_nettype none

module fnic_xdma_tx_to_aurora_bridge_256 #(
    parameter FIFO_ADDR_WIDTH = 12
) (
    input  wire         xdma_clk,
    input  wire         xdma_rst,
    input  wire         xdma_enable,
    input  wire [255:0] s_axis_tdata,
    input  wire [31:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    input  wire         aurora_clk,
    input  wire         aurora_rst,
    input  wire         aurora_enable,
    input  wire         aurora_channel_up,
    input  wire         remote_pause,
    output wire [255:0] m_axis_tdata,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    output wire [15:0]  fifo_wr_occupancy,
    output wire [15:0]  fifo_rd_occupancy,
    output wire [31:0]  xdma_tx_frame_count,
    output wire [31:0]  xdma_tx_beat_count,
    output wire [31:0]  xdma_tx_bad_magic_count,
    output wire [31:0]  xdma_tx_bad_length_count,
    output wire [31:0]  xdma_tx_bad_keep_count,
    output wire [31:0]  xdma_tx_short_frame_count,
    output wire [31:0]  xdma_tx_overflow_count,
    output wire [31:0]  xdma_tx_drop_frame_count,
    output wire [31:0]  aurora_tx_frame_count,
    output wire [31:0]  aurora_tx_beat_count,
    output wire [31:0]  aurora_tx_bad_magic_count,
    output wire [31:0]  aurora_tx_bad_length_count,
    output wire [31:0]  aurora_tx_backpressure_count
);

    wire [255:0] deframe_tdata;
    wire         deframe_tvalid;
    wire         deframe_tready;
    wire [255:0] fifo_tdata;
    wire         fifo_tvalid;
    wire         fifo_tready;
    wire         flow_gated_fifo_tvalid;
    wire         flow_gated_fifo_tready;
    wire         flow_gated_m_tvalid;
    wire         flow_gated_m_tready;
    reg          aurora_packet_active = 1'b0;
    reg  [31:0]  aurora_packet_beats_remaining = 32'd0;

    localparam integer BYTES_PER_BEAT = 32;
    localparam [15:0] AURORA_MAGIC_TX_DATA = 16'h5604;

    wire [63:0] fifo_header = fifo_tdata[63:0];
    wire [15:0] fifo_magic = fifo_header[63:48];
    wire [23:0] fifo_length = fifo_header[23:0];
    wire [31:0] fifo_length_ext = {8'd0, fifo_length};
    wire [31:0] fifo_packet_beats =
        (fifo_length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire fifo_header_ok = (fifo_magic == AURORA_MAGIC_TX_DATA) &&
                          (fifo_packet_beats != 32'd0);
    wire aurora_packet_can_start = !remote_pause;
    wire fifo_packet_fire = fifo_tvalid && fifo_tready;

    assign fifo_tready =
        flow_gated_fifo_tready &&
        (aurora_packet_active || aurora_packet_can_start);
    assign flow_gated_fifo_tvalid =
        fifo_tvalid && (aurora_packet_active || aurora_packet_can_start);
    assign m_axis_tvalid = flow_gated_m_tvalid;
    assign flow_gated_m_tready = m_axis_tready;

    // H2C1 packets arrive with XDMA framing/keep/last.  The deframer removes
    // that wrapper and validates the host packet before it is allowed onto
    // the Aurora side.
    fnic_xdma_tx_deframer_256 u_deframer (
        .clk                (xdma_clk),
        .rst                (xdma_rst),
        .enable             (xdma_enable),
        .s_axis_tdata       (s_axis_tdata),
        .s_axis_tkeep       (s_axis_tkeep),
        .s_axis_tlast       (s_axis_tlast),
        .s_axis_tvalid      (s_axis_tvalid),
        .s_axis_tready      (s_axis_tready),
        .m_axis_tdata       (deframe_tdata),
        .m_axis_tvalid      (deframe_tvalid),
        .m_axis_tready      (deframe_tready),
        .frame_count        (xdma_tx_frame_count),
        .beat_count         (xdma_tx_beat_count),
        .bad_magic_count    (xdma_tx_bad_magic_count),
        .bad_length_count   (xdma_tx_bad_length_count),
        .bad_keep_count     (xdma_tx_bad_keep_count),
        .short_frame_count  (xdma_tx_short_frame_count),
        .overflow_count     (xdma_tx_overflow_count),
        .drop_frame_count   (xdma_tx_drop_frame_count),
        .last_header        (),
        .last_seq           (),
        .last_sid           (),
        .last_length        (),
        .frame_active       ()
    );

    // Clock crossing from XDMA bus clock to Aurora user clock.
    fnic_axis_async_fifo_256 #(
        .ADDR_WIDTH(FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_async_fifo (
        .s_clk          (xdma_clk),
        .s_rst          (xdma_rst),
        .s_axis_tdata   (deframe_tdata),
        .s_axis_tvalid  (deframe_tvalid),
        .s_axis_tready  (deframe_tready),
        .m_clk          (aurora_clk),
        .m_rst          (aurora_rst),
        .m_axis_tdata   (fifo_tdata),
        .m_axis_tvalid  (fifo_tvalid),
        .m_axis_tready  (fifo_tready),
        .wr_occupancy   (fifo_wr_occupancy),
        .rd_occupancy   (fifo_rd_occupancy)
    );

    // Remote pause from T510 is applied only at 0x5604 packet boundaries.
    // T510's flow-control threshold leaves room for one in-flight packet, so
    // finishing the current packet avoids corrupting packet framing while the
    // next packet waits in the local FIFO.
    always @(posedge aurora_clk) begin
        if (aurora_rst || !aurora_enable || !aurora_channel_up) begin
            aurora_packet_active <= 1'b0;
            aurora_packet_beats_remaining <= 32'd0;
        end else if (fifo_packet_fire) begin
            if (!aurora_packet_active) begin
                if (fifo_header_ok && fifo_packet_beats > 32'd1) begin
                    aurora_packet_active <= 1'b1;
                    aurora_packet_beats_remaining <= fifo_packet_beats - 1'b1;
                end else begin
                    aurora_packet_active <= 1'b0;
                    aurora_packet_beats_remaining <= 32'd0;
                end
            end else if (aurora_packet_beats_remaining <= 32'd1) begin
                aurora_packet_active <= 1'b0;
                aurora_packet_beats_remaining <= 32'd0;
            end else begin
                aurora_packet_beats_remaining <=
                    aurora_packet_beats_remaining - 1'b1;
            end
        end
    end

    // Add the 0x5604 Aurora header understood by the T510 TX sink/checker.
    fnic_aurora_tx_framer_256 u_framer (
        .clk                (aurora_clk),
        .rst                (aurora_rst),
        .enable             (aurora_enable),
        .aurora_channel_up  (aurora_channel_up),
        .s_axis_tdata       (fifo_tdata),
        .s_axis_tvalid      (flow_gated_fifo_tvalid),
        .s_axis_tready      (flow_gated_fifo_tready),
        .m_axis_tdata       (m_axis_tdata),
        .m_axis_tvalid      (flow_gated_m_tvalid),
        .m_axis_tready      (flow_gated_m_tready),
        .frame_count        (aurora_tx_frame_count),
        .beat_count         (aurora_tx_beat_count),
        .bad_magic_count    (aurora_tx_bad_magic_count),
        .bad_length_count   (aurora_tx_bad_length_count),
        .backpressure_count (aurora_tx_backpressure_count),
        .last_header        (),
        .last_seq           (),
        .last_sid           (),
        .last_length        ()
    );

endmodule

`default_nettype wire
