`timescale 1ns / 1ps
`default_nettype none

module fnic_aurora_tx_arbiter_256 (
    input  wire         clk,
    input  wire         rst,
    input  wire         enable,

    input  wire [255:0] ctrl_tdata,
    input  wire         ctrl_tvalid,
    output wire         ctrl_tready,

    input  wire [255:0] flow_tdata,
    input  wire         flow_tvalid,
    output wire         flow_tready,

    input  wire [255:0] data_tdata,
    input  wire         data_tvalid,
    output wire         data_tready,

    output wire [255:0] m_axis_tdata,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    output reg  [31:0]  ctrl_grant_count,
    output reg  [31:0]  flow_grant_count,
    output reg  [31:0]  data_grant_count
);

    localparam integer BYTES_PER_BEAT = 32;
    localparam [15:0] AURORA_MAGIC_TX_DATA = 16'h5604;

    reg        data_active_r;
    reg [31:0] data_beats_remaining_r;

    wire [63:0] data_header = data_tdata[63:0];
    wire [15:0] data_magic = data_header[63:48];
    wire [23:0] data_length = data_header[23:0];
    wire [31:0] data_length_ext = {8'd0, data_length};
    wire [31:0] data_packet_beats =
        (data_length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire data_header_ok = (data_magic == AURORA_MAGIC_TX_DATA) &&
                          (data_packet_beats != 32'd0);

    wire select_ctrl = !data_active_r && ctrl_tvalid;
    wire select_flow = !data_active_r && !ctrl_tvalid && flow_tvalid;
    wire select_data = data_active_r ? data_tvalid :
                                      (!ctrl_tvalid && !flow_tvalid && data_tvalid);
    wire out_valid = enable && ((select_ctrl && ctrl_tvalid) ||
                                (select_flow && flow_tvalid) ||
                                (select_data && data_tvalid));
    wire out_fire = out_valid && m_axis_tready;

    // Control and flow frames may interleave between data packets, but once a
    // 0x5604 data packet starts it is held until its declared length is sent.
    // This prevents T510 from seeing another header in the middle of a packet.
    assign m_axis_tdata = select_ctrl ? ctrl_tdata :
                           (select_flow ? flow_tdata : data_tdata);
    assign m_axis_tvalid = out_valid;
    assign ctrl_tready = enable && select_ctrl && m_axis_tready;
    assign flow_tready = enable && select_flow && m_axis_tready;
    assign data_tready = enable &&
                         (data_active_r || (!ctrl_tvalid && !flow_tvalid && data_tvalid)) &&
                         m_axis_tready;

    always @(posedge clk) begin
        if (rst || !enable) begin
            data_active_r <= 1'b0;
            data_beats_remaining_r <= 32'd0;
            ctrl_grant_count <= 32'd0;
            flow_grant_count <= 32'd0;
            data_grant_count <= 32'd0;
        end else if (out_fire) begin
            if (select_ctrl) begin
                ctrl_grant_count <= ctrl_grant_count + 1'b1;
            end else if (select_flow) begin
                flow_grant_count <= flow_grant_count + 1'b1;
            end else if (select_data) begin
                data_grant_count <= data_grant_count + 1'b1;
                if (!data_active_r) begin
                    if (data_header_ok && data_packet_beats > 32'd1) begin
                        data_active_r <= 1'b1;
                        data_beats_remaining_r <= data_packet_beats - 1'b1;
                    end else begin
                        data_active_r <= 1'b0;
                        data_beats_remaining_r <= 32'd0;
                    end
                end else if (data_beats_remaining_r <= 32'd1) begin
                    data_active_r <= 1'b0;
                    data_beats_remaining_r <= 32'd0;
                end else begin
                    data_beats_remaining_r <= data_beats_remaining_r - 1'b1;
                end
            end
        end
    end

endmodule

`default_nettype wire
