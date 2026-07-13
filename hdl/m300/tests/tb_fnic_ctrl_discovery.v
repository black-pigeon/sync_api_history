`timescale 1ns / 1ps

module tb_fnic_ctrl_discovery;
    localparam CMD_READ_REG = 16'h0003;
    localparam CMD_DISCOVER = 16'h0004;
    localparam STATUS_OK = 16'h0000;
    localparam STATUS_BAD_CMD = 16'h0003;
    localparam DEVICE_MAGIC = 32'h4951_5458;
    localparam PRODUCT_ID = 32'h4d33_3030;
    localparam DISCOVERY_INFO = 32'h0001_001f;
    localparam DISCOVERY_COOKIE = 32'h4453_4356;
    localparam [63:0] NONCE = 64'h0123_4567_89ab_cdef;
    localparam [63:0] NONCE_XOR = 64'h4951_5458_4d33_3030;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg cmd_valid = 1'b0;
    wire cmd_ready;
    reg [15:0] cmd_status = STATUS_OK;
    reg [15:0] cmd_seq = 16'h1234;
    reg [7:0] cmd_sid = 8'hd3;
    reg [63:0] cmd_timestamp = NONCE;
    reg [15:0] cmd_id = 16'd0;
    reg [7:0] cmd_flags = 8'd0;
    reg [7:0] cmd_target = 8'd0;
    reg [31:0] cmd_arg0 = 32'd0;
    reg [31:0] cmd_arg1 = 32'd0;
    reg [31:0] cmd_arg2 = 32'd0;
    wire resp_valid;
    reg resp_ready = 1'b1;
    wire [15:0] resp_seq;
    wire [7:0] resp_sid;
    wire [63:0] resp_timestamp;
    wire [15:0] resp_cmd_id;
    wire [15:0] resp_status;
    wire [31:0] resp_value0;
    wire [31:0] resp_value1;
    wire [31:0] resp_value2;

    always #4 clk = ~clk;

    fnic_ctrl_regs dut (
        .clk(clk), .rst(rst),
        .cmd_valid(cmd_valid), .cmd_ready(cmd_ready),
        .cmd_status(cmd_status), .cmd_seq(cmd_seq), .cmd_sid(cmd_sid),
        .cmd_timestamp(cmd_timestamp), .cmd_id(cmd_id), .cmd_flags(cmd_flags),
        .cmd_target(cmd_target), .cmd_arg0(cmd_arg0), .cmd_arg1(cmd_arg1),
        .cmd_arg2(cmd_arg2),
        .resp_valid(resp_valid), .resp_ready(resp_ready), .resp_seq(resp_seq),
        .resp_sid(resp_sid), .resp_timestamp(resp_timestamp),
        .resp_cmd_id(resp_cmd_id), .resp_status(resp_status),
        .resp_value0(resp_value0), .resp_value1(resp_value1),
        .resp_value2(resp_value2),
        .rx_enable(), .rx_restart(), .rx_packet_bytes(), .rx_sid(),
        .rx_source_sel(), .timestamp_counter(), .gpio_out(), .gpio_oe(),
        .gpio_in(32'd0), .aurora_status(32'd0), .xdma_status(32'd0),
        .rx_fifo_wr_level(16'd0), .rx_fifo_rd_level(16'd0),
        .aurora_rx_frames(32'd0), .aurora_rx_drops(32'd0),
        .aurora_rx_overflows(32'd0), .aurora_rx_seq_jumps(32'd0),
        .xdma_rx_frames(32'd0), .xdma_rx_backpressure(32'd0)
    );

    task send_command;
        input [15:0] id;
        input [7:0] flags;
        input [31:0] arg0;
        input [31:0] arg1;
        input [31:0] arg2;
        begin
            @(negedge clk);
            cmd_id = id;
            cmd_flags = flags;
            cmd_arg0 = arg0;
            cmd_arg1 = arg1;
            cmd_arg2 = arg2;
            cmd_valid = 1'b1;
            @(posedge clk);
            #1;
            cmd_valid = 1'b0;
            if (!resp_valid) begin
                $display("FAIL: response missing for command %h", id);
                $fatal(1);
            end
        end
    endtask

    task expect_read;
        input [31:0] addr;
        input [31:0] expected;
        begin
            send_command(CMD_READ_REG, 8'h01, addr, 32'd0, 32'd0);
            if (resp_status !== STATUS_OK || resp_value0 !== expected) begin
                $display("FAIL: read %h got status=%h value=%h expected=%h",
                         addr, resp_status, resp_value0, expected);
                $fatal(1);
            end
        end
    endtask

    initial begin
        repeat (4) @(posedge clk);
        rst = 1'b0;

        send_command(CMD_DISCOVER, 8'ha5, NONCE[31:0], NONCE[63:32],
                     DISCOVERY_COOKIE);
        if (resp_status !== STATUS_OK || resp_seq !== cmd_seq ||
            resp_sid !== cmd_sid || resp_cmd_id !== CMD_DISCOVER ||
            resp_timestamp !== (NONCE ^ NONCE_XOR) ||
            resp_value0 !== DEVICE_MAGIC || resp_value1 !== PRODUCT_ID ||
            resp_value2 !== DISCOVERY_INFO) begin
            $display("FAIL: valid discovery response mismatch");
            $fatal(1);
        end

        send_command(CMD_DISCOVER, 8'ha5, NONCE[31:0], NONCE[63:32], 32'd0);
        if (resp_status !== STATUS_BAD_CMD) begin
            $display("FAIL: invalid discovery cookie was accepted");
            $fatal(1);
        end

        expect_read(32'h0001_0068, DEVICE_MAGIC);
        expect_read(32'h0001_0070, PRODUCT_ID);
        expect_read(32'h0001_0078, 32'h0000_0001);
        expect_read(32'h0001_0080, 32'h0000_001f);

        $display("PASS: M300 discovery handshake and identity registers");
        $finish;
    end
endmodule
