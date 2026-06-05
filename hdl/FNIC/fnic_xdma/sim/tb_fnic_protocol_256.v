`timescale 1ns / 1ps

module tb_fnic_protocol_256;

    localparam MAGIC_TYPE_CTRL = 16'h5501;
    localparam MAGIC_TYPE_RESP = 16'h5502;
    localparam MAGIC_TYPE_RX_DATA = 16'h5503;
    localparam CTRL_BYTES = 24'd32;
    localparam RESP_BYTES = 24'd32;

    localparam STATUS_OK = 16'h0000;

    localparam CMD_GET_VERSION = 16'h0001;
    localparam CMD_WRITE_REG = 16'h0002;
    localparam CMD_READ_REG = 16'h0003;
    localparam CMD_GET_STATUS = 16'h0010;

    localparam TARGET_FNIC_GLOBAL = 8'h00;
    localparam TARGET_FNIC_RX = 8'h01;

    localparam REG_VERSION = 32'h0001_0000;
    localparam REG_BUILD_ID = 32'h0001_0008;
    localparam REG_RX_PACKET_BYTES = 32'h0001_0018;
    localparam REG_STREAM_ENABLE = 32'h0001_0028;

    reg clk = 1'b0;
    reg rst = 1'b1;

    reg [255:0] ctrl_tdata = 256'd0;
    reg [31:0]  ctrl_tkeep = 32'd0;
    reg         ctrl_tlast = 1'b0;
    wire        ctrl_tready;
    reg         ctrl_tvalid = 1'b0;

    wire [255:0] resp_tdata;
    wire [31:0]  resp_tkeep;
    wire         resp_tlast;
    reg          resp_tready = 1'b1;
    wire         resp_tvalid;

    wire        rx_enable;
    wire        rx_restart;
    wire [23:0] rx_packet_bytes;
    wire [7:0]  rx_sid;
    wire [63:0] timestamp_counter;

    wire [255:0] rx_tdata;
    wire [31:0]  rx_tkeep;
    wire         rx_tlast;
    wire         rx_tvalid;
    reg          rx_tready = 1'b0;
    wire [255:0] aurora_ctrl_tdata;
    wire         aurora_ctrl_tvalid;
    reg          aurora_ctrl_tready = 1'b1;

    integer errors = 0;
    integer rx_beats = 0;

    reg [63:0] header;
    reg [63:0] timestamp;
    reg [15:0] resp_cmd_id;
    reg [15:0] status;
    reg [31:0] value0;
    reg [31:0] value1;
    reg [31:0] value2;
    reg [63:0] read_value;

    fnic_protocol_core_256 u_dut (
        .clk(clk),
        .rst(rst),
        .ctrl_tdata(ctrl_tdata),
        .ctrl_tkeep(ctrl_tkeep),
        .ctrl_tlast(ctrl_tlast),
        .ctrl_tready(ctrl_tready),
        .ctrl_tvalid(ctrl_tvalid),
        .resp_tdata(resp_tdata),
        .resp_tkeep(resp_tkeep),
        .resp_tlast(resp_tlast),
        .resp_tready(resp_tready),
        .resp_tvalid(resp_tvalid),
        .rx_enable(rx_enable),
        .rx_restart(rx_restart),
        .rx_packet_bytes(rx_packet_bytes),
        .rx_sid(rx_sid),
        .timestamp_counter(timestamp_counter),
        .aurora_status(32'h0000_000f),
        .xdma_status(32'h0000_0003),
        .rx_fifo_wr_level(16'd0),
        .rx_fifo_rd_level(16'd0),
        .aurora_rx_frames(32'd0),
        .aurora_rx_drops(32'd0),
        .aurora_rx_overflows(32'd0),
        .aurora_rx_seq_jumps(32'd0),
        .xdma_rx_frames(32'd0),
        .xdma_rx_backpressure(32'd0),
        .aurora_clk(clk),
        .aurora_rst(rst),
        .aurora_channel_up(1'b0),
        .aurora_ctrl_tdata(aurora_ctrl_tdata),
        .aurora_ctrl_tvalid(aurora_ctrl_tvalid),
        .aurora_ctrl_tready(aurora_ctrl_tready),
        .aurora_resp_tdata(256'd0),
        .aurora_resp_tvalid(1'b0)
    );

    fnic_rx_framer_256 u_rx_framer (
        .clk(clk),
        .rst(rst),
        .user_lnk_up(1'b1),
        .cfg_enable(rx_enable),
        .cfg_restart(rx_restart),
        .cfg_packet_bytes(rx_packet_bytes),
        .cfg_sid(rx_sid),
        .cfg_timestamp(timestamp_counter),
        .m_axis_tdata(rx_tdata),
        .m_axis_tkeep(rx_tkeep),
        .m_axis_tlast(rx_tlast),
        .m_axis_tvalid(rx_tvalid),
        .m_axis_tready(rx_tready)
    );

    always #4 clk = ~clk;

    task fail;
        input [511:0] msg;
        begin
            errors = errors + 1;
            $display("FAIL: %0s", msg);
        end
    endtask

    task send_ctrl;
        input [15:0] seq;
        input [7:0] sid;
        input [15:0] cmd_id;
        input [7:0] flags;
        input [7:0] target;
        input [31:0] arg0;
        input [31:0] arg1;
        input [31:0] arg2;
        begin
            @(posedge clk);
            while (!ctrl_tready)
                @(posedge clk);

            ctrl_tdata <= {
                arg2,
                arg1,
                arg0,
                target,
                flags,
                cmd_id,
                64'd0,
                MAGIC_TYPE_CTRL,
                seq,
                sid,
                CTRL_BYTES
            };
            ctrl_tkeep <= 32'hffff_ffff;
            ctrl_tlast <= 1'b1;
            ctrl_tvalid <= 1'b1;

            @(posedge clk);
            ctrl_tvalid <= 1'b0;
            ctrl_tlast <= 1'b0;
            ctrl_tkeep <= 32'd0;
            ctrl_tdata <= 256'd0;
        end
    endtask

    task recv_resp;
        output [63:0] header;
        output [63:0] timestamp;
        output [15:0] cmd_id;
        output [15:0] status;
        output [31:0] value0;
        output [31:0] value1;
        output [31:0] value2;
        begin
            while (!resp_tvalid)
                @(posedge clk);

            header = resp_tdata[63:0];
            timestamp = resp_tdata[127:64];
            cmd_id = resp_tdata[143:128];
            status = resp_tdata[159:144];
            value0 = resp_tdata[191:160];
            value1 = resp_tdata[223:192];
            value2 = resp_tdata[255:224];

            if (resp_tkeep !== 32'hffff_ffff)
                fail("RESP tkeep is not full");
            if (resp_tlast !== 1'b1)
                fail("RESP missing tlast");

            @(posedge clk);
        end
    endtask

    task check_resp_header;
        input [63:0] header;
        input [15:0] seq;
        input [7:0] sid;
        begin
            if (header[63:48] !== MAGIC_TYPE_RESP)
                fail("RESP magic mismatch");
            if (header[47:32] !== seq)
                fail("RESP seq mismatch");
            if (header[31:24] !== sid)
                fail("RESP sid mismatch");
            if (header[23:0] !== RESP_BYTES)
                fail("RESP length mismatch");
        end
    endtask

    task write_reg64;
        input [15:0] seq;
        input [7:0] target;
        input [31:0] addr;
        input [63:0] value;
        begin
            send_ctrl(seq, 8'h00, CMD_WRITE_REG, 8'h02, target,
                      addr, value[31:0], value[63:32]);
            recv_resp(header, timestamp, resp_cmd_id, status, value0, value1, value2);
            check_resp_header(header, seq, 8'h00);
            if (resp_cmd_id !== CMD_WRITE_REG)
                fail("WRITE_REG cmd_id mismatch");
            if (status !== STATUS_OK)
                fail("WRITE_REG status mismatch");
        end
    endtask

    task read_reg64;
        input [15:0] seq;
        input [7:0] target;
        input [31:0] addr;
        output [63:0] value;
        begin
            send_ctrl(seq, 8'h00, CMD_READ_REG, 8'h01, target, addr, 32'd0, 32'd0);
            recv_resp(header, timestamp, resp_cmd_id, status, value0, value1, value2);
            check_resp_header(header, seq, 8'h00);
            if (resp_cmd_id !== CMD_READ_REG)
                fail("READ_REG cmd_id mismatch");
            if (status !== STATUS_OK)
                fail("READ_REG status mismatch");
            value = {value1, value0};
        end
    endtask

    initial begin
        repeat (8) @(posedge clk);
        rst <= 1'b0;
        repeat (4) @(posedge clk);

        send_ctrl(16'h0101, 8'h00, CMD_GET_VERSION, 8'h00, TARGET_FNIC_GLOBAL,
                  32'd0, 32'd0, 32'd0);
        recv_resp(header, timestamp, resp_cmd_id, status, value0, value1, value2);
        check_resp_header(header, 16'h0101, 8'h00);
        if (resp_cmd_id !== CMD_GET_VERSION)
            fail("GET_VERSION cmd_id mismatch");
        if (status !== STATUS_OK)
            fail("GET_VERSION status mismatch");
        if (value0 !== 32'h0001_0000)
            fail("GET_VERSION version mismatch");
        if (value1 !== 32'h2026_0519)
            fail("GET_VERSION build id mismatch");

        read_reg64(16'h0102, TARGET_FNIC_GLOBAL, REG_VERSION, read_value);
        if (read_value !== 64'h0000_0000_0001_0000)
            fail("REG_VERSION read mismatch");

        read_reg64(16'h0103, TARGET_FNIC_GLOBAL, REG_BUILD_ID, read_value);
        if (read_value !== 64'h0000_0000_2026_0519)
            fail("REG_BUILD_ID read mismatch");

        write_reg64(16'h0104, TARGET_FNIC_GLOBAL, REG_STREAM_ENABLE, 64'd0);
        if (rx_enable !== 1'b0)
            fail("rx_enable did not clear");

        repeat (4) @(posedge clk);

        write_reg64(16'h0105, TARGET_FNIC_RX, REG_RX_PACKET_BYTES, 64'd64);
        repeat (2) @(posedge clk);
        read_reg64(16'h0106, TARGET_FNIC_RX, REG_RX_PACKET_BYTES, read_value);
        if (read_value !== 64'd64) begin
            $display("DEBUG: RX_PACKET_BYTES read_value=0x%016h signal=%0d", read_value, rx_packet_bytes);
            fail("RX_PACKET_BYTES readback mismatch");
        end
        if (rx_packet_bytes !== 24'd64)
            fail("rx_packet_bytes signal mismatch");

        send_ctrl(16'h0107, 8'h00, CMD_GET_STATUS, 8'h00, TARGET_FNIC_GLOBAL,
                  32'd0, 32'd0, 32'habcdef01);
        recv_resp(header, timestamp, resp_cmd_id, status, value0, value1, value2);
        check_resp_header(header, 16'h0107, 8'h00);
        if (status !== STATUS_OK)
            fail("GET_STATUS status mismatch");
        if (value0[0] !== 1'b0)
            fail("GET_STATUS rx_enable mismatch");
        if (value1[23:0] !== 24'd64)
            fail("GET_STATUS packet bytes mismatch");

        write_reg64(16'h0108, TARGET_FNIC_GLOBAL, REG_STREAM_ENABLE, 64'd1);
        if (rx_enable !== 1'b1)
            fail("rx_enable did not set");

        repeat (4) @(posedge clk);
        while (!rx_tvalid)
            @(posedge clk);
        #1;

        if (rx_tdata[63:48] !== MAGIC_TYPE_RX_DATA)
            fail("RX magic mismatch");
        if (rx_tdata[31:24] !== 8'h00)
            fail("RX sid mismatch");
        if (rx_tdata[23:0] !== 24'd64)
            fail("RX length mismatch");
        if (rx_tkeep !== 32'hffff_ffff)
            fail("RX first beat tkeep mismatch");

        rx_beats = 0;
        rx_tready = 1'b1;
        while (rx_beats < 2) begin
            if (rx_tvalid && rx_tready) begin
                rx_beats = rx_beats + 1;
                if (rx_beats < 2 && rx_tlast)
                    fail("RX asserted tlast early");
                if (rx_beats == 2 && !rx_tlast)
                    fail("RX did not assert tlast on second 32-byte beat for 64-byte packet");
            end
            @(posedge clk);
            #1;
        end

        repeat (4) @(posedge clk);
        if (errors == 0) begin
            $display("PASS: tb_fnic_protocol_256");
            $finish;
        end

        $display("FAIL: tb_fnic_protocol_256 errors=%0d", errors);
        $finish;
    end

endmodule
