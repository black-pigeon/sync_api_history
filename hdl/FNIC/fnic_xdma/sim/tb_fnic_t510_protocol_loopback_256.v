`timescale 1ns / 1ps

module tb_fnic_t510_protocol_loopback_256;

    localparam [23:0] PACKET_BYTES = 24'd128;
    localparam [7:0]  SID = 8'h5a;
    localparam integer PACKET_BEATS = PACKET_BYTES / 32;
    localparam integer PACKETS = 8;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;
    reg [255:0] h2c_tdata = 256'd0;
    reg [31:0]  h2c_tkeep = 32'd0;
    reg         h2c_tlast = 1'b0;
    reg         h2c_tvalid = 1'b0;
    wire        h2c_tready;

    wire [255:0] aurora_tx_tdata;
    wire         aurora_tx_tvalid;
    wire        aurora_tx_tready;
    wire [255:0] loop_tdata;
    wire         loop_tvalid;
    wire [255:0] c2h_tdata;
    wire [31:0]  c2h_tkeep;
    wire         c2h_tlast;
    wire         c2h_tvalid;
    reg          c2h_tready = 1'b1;

    wire [15:0] loop_fifo_occupancy;
    wire [15:0] loop_fifo_space;
    wire [31:0] loop_rx_frame_count;
    wire [31:0] loop_rx_beat_count;
    wire [31:0] loop_tx_frame_count;
    wire [31:0] loop_tx_beat_count;
    wire [31:0] loop_bad_magic_count;
    wire [31:0] loop_bad_length_count;
    wire [31:0] loop_overflow_count;
    wire [31:0] loop_drop_frame_count;

    wire [15:0] tx_fifo_wr_occupancy;
    wire [15:0] tx_fifo_rd_occupancy;
    wire [31:0] xdma_tx_frame_count;
    wire [31:0] xdma_tx_beat_count;
    wire [31:0] xdma_tx_bad_magic_count;
    wire [31:0] xdma_tx_bad_length_count;
    wire [31:0] xdma_tx_bad_keep_count;
    wire [31:0] xdma_tx_short_frame_count;
    wire [31:0] xdma_tx_overflow_count;
    wire [31:0] xdma_tx_drop_frame_count;
    wire [31:0] aurora_out_frame_count;
    wire [31:0] aurora_out_beat_count;
    wire [31:0] aurora_out_bad_magic_count;
    wire [31:0] aurora_out_bad_length_count;
    wire [31:0] aurora_out_backpressure_count;

    wire [15:0] rx_fifo_wr_occupancy;
    wire [15:0] rx_fifo_rd_occupancy;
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
    integer i;
    integer rx_packet_count = 0;
    integer rx_beat_index = 0;
    integer expected_seq = 0;
    integer expected_payload_word = 0;

    always #5 clk = ~clk;

    assign aurora_tx_tready = 1'b1;

    fnic_xdma_tx_to_aurora_bridge_256 #(
        .FIFO_ADDR_WIDTH(5)
    ) u_tx_bridge (
        .xdma_clk                     (clk),
        .xdma_rst                     (rst),
        .xdma_enable                  (enable),
        .s_axis_tdata                 (h2c_tdata),
        .s_axis_tkeep                 (h2c_tkeep),
        .s_axis_tlast                 (h2c_tlast),
        .s_axis_tvalid                (h2c_tvalid),
        .s_axis_tready                (h2c_tready),
        .aurora_clk                   (clk),
        .aurora_rst                   (rst),
        .aurora_enable                (enable),
        .aurora_channel_up            (1'b1),
        .m_axis_tdata                 (aurora_tx_tdata),
        .m_axis_tvalid                (aurora_tx_tvalid),
        .m_axis_tready                (aurora_tx_tready),
        .fifo_wr_occupancy            (tx_fifo_wr_occupancy),
        .fifo_rd_occupancy            (tx_fifo_rd_occupancy),
        .xdma_tx_frame_count          (xdma_tx_frame_count),
        .xdma_tx_beat_count           (xdma_tx_beat_count),
        .xdma_tx_bad_magic_count      (xdma_tx_bad_magic_count),
        .xdma_tx_bad_length_count     (xdma_tx_bad_length_count),
        .xdma_tx_bad_keep_count       (xdma_tx_bad_keep_count),
        .xdma_tx_short_frame_count    (xdma_tx_short_frame_count),
        .xdma_tx_overflow_count       (xdma_tx_overflow_count),
        .xdma_tx_drop_frame_count     (xdma_tx_drop_frame_count),
        .aurora_tx_frame_count        (aurora_out_frame_count),
        .aurora_tx_beat_count         (aurora_out_beat_count),
        .aurora_tx_bad_magic_count    (aurora_out_bad_magic_count),
        .aurora_tx_bad_length_count   (aurora_out_bad_length_count),
        .aurora_tx_backpressure_count (aurora_out_backpressure_count)
    );

    t510_fnic_aurora_tx_loopback_256 #(
        .FIFO_ADDR_WIDTH(5)
    ) u_loopback (
        .clk                (clk),
        .rst                (rst),
        .enable             (enable),
        .s_axis_tdata       (aurora_tx_tdata),
        .s_axis_tvalid      (aurora_tx_tvalid && aurora_tx_tready),
        .m_axis_tdata       (loop_tdata),
        .m_axis_tvalid      (loop_tvalid),
        .m_axis_tready      (1'b1),
        .fifo_occupancy     (loop_fifo_occupancy),
        .fifo_space         (loop_fifo_space),
        .rx_frame_count     (loop_rx_frame_count),
        .rx_beat_count      (loop_rx_beat_count),
        .tx_frame_count     (loop_tx_frame_count),
        .tx_beat_count      (loop_tx_beat_count),
        .bad_magic_count    (loop_bad_magic_count),
        .bad_length_count   (loop_bad_length_count),
        .overflow_count     (loop_overflow_count),
        .drop_frame_count   (loop_drop_frame_count),
        .last_header        (),
        .last_seq           (),
        .last_sid           (),
        .last_length        ()
    );

    fnic_aurora_rx_to_xdma_bridge_256 #(
        .FIFO_ADDR_WIDTH(5)
    ) u_rx_bridge (
        .aurora_clk                 (clk),
        .aurora_rst                 (rst),
        .aurora_enable              (enable),
        .aurora_channel_up          (1'b1),
        .aurora_rx_tdata            (loop_tdata),
        .aurora_rx_tvalid           (loop_tvalid),
        .xdma_clk                   (clk),
        .xdma_rst                   (rst),
        .xdma_enable                (enable),
        .m_axis_tdata               (c2h_tdata),
        .m_axis_tkeep               (c2h_tkeep),
        .m_axis_tlast               (c2h_tlast),
        .m_axis_tvalid              (c2h_tvalid),
        .m_axis_tready              (c2h_tready),
        .fifo_wr_occupancy          (rx_fifo_wr_occupancy),
        .fifo_rd_occupancy          (rx_fifo_rd_occupancy),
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
        begin
            beat = 256'd0;
            if (beat_index == 0) begin
                beat[63:0] = {16'h5504, seq, SID, PACKET_BYTES};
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
                @(posedge clk);
                h2c_tdata <= beat;
                h2c_tkeep <= 32'hffff_ffff;
                h2c_tlast <= (beat_index == PACKET_BEATS - 1);
                h2c_tvalid <= 1'b1;
                while (!h2c_tready)
                    @(posedge clk);
            end
            @(posedge clk);
            h2c_tvalid <= 1'b0;
            h2c_tlast <= 1'b0;
            h2c_tkeep <= 32'd0;
        end
    endtask

    always @(posedge clk) begin
        if (rst || !enable) begin
            c2h_tready <= 1'b1;
        end else begin
            c2h_tready <= (xdma_rx_beat_count[3:0] != 4'h9);
        end
    end

    always @(posedge clk) begin
        if (rst || !enable) begin
            rx_packet_count <= 0;
            rx_beat_index <= 0;
            expected_seq <= 0;
            expected_payload_word <= 0;
        end else if (c2h_tvalid && c2h_tready) begin
            if (rx_beat_index == 0) begin
                if (c2h_tdata[63:48] !== 16'h5503)
                    fail("C2H magic mismatch");
                if (c2h_tdata[47:32] !== expected_seq[15:0])
                    fail("C2H sequence mismatch");
                if (c2h_tdata[31:24] !== SID)
                    fail("C2H SID mismatch");
                if (c2h_tdata[23:0] !== PACKET_BYTES)
                    fail("C2H length mismatch");
                rx_beat_index <= 1;
                expected_payload_word <= 4;
            end else if (rx_beat_index == PACKET_BEATS - 1) begin
                if (!c2h_tlast)
                    fail("missing C2H tlast");
                rx_packet_count <= rx_packet_count + 1;
                expected_seq <= expected_seq + 1;
                rx_beat_index <= 0;
                expected_payload_word <= 0;
            end else begin
                if (c2h_tlast)
                    fail("early C2H tlast");
                rx_beat_index <= rx_beat_index + 1;
                expected_payload_word <= expected_payload_word + 8;
            end
        end
    end

    initial begin
        repeat (10) @(posedge clk);
        rst <= 1'b0;
        enable <= 1'b1;

        for (i = 0; i < PACKETS; i = i + 1)
            send_packet(i[15:0]);

        wait (rx_packet_count == PACKETS);
        repeat (30) @(posedge clk);

        if (xdma_tx_frame_count != PACKETS)
            fail("XDMA TX frame count mismatch");
        if (loop_rx_frame_count != PACKETS || loop_tx_frame_count != PACKETS)
            fail("T510 loopback frame count mismatch");
        if (aurora_rx_frame_count != PACKETS || xdma_rx_frame_count != PACKETS)
            fail("FNIC RX return frame count mismatch");
        if (xdma_tx_bad_magic_count != 0 || xdma_tx_bad_length_count != 0 ||
            xdma_tx_bad_keep_count != 0 || xdma_tx_short_frame_count != 0 ||
            xdma_tx_overflow_count != 0 || xdma_tx_drop_frame_count != 0)
            fail("XDMA TX error counter nonzero");
        if (loop_bad_magic_count != 0 || loop_bad_length_count != 0 ||
            loop_overflow_count != 0 || loop_drop_frame_count != 0)
            fail("loopback error counter nonzero");
        if (aurora_rx_bad_magic_count != 0 || aurora_rx_bad_length_count != 0 ||
            aurora_rx_seq_jump_count != 0 || aurora_rx_overflow_count != 0 ||
            aurora_rx_drop_frame_count != 0)
            fail("FNIC RX return error counter nonzero");

        if (errors == 0)
            $display("PASS: protocol_loopback packets=%0d tx_beats=%0d rx_beats=%0d",
                     rx_packet_count, xdma_tx_beat_count, xdma_rx_beat_count);
        else begin
            $display("FAIL: errors=%0d", errors);
            $finish;
        end
        $finish;
    end

endmodule
