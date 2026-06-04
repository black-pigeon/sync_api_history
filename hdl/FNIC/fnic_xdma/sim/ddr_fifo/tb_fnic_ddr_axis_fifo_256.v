`timescale 1ns/1ps
`default_nettype none

module tb_fnic_ddr_axis_fifo_256;

    localparam AXI_ADDR_WIDTH = 32;
    localparam AXI_ID_WIDTH = 4;
    localparam FIFO_PTR_WIDTH = 15;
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
        .ADDR_WIDTH     (AXI_ADDR_WIDTH),
        .ID_WIDTH       (AXI_ID_WIDTH),
        .DATA_WIDTH     (256),
        .MEM_ADDR_WIDTH (FIFO_PTR_WIDTH),
        .READ_LATENCY   (11)
    ) ram (
        .clk            (clk),
        .rst            (rst),
        .s_axi_awid     (m_axi_awid),
        .s_axi_awaddr   (m_axi_awaddr),
        .s_axi_awlen    (m_axi_awlen),
        .s_axi_awsize   (m_axi_awsize),
        .s_axi_awburst  (m_axi_awburst),
        .s_axi_awvalid  (m_axi_awvalid),
        .s_axi_awready  (m_axi_awready),
        .s_axi_wdata    (m_axi_wdata),
        .s_axi_wstrb    (m_axi_wstrb),
        .s_axi_wlast    (m_axi_wlast),
        .s_axi_wvalid   (m_axi_wvalid),
        .s_axi_wready   (m_axi_wready),
        .s_axi_bid      (m_axi_bid),
        .s_axi_bresp    (m_axi_bresp),
        .s_axi_bvalid   (m_axi_bvalid),
        .s_axi_bready   (m_axi_bready),
        .s_axi_arid     (m_axi_arid),
        .s_axi_araddr   (m_axi_araddr),
        .s_axi_arlen    (m_axi_arlen),
        .s_axi_arsize   (m_axi_arsize),
        .s_axi_arburst  (m_axi_arburst),
        .s_axi_arvalid  (m_axi_arvalid),
        .s_axi_arready  (m_axi_arready),
        .s_axi_rid      (m_axi_rid),
        .s_axi_rdata    (m_axi_rdata),
        .s_axi_rresp    (m_axi_rresp),
        .s_axi_rlast    (m_axi_rlast),
        .s_axi_rvalid   (m_axi_rvalid),
        .s_axi_rready   (m_axi_rready)
    );

    initial begin
        repeat (20) @(posedge clk);
        rst <= 1'b0;
        enable <= 1'b1;
        repeat (8) @(posedge clk);

        send_frame(16'h0000, 24'd1024);
        send_frame(16'h0001, 24'd4096);
        send_frame(16'h0002, 24'd32768);
        send_frame(16'h0003, 24'd1056);
        send_frame(16'h0004, 24'd8192);

        s_axis_tvalid <= 1'b0;
        s_axis_tdata <= 256'd0;

        wait_for_rx_done(5);

        if (wr_frame_count !== 32'd5 || rd_frame_count !== 32'd5)
            fail("frame counters mismatch");
        if (drop_frame_count !== 32'd0 || overflow_count !== 32'd0)
            fail("unexpected drop or overflow");
        if (bad_magic_count !== 32'd0 || bad_length_count !== 32'd0)
            fail("unexpected input protocol error");
        if (axi_wr_error_count !== 32'd0 || axi_rd_error_count !== 32'd0)
            fail("unexpected AXI error");
        if (rx_beats !== tx_beats)
            fail("beat count mismatch");

        $display("PASS: frames=%0d beats=%0d used_peak=%0d wr_stall=%0d rd_stall=%0d",
                 rx_frames, rx_beats, used_peak_beats,
                 axi_wr_stall_count, axi_rd_stall_count);
        $finish;
    end

    always @(posedge clk) begin
        if (rst) begin
            m_axis_tready <= 1'b0;
        end else begin
            m_axis_tready <= (($random % 11) != 0);
        end
    end

    always @(posedge clk) begin
        if (!rst && m_axis_tvalid && m_axis_tready) begin
            check_rx_beat(m_axis_tdata);
            rx_beats <= rx_beats + 1;
        end
    end

    task send_frame;
        input [15:0] seq;
        input [23:0] length;
        integer beats;
        integer i;
        integer sent;
        begin
            beats = (length + 31) / 32;
            s_axis_tvalid <= 1'b1;
            for (i = 0; i < beats; i = i + 1) begin
                s_axis_tdata <= make_beat(seq, length, i);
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
    endtask

    task wait_for_rx_done;
        input integer expected_frames;
        begin
            idle_cycles = 0;
            timeout_cycles = 0;
            while ((rx_frames < expected_frames) || (idle_cycles < 200)) begin
                @(posedge clk);
                timeout_cycles = timeout_cycles + 1;
                if (m_axis_tvalid && m_axis_tready)
                    idle_cycles = 0;
                else if (rx_frames >= expected_frames)
                    idle_cycles = idle_cycles + 1;
                if (timeout_cycles > 200000)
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
                if (seq !== rx_frames[15:0])
                    fail("bad output sequence");
                rx_frames <= rx_frames + 1;
            end

            expected = make_beat(cur_rx_seq[15:0], beat[23:0], cur_rx_beat_idx);
            if (cur_rx_beat_idx != 0)
                expected = make_beat(cur_rx_seq[15:0],
                                     frame_length_from_seq(cur_rx_seq[15:0]),
                                     cur_rx_beat_idx);

            if (beat !== expected)
                fail("output beat data mismatch");

            if (cur_rx_beat_idx == (cur_rx_frame_beats - 1))
                cur_rx_beat_idx <= 0;
            else
                cur_rx_beat_idx <= cur_rx_beat_idx + 1;
        end
    endtask

    function [23:0] frame_length_from_seq;
        input [15:0] seq;
        begin
            case (seq)
            16'h0000: frame_length_from_seq = 24'd1024;
            16'h0001: frame_length_from_seq = 24'd4096;
            16'h0002: frame_length_from_seq = 24'd32768;
            16'h0003: frame_length_from_seq = 24'd1056;
            16'h0004: frame_length_from_seq = 24'd8192;
            default:  frame_length_from_seq = 24'd0;
            endcase
        end
    endfunction

    function [255:0] make_beat;
        input [15:0] seq;
        input [23:0] length;
        input integer beat_idx;
        integer lane;
        reg [255:0] value;
        begin
            value = 256'd0;
            value[63:0] = {16'h5503, seq, 8'h2a, length};
            value[127:64] = {32'h1234_0000, seq, beat_idx[15:0]};
            for (lane = 16; lane < 32; lane = lane + 1) begin
                value[lane*8 +: 8] = seq[7:0] + beat_idx[7:0] + lane[7:0];
            end
            if (beat_idx != 0) begin
                for (lane = 0; lane < 32; lane = lane + 1) begin
                    value[lane*8 +: 8] = seq[7:0] ^ beat_idx[7:0] ^ lane[7:0];
                end
            end
            make_beat = value;
        end
    endfunction

    task fail;
        input [8*80-1:0] msg;
        begin
            $display("FAIL: %0s at time %0t", msg, $time);
            $display("state: tx_frames=%0d rx_frames=%0d tx_beats=%0d rx_beats=%0d used=%0d free=%0d",
                     tx_frames, rx_frames, tx_beats, rx_beats, used_beats, free_beats);
            $finish;
        end
    endtask

endmodule

`default_nettype wire
