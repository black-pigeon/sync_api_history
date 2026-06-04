`timescale 1ns / 1ps

module tb_fnic_aurora_rx_to_xdma_bridge_256_stress;

    localparam [23:0] PACKET_BYTES = 24'd1040;
    localparam [7:0]  SID = 8'h00;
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
    integer seq_jump_count = 0;
    integer expected_seq = -1;
    integer wait_cycles = 0;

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

    always @(posedge xdma_clk) begin
        if (rst || !enable) begin
            out_beat_in_packet <= 0;
            out_frame_count <= 0;
            seq_jump_count <= 0;
            expected_seq <= -1;
        end else if (xdma_tvalid && xdma_tready) begin
            if (out_beat_in_packet == 0) begin
                if (xdma_tdata[63:48] !== 16'h5503)
                    fail("XDMA header magic mismatch after stress");
                if (xdma_tdata[31:24] !== SID)
                    fail("XDMA SID mismatch after stress");
                if (xdma_tdata[23:0] !== PACKET_BYTES)
                    fail("XDMA length mismatch after stress");
                if (xdma_tkeep !== 32'hffff_ffff)
                    fail("unexpected first beat tkeep after stress");
                if (xdma_tlast)
                    fail("unexpected first beat tlast after stress");
                if (expected_seq >= 0 && xdma_tdata[47:32] !== expected_seq[15:0])
                    seq_jump_count <= seq_jump_count + 1;
                expected_seq <= xdma_tdata[47:32] + 1;
                out_beat_in_packet <= 1;
            end else if (out_beat_in_packet == PACKET_BEATS - 1) begin
                if (!xdma_tlast)
                    fail("missing final tlast after stress");
                if (xdma_tkeep !== EXPECT_LAST_KEEP)
                    fail("final tkeep mismatch after stress");
                out_beat_in_packet <= 0;
                out_frame_count <= out_frame_count + 1;
            end else begin
                if (xdma_tlast)
                    fail("early tlast after stress");
                if (xdma_tkeep !== 32'hffff_ffff)
                    fail("middle tkeep mismatch after stress");
                out_beat_in_packet <= out_beat_in_packet + 1;
            end
        end
    end

    initial begin
        repeat (16) @(posedge xdma_clk);
        rst <= 1'b0;
        enable <= 1'b1;

        wait (out_frame_count >= 8);

        xdma_tready <= 1'b0;
        repeat (6000) @(posedge xdma_clk);
        xdma_tready <= 1'b1;

        wait_cycles = 0;
        while (out_frame_count < 180 && wait_cycles < 400000) begin
            wait_cycles = wait_cycles + 1;
            @(posedge xdma_clk);
        end
        repeat (20) @(posedge xdma_clk);

        if (out_frame_count < 180)
            fail("timed out waiting for recovered frames after stress");
        if (aurora_rx_bad_magic_count !== 32'd0)
            fail("Aurora bad magic counter nonzero");
        if (aurora_rx_bad_length_count !== 32'd0)
            fail("Aurora bad length counter nonzero");
        if (aurora_rx_overflow_count == 32'd0)
            fail("Aurora overflow counter did not increment during stress");
        if (aurora_rx_drop_frame_count == 32'd0)
            fail("Aurora drop counter did not increment during stress");
        if (xdma_rx_bad_magic_count !== 32'd0)
            fail("XDMA bad magic counter nonzero");
        if (xdma_rx_bad_length_count !== 32'd0)
            fail("XDMA bad length counter nonzero");
        if (xdma_rx_backpressure_count == 32'd0)
            fail("XDMA backpressure counter did not increment");
        if (seq_jump_count == 0)
            fail("sequence did not jump after forced drop");

        if (errors == 0) begin
            $display("PASS: stress bridged %0d frames, seq_jumps=%0d drops=%0d fifo wr=%0d rd=%0d",
                     out_frame_count, seq_jump_count, aurora_rx_drop_frame_count,
                     fifo_wr_occupancy, fifo_rd_occupancy);
        end else begin
            $display("FAIL: %0d errors", errors);
        end

        $finish;
    end

endmodule
