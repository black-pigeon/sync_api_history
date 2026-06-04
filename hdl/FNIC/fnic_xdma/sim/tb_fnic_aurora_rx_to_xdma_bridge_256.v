`timescale 1ns / 1ps

module tb_fnic_aurora_rx_to_xdma_bridge_256;

    localparam [23:0] PACKET_BYTES = 24'd1040;
    localparam [7:0]  SID = 8'h2c;
    localparam integer PACKET_BEATS = (PACKET_BYTES + 31) / 32;
    localparam [31:0] EXPECT_LAST_KEEP = 32'h0000_ffff;

    reg aurora_clk = 1'b0;
    reg xdma_clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;
    reg xdma_tready = 1'b1;

    wire [255:0] src_tdata;
    wire         src_tvalid;
    wire         src_tready;
    wire [15:0]  src_packet_seq;
    wire [31:0]  src_packet_count;
    wire [31:0]  src_beat_count;

    wire [255:0] xdma_tdata;
    wire [31:0]  xdma_tkeep;
    wire         xdma_tlast;
    wire         xdma_tvalid;

    wire [15:0] fifo_wr_occupancy;
    wire [15:0] fifo_rd_occupancy;
    wire [31:0] aurora_rx_frame_count;
    wire [31:0] aurora_rx_beat_count;
    wire [31:0] aurora_rx_bad_magic_count;
    wire [31:0] aurora_rx_bad_length_count;
    wire [31:0] aurora_rx_seq_jump_count;
    wire [31:0] aurora_rx_overflow_count;
    wire [31:0] aurora_rx_drop_frame_count;
    wire [31:0] xdma_rx_frame_count;
    wire [31:0] xdma_rx_beat_count;
    wire [31:0] xdma_rx_bad_magic_count;
    wire [31:0] xdma_rx_bad_length_count;
    wire [31:0] xdma_rx_backpressure_count;

    integer errors = 0;
    integer out_beat_in_packet = 0;
    integer out_frame_count = 0;
    integer expected_seq = -1;
    integer expected_payload_base = 0;

    t510_fnic_aurora_rx_test_source_256 #(
        .PACKET_BYTES(PACKET_BYTES),
        .SID(SID)
    ) u_source (
        .clk           (aurora_clk),
        .rst           (rst),
        .enable        (enable),
        .pause         (1'b0),
        .m_axis_tdata  (src_tdata),
        .m_axis_tvalid (src_tvalid),
        .m_axis_tready (src_tready),
        .packet_seq    (src_packet_seq),
        .packet_count  (src_packet_count),
        .beat_count    (src_beat_count)
    );

    fnic_aurora_rx_to_xdma_bridge_256 #(
        .FIFO_ADDR_WIDTH(12)
    ) u_bridge (
        .aurora_clk                 (aurora_clk),
        .aurora_rst                 (rst),
        .aurora_enable              (enable),
        .aurora_channel_up          (1'b1),
        .aurora_rx_tdata            (src_tdata),
        .aurora_rx_tvalid           (src_tvalid && src_tready),
        .xdma_clk                   (xdma_clk),
        .xdma_rst                   (rst),
        .xdma_enable                (enable),
        .m_axis_tdata               (xdma_tdata),
        .m_axis_tkeep               (xdma_tkeep),
        .m_axis_tlast               (xdma_tlast),
        .m_axis_tvalid              (xdma_tvalid),
        .m_axis_tready              (xdma_tready),
        .fifo_wr_occupancy          (fifo_wr_occupancy),
        .fifo_rd_occupancy          (fifo_rd_occupancy),
        .aurora_rx_frame_count      (aurora_rx_frame_count),
        .aurora_rx_beat_count       (aurora_rx_beat_count),
        .aurora_rx_bad_magic_count  (aurora_rx_bad_magic_count),
        .aurora_rx_bad_length_count (aurora_rx_bad_length_count),
        .aurora_rx_seq_jump_count   (aurora_rx_seq_jump_count),
        .aurora_rx_overflow_count   (aurora_rx_overflow_count),
        .aurora_rx_drop_frame_count (aurora_rx_drop_frame_count),
        .xdma_rx_frame_count        (xdma_rx_frame_count),
        .xdma_rx_beat_count         (xdma_rx_beat_count),
        .xdma_rx_bad_magic_count    (xdma_rx_bad_magic_count),
        .xdma_rx_bad_length_count   (xdma_rx_bad_length_count),
        .xdma_rx_backpressure_count (xdma_rx_backpressure_count)
    );

    assign src_tready = 1'b1;

    always #3 aurora_clk = ~aurora_clk;
    always #5 xdma_clk = ~xdma_clk;

    task fail;
        input [511:0] msg;
        begin
            errors = errors + 1;
            $display("FAIL: %0s", msg);
        end
    endtask

    task check_word;
        input [31:0] got;
        input [31:0] expected;
        input [511:0] msg;
        begin
            if (got !== expected) begin
                errors = errors + 1;
                $display("FAIL: %0s got=0x%08x expected=0x%08x",
                         msg, got, expected);
            end
        end
    endtask

    always @(posedge xdma_clk) begin
        if (rst || !enable) begin
            out_beat_in_packet <= 0;
            out_frame_count <= 0;
            expected_seq <= -1;
            expected_payload_base <= 0;
        end else if (xdma_tvalid && xdma_tready) begin
            if (out_beat_in_packet == 0) begin
                if (xdma_tdata[63:48] !== 16'h5503)
                    fail("XDMA header magic mismatch");
                if (expected_seq < 0)
                    expected_seq <= xdma_tdata[47:32];
                if ((expected_seq >= 0) && (xdma_tdata[47:32] !== expected_seq[15:0]))
                    fail("XDMA sequence mismatch");
                if (xdma_tdata[31:24] !== SID)
                    fail("XDMA SID mismatch");
                if (xdma_tdata[23:0] !== PACKET_BYTES)
                    fail("XDMA length mismatch");
                check_word(xdma_tdata[159:128], 32'd0, "first payload word 0");
                check_word(xdma_tdata[191:160], 32'd1, "first payload word 1");
                check_word(xdma_tdata[223:192], 32'd2, "first payload word 2");
                check_word(xdma_tdata[255:224], 32'd3, "first payload word 3");
                if (xdma_tlast)
                    fail("unexpected tlast on first beat");
                if (xdma_tkeep !== 32'hffff_ffff)
                    fail("unexpected first beat tkeep");
                out_beat_in_packet <= 1;
                expected_payload_base <= 4;
            end else if (out_beat_in_packet == PACKET_BEATS - 1) begin
                check_word(xdma_tdata[31:0], expected_payload_base[31:0],
                           "last beat payload word 0");
                check_word(xdma_tdata[63:32], (expected_payload_base + 1) & 32'hffff_ffff,
                           "last beat payload word 1");
                check_word(xdma_tdata[95:64], (expected_payload_base + 2) & 32'hffff_ffff,
                           "last beat payload word 2");
                check_word(xdma_tdata[127:96], (expected_payload_base + 3) & 32'hffff_ffff,
                           "last beat payload word 3");
                if (!xdma_tlast)
                    fail("missing tlast on final beat");
                if (xdma_tkeep !== EXPECT_LAST_KEEP)
                    fail("final tkeep mismatch");
                out_beat_in_packet <= 0;
                out_frame_count <= out_frame_count + 1;
                expected_seq <= expected_seq + 1;
                expected_payload_base <= 0;
            end else begin
                check_word(xdma_tdata[31:0], expected_payload_base[31:0],
                           "payload word 0");
                check_word(xdma_tdata[63:32], (expected_payload_base + 1) & 32'hffff_ffff,
                           "payload word 1");
                check_word(xdma_tdata[95:64], (expected_payload_base + 2) & 32'hffff_ffff,
                           "payload word 2");
                check_word(xdma_tdata[127:96], (expected_payload_base + 3) & 32'hffff_ffff,
                           "payload word 3");
                check_word(xdma_tdata[159:128], (expected_payload_base + 4) & 32'hffff_ffff,
                           "payload word 4");
                check_word(xdma_tdata[191:160], (expected_payload_base + 5) & 32'hffff_ffff,
                           "payload word 5");
                check_word(xdma_tdata[223:192], (expected_payload_base + 6) & 32'hffff_ffff,
                           "payload word 6");
                check_word(xdma_tdata[255:224], (expected_payload_base + 7) & 32'hffff_ffff,
                           "payload word 7");
                if (xdma_tlast)
                    fail("early tlast");
                if (xdma_tkeep !== 32'hffff_ffff)
                    fail("middle beat tkeep mismatch");
                out_beat_in_packet <= out_beat_in_packet + 1;
                expected_payload_base <= expected_payload_base + 8;
            end
        end
    end

    always @(posedge xdma_clk) begin
        if (rst || !enable) begin
            xdma_tready <= 1'b1;
        end else begin
            if ((xdma_rx_beat_count[3:0] == 4'h7) ||
                (xdma_rx_beat_count[4:0] == 5'h12))
                xdma_tready <= 1'b0;
            else
                xdma_tready <= 1'b1;
        end
    end

    initial begin
        repeat (16) @(posedge xdma_clk);
        rst <= 1'b0;
        enable <= 1'b1;

        wait (out_frame_count >= 8);
        repeat (20) @(posedge xdma_clk);

        if (aurora_rx_frame_count < 32'd8)
            fail("too few Aurora RX frames");
        if (xdma_rx_frame_count < 32'd8)
            fail("too few XDMA RX frames");
        if (aurora_rx_bad_magic_count !== 32'd0)
            fail("Aurora bad magic counter nonzero");
        if (aurora_rx_bad_length_count !== 32'd0)
            fail("Aurora bad length counter nonzero");
        if (aurora_rx_seq_jump_count !== 32'd0)
            fail("Aurora seq jump counter nonzero");
        if (aurora_rx_overflow_count !== 32'd0)
            fail("Aurora overflow counter nonzero");
        if (aurora_rx_drop_frame_count !== 32'd0)
            fail("Aurora drop frame counter nonzero");
        if (xdma_rx_bad_magic_count !== 32'd0)
            fail("XDMA bad magic counter nonzero");
        if (xdma_rx_bad_length_count !== 32'd0)
            fail("XDMA bad length counter nonzero");
        if (xdma_rx_backpressure_count == 32'd0)
            fail("XDMA backpressure counter did not increment");

        if (errors == 0) begin
            $display("PASS: bridged %0d frames, last fifo wr=%0d rd=%0d",
                     out_frame_count, fifo_wr_occupancy, fifo_rd_occupancy);
        end else begin
            $display("FAIL: %0d errors", errors);
        end

        $finish;
    end

endmodule
