`default_nettype none
`timescale 1 ns / 1 ps

module rx_framer_v2 (
    input   wire            clk,
    input   wire            rst,
    input   wire    [63:0]  vita_time_cpack,
    input   wire    [127:0] cpack_data,
    input   wire            cpack_valid,
    output  wire            cpack_ready,
    input   wire    [7:0]   channel_enable,
    input   wire    [1:0]   rx_mode,
    input   wire            rx_mode_strobe,
    input   wire            mode_exit,
    input   wire            stream_start,
    input   wire    [63:0]  rx_sync_timestamp,
    input   wire            rx_sync_timestamp_strobe,
    input   wire            capture_one_block,
    input   wire    [31:0]  rx_sample_bytes,
    input   wire    [31:0]  max_sample_bytes_per_packet,
    input   wire    [15:0]  dma_s2mm_pkt_per_burst,
    input   wire            packet_pause,
    output  wire            rx_tvalid,
    output  wire    [127:0] rx_tdata,
    output  wire            rx_tlast,
    input   wire            rx_tready
);
    localparam BYTES_PER_WORD = 16;
    localparam PACKET_GATE_SIZE = 12;
    localparam [10:0] DATA_RESUME_LEVEL = 11'd512;
    localparam [5:0]  META_RESUME_LEVEL = 6'd8;

    wire request_active;
    wire request_start;
    wire request_done;
    reg request_abort = 1'b0;
    wire [1:0] current_mode;
    wire mode_idle;
    wire stream_repeat;
    wire [63:0] timestamp_step;

    wire packet_last_word;
    wire request_last_word;
    wire [31:0] current_packet_payload_bytes;
    wire [31:0] sample_left_in_bytes;
    wire [31:0] packet_count_in_bytes;

    reg packet_open = 1'b0;
    reg [15:0] rx_seq = 16'd0;

    wire [63:0] header_word;
    wire [31:0] packet_length_in_bytes = current_packet_payload_bytes + 32'd16;

    wire head_full;
    wire head_almost_full;
    wire head_empty;
    wire [5:0] head_usedw;
    wire time_full;
    wire time_almost_full;
    wire time_empty;
    wire [5:0] time_usedw;
    wire data_full;
    wire data_almost_full;
    wire data_empty;
    wire [10:0] data_usedw;

    wire [63:0] head_fifo_data;
    wire [63:0] time_fifo_data;
    wire [129:0] data_fifo_data;
    wire head_fifo_rd;
    wire time_fifo_rd;
    wire data_fifo_rd;

    reg [63:0] expected_next_timestamp = 64'd0;
    reg packet_timestamp_valid = 1'b0;
    reg downstream_packet_open = 1'b0;
    reg gate_clear_pending = 1'b0;
    reg packet_gap_active = 1'b0;
    reg start_clear = 1'b0;
    reg request_start_after_clear = 1'b0;

    wire config_valid = (rx_sample_bytes != 32'd0) && (max_sample_bytes_per_packet != 32'd0) &&
                        (rx_sample_bytes[3:0] == 4'd0) &&
                        (max_sample_bytes_per_packet[3:0] == 4'd0);
    wire soft_fifo_pressure = head_almost_full || time_almost_full || data_almost_full;
    wire hard_fifo_full = head_full || time_full || data_full;
    wire clear_request = mode_exit || hard_fifo_full;
    wire upstream_clear = clear_request || start_clear;
    wire rx_axis_fire = rx_tvalid && rx_tready;
    wire gate_clear = start_clear ||
                      (clear_request && !downstream_packet_open) ||
                      (gate_clear_pending && !downstream_packet_open);
    wire stream_empty_restart = stream_repeat && request_active && config_valid && !request_start &&
                                !packet_open && !start_clear && !request_start_after_clear &&
                                (sample_left_in_bytes == 32'd0);
    wire counter_request_start = request_start_after_clear || stream_empty_restart;
    wire request_has_bytes = config_valid &&
                             (counter_request_start ? (rx_sample_bytes != 32'd0) : (sample_left_in_bytes != 32'd0));
    wire packet_start_blocked = request_active && request_has_bytes && !packet_open &&
                                cpack_valid && !mode_exit && packet_gap_active;
    wire packet_start_pressure = !packet_open && (soft_fifo_pressure || packet_pause);
    wire packet_gap_resume = !packet_open && !packet_pause && !soft_fifo_pressure && !hard_fifo_full &&
                             (data_usedw <= DATA_RESUME_LEVEL) &&
                             (head_usedw <= META_RESUME_LEVEL) &&
                             (time_usedw <= META_RESUME_LEVEL);
    wire payload_candidate = request_active && request_has_bytes &&
                             cpack_valid && !mode_exit && !start_clear && !packet_start_pressure && !hard_fifo_full &&
                             (packet_open || !packet_gap_active);
    wire timestamp_gap = payload_candidate && packet_open && packet_timestamp_valid &&
                         (vita_time_cpack != expected_next_timestamp);
    wire payload_accept = payload_candidate && !timestamp_gap;
    wire payload_starts_packet = payload_accept && !packet_open;
    wire payload_ends_packet = payload_accept && packet_last_word;
    wire payload_ends_request = payload_accept && request_last_word;
    wire start_pressure_abort = request_active && !stream_repeat && !packet_open &&
                                cpack_valid && config_valid &&
                                (soft_fifo_pressure || hard_fifo_full);
    wire invalid_config_abort = request_active && !config_valid;
    wire abort_close_packet = packet_open && !data_full &&
                              (mode_exit || timestamp_gap);
    wire request_abort_next = abort_close_packet || clear_request ||
                              start_pressure_abort || invalid_config_abort;

    wire head_wr = payload_starts_packet;
    wire time_wr = payload_starts_packet;
    wire data_wr = payload_accept || abort_close_packet;
    wire data_tlast = abort_close_packet ? 1'b1 : payload_ends_packet;
    wire data_terror = abort_close_packet;
    wire [127:0] data_payload = abort_close_packet ? 128'd0 : cpack_data;

    wire [127:0] asm_tdata;
    wire asm_tvalid;
    wire asm_tlast;
    wire asm_terror;
    wire asm_tready;
    wire [2:0] mode_fsm_state;

    assign request_done = payload_ends_request;
    assign stream_repeat = (current_mode == 2'd1);
    assign timestamp_step = (channel_enable == 8'd1) ? 64'd2 :
                            (channel_enable == 8'd3) ? 64'd1 : 64'd1;
    assign cpack_ready = !request_active || payload_accept || packet_start_blocked ||
                         mode_exit || request_abort_next;

    rx_mode_fsm u_mode_fsm (
        .clk(clk),
        .rst(rst),
        .rx_mode(rx_mode),
        .rx_mode_strobe(rx_mode_strobe),
        .mode_exit(mode_exit),
        .stream_start(stream_start),
        .capture_one_block(capture_one_block),
        .vita_time_cpack(vita_time_cpack),
        .rx_sync_timestamp(rx_sync_timestamp),
        .rx_sync_timestamp_strobe(rx_sync_timestamp_strobe),
        .request_done(request_done),
        .request_abort(request_abort),
        .request_active(request_active),
        .request_start(request_start),
        .current_mode(current_mode),
        .mode_idle(mode_idle),
        .debug_state(mode_fsm_state)
    );

    rx_packet_counter #(
        .BYTES_PER_WORD(BYTES_PER_WORD)
    ) u_packet_counter (
        .clk(clk),
        .rst(rst),
        .request_start(counter_request_start),
        .repeat_request(stream_repeat),
        .mode_exit(mode_exit),
        .request_abort(request_abort),
        .payload_accept(payload_accept),
        .rx_sample_bytes(rx_sample_bytes),
        .max_sample_bytes_per_packet(max_sample_bytes_per_packet),
        .packet_last_word(packet_last_word),
        .request_last_word(request_last_word),
        .current_packet_payload_bytes(current_packet_payload_bytes),
        .sample_left_in_bytes(sample_left_in_bytes),
        .packet_count_in_bytes(packet_count_in_bytes)
    );

    rx_header_gen u_header_gen (
        .seq(rx_seq),
        .packet_length_in_bytes(packet_length_in_bytes),
        .header(header_word)
    );

    rx_framer_fifo64 u_head_fifo (
        .clk(clk),
        .rst(rst),
        .clear(upstream_clear),
        .wr_en(head_wr),
        .wr_data(header_word),
        .rd_en(head_fifo_rd),
        .rd_data(head_fifo_data),
        .full(head_full),
        .almost_full(head_almost_full),
        .empty(head_empty),
        .usedw(head_usedw)
    );

    rx_framer_fifo64 u_time_fifo (
        .clk(clk),
        .rst(rst),
        .clear(upstream_clear),
        .wr_en(time_wr),
        .wr_data(vita_time_cpack),
        .rd_en(time_fifo_rd),
        .rd_data(time_fifo_data),
        .full(time_full),
        .almost_full(time_almost_full),
        .empty(time_empty),
        .usedw(time_usedw)
    );

    rx_framer_fifo66 u_data_fifo (
        .clk(clk),
        .rst(rst),
        .clear(upstream_clear),
        .wr_en(data_wr),
        .wr_data({data_terror, data_tlast, data_payload}),
        .rd_en(data_fifo_rd),
        .rd_data(data_fifo_data),
        .full(data_full),
        .almost_full(data_almost_full),
        .empty(data_empty),
        .usedw(data_usedw)
    );

    rx_axis_packet_assembler u_assembler (
        .clk(clk),
        .rst(rst),
        .clear(upstream_clear),
        .head_fifo_data(head_fifo_data),
        .head_fifo_empty(head_empty),
        .head_fifo_rd(head_fifo_rd),
        .time_fifo_data(time_fifo_data),
        .time_fifo_empty(time_empty),
        .time_fifo_rd(time_fifo_rd),
        .data_fifo_data(data_fifo_data),
        .data_fifo_empty(data_empty),
        .data_fifo_rd(data_fifo_rd),
        .m_tdata(asm_tdata),
        .m_tvalid(asm_tvalid),
        .m_tlast(asm_tlast),
        .m_terror(asm_terror),
        .m_tready(asm_tready)
    );

    rx_framer_packet_gate #(
        .WIDTH(128),
        .SIZE(PACKET_GATE_SIZE),
        .MIN_PKT_SIZE(3)
    ) u_packet_gate (
        .clk(clk),
        .rst(rst),
        .clear(gate_clear),
        .i_tdata(asm_tdata),
        .i_tlast(asm_tlast),
        .i_terror(asm_terror),
        .i_tvalid(asm_tvalid),
        .i_tready(asm_tready),
        .o_tdata(rx_tdata),
        .o_tlast(rx_tlast),
        .o_tvalid(rx_tvalid),
        .o_tready(rx_tready)
    );

    always @(posedge clk) begin
        if (rst || upstream_clear) begin
            packet_open <= 1'b0;
        end else if (abort_close_packet) begin
            packet_open <= 1'b0;
        end else if (payload_accept) begin
            packet_open <= !payload_ends_packet;
        end
    end

    always @(posedge clk) begin
        if (rst || upstream_clear || abort_close_packet) begin
            expected_next_timestamp <= 64'd0;
            packet_timestamp_valid <= 1'b0;
        end else if (payload_accept) begin
            expected_next_timestamp <= vita_time_cpack + timestamp_step;
            packet_timestamp_valid <= !payload_ends_packet;
        end
    end

    always @(posedge clk) begin
        if (rst || mode_idle) begin
            rx_seq <= 16'd0;
        end else if (payload_ends_packet) begin
            rx_seq <= rx_seq + 1'b1;
        end
    end

    always @(posedge clk) begin
        if (rst || upstream_clear) begin
            packet_gap_active <= 1'b0;
        end else if ((payload_ends_packet || abort_close_packet) &&
                     (packet_pause || soft_fifo_pressure || hard_fifo_full)) begin
            packet_gap_active <= 1'b1;
        end else if (!packet_open && packet_start_pressure) begin
            packet_gap_active <= 1'b1;
        end else if (packet_gap_active && packet_gap_resume) begin
            packet_gap_active <= 1'b0;
        end
    end

    always @(posedge clk) begin
        if (rst || mode_exit) begin
            start_clear <= 1'b0;
            request_start_after_clear <= 1'b0;
        end else begin
            start_clear <= request_start;
            request_start_after_clear <= start_clear;
        end
    end

    always @(posedge clk) begin
        if (rst || mode_exit || start_clear) begin
            request_abort <= 1'b0;
        end else begin
            request_abort <= request_abort_next;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            downstream_packet_open <= 1'b0;
            gate_clear_pending <= 1'b0;
        end else begin
            if (clear_request && downstream_packet_open) begin
                gate_clear_pending <= 1'b1;
            end else if (gate_clear) begin
                gate_clear_pending <= 1'b0;
            end

            if (gate_clear) begin
                downstream_packet_open <= 1'b0;
            end else if (rx_axis_fire) begin
                downstream_packet_open <= !rx_tlast;
            end
        end
    end

    wire unused_channel_enable = |channel_enable;
    wire unused_burst = |dma_s2mm_pkt_per_burst;
    wire unused_current_mode = |current_mode;
    wire unused_packet_count = |packet_count_in_bytes;
    wire unused_packet_start_blocked = packet_start_blocked;
    wire unused_silence = unused_channel_enable | unused_burst | unused_current_mode |
                          unused_packet_count | unused_packet_start_blocked;


`ifdef M300_ENABLE_IQ_ILA
    wire [255:0] probe0;
    assign probe0 = {
        cpack_data[63:0],                   // [255:192]
        rx_tdata[63:0],                     // [191:128]
        rx_sample_bytes[15:0],              // [127:112]
        max_sample_bytes_per_packet[15:0],  // [111:96]
        sample_left_in_bytes[15:0],         // [95:80]
        packet_count_in_bytes[15:0],        // [79:64]
        data_usedw,                         // [63:53]
        time_usedw,                         // [52:47]
        head_usedw,                         // [46:41]
        current_mode,                       // [40:39]
        mode_fsm_state,                     // [38:36]
        rst,                                // [35]
        config_valid,                       // [34]
        rx_mode_strobe,                     // [33]
        mode_exit,                          // [32]
        stream_start,                       // [31]
        capture_one_block,                  // [30]
        request_active,                     // [29]
        request_start,                      // [28]
        counter_request_start,              // [27]
        request_done,                       // [26]
        request_abort,                      // [25]
        request_abort_next,                 // [24]
        request_has_bytes,                  // [23]
        payload_candidate,                  // [22]
        payload_accept,                     // [21]
        payload_starts_packet,              // [20]
        payload_ends_packet,                // [19]
        payload_ends_request,               // [18]
        packet_open,                        // [17]
        packet_start_pressure,              // [16]
        packet_start_blocked,               // [15]
        packet_gap_active,                  // [14]
        timestamp_gap,                      // [13]
        packet_pause,                       // [12]
        soft_fifo_pressure,                 // [11]
        hard_fifo_full,                     // [10]
        cpack_valid,                        // [9]
        cpack_ready,                        // [8]
        data_wr,                            // [7]
        head_wr,                            // [6]
        time_wr,                            // [5]
        asm_tvalid,                         // [4]
        asm_tready,                         // [3]
        asm_tlast,                          // [2]
        rx_tvalid,                          // [1]
        rx_tready                           // [0]
    };

    ila_0 u_ila_rx_framer_v2 (
        .clk(clk),
        .probe0(probe0)
    );
`endif
endmodule

`default_nettype wire
