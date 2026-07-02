`timescale 1 ns / 1 ps
`default_nettype none

module tb_rx_dma_framer;
    reg clk = 1'b0;
    reg rst = 1'b1;

    reg  [63:0] vita_time_cpack = 64'd0;
    reg  [63:0] cpack_data = 64'h1000_0000_0000_0000;
    reg         cpack_valid = 1'b0;
    wire        cpack_ready;
    reg  [7:0]  channel_enable = 8'h03;
    reg  [1:0]  rx_mode = 2'd1;
    reg         rx_mode_strobe = 1'b0;
    reg         mode_exit = 1'b0;
    reg         stream_start = 1'b0;
    reg  [63:0] rx_sync_timestamp = 64'd0;
    reg         rx_sync_timestamp_strobe = 1'b0;
    reg         capture_one_block = 1'b0;
    reg  [31:0] rx_sample_bytes = 32'd1024;
    reg  [31:0] max_sample_bytes_per_packet = 32'd128;
    reg  [15:0] dma_s2mm_pkt_per_burst = 16'd0;
    reg         packet_pause = 1'b0;
    wire        rx_tvalid;
    wire [63:0] rx_tdata;
    wire        rx_tlast;
    reg         rx_tready = 1'b1;

    integer word_state = 0;
    integer packet_count = 0;
    integer body_words = 0;
    integer packet_len = 0;
    integer seq = 0;
    integer errors = 0;
    reg [63:0] timestamp = 64'd0;

    always #5 clk = ~clk;

    task tick;
        begin
            @(posedge clk);
            #1;
        end
    endtask

    rx_dma_framer #(
        .MAX_DMA_TRANSFER_BYTES(32'd128)
    ) dut (
        .clk(clk),
        .rst(rst),
        .vita_time_cpack(vita_time_cpack),
        .cpack_data(cpack_data),
        .cpack_valid(cpack_valid),
        .cpack_ready(cpack_ready),
        .channel_enable(channel_enable),
        .rx_mode(rx_mode),
        .rx_mode_strobe(rx_mode_strobe),
        .mode_exit(mode_exit),
        .stream_start(stream_start),
        .rx_sync_timestamp(rx_sync_timestamp),
        .rx_sync_timestamp_strobe(rx_sync_timestamp_strobe),
        .capture_one_block(capture_one_block),
        .rx_sample_bytes(rx_sample_bytes),
        .max_sample_bytes_per_packet(max_sample_bytes_per_packet),
        .dma_s2mm_pkt_per_burst(dma_s2mm_pkt_per_burst),
        .packet_pause(packet_pause),
        .rx_tvalid(rx_tvalid),
        .rx_tdata(rx_tdata),
        .rx_tlast(rx_tlast),
        .rx_tready(rx_tready)
    );

    always @(posedge clk) begin
        if (rst) begin
            vita_time_cpack <= 64'd0;
            cpack_data <= 64'h1000_0000_0000_0000;
        end else begin
            vita_time_cpack <= vita_time_cpack + 64'd1;
            if (cpack_valid) begin
                cpack_data <= cpack_data + 64'd1;
            end
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            word_state <= 0;
            packet_count <= 0;
            body_words <= 0;
            packet_len <= 0;
            seq <= 0;
            timestamp <= 64'd0;
            errors <= 0;
        end else if (rx_tvalid && rx_tready) begin
            if (word_state == 0) begin
                if (rx_tdata[63:48] != 16'h5503) begin
                    $display("ERROR: bad magic 0x%04h at t=%0t", rx_tdata[63:48], $time);
                    errors <= errors + 1;
                end
                packet_len <= rx_tdata[23:0];
                seq <= rx_tdata[47:32];
                body_words <= 0;
                word_state <= 1;
            end else if (word_state == 1) begin
                timestamp <= rx_tdata;
                word_state <= 2;
            end else begin
                body_words <= body_words + 1;
                if (rx_tlast) begin
                    $display("pkt=%0d seq=%0d len=%0d ts=%0d body_words=%0d last_data=0x%016h",
                             packet_count, seq, packet_len, timestamp, body_words + 1, rx_tdata);

                    if (packet_len != 128) begin
                        $display("ERROR: expected packet_len=128 got %0d", packet_len);
                        errors <= errors + 1;
                    end
                    if ((body_words + 1) != 14) begin
                        $display("ERROR: expected 14 payload words got %0d", body_words + 1);
                        errors <= errors + 1;
                    end

                    packet_count <= packet_count + 1;
                    word_state <= 0;
                    if (packet_count == 7) begin
                        if (errors == 0) begin
                            $display("PASS: rx_dma_framer generated %0d DMA-sized IQTAXI packets", packet_count + 1);
                        end else begin
                            $display("FAIL: rx_dma_framer errors=%0d", errors);
                        end
                        $finish;
                    end
                end
            end
        end
    end

    initial begin
        repeat (20) tick();
        rst = 1'b0;
        repeat (4) tick();
        rx_mode_strobe = 1'b1;
        tick();
        rx_mode_strobe = 1'b0;
        repeat (4) tick();
        stream_start = 1'b1;
        cpack_valid = 1'b1;
        tick();
        stream_start = 1'b0;
        repeat (5000) tick();
        $display("FAIL: timeout packets=%0d errors=%0d", packet_count, errors);
        $finish;
    end
endmodule

`default_nettype wire
