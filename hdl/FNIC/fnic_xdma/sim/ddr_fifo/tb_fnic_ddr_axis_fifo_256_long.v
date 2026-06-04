`timescale 1ns/1ps
`default_nettype none

module tb_fnic_ddr_axis_fifo_256_long;

    localparam AXI_ADDR_WIDTH = 32;
    localparam AXI_ID_WIDTH = 4;
    localparam FIFO_PTR_WIDTH = 18;
    localparam CLK_PERIOD = 4;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;

    reg  [255:0] s_axis_tdata = 256'd0;
    reg          s_axis_tvalid = 1'b0;
    wire         s_axis_tready;

    wire [255:0] m_axis_tdata;
    wire         m_axis_tvalid;
    reg          m_axis_tready = 1'b0;

    wire [AXI_ID_WIDTH-1:0]   m_axi_awid;
    wire [AXI_ADDR_WIDTH-1:0] m_axi_awaddr;
    wire [7:0]                m_axi_awlen;
    wire [2:0]                m_axi_awsize;
    wire [1:0]                m_axi_awburst;
    wire                      m_axi_awvalid;
    wire                      m_axi_awready;
    wire [255:0]              m_axi_wdata;
    wire [31:0]               m_axi_wstrb;
    wire                      m_axi_wlast;
    wire                      m_axi_wvalid;
    wire                      m_axi_wready;
    wire [AXI_ID_WIDTH-1:0]   m_axi_bid;
    wire [1:0]                m_axi_bresp;
    wire                      m_axi_bvalid;
    wire                      m_axi_bready;
    wire [AXI_ID_WIDTH-1:0]   m_axi_arid;
    wire [AXI_ADDR_WIDTH-1:0] m_axi_araddr;
    wire [7:0]                m_axi_arlen;
    wire [2:0]                m_axi_arsize;
    wire [1:0]                m_axi_arburst;
    wire                      m_axi_arvalid;
    wire                      m_axi_arready;
    wire [AXI_ID_WIDTH-1:0]   m_axi_rid;
    wire [255:0]              m_axi_rdata;
    wire [1:0]                m_axi_rresp;
    wire                      m_axi_rlast;
    wire                      m_axi_rvalid;
    wire                      m_axi_rready;

    wire        ddr_fifo_ready;
    wire [31:0] used_beats;
    wire [31:0] free_beats;
    wire [31:0] used_peak_beats;
    wire [31:0] wr_frame_count;
    wire [31:0] rd_frame_count;
    wire [31:0] drop_frame_count;
    wire [31:0] overflow_count;
    wire [31:0] bad_magic_count;
    wire [31:0] bad_length_count;
    wire [31:0] underflow_count;
    wire [31:0] axi_wr_error_count;
    wire [31:0] axi_rd_error_count;
    wire [31:0] axi_wr_stall_count;
    wire [31:0] axi_rd_stall_count;

    integer total_bytes = 4 * 1024 * 1024;
    integer packet_bytes = 32768;
    integer total_frames;
    integer tx_frames = 0;
    integer tx_beats = 0;
    integer rx_frames = 0;
    integer rx_beats = 0;
    integer cur_rx_seq = 0;
    integer cur_rx_frame_beats = 0;
    integer cur_rx_beat_idx = 0;
    integer idle_cycles = 0;
    integer timeout_cycles = 0;

    always #(CLK_PERIOD/2) clk = ~clk;

    fnic_ddr_axis_fifo_256 #(
        .AXI_ADDR_WIDTH      (AXI_ADDR_WIDTH),
        .AXI_ID_WIDTH        (AXI_ID_WIDTH),
        .FIFO_PTR_WIDTH      (FIFO_PTR_WIDTH),
        .WR_FIFO_ADDR_WIDTH  (11),
        .RD_FIFO_ADDR_WIDTH  (11),
        .MAX_BURST_BEATS     (64),
        .FRAME_GUARD_BEATS   (16),
        .DDR_BASE_ADDR       (32'h0000_0000)
    ) dut (
        .clk                 (clk),
        .rst                 (rst),
        .enable              (enable),
        .s_axis_tdata        (s_axis_tdata),
        .s_axis_tvalid       (s_axis_tvalid),
        .s_axis_tready       (s_axis_tready),
        .m_axis_tdata        (m_axis_tdata),
        .m_axis_tvalid       (m_axis_tvalid),
        .m_axis_tready       (m_axis_tready),
        .m_axi_awid          (m_axi_awid),
        .m_axi_awaddr        (m_axi_awaddr),
        .m_axi_awlen         (m_axi_awlen),
        .m_axi_awsize        (m_axi_awsize),
        .m_axi_awburst       (m_axi_awburst),
        .m_axi_awvalid       (m_axi_awvalid),
        .m_axi_awready       (m_axi_awready),
        .m_axi_wdata         (m_axi_wdata),
        .m_axi_wstrb         (m_axi_wstrb),
        .m_axi_wlast         (m_axi_wlast),
        .m_axi_wvalid        (m_axi_wvalid),
        .m_axi_wready        (m_axi_wready),
        .m_axi_bid           (m_axi_bid),
        .m_axi_bresp         (m_axi_bresp),
        .m_axi_bvalid        (m_axi_bvalid),
        .m_axi_bready        (m_axi_bready),
        .m_axi_arid          (m_axi_arid),
        .m_axi_araddr        (m_axi_araddr),
        .m_axi_arlen         (m_axi_arlen),
        .m_axi_arsize        (m_axi_arsize),
        .m_axi_arburst       (m_axi_arburst),
        .m_axi_arvalid       (m_axi_arvalid),
        .m_axi_arready       (m_axi_arready),
        .m_axi_rid           (m_axi_rid),
        .m_axi_rdata         (m_axi_rdata),
        .m_axi_rresp         (m_axi_rresp),
        .m_axi_rlast         (m_axi_rlast),
        .m_axi_rvalid        (m_axi_rvalid),
        .m_axi_rready        (m_axi_rready),
        .ddr_fifo_ready      (ddr_fifo_ready),
        .used_beats          (used_beats),
        .free_beats          (free_beats),
        .used_peak_beats     (used_peak_beats),
        .wr_frame_count      (wr_frame_count),
        .rd_frame_count      (rd_frame_count),
        .drop_frame_count    (drop_frame_count),
        .overflow_count      (overflow_count),
        .bad_magic_count     (bad_magic_count),
        .bad_length_count    (bad_length_count),
        .underflow_count     (underflow_count),
        .axi_wr_error_count  (axi_wr_error_count),
        .axi_rd_error_count  (axi_rd_error_count),
        .axi_wr_stall_count  (axi_wr_stall_count),
        .axi_rd_stall_count  (axi_rd_stall_count)
    );

    fnic_axi_ram_256_model #(
        .ADDR_WIDTH          (AXI_ADDR_WIDTH),
        .ID_WIDTH            (AXI_ID_WIDTH),
        .DATA_WIDTH          (256),
        .MEM_ADDR_WIDTH      (FIFO_PTR_WIDTH),
        .READ_LATENCY        (24),
        .READ_LATENCY_JITTER (48),
        .AW_STALL_PERCENT    (8),
        .W_STALL_PERCENT     (5),
        .AR_STALL_PERCENT    (10),
        .R_STALL_PERCENT     (12)
    ) ram (
        .clk                 (clk),
        .rst                 (rst),
        .s_axi_awid          (m_axi_awid),
        .s_axi_awaddr        (m_axi_awaddr),
        .s_axi_awlen         (m_axi_awlen),
        .s_axi_awsize        (m_axi_awsize),
        .s_axi_awburst       (m_axi_awburst),
        .s_axi_awvalid       (m_axi_awvalid),
        .s_axi_awready       (m_axi_awready),
        .s_axi_wdata         (m_axi_wdata),
        .s_axi_wstrb         (m_axi_wstrb),
        .s_axi_wlast         (m_axi_wlast),
        .s_axi_wvalid        (m_axi_wvalid),
        .s_axi_wready        (m_axi_wready),
        .s_axi_bid           (m_axi_bid),
        .s_axi_bresp         (m_axi_bresp),
        .s_axi_bvalid        (m_axi_bvalid),
        .s_axi_bready        (m_axi_bready),
        .s_axi_arid          (m_axi_arid),
        .s_axi_araddr        (m_axi_araddr),
        .s_axi_arlen         (m_axi_arlen),
        .s_axi_arsize        (m_axi_arsize),
        .s_axi_arburst       (m_axi_arburst),
        .s_axi_arvalid       (m_axi_arvalid),
        .s_axi_arready       (m_axi_arready),
        .s_axi_rid           (m_axi_rid),
        .s_axi_rdata         (m_axi_rdata),
        .s_axi_rresp         (m_axi_rresp),
        .s_axi_rlast         (m_axi_rlast),
        .s_axi_rvalid        (m_axi_rvalid),
        .s_axi_rready        (m_axi_rready)
    );

    initial begin
        if (!$value$plusargs("TOTAL_BYTES=%d", total_bytes))
            total_bytes = 4 * 1024 * 1024;
        if (!$value$plusargs("PACKET_BYTES=%d", packet_bytes))
            packet_bytes = 32768;

        total_frames = (total_bytes + packet_bytes - 1) / packet_bytes;
        $display("DDR FIFO long jitter test: TOTAL_BYTES=%0d PACKET_BYTES=%0d FRAMES=%0d",
                 total_bytes, packet_bytes, total_frames);

        repeat (20) @(posedge clk);
        rst <= 1'b0;
        enable <= 1'b1;
        repeat (8) @(posedge clk);

        fork
            begin
                send_frames(total_frames, packet_bytes);
                s_axis_tvalid <= 1'b0;
                s_axis_tdata <= 256'd0;
            end
            begin
                wait_for_rx_done(total_frames);
            end
        join

        if (wr_frame_count !== total_frames[31:0] || rd_frame_count !== total_frames[31:0])
            fail("frame counters mismatch");
        if (drop_frame_count !== 32'd0 || overflow_count !== 32'd0)
            fail("unexpected drop or overflow");
        if (bad_magic_count !== 32'd0 || bad_length_count !== 32'd0)
            fail("unexpected input protocol error");
        if (axi_wr_error_count !== 32'd0 || axi_rd_error_count !== 32'd0)
            fail("unexpected AXI error");
        if (rx_beats !== tx_beats)
            fail("beat count mismatch");

        $display("PASS DDR FIFO long jitter: frames=%0d bytes=%0d beats=%0d used_peak=%0d wr_stall=%0d rd_stall=%0d underflow=%0d",
                 rx_frames, total_bytes, rx_beats, used_peak_beats,
                 axi_wr_stall_count, axi_rd_stall_count, underflow_count);
        $finish;
    end

    always @(posedge clk) begin
        if (rst)
            m_axis_tready <= 1'b0;
        else
            m_axis_tready <= (($random % 13) != 0);
    end

    always @(posedge clk) begin
        if (!rst && m_axis_tvalid && m_axis_tready) begin
            check_rx_beat(m_axis_tdata);
            rx_beats <= rx_beats + 1;
        end
    end

    task send_frames;
        input integer frames;
        input integer length;
        integer frame;
        integer beat;
        integer beats;
        integer sent;
        begin
            beats = (length + 31) / 32;
            for (frame = 0; frame < frames; frame = frame + 1) begin
                s_axis_tvalid <= 1'b1;
                for (beat = 0; beat < beats; beat = beat + 1) begin
                    s_axis_tdata <= make_beat(frame[15:0], length[23:0], beat);
                    sent = 0;
                    while (!sent) begin
                        @(posedge clk);
                        if (s_axis_tready)
                            sent = 1;
                    end
                    tx_beats = tx_beats + 1;
                end
                tx_frames = tx_frames + 1;
                s_axis_tvalid <= 1'b0;
                @(posedge clk);
            end
        end
    endtask

    task wait_for_rx_done;
        input integer expected_frames;
        begin
            idle_cycles = 0;
            timeout_cycles = 0;
            while ((rx_frames < expected_frames) || (idle_cycles < 400)) begin
                @(posedge clk);
                timeout_cycles = timeout_cycles + 1;
                if ((timeout_cycles % 250000) == 0)
                    $display("progress: tx_frames=%0d rx_frames=%0d used=%0d free=%0d wr_stall=%0d rd_stall=%0d",
                             tx_frames, rx_frames, used_beats, free_beats,
                             axi_wr_stall_count, axi_rd_stall_count);
                if (m_axis_tvalid && m_axis_tready)
                    idle_cycles = 0;
                else if (rx_frames >= expected_frames)
                    idle_cycles = idle_cycles + 1;
                if (timeout_cycles > 20000000)
                    fail("timeout waiting for output frames");
            end
        end
    endtask

    task check_rx_beat;
        input [255:0] beat;
        reg [15:0] seq;
        reg [23:0] length;
        reg [255:0] expected;
        begin
            if (cur_rx_beat_idx == 0) begin
                if (beat[63:48] !== 16'h5503)
                    fail("bad output magic");
                seq = beat[47:32];
                length = beat[23:0];
                cur_rx_seq = seq;
                cur_rx_frame_beats = (length + 31) / 32;
                if (seq !== rx_frames[15:0]) begin
                    $display("sequence detail: expected_seq=%0d actual_seq=%0d length=%0d rx_beats=%0d",
                             rx_frames[15:0], seq, length, rx_beats);
                    $display("dut detail: wr_ptr=%0d rd_ptr=%0d used=%0d reserved=%0d wr_state=%0d rd_state=%0d wr_burst=%0d rd_burst=%0d wr_idx=%0d rd_idx=%0d",
                             dut.wr_ptr, dut.rd_ptr, dut.used_beats_r, dut.reserved_beats_r,
                             dut.wr_state, dut.rd_state, dut.wr_burst_beats, dut.rd_burst_beats,
                             dut.wr_beat_index, dut.rd_beat_index);
                    $display("fifo detail: wr_occ=%0d rd_occ=%0d wr_start=%0d rd_start=%0d wr_cand=%0d rd_cand=%0d",
                             dut.wr_fifo_occupancy, dut.rd_fifo_occupancy,
                             dut.wr_start_valid_r, dut.rd_start_valid_r,
                             dut.wr_candidate_beats_9, dut.rd_candidate_beats_9);
                    fail("bad output sequence");
                end
                rx_frames <= rx_frames + 1;
            end

            expected = make_beat(cur_rx_seq[15:0], packet_bytes[23:0], cur_rx_beat_idx);
            if (beat !== expected) begin
                $display("mismatch detail: seq=%0d beat_idx=%0d frame_beats=%0d rx_frames=%0d rx_beats=%0d",
                         cur_rx_seq, cur_rx_beat_idx, cur_rx_frame_beats, rx_frames, rx_beats);
                $display("actual  = %064x", beat);
                $display("expected= %064x", expected);
                fail("output beat data mismatch");
            end

            if (cur_rx_beat_idx == (cur_rx_frame_beats - 1))
                cur_rx_beat_idx <= 0;
            else
                cur_rx_beat_idx <= cur_rx_beat_idx + 1;
        end
    endtask

    function [255:0] make_beat;
        input [15:0] seq;
        input [23:0] length;
        input integer beat_idx;
        integer lane;
        reg [255:0] value;
        begin
            value = 256'd0;
            value[63:0] = {16'h5503, seq, 8'h2a, length};
            value[127:64] = {32'h2026_0521, seq, beat_idx[15:0]};
            for (lane = 16; lane < 32; lane = lane + 1)
                value[lane*8 +: 8] = seq[7:0] + beat_idx[7:0] + lane[7:0];
            if (beat_idx != 0) begin
                for (lane = 0; lane < 32; lane = lane + 1)
                    value[lane*8 +: 8] = seq[7:0] ^ beat_idx[7:0] ^ lane[7:0];
            end
            make_beat = value;
        end
    endfunction

    task fail;
        input [8*96-1:0] msg;
        begin
            $display("FAIL: %0s at time %0t", msg, $time);
            $display("state: tx_frames=%0d rx_frames=%0d tx_beats=%0d rx_beats=%0d used=%0d free=%0d wr_err=%0d rd_err=%0d",
                     tx_frames, rx_frames, tx_beats, rx_beats,
                     used_beats, free_beats, axi_wr_error_count, axi_rd_error_count);
            $finish;
        end
    endtask

endmodule

`default_nettype wire
