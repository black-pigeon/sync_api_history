`timescale 1ns/1ps
`default_nettype none

module tb_fnic_rx_ddr_deep_fifo_bridge_256_evt;
    localparam AXI_ADDR_WIDTH = 32;
    localparam AXI_ID_WIDTH = 4;
    localparam DDR_PTR_WIDTH = 18;
    localparam RAW_FIFO_ADDR_WIDTH = 12;
    localparam OUT_FIFO_ADDR_WIDTH = 8;
    localparam PACKET_BYTES = 4096;
    localparam BEATS_PER_PACKET = PACKET_BYTES / 32;
    localparam TOTAL_FRAMES = 96;
    localparam READ_START_FRAME = 48;
    localparam AURORA_MAGIC_RX_DATA = 16'h5603;
    localparam XDMA_MAGIC_RX_DATA = 16'h5503;
    localparam TEST_SID = 8'h5a;

    reg clk = 1'b0;
    reg rst = 1'b1;
    reg enable = 1'b0;
    reg channel_up = 1'b0;
    reg ddr_init_done = 1'b0;

    reg [255:0] aurora_rx_tdata = 256'd0;
    reg         aurora_rx_tvalid = 1'b0;

    wire [255:0] m_axis_tdata;
    wire [31:0]  m_axis_tkeep;
    wire         m_axis_tlast;
    wire         m_axis_tvalid;
    reg          m_axis_tready = 1'b0;

    wire [AXI_ID_WIDTH-1:0]   awid;
    wire [AXI_ADDR_WIDTH-1:0] awaddr;
    wire [7:0]                awlen;
    wire [2:0]                awsize;
    wire [1:0]                awburst;
    wire                      awvalid;
    wire                      awready;
    wire [255:0]              wdata;
    wire [31:0]               wstrb;
    wire                      wlast;
    wire                      wvalid;
    wire                      wready;
    wire [AXI_ID_WIDTH-1:0]   bid;
    wire [1:0]                bresp;
    wire                      bvalid;
    wire                      bready;
    wire [AXI_ID_WIDTH-1:0]   arid;
    wire [AXI_ADDR_WIDTH-1:0] araddr;
    wire [7:0]                arlen;
    wire [2:0]                arsize;
    wire [1:0]                arburst;
    wire                      arvalid;
    wire                      arready;
    wire [AXI_ID_WIDTH-1:0]   rid;
    wire [255:0]              rdata;
    wire [1:0]                rresp;
    wire                      rlast;
    wire                      rvalid;
    wire                      rready;

    wire [15:0] aurora_raw_fifo_wr_occupancy;
    wire [15:0] aurora_raw_fifo_rd_occupancy;
    wire [15:0] xdma_out_fifo_wr_occupancy;
    wire [15:0] xdma_out_fifo_rd_occupancy;
    wire [31:0] aurora_rx_frame_count;
    wire [31:0] aurora_rx_beat_count;
    wire [31:0] aurora_rx_bad_magic_count;
    wire [31:0] aurora_rx_bad_length_count;
    wire [31:0] aurora_rx_seq_jump_count;
    wire [31:0] aurora_rx_overflow_count;
    wire [31:0] aurora_rx_drop_frame_count;
    wire [31:0] ddr_fifo_used_beats;
    wire [31:0] ddr_fifo_free_beats;
    wire [31:0] ddr_fifo_used_peak_beats;
    wire [31:0] ddr_fifo_wr_frame_count;
    wire [31:0] ddr_fifo_rd_frame_count;
    wire [31:0] ddr_fifo_drop_frame_count;
    wire [31:0] ddr_fifo_overflow_count;
    wire [31:0] ddr_fifo_bad_magic_count;
    wire [31:0] ddr_fifo_bad_length_count;
    wire [31:0] ddr_fifo_underflow_count;
    wire [31:0] ddr_fifo_axi_wr_error_count;
    wire [31:0] ddr_fifo_axi_rd_error_count;
    wire [31:0] ddr_fifo_axi_wr_stall_count;
    wire [31:0] ddr_fifo_axi_rd_stall_count;
    wire [31:0] xdma_rx_frame_count;
    wire [31:0] xdma_rx_beat_count;
    wire [31:0] xdma_rx_bad_magic_count;
    wire [31:0] xdma_rx_bad_length_count;
    wire [31:0] xdma_rx_backpressure_count;
    wire        rx_bridge_empty;
    wire [19:0] debug_status;

    integer tx_frame = 0;
    integer rx_frame = 0;
    integer rx_beat = 0;
    integer errors = 0;
    integer cycles = 0;
    reg read_enable = 1'b0;

    always #2.5 clk = ~clk;

    fnic_rx_ddr_deep_fifo_bridge_256 #(
        .RAW_FIFO_ADDR_WIDTH (RAW_FIFO_ADDR_WIDTH),
        .OUT_FIFO_ADDR_WIDTH (OUT_FIFO_ADDR_WIDTH),
        .DDR_FIFO_PTR_WIDTH  (DDR_PTR_WIDTH),
        .AXI_ADDR_WIDTH      (AXI_ADDR_WIDTH),
        .AXI_ID_WIDTH        (AXI_ID_WIDTH)
    ) dut (
        .aurora_clk                    (clk),
        .aurora_rst                    (rst),
        .aurora_enable                 (enable),
        .aurora_channel_up             (channel_up),
        .aurora_rx_tdata               (aurora_rx_tdata),
        .aurora_rx_tvalid              (aurora_rx_tvalid),
        .aurora_expected_length        (PACKET_BYTES[23:0]),
        .ddr_clk                       (clk),
        .ddr_rst                       (rst),
        .ddr_enable                    (enable),
        .ddr_init_done                 (ddr_init_done),
        .ddr_debug_inputs              (8'd0),
        .xdma_clk                      (clk),
        .xdma_rst                      (rst),
        .xdma_enable                   (enable),
        .m_axis_tdata                  (m_axis_tdata),
        .m_axis_tkeep                  (m_axis_tkeep),
        .m_axis_tlast                  (m_axis_tlast),
        .m_axis_tvalid                 (m_axis_tvalid),
        .m_axis_tready                 (m_axis_tready),
        .m_axi_awid                    (awid),
        .m_axi_awaddr                  (awaddr),
        .m_axi_awlen                   (awlen),
        .m_axi_awsize                  (awsize),
        .m_axi_awburst                 (awburst),
        .m_axi_awvalid                 (awvalid),
        .m_axi_awready                 (awready),
        .m_axi_wdata                   (wdata),
        .m_axi_wstrb                   (wstrb),
        .m_axi_wlast                   (wlast),
        .m_axi_wvalid                  (wvalid),
        .m_axi_wready                  (wready),
        .m_axi_bid                     (bid),
        .m_axi_bresp                   (bresp),
        .m_axi_bvalid                  (bvalid),
        .m_axi_bready                  (bready),
        .m_axi_arid                    (arid),
        .m_axi_araddr                  (araddr),
        .m_axi_arlen                   (arlen),
        .m_axi_arsize                  (arsize),
        .m_axi_arburst                 (arburst),
        .m_axi_arvalid                 (arvalid),
        .m_axi_arready                 (arready),
        .m_axi_rid                     (rid),
        .m_axi_rdata                   (rdata),
        .m_axi_rresp                   (rresp),
        .m_axi_rlast                   (rlast),
        .m_axi_rvalid                  (rvalid),
        .m_axi_rready                  (rready),
        .aurora_raw_fifo_wr_occupancy  (aurora_raw_fifo_wr_occupancy),
        .aurora_raw_fifo_rd_occupancy  (aurora_raw_fifo_rd_occupancy),
        .xdma_out_fifo_wr_occupancy    (xdma_out_fifo_wr_occupancy),
        .xdma_out_fifo_rd_occupancy    (xdma_out_fifo_rd_occupancy),
        .aurora_rx_frame_count         (aurora_rx_frame_count),
        .aurora_rx_beat_count          (aurora_rx_beat_count),
        .aurora_rx_bad_magic_count     (aurora_rx_bad_magic_count),
        .aurora_rx_bad_length_count    (aurora_rx_bad_length_count),
        .aurora_rx_seq_jump_count      (aurora_rx_seq_jump_count),
        .aurora_rx_overflow_count      (aurora_rx_overflow_count),
        .aurora_rx_drop_frame_count    (aurora_rx_drop_frame_count),
        .ddr_fifo_used_beats           (ddr_fifo_used_beats),
        .ddr_fifo_free_beats           (ddr_fifo_free_beats),
        .ddr_fifo_used_peak_beats      (ddr_fifo_used_peak_beats),
        .ddr_fifo_wr_frame_count       (ddr_fifo_wr_frame_count),
        .ddr_fifo_rd_frame_count       (ddr_fifo_rd_frame_count),
        .ddr_fifo_drop_frame_count     (ddr_fifo_drop_frame_count),
        .ddr_fifo_overflow_count       (ddr_fifo_overflow_count),
        .ddr_fifo_bad_magic_count      (ddr_fifo_bad_magic_count),
        .ddr_fifo_bad_length_count     (ddr_fifo_bad_length_count),
        .ddr_fifo_underflow_count      (ddr_fifo_underflow_count),
        .ddr_fifo_axi_wr_error_count   (ddr_fifo_axi_wr_error_count),
        .ddr_fifo_axi_rd_error_count   (ddr_fifo_axi_rd_error_count),
        .ddr_fifo_axi_wr_stall_count   (ddr_fifo_axi_wr_stall_count),
        .ddr_fifo_axi_rd_stall_count   (ddr_fifo_axi_rd_stall_count),
        .xdma_rx_frame_count           (xdma_rx_frame_count),
        .xdma_rx_beat_count            (xdma_rx_beat_count),
        .xdma_rx_bad_magic_count       (xdma_rx_bad_magic_count),
        .xdma_rx_bad_length_count      (xdma_rx_bad_length_count),
        .xdma_rx_backpressure_count    (xdma_rx_backpressure_count),
        .rx_bridge_empty               (rx_bridge_empty),
        .debug_status                  (debug_status)
    );

    fnic_axi_ram_256_model #(
        .ADDR_WIDTH          (AXI_ADDR_WIDTH),
        .ID_WIDTH            (AXI_ID_WIDTH),
        .DATA_WIDTH          (256),
        .MEM_ADDR_WIDTH      (DDR_PTR_WIDTH),
        .READ_LATENCY        (12),
        .READ_LATENCY_JITTER (8),
        .AW_STALL_PERCENT    (2),
        .W_STALL_PERCENT     (2),
        .AR_STALL_PERCENT    (2),
        .R_STALL_PERCENT     (2)
    ) ram (
        .clk                 (clk),
        .rst                 (rst),
        .s_axi_awid          (awid),
        .s_axi_awaddr        (awaddr),
        .s_axi_awlen         (awlen),
        .s_axi_awsize        (awsize),
        .s_axi_awburst       (awburst),
        .s_axi_awvalid       (awvalid),
        .s_axi_awready       (awready),
        .s_axi_wdata         (wdata),
        .s_axi_wstrb         (wstrb),
        .s_axi_wlast         (wlast),
        .s_axi_wvalid        (wvalid),
        .s_axi_wready        (wready),
        .s_axi_bid           (bid),
        .s_axi_bresp         (bresp),
        .s_axi_bvalid        (bvalid),
        .s_axi_bready        (bready),
        .s_axi_arid          (arid),
        .s_axi_araddr        (araddr),
        .s_axi_arlen         (arlen),
        .s_axi_arsize        (arsize),
        .s_axi_arburst       (arburst),
        .s_axi_arvalid       (arvalid),
        .s_axi_arready       (arready),
        .s_axi_rid           (rid),
        .s_axi_rdata         (rdata),
        .s_axi_rresp         (rresp),
        .s_axi_rlast         (rlast),
        .s_axi_rvalid        (rvalid),
        .s_axi_rready        (rready)
    );

    initial begin
        repeat (20) @(posedge clk);
        rst <= 1'b0;
        enable <= 1'b1;
        channel_up <= 1'b1;
        ddr_init_done <= 1'b1;
        repeat (20) @(posedge clk);

        for (tx_frame = 0; tx_frame < TOTAL_FRAMES; tx_frame = tx_frame + 1) begin
            send_frame(tx_frame[15:0]);
            if (tx_frame == READ_START_FRAME)
                read_enable <= 1'b1;
        end

        aurora_rx_tvalid <= 1'b0;
        aurora_rx_tdata <= 256'd0;
        read_enable <= 1'b1;
    end

    always @(posedge clk) begin
        cycles <= cycles + 1;
        if (rst)
            m_axis_tready <= 1'b0;
        else
            m_axis_tready <= read_enable && (($random % 17) != 0);

        if (!rst && (cycles > 3000000)) begin
            $display("FAIL: timeout rx_frames=%0d rx_beat=%0d aurora=%0d xdma=%0d ddr_wr=%0d ddr_rd=%0d used=%0d peak=%0d drops=%0d overflows=%0d mvalid=%0b mready=%0b mlast=%0b tkeep=%08x out_wr=%0d out_rd=%0d",
                     rx_frame, rx_beat, aurora_rx_frame_count, xdma_rx_frame_count,
                     ddr_fifo_wr_frame_count, ddr_fifo_rd_frame_count,
                     ddr_fifo_used_beats, ddr_fifo_used_peak_beats,
                     aurora_rx_drop_frame_count, ddr_fifo_overflow_count,
                     m_axis_tvalid, m_axis_tready, m_axis_tlast,
                     m_axis_tkeep, xdma_out_fifo_wr_occupancy,
                     xdma_out_fifo_rd_occupancy);
            $finish;
        end
    end

    always @(posedge clk) begin
        if (!rst && m_axis_tvalid && m_axis_tready)
            check_rx_beat(m_axis_tdata, m_axis_tkeep, m_axis_tlast);

        if (!rst && (rx_frame == TOTAL_FRAMES)) begin
            if ((errors == 0) &&
                (aurora_rx_frame_count == TOTAL_FRAMES[31:0]) &&
                (xdma_rx_frame_count == TOTAL_FRAMES[31:0]) &&
                (ddr_fifo_wr_frame_count == TOTAL_FRAMES[31:0]) &&
                (ddr_fifo_rd_frame_count == TOTAL_FRAMES[31:0]) &&
                (aurora_rx_bad_magic_count == 32'd0) &&
                (aurora_rx_bad_length_count == 32'd0) &&
                (aurora_rx_seq_jump_count == 32'd0) &&
                (aurora_rx_drop_frame_count == 32'd0) &&
                (ddr_fifo_overflow_count == 32'd0) &&
                (ddr_fifo_axi_wr_error_count == 32'd0) &&
                (ddr_fifo_axi_rd_error_count == 32'd0) &&
                (ddr_fifo_used_peak_beats >= 32'd128)) begin
                $display("PASS: bridge frames=%0d beats=%0d ddr_wr_frames=%0d ddr_rd_frames=%0d used_peak=%0d backpressure=%0d wr_stall=%0d rd_stall=%0d",
                         rx_frame, xdma_rx_beat_count,
                         ddr_fifo_wr_frame_count, ddr_fifo_rd_frame_count,
                         ddr_fifo_used_peak_beats, xdma_rx_backpressure_count,
                         ddr_fifo_axi_wr_stall_count, ddr_fifo_axi_rd_stall_count);
            end else begin
                $display("FAIL: errors=%0d rx=%0d aurora=%0d xdma=%0d ddr_wr=%0d ddr_rd=%0d bad_magic=%0d bad_len=%0d drops=%0d overflows=%0d wrerr=%0d rderr=%0d peak=%0d",
                         errors, rx_frame, aurora_rx_frame_count,
                         xdma_rx_frame_count, ddr_fifo_wr_frame_count,
                         ddr_fifo_rd_frame_count, aurora_rx_bad_magic_count,
                         aurora_rx_bad_length_count, aurora_rx_drop_frame_count,
                         ddr_fifo_overflow_count, ddr_fifo_axi_wr_error_count,
                         ddr_fifo_axi_rd_error_count, ddr_fifo_used_peak_beats);
            end
            $finish;
        end
    end

    task send_frame;
        input [15:0] seq;
        integer beat;
        begin
            for (beat = 0; beat < BEATS_PER_PACKET; beat = beat + 1) begin
                aurora_rx_tdata <= (beat == 0) ? make_header_word(seq) :
                                   make_payload_word(seq, beat[15:0]);
                aurora_rx_tvalid <= 1'b1;
                @(posedge clk);
            end
            aurora_rx_tvalid <= 1'b0;
            aurora_rx_tdata <= 256'd0;
            @(posedge clk);
        end
    endtask

    task check_rx_beat;
        input [255:0] data;
        input [31:0] keep;
        input        last;
        integer i;
        reg [31:0] expected;
        begin
            if (rx_beat == 0) begin
                if (data[63:48] != XDMA_MAGIC_RX_DATA)
                    fail("bad output magic");
                if (data[47:32] != rx_frame[15:0])
                    fail("bad output seq");
                if (data[31:24] != TEST_SID)
                    fail("bad output sid");
                if (data[23:0] != PACKET_BYTES[23:0])
                    fail("bad output length");
                for (i = 0; i < 4; i = i + 1) begin
                    expected = {rx_frame[15:0], 16'd0} + i[31:0];
                    if (data[128 + i*32 +: 32] != expected)
                        fail("bad first beat payload");
                end
            end else begin
                for (i = 0; i < 8; i = i + 1) begin
                    expected = {rx_frame[15:0], rx_beat[15:0]} + i[31:0];
                    if (data[i*32 +: 32] != expected)
                        fail("bad payload");
                end
            end

            if (keep != 32'hffff_ffff)
                fail("bad tkeep");
            if (last != (rx_beat == (BEATS_PER_PACKET - 1)))
                fail("bad tlast");

            if (rx_beat == (BEATS_PER_PACKET - 1)) begin
                rx_beat <= 0;
                rx_frame <= rx_frame + 1;
            end else begin
                rx_beat <= rx_beat + 1;
            end
        end
    endtask

    task fail;
        input [8*64-1:0] msg;
        begin
            errors = errors + 1;
            $display("FAIL: %0s at t=%0t frame=%0d beat=%0d", msg, $time, rx_frame, rx_beat);
        end
    endtask

    function [255:0] make_header_word;
        input [15:0] seq;
        begin
            make_header_word = 256'd0;
            make_header_word[63:48] = AURORA_MAGIC_RX_DATA;
            make_header_word[47:32] = seq;
            make_header_word[31:24] = TEST_SID;
            make_header_word[23:0] = PACKET_BYTES[23:0];
            make_header_word[127:64] = {48'd0, seq};
            make_header_word[159:128] = {seq, 16'd0};
            make_header_word[191:160] = {seq, 16'd1};
            make_header_word[223:192] = {seq, 16'd2};
            make_header_word[255:224] = {seq, 16'd3};
        end
    endfunction

    function [255:0] make_payload_word;
        input [15:0] seq;
        input [15:0] beat;
        integer i;
        begin
            make_payload_word = 256'd0;
            for (i = 0; i < 8; i = i + 1)
                make_payload_word[i*32 +: 32] = {seq, beat} + i[31:0];
        end
    endfunction

endmodule

module ila_1(
    input wire clk,
    input wire [511:0] probe0
);
endmodule

`default_nettype wire
