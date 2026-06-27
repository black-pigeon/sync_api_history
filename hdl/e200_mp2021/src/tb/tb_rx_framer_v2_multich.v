`timescale 1 ns / 1 ps
`default_nettype none

module tb_rx_framer_v2_multich;
    reg clk = 1'b0;
    reg rst = 1'b1;

    reg  [63:0] vita_time_cpack = 64'd0;
    reg  [63:0] cpack_data = 64'd0;
    reg         cpack_valid = 1'b0;
    reg  [7:0]  channel_enable = 8'h03;
    reg  [1:0]  rx_mode = 2'd1;
    reg         rx_mode_strobe = 1'b0;
    reg         mode_exit = 1'b0;
    reg         stream_start = 1'b0;
    reg  [63:0] rx_sync_timestamp = 64'd0;
    reg         rx_sync_timestamp_strobe = 1'b0;
    reg         capture_one_block = 1'b0;
    reg  [31:0] rx_sample_bytes = 32'd32768;
    reg  [31:0] max_sample_bytes_per_packet = 32'd1456;
    reg  [15:0] dma_s2mm_pkt_per_burst = 16'd0;
    wire        rx_tvalid;
    wire [63:0] rx_tdata;
    wire        rx_tlast;
    reg         rx_tready = 1'b1;

    integer word_state = 0;
    integer packet_count = 0;
    integer body_words = 0;
    integer packet_len = 0;
    integer seq = 0;
    integer gap = 0;
    reg [63:0] timestamp = 64'd0;
    reg [63:0] last_timestamp = 64'd0;
    integer last_body_words = 0;
    integer gap_packets = 0;
    integer dbg_count = 0;

    always #5 clk = ~clk;

    task tick;
        begin
            @(posedge clk);
            #1;
        end
    endtask

    rx_framer_v2 dut (
        .clk(clk),
        .rst(rst),
        .vita_time_cpack(vita_time_cpack),
        .cpack_data(cpack_data),
        .cpack_valid(cpack_valid),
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
        .rx_tvalid(rx_tvalid),
        .rx_tdata(rx_tdata),
        .rx_tlast(rx_tlast),
        .rx_tready(rx_tready)
    );

    always @(posedge clk) begin
        if (rst) begin
            vita_time_cpack <= 64'd0;
            cpack_data <= 64'd0;
        end else begin
            vita_time_cpack <= vita_time_cpack + 64'd1;
            if (cpack_valid) begin
                cpack_data <= cpack_data + 64'd1;
            end
        end
    end

    always @(posedge clk) begin
        if (!rst && dbg_count < 20) begin
            dbg_count <= dbg_count + 1;
            $display("dbg t=%0t state=%0d req_act=%0b req_start=%0b cvalid=%0b p_accept=%0b pkt_open=%0b left=%0d pbytes=%0d data_empty=%0b head_empty=%0b time_empty=%0b asm_valid=%0b rx_valid=%0b",
                     $time,
                     dut.u_mode_fsm.state,
                     dut.request_active,
                     dut.request_start,
                     cpack_valid,
                     dut.payload_accept,
                     dut.packet_open,
                     dut.sample_left_in_bytes,
                     dut.current_packet_payload_bytes,
                     dut.data_empty,
                     dut.head_empty,
                     dut.time_empty,
                     dut.asm_tvalid,
                     rx_tvalid);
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
            last_timestamp <= 64'd0;
            last_body_words <= 0;
            gap_packets <= 0;
        end else if (rx_tvalid && rx_tready) begin
            if (word_state == 0) begin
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
                    packet_count <= packet_count + 1;
                    if (packet_count != 0) begin
                        gap = (rx_tdata === rx_tdata) ?
                              ($signed(timestamp - last_timestamp) - last_body_words) : 0;
                        if (gap != 0) begin
                            gap_packets <= gap_packets + 1;
                        end
                    end else begin
                        gap = 0;
                    end

                    $display("pkt=%0d seq=%0d len=%0d ts=%0d body_words=%0d gap_from_prev=%0d",
                             packet_count, seq, packet_len, timestamp, body_words + 1, gap);

                    if (packet_len != ((body_words + 1) * 8 + 16)) begin
                        $display("ERROR: packet_len mismatch: len=%0d body_words=%0d",
                                 packet_len, body_words + 1);
                    end

                    last_timestamp <= timestamp;
                    last_body_words <= body_words + 1;
                    word_state <= 0;

                    if (packet_count == 80) begin
                        $display("SUMMARY packets=%0d gap_packets=%0d", packet_count + 1, gap_packets);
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
        repeat (20000) tick();
        $display("ERROR: timeout");
        $finish;
    end
endmodule

`default_nettype wire
