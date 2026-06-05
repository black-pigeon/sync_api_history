`timescale 1ns / 1ps

module tb_fnic_xdma_tx_to_aurora_bridge_256;

    localparam [23:0] PACKET_BYTES = 24'd128;
    localparam [7:0]  SID = 8'h34;
    localparam integer PACKET_BEATS = PACKET_BYTES / 32;
    localparam integer PACKETS = 12;

    reg xdma_clk = 1'b0;
    reg aurora_clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;

    reg [255:0] xdma_tdata = 256'd0;
    reg [31:0]  xdma_tkeep = 32'd0;
    reg         xdma_tlast = 1'b0;
    reg         xdma_tvalid = 1'b0;
    wire        xdma_tready;

    wire [255:0] aurora_tdata;
    wire         aurora_tvalid;
    reg          aurora_tready = 1'b1;
    reg          remote_pause = 1'b0;

    wire [15:0] fifo_wr_occupancy;
    wire [15:0] fifo_rd_occupancy;
    wire [31:0] xdma_tx_frame_count;
    wire [31:0] xdma_tx_beat_count;
    wire [31:0] xdma_tx_bad_magic_count;
    wire [31:0] xdma_tx_bad_length_count;
    wire [31:0] xdma_tx_bad_keep_count;
    wire [31:0] xdma_tx_short_frame_count;
    wire [31:0] xdma_tx_overflow_count;
    wire [31:0] xdma_tx_drop_frame_count;
    wire [31:0] aurora_tx_frame_count;
    wire [31:0] aurora_tx_beat_count;
    wire [31:0] aurora_tx_bad_magic_count;
    wire [31:0] aurora_tx_bad_length_count;
    wire [31:0] aurora_tx_backpressure_count;

    wire [31:0] sink_frame_count;
    wire [31:0] sink_beat_count;
    wire [31:0] sink_bad_magic_count;
    wire [31:0] sink_bad_length_count;
    wire [31:0] sink_seq_jump_count;
    wire [31:0] sink_payload_error_count;
    wire [63:0] sink_last_header;
    wire [63:0] sink_last_timestamp;
    wire [15:0] sink_last_seq;
    wire [7:0]  sink_last_sid;
    wire [23:0] sink_last_length;
    wire        sink_frame_active;

    integer errors = 0;
    integer i;
    integer pause_start_beat = 0;
    reg [7:0] pause_hold_cycles = 8'd0;

    always #4 xdma_clk = ~xdma_clk;
    always #5 aurora_clk = ~aurora_clk;

    fnic_xdma_tx_to_aurora_bridge_256 #(
        .FIFO_ADDR_WIDTH(5)
    ) u_bridge (
        .xdma_clk                     (xdma_clk),
        .xdma_rst                     (rst),
        .xdma_enable                  (enable),
        .s_axis_tdata                 (xdma_tdata),
        .s_axis_tkeep                 (xdma_tkeep),
        .s_axis_tlast                 (xdma_tlast),
        .s_axis_tvalid                (xdma_tvalid),
        .s_axis_tready                (xdma_tready),
        .aurora_clk                   (aurora_clk),
        .aurora_rst                   (rst),
        .aurora_enable                (enable),
        .aurora_channel_up            (1'b1),
        .remote_pause                 (remote_pause),
        .m_axis_tdata                 (aurora_tdata),
        .m_axis_tvalid                (aurora_tvalid),
        .m_axis_tready                (aurora_tready),
        .fifo_wr_occupancy            (fifo_wr_occupancy),
        .fifo_rd_occupancy            (fifo_rd_occupancy),
        .xdma_tx_frame_count          (xdma_tx_frame_count),
        .xdma_tx_beat_count           (xdma_tx_beat_count),
        .xdma_tx_bad_magic_count      (xdma_tx_bad_magic_count),
        .xdma_tx_bad_length_count     (xdma_tx_bad_length_count),
        .xdma_tx_bad_keep_count       (xdma_tx_bad_keep_count),
        .xdma_tx_short_frame_count    (xdma_tx_short_frame_count),
        .xdma_tx_overflow_count       (xdma_tx_overflow_count),
        .xdma_tx_drop_frame_count     (xdma_tx_drop_frame_count),
        .aurora_tx_frame_count        (aurora_tx_frame_count),
        .aurora_tx_beat_count         (aurora_tx_beat_count),
        .aurora_tx_bad_magic_count    (aurora_tx_bad_magic_count),
        .aurora_tx_bad_length_count   (aurora_tx_bad_length_count),
        .aurora_tx_backpressure_count (aurora_tx_backpressure_count)
    );

    t510_fnic_aurora_tx_sink_checker_256 u_sink (
        .clk                 (aurora_clk),
        .rst                 (rst),
        .enable              (enable),
        .s_axis_tdata        (aurora_tdata),
        .s_axis_tvalid       (aurora_tvalid && aurora_tready),
        .frame_count         (sink_frame_count),
        .beat_count          (sink_beat_count),
        .bad_magic_count     (sink_bad_magic_count),
        .bad_length_count    (sink_bad_length_count),
        .seq_jump_count      (sink_seq_jump_count),
        .payload_error_count (sink_payload_error_count),
        .last_header         (sink_last_header),
        .last_timestamp      (sink_last_timestamp),
        .last_seq            (sink_last_seq),
        .last_sid            (sink_last_sid),
        .last_length         (sink_last_length),
        .frame_active        (sink_frame_active)
    );

    task fail;
        input [511:0] msg;
        begin
            errors = errors + 1;
            $display("FAIL: %0s", msg);
        end
    endtask

    task put_word;
        inout [255:0] beat;
        input integer word_index;
        input [31:0] value;
        begin
            beat[word_index * 32 +: 32] = value;
        end
    endtask

    task build_tx_beat;
        input [15:0] seq;
        input integer beat_index;
        output [255:0] beat;
        integer word;
        integer payload_word;
        reg [63:0] header;
        begin
            beat = 256'd0;
            if (beat_index == 0) begin
                header = {16'h5504, seq, SID, PACKET_BYTES};
                beat[63:0] = header;
                beat[127:64] = {48'd0, seq};
                for (word = 4; word < 8; word = word + 1)
                    put_word(beat, word, word - 4);
            end else begin
                payload_word = 4 + ((beat_index - 1) * 8);
                for (word = 0; word < 8; word = word + 1)
                    put_word(beat, word, payload_word + word);
            end
        end
    endtask

    task send_packet;
        input [15:0] seq;
        integer beat_index;
        reg [255:0] beat;
        begin
            for (beat_index = 0; beat_index < PACKET_BEATS; beat_index = beat_index + 1) begin
                build_tx_beat(seq, beat_index, beat);
                @(posedge xdma_clk);
                xdma_tdata <= beat;
                xdma_tkeep <= 32'hffff_ffff;
                xdma_tlast <= (beat_index == PACKET_BEATS - 1);
                xdma_tvalid <= 1'b1;
                while (!xdma_tready)
                    @(posedge xdma_clk);
            end
            @(posedge xdma_clk);
            xdma_tvalid <= 1'b0;
            xdma_tlast <= 1'b0;
            xdma_tkeep <= 32'd0;
            xdma_tdata <= 256'd0;
        end
    endtask

    always @(posedge aurora_clk) begin
        if (rst || !enable) begin
            aurora_tready <= 1'b1;
        end else if (aurora_tx_beat_count[2:0] == 3'd5) begin
            aurora_tready <= 1'b0;
        end else begin
            aurora_tready <= 1'b1;
        end
    end

    always @(posedge aurora_clk) begin
        if (rst || !enable) begin
            remote_pause <= 1'b0;
            pause_hold_cycles <= 8'd0;
        end else if (aurora_tx_frame_count == 32'd1 &&
                     aurora_tx_beat_count == 32'd1) begin
            remote_pause <= 1'b1;
            pause_hold_cycles <= 8'd0;
        end else if (remote_pause && aurora_tx_beat_count == PACKET_BEATS) begin
            if (pause_hold_cycles >= 8'd20) begin
                remote_pause <= 1'b0;
            end else begin
                pause_hold_cycles <= pause_hold_cycles + 1'b1;
            end
        end
    end

    initial begin
        repeat (12) @(posedge xdma_clk);
        rst <= 1'b0;
        enable <= 1'b1;

        fork
            begin
                for (i = 0; i < PACKETS; i = i + 1)
                    send_packet(i[15:0]);
            end
            begin
                wait (remote_pause);
                pause_start_beat = aurora_tx_beat_count;
                wait (aurora_tx_beat_count == PACKET_BEATS);
                if (aurora_tx_frame_count != 32'd1)
                    fail("remote_pause allowed a second packet to start");
                repeat (12) @(posedge aurora_clk);
                if (aurora_tx_beat_count != PACKET_BEATS)
                    fail("remote_pause did not hold at packet boundary");
                wait (!remote_pause);
                if (aurora_tx_beat_count < pause_start_beat + 1)
                    fail("remote_pause stopped an active Aurora packet");
            end
        join

        wait (sink_frame_count == PACKETS);
        repeat (20) @(posedge aurora_clk);

        if (xdma_tx_frame_count != PACKETS)
            fail("XDMA TX frame count mismatch");
        if (aurora_tx_frame_count != PACKETS)
            fail("Aurora TX frame count mismatch");
        if (sink_frame_count != PACKETS)
            fail("sink frame count mismatch");
        if (xdma_tx_beat_count != PACKETS * PACKET_BEATS)
            fail("XDMA TX beat count mismatch");
        if (aurora_tx_beat_count != PACKETS * PACKET_BEATS)
            fail("Aurora TX beat count mismatch");
        if (sink_beat_count != PACKETS * PACKET_BEATS)
            fail("sink beat count mismatch");
        if (xdma_tx_bad_magic_count != 32'd0 ||
            xdma_tx_bad_length_count != 32'd0 ||
            xdma_tx_bad_keep_count != 32'd0 ||
            xdma_tx_short_frame_count != 32'd0 ||
            xdma_tx_overflow_count != 32'd0 ||
            xdma_tx_drop_frame_count != 32'd0)
            fail("XDMA TX error counter is nonzero");
        if (aurora_tx_bad_magic_count != 32'd0 ||
            aurora_tx_bad_length_count != 32'd0)
            fail("Aurora TX error counter is nonzero");
        if (sink_bad_magic_count != 32'd0 ||
            sink_bad_length_count != 32'd0 ||
            sink_seq_jump_count != 32'd0 ||
            sink_payload_error_count != 32'd0)
            fail("T510 sink error counter is nonzero");
        if (sink_last_header[63:48] != 16'h5604)
            fail("sink last magic mismatch");
        if (sink_last_seq != PACKETS - 1)
            fail("sink last sequence mismatch");
        if (sink_last_sid != SID)
            fail("sink last SID mismatch");
        if (sink_last_length != PACKET_BYTES)
            fail("sink last length mismatch");

        if (errors == 0) begin
            $display("PASS: h2c_tx bridge packets=%0d beats=%0d backpressure=%0d",
                     sink_frame_count, sink_beat_count,
                     aurora_tx_backpressure_count);
        end else begin
            $display("FAIL: errors=%0d", errors);
            $finish;
        end
        $finish;
    end

endmodule
