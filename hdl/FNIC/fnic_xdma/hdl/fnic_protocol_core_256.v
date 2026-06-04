`timescale 1ns / 1ps

module fnic_protocol_core_256(
    input  wire         clk,
    input  wire         rst,

    input  wire [255:0] ctrl_tdata,
    input  wire [31:0]  ctrl_tkeep,
    input  wire         ctrl_tlast,
    output wire         ctrl_tready,
    input  wire         ctrl_tvalid,

    output wire [255:0] resp_tdata,
    output wire [31:0]  resp_tkeep,
    output wire         resp_tlast,
    input  wire         resp_tready,
    output wire         resp_tvalid,

    output wire         rx_enable,
    output wire         rx_restart,
    output wire [23:0]  rx_packet_bytes,
    output wire [7:0]   rx_sid,
    output wire [63:0]  timestamp_counter,

    input  wire [31:0]  aurora_status,
    input  wire [31:0]  xdma_status,
    input  wire [15:0]  rx_fifo_wr_level,
    input  wire [15:0]  rx_fifo_rd_level,
    input  wire [31:0]  aurora_rx_frames,
    input  wire [31:0]  aurora_rx_drops,
    input  wire [31:0]  aurora_rx_overflows,
    input  wire [31:0]  aurora_rx_seq_jumps,
    input  wire [31:0]  xdma_rx_frames,
    input  wire [31:0]  xdma_rx_backpressure
    );

    wire        cmd_valid;
    wire        cmd_ready;
    wire [15:0] cmd_status;
    wire [15:0] cmd_seq;
    wire [7:0]  cmd_sid;
    wire [63:0] cmd_timestamp;
    wire [15:0] cmd_id;
    wire [7:0]  cmd_flags;
    wire [7:0]  cmd_target;
    wire [31:0] cmd_arg0;
    wire [31:0] cmd_arg1;
    wire [31:0] cmd_arg2;

    wire        resp_req_valid;
    wire        resp_req_ready;
    wire [15:0] resp_req_seq;
    wire [7:0]  resp_req_sid;
    wire [63:0] resp_req_timestamp;
    wire [15:0] resp_req_cmd_id;
    wire [15:0] resp_req_status;
    wire [31:0] resp_req_value0;
    wire [31:0] resp_req_value1;
    wire [31:0] resp_req_value2;

    fnic_ctrl_parser_256 u_ctrl_parser (
        .clk(clk),
        .rst(rst),
        .s_axis_tdata(ctrl_tdata),
        .s_axis_tkeep(ctrl_tkeep),
        .s_axis_tlast(ctrl_tlast),
        .s_axis_tvalid(ctrl_tvalid),
        .s_axis_tready(ctrl_tready),
        .cmd_valid(cmd_valid),
        .cmd_ready(cmd_ready),
        .cmd_status(cmd_status),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_flags(cmd_flags),
        .cmd_target(cmd_target),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2)
    );

    fnic_ctrl_regs u_ctrl_regs (
        .clk(clk),
        .rst(rst),
        .cmd_valid(cmd_valid),
        .cmd_ready(cmd_ready),
        .cmd_status(cmd_status),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_flags(cmd_flags),
        .cmd_target(cmd_target),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2),
        .resp_valid(resp_req_valid),
        .resp_ready(resp_req_ready),
        .resp_seq(resp_req_seq),
        .resp_sid(resp_req_sid),
        .resp_timestamp(resp_req_timestamp),
        .resp_cmd_id(resp_req_cmd_id),
        .resp_status(resp_req_status),
        .resp_value0(resp_req_value0),
        .resp_value1(resp_req_value1),
        .resp_value2(resp_req_value2),
        .rx_enable(rx_enable),
        .rx_restart(rx_restart),
        .rx_packet_bytes(rx_packet_bytes),
        .rx_sid(rx_sid),
        .timestamp_counter(timestamp_counter),
        .aurora_status(aurora_status),
        .xdma_status(xdma_status),
        .rx_fifo_wr_level(rx_fifo_wr_level),
        .rx_fifo_rd_level(rx_fifo_rd_level),
        .aurora_rx_frames(aurora_rx_frames),
        .aurora_rx_drops(aurora_rx_drops),
        .aurora_rx_overflows(aurora_rx_overflows),
        .aurora_rx_seq_jumps(aurora_rx_seq_jumps),
        .xdma_rx_frames(xdma_rx_frames),
        .xdma_rx_backpressure(xdma_rx_backpressure)
    );

    fnic_resp_builder_256 u_resp_builder (
        .clk(clk),
        .rst(rst),
        .resp_valid(resp_req_valid),
        .resp_ready(resp_req_ready),
        .resp_seq(resp_req_seq),
        .resp_sid(resp_req_sid),
        .resp_timestamp(resp_req_timestamp),
        .resp_cmd_id(resp_req_cmd_id),
        .resp_status(resp_req_status),
        .resp_value0(resp_req_value0),
        .resp_value1(resp_req_value1),
        .resp_value2(resp_req_value2),
        .m_axis_tdata(resp_tdata),
        .m_axis_tkeep(resp_tkeep),
        .m_axis_tlast(resp_tlast),
        .m_axis_tvalid(resp_tvalid),
        .m_axis_tready(resp_tready)
    );

endmodule
