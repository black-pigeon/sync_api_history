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

    fnic_aurora_tx_framer_256 u_framer (
        .clk                (aurora_clk),
        .rst                (aurora_rst),
        .enable             (aurora_enable),
        .aurora_channel_up  (aurora_channel_up),
        .s_axis_tdata       (fifo_tdata),
        .s_axis_tvalid      (fifo_tvalid),
        .s_axis_tready      (fifo_tready),
        .m_axis_tdata       (m_axis_tdata),
        .m_axis_tvalid      (m_axis_tvalid),
        .m_axis_tready      (m_axis_tready),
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
