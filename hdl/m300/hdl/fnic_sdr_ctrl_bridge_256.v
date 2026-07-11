`timescale 1ns / 1ps
`default_nettype none

module fnic_sdr_ctrl_bridge_256 #(
    parameter FIFO_ADDR_WIDTH = 4,
    parameter TIMEOUT_CYCLES  = 32'd100000000
) (
    input  wire         clk,
    input  wire         rst,

    input  wire         cmd_valid,
    output wire         cmd_ready,
    input  wire [15:0]  cmd_seq,
    input  wire [7:0]   cmd_sid,
    input  wire [63:0]  cmd_timestamp,
    input  wire [15:0]  cmd_id,
    input  wire [7:0]   cmd_flags,
    input  wire [7:0]   cmd_target,
    input  wire [31:0]  cmd_arg0,
    input  wire [31:0]  cmd_arg1,
    input  wire [31:0]  cmd_arg2,

    output reg          resp_valid,
    input  wire         resp_ready,
    output reg  [15:0]  resp_seq,
    output reg  [7:0]   resp_sid,
    output reg  [63:0]  resp_timestamp,
    output reg  [15:0]  resp_cmd_id,
    output reg  [15:0]  resp_status,
    output reg  [31:0]  resp_value0,
    output reg  [31:0]  resp_value1,
    output reg  [31:0]  resp_value2,

    output wire         busy,

    input  wire         aurora_clk,
    input  wire         aurora_rst,
    input  wire         aurora_channel_up,

    output wire [127:0] aurora_ctrl_tdata,
    output wire         aurora_ctrl_tvalid,
    input  wire         aurora_ctrl_tready,

    input  wire [127:0] aurora_resp_tdata,
    input  wire         aurora_resp_tvalid
);

    localparam [1:0] S_IDLE = 2'd0;
    localparam [1:0] S_SEND = 2'd1;
    localparam [1:0] S_WAIT = 2'd2;
    localparam [1:0] S_RESP = 2'd3;

    localparam [15:0] AURORA_MAGIC_CTRL = 16'h5601;
    localparam [15:0] AURORA_MAGIC_RESP = 16'h5602;
    localparam [23:0] CTRL_RESP_BYTES   = 24'd32;

    localparam [15:0] STATUS_OK      = 16'h0000;
    localparam [15:0] STATUS_TIMEOUT = 16'h0007;

    reg [1:0]  state = S_IDLE;
    reg [31:0] timeout_count = 32'd0;
    reg [15:0] pending_seq = 16'd0;
    reg [7:0]  pending_sid = 8'd0;
    reg [15:0] pending_cmd_id = 16'd0;
    reg [127:0] pending_ctrl_word1 = 128'd0;
    reg [127:0] resp_word0 = 128'd0;
    reg         resp_word0_valid = 1'b0;

    reg [2:0] aurora_up_sync = 3'b000;

    wire aurora_up_bus = aurora_up_sync[2];
    wire resp_slot_ready = !resp_valid || resp_ready;
    wire cmd_fire = cmd_valid && cmd_ready;
    wire ctrl_word1_fire = (state == S_SEND) && ctrl_fifo_s_tready;

    wire [63:0] ctrl_header =
        {AURORA_MAGIC_CTRL, cmd_seq, cmd_sid, CTRL_RESP_BYTES};
    wire [127:0] ctrl_word0 = {
        cmd_timestamp,
        ctrl_header
    };
    wire [127:0] ctrl_word1 = {
        cmd_arg2,
        cmd_arg1,
        cmd_arg0,
        cmd_target,
        cmd_flags,
        cmd_id
    };
    wire [127:0] ctrl_fifo_tdata =
        (state == S_SEND) ? pending_ctrl_word1 : ctrl_word0;
    wire ctrl_fifo_tvalid =
        ((state == S_IDLE) && cmd_fire && aurora_up_bus) ||
        (state == S_SEND);

    wire [127:0] resp_fifo_tdata;
    wire         resp_fifo_tvalid;
    wire         resp_fifo_tready;
    wire         resp_fifo_s_tready;
    wire         ctrl_fifo_s_tready;
    wire aurora_resp_accept =
        aurora_channel_up &&
        aurora_resp_tvalid &&
        resp_fifo_s_tready;

    wire [15:0] unused_tx_wr_occupancy;
    wire [15:0] unused_tx_rd_occupancy;
    wire [15:0] unused_resp_wr_occupancy;
    wire [15:0] unused_resp_rd_occupancy;

    wire [63:0] resp_fifo_header = resp_fifo_tdata[63:0];
    wire [15:0] resp_fifo_magic = resp_fifo_header[63:48];
    wire [23:0] resp_fifo_length = resp_fifo_header[23:0];
    wire [63:0] resp_header = resp_word0[63:0];
    wire [15:0] resp_magic_in = resp_header[63:48];
    wire [15:0] resp_seq_in = resp_header[47:32];
    wire [7:0]  resp_sid_in = resp_header[31:24];
    wire [23:0] resp_length_in = resp_header[23:0];
    wire [15:0] resp_cmd_id_in = resp_fifo_tdata[15:0];
    wire        resp_header_ok =
        (resp_magic_in == AURORA_MAGIC_RESP) &&
        (resp_length_in == CTRL_RESP_BYTES);
    wire        resp_match =
        resp_header_ok &&
        (resp_seq_in == pending_seq) &&
        (resp_sid_in == pending_sid) &&
        (resp_cmd_id_in == pending_cmd_id);

    // One SDR command is allowed in flight.  That keeps matching simple:
    // send one 0x5601 control frame, wait for the matching 0x5602 response,
    // or synthesize a timeout response for the host.
    assign busy = (state != S_IDLE) || resp_valid;
    assign cmd_ready = (state == S_IDLE) && resp_slot_ready &&
                       (aurora_up_bus ? ctrl_fifo_s_tready : 1'b1);
    assign resp_fifo_tready = (state == S_WAIT) && resp_slot_ready;

    always @(posedge clk) begin
        if (rst) begin
            aurora_up_sync <= 3'b000;
        end else begin
            aurora_up_sync <= {aurora_up_sync[1:0], aurora_channel_up};
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            state <= S_IDLE;
            timeout_count <= 32'd0;
            pending_seq <= 16'd0;
            pending_sid <= 8'd0;
            pending_cmd_id <= 16'd0;
            pending_ctrl_word1 <= 128'd0;
            resp_word0 <= 128'd0;
            resp_word0_valid <= 1'b0;
            resp_valid <= 1'b0;
            resp_seq <= 16'd0;
            resp_sid <= 8'd0;
            resp_timestamp <= 64'd0;
            resp_cmd_id <= 16'd0;
            resp_status <= STATUS_OK;
            resp_value0 <= 32'd0;
            resp_value1 <= 32'd0;
            resp_value2 <= 32'd0;
        end else begin
            if (resp_valid && resp_ready)
                resp_valid <= 1'b0;

            case (state)
            S_IDLE: begin
                timeout_count <= 32'd0;
                resp_word0_valid <= 1'b0;
                if (cmd_fire) begin
                    pending_seq <= cmd_seq;
                    pending_sid <= cmd_sid;
                    pending_cmd_id <= cmd_id;
                    pending_ctrl_word1 <= ctrl_word1;
                    if (!aurora_up_bus) begin
                        resp_valid <= 1'b1;
                        resp_seq <= cmd_seq;
                        resp_sid <= cmd_sid;
                        resp_timestamp <= 64'd0;
                        resp_cmd_id <= cmd_id;
                        resp_status <= STATUS_TIMEOUT;
                        resp_value0 <= 32'd0;
                        resp_value1 <= 32'd0;
                        resp_value2 <= 32'd0;
                        state <= S_RESP;
                    end else begin
                        state <= S_SEND;
                    end
                end
            end

            S_SEND: begin
                if (ctrl_word1_fire)
                    state <= S_WAIT;
            end

            S_WAIT: begin
                if (resp_fifo_tvalid && resp_fifo_tready) begin
                    if (!resp_word0_valid) begin
                        if ((resp_fifo_magic == AURORA_MAGIC_RESP) &&
                            (resp_fifo_length == CTRL_RESP_BYTES)) begin
                            resp_word0 <= resp_fifo_tdata;
                            resp_word0_valid <= 1'b1;
                        end
                    end else begin
                        resp_word0_valid <= 1'b0;
                        if (resp_match) begin
                        resp_valid <= 1'b1;
                        resp_seq <= resp_seq_in;
                        resp_sid <= resp_sid_in;
                        resp_timestamp <= resp_word0[127:64];
                        resp_cmd_id <= resp_cmd_id_in;
                        resp_status <= resp_fifo_tdata[31:16];
                        resp_value0 <= resp_fifo_tdata[63:32];
                        resp_value1 <= resp_fifo_tdata[95:64];
                        resp_value2 <= resp_fifo_tdata[127:96];
                        state <= S_RESP;
                        end
                    end
                end else if (timeout_count >= TIMEOUT_CYCLES) begin
                    resp_word0_valid <= 1'b0;
                    resp_valid <= 1'b1;
                    resp_seq <= pending_seq;
                    resp_sid <= pending_sid;
                    resp_timestamp <= 64'd0;
                    resp_cmd_id <= pending_cmd_id;
                    resp_status <= STATUS_TIMEOUT;
                    resp_value0 <= 32'd0;
                    resp_value1 <= 32'd0;
                    resp_value2 <= 32'd0;
                    state <= S_RESP;
                end else begin
                    timeout_count <= timeout_count + 1'b1;
                end
            end

            S_RESP: begin
                if (!resp_valid || resp_ready)
                    state <= S_IDLE;
            end

            default: begin
                state <= S_IDLE;
            end
            endcase
        end
    end

    // Control frames cross bus_clk -> aurora_clk before they enter the
    // Aurora TX arbiter.
    fnic_axis_async_fifo_256 #(
        .ADDR_WIDTH(FIFO_ADDR_WIDTH),
        .DATA_WIDTH(128)
    ) u_ctrl_fifo (
        .s_clk          (clk),
        .s_rst          (rst),
        .s_axis_tdata   (ctrl_fifo_tdata),
        .s_axis_tvalid  (ctrl_fifo_tvalid),
        .s_axis_tready  (ctrl_fifo_s_tready),
        .m_clk          (aurora_clk),
        .m_rst          (aurora_rst),
        .m_axis_tdata   (aurora_ctrl_tdata),
        .m_axis_tvalid  (aurora_ctrl_tvalid),
        .m_axis_tready  (aurora_ctrl_tready),
        .wr_occupancy   (unused_tx_wr_occupancy),
        .rd_occupancy   (unused_tx_rd_occupancy)
    );

    // Response frames are filtered by magic/length in the Aurora clock
    // domain, then returned to bus_clk for sequence matching.
    fnic_axis_async_fifo_256 #(
        .ADDR_WIDTH(FIFO_ADDR_WIDTH),
        .DATA_WIDTH(128)
    ) u_resp_fifo (
        .s_clk          (aurora_clk),
        .s_rst          (aurora_rst),
        .s_axis_tdata   (aurora_resp_tdata),
        .s_axis_tvalid  (aurora_resp_accept),
        .s_axis_tready  (resp_fifo_s_tready),
        .m_clk          (clk),
        .m_rst          (rst),
        .m_axis_tdata   (resp_fifo_tdata),
        .m_axis_tvalid  (resp_fifo_tvalid),
        .m_axis_tready  (resp_fifo_tready),
        .wr_occupancy   (unused_resp_wr_occupancy),
        .rd_occupancy   (unused_resp_rd_occupancy)
    );

endmodule

`default_nettype wire
