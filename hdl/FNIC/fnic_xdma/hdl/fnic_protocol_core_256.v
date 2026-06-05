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
    input  wire [31:0]  xdma_rx_backpressure,

    input  wire         aurora_clk,
    input  wire         aurora_rst,
    input  wire         aurora_channel_up,
    output wire [255:0] aurora_ctrl_tdata,
    output wire         aurora_ctrl_tvalid,
    input  wire         aurora_ctrl_tready,
    input  wire [255:0] aurora_resp_tdata,
    input  wire         aurora_resp_tvalid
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

    wire        local_cmd_ready;
    wire        local_cmd_valid;
    wire        sdr_cmd_ready;
    wire        sdr_cmd_valid;
    wire        sdr_busy;
    wire        cmd_to_sdr;

    wire        sdr_resp_req_valid;
    wire        sdr_resp_req_ready;
    wire [15:0] sdr_resp_req_seq;
    wire [7:0]  sdr_resp_req_sid;
    wire [63:0] sdr_resp_req_timestamp;
    wire [15:0] sdr_resp_req_cmd_id;
    wire [15:0] sdr_resp_req_status;
    wire [31:0] sdr_resp_req_value0;
    wire [31:0] sdr_resp_req_value1;
    wire [31:0] sdr_resp_req_value2;

    wire        mux_resp_valid;
    wire        mux_resp_ready;
    wire [15:0] mux_resp_seq;
    wire [7:0]  mux_resp_sid;
    wire [63:0] mux_resp_timestamp;
    wire [15:0] mux_resp_cmd_id;
    wire [15:0] mux_resp_status;
    wire [31:0] mux_resp_value0;
    wire [31:0] mux_resp_value1;
    wire [31:0] mux_resp_value2;

    // Command targets 0x10..0x13 are T510/SDR-side operations.  They leave
    // FNIC over Aurora; all other valid commands are handled by local regs.
    assign cmd_to_sdr =
        (cmd_status == 16'h0000) &&
        (cmd_target == 8'h10 || cmd_target == 8'h11 ||
         cmd_target == 8'h12 || cmd_target == 8'h13);
    assign local_cmd_valid = cmd_valid && !cmd_to_sdr && !sdr_busy;
    assign sdr_cmd_valid = cmd_valid && cmd_to_sdr;
    assign cmd_ready = cmd_to_sdr ? sdr_cmd_ready :
                                    (sdr_busy ? 1'b0 : local_cmd_ready);

    // Local register responses have priority.  Only one SDR command is in
    // flight, so the simple two-source mux is enough for the C2H0 response
    // stream.
    assign mux_resp_valid = resp_req_valid || sdr_resp_req_valid;
    assign mux_resp_seq = resp_req_valid ? resp_req_seq : sdr_resp_req_seq;
    assign mux_resp_sid = resp_req_valid ? resp_req_sid : sdr_resp_req_sid;
    assign mux_resp_timestamp = resp_req_valid ? resp_req_timestamp :
                                                 sdr_resp_req_timestamp;
    assign mux_resp_cmd_id = resp_req_valid ? resp_req_cmd_id :
                                              sdr_resp_req_cmd_id;
    assign mux_resp_status = resp_req_valid ? resp_req_status :
                                              sdr_resp_req_status;
    assign mux_resp_value0 = resp_req_valid ? resp_req_value0 :
                                              sdr_resp_req_value0;
    assign mux_resp_value1 = resp_req_valid ? resp_req_value1 :
                                              sdr_resp_req_value1;
    assign mux_resp_value2 = resp_req_valid ? resp_req_value2 :
                                              sdr_resp_req_value2;
    assign resp_req_ready = mux_resp_ready && resp_req_valid;
    assign sdr_resp_req_ready = mux_resp_ready && !resp_req_valid &&
                                sdr_resp_req_valid;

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
        .cmd_valid(local_cmd_valid),
        .cmd_ready(local_cmd_ready),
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

    fnic_sdr_ctrl_bridge_256 u_sdr_ctrl_bridge (
        .clk(clk),
        .rst(rst),
        .cmd_valid(sdr_cmd_valid),
        .cmd_ready(sdr_cmd_ready),
        .cmd_seq(cmd_seq),
        .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp),
        .cmd_id(cmd_id),
        .cmd_flags(cmd_flags),
        .cmd_target(cmd_target),
        .cmd_arg0(cmd_arg0),
        .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2),
        .resp_valid(sdr_resp_req_valid),
        .resp_ready(sdr_resp_req_ready),
        .resp_seq(sdr_resp_req_seq),
        .resp_sid(sdr_resp_req_sid),
        .resp_timestamp(sdr_resp_req_timestamp),
        .resp_cmd_id(sdr_resp_req_cmd_id),
        .resp_status(sdr_resp_req_status),
        .resp_value0(sdr_resp_req_value0),
        .resp_value1(sdr_resp_req_value1),
        .resp_value2(sdr_resp_req_value2),
        .busy(sdr_busy),
        .aurora_clk(aurora_clk),
        .aurora_rst(aurora_rst),
        .aurora_channel_up(aurora_channel_up),
        .aurora_ctrl_tdata(aurora_ctrl_tdata),
        .aurora_ctrl_tvalid(aurora_ctrl_tvalid),
        .aurora_ctrl_tready(aurora_ctrl_tready),
        .aurora_resp_tdata(aurora_resp_tdata),
        .aurora_resp_tvalid(aurora_resp_tvalid)
    );

    fnic_resp_builder_256 u_resp_builder (
        .clk(clk),
        .rst(rst),
        .resp_valid(mux_resp_valid),
        .resp_ready(mux_resp_ready),
        .resp_seq(mux_resp_seq),
        .resp_sid(mux_resp_sid),
        .resp_timestamp(mux_resp_timestamp),
        .resp_cmd_id(mux_resp_cmd_id),
        .resp_status(mux_resp_status),
        .resp_value0(mux_resp_value0),
        .resp_value1(mux_resp_value1),
        .resp_value2(mux_resp_value2),
        .m_axis_tdata(resp_tdata),
        .m_axis_tkeep(resp_tkeep),
        .m_axis_tlast(resp_tlast),
        .m_axis_tvalid(resp_tvalid),
        .m_axis_tready(resp_tready)
    );

endmodule
