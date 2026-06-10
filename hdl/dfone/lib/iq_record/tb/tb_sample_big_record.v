`timescale 1ns / 1ps
`default_nettype none

module tb_sample_big_record;
    localparam integer BYTES_PER_BEAT = 16;
    localparam [31:0]  DMA_BLOCK_SIZE = 32'd64;
    localparam [63:0]  RECORD_BYTES   = 64'd256;

    reg                 radio_clk = 1'b0;
    reg                 bus_clk = 1'b0;
    reg                 rst = 1'b1;
    reg signed [15:0]   ch0_adc_i = 16'sd0;
    reg signed [15:0]   ch0_adc_q = 16'sd100;
    reg signed [15:0]   ch2_adc_i = 16'sd200;
    reg signed [15:0]   ch2_adc_q = 16'sd300;
    reg signed [15:0]   ch4_adc_i = 16'sd400;
    reg signed [15:0]   ch4_adc_q = 16'sd500;
    reg signed [15:0]   ch6_adc_i = 16'sd600;
    reg signed [15:0]   ch6_adc_q = 16'sd700;
    reg                 ssd_exist = 1'b0;
    reg         [3:0]   record_enable_chan = 4'hf;
    reg         [63:0]  record_byte_len = RECORD_BYTES;
    reg                 record_start = 1'b0;
    wire                record_done;
    reg         [31:0]  dma_block_size = DMA_BLOCK_SIZE;

    wire                led;
    wire                perstn;
    wire                ssd_en;
    reg                 pcie_sys_clk_p = 1'b0;
    reg                 pcie_sys_clk_n = 1'b1;
    reg                 pcie_sys_rst_n = 1'b1;
    wire        [3:0]   pci_exp_txp;
    wire        [3:0]   pci_exp_txn;
    reg         [3:0]   pci_exp_rxp = 4'd0;
    reg         [3:0]   pci_exp_rxn = 4'd0;

    wire [0:0]          m_axi_awid;
    wire [31:0]         m_axi_awaddr;
    wire [7:0]          m_axi_awlen;
    wire [2:0]          m_axi_awsize;
    wire [1:0]          m_axi_awburst;
    wire                m_axi_awlock;
    wire [3:0]          m_axi_awcache;
    wire [2:0]          m_axi_awprot;
    wire [3:0]          m_axi_awqos;
    wire [0:0]          m_axi_awuser;
    wire                m_axi_awvalid;
    reg                 m_axi_awready = 1'b1;
    wire [127:0]        m_axi_wdata;
    wire [15:0]         m_axi_wstrb;
    wire                m_axi_wlast;
    wire [0:0]          m_axi_wuser;
    wire                m_axi_wvalid;
    reg                 m_axi_wready = 1'b1;
    reg  [0:0]          m_axi_bid = 1'b0;
    reg  [1:0]          m_axi_bresp = 2'b00;
    reg  [0:0]          m_axi_buser = 1'b0;
    reg                 m_axi_bvalid = 1'b0;
    wire                m_axi_bready;
    wire [0:0]          m_axi_arid;
    wire [31:0]         m_axi_araddr;
    wire [7:0]          m_axi_arlen;
    wire [2:0]          m_axi_arsize;
    wire [1:0]          m_axi_arburst;
    wire                m_axi_arlock;
    wire [3:0]          m_axi_arcache;
    wire [2:0]          m_axi_arprot;
    wire [3:0]          m_axi_arqos;
    wire [0:0]          m_axi_aruser;
    wire                m_axi_arvalid;
    reg                 m_axi_arready = 1'b1;
    reg  [0:0]          m_axi_rid = 1'b0;
    reg  [127:0]        m_axi_rdata = 128'd0;
    reg  [1:0]          m_axi_rresp = 2'b00;
    reg                 m_axi_rlast = 1'b0;
    reg  [0:0]          m_axi_ruser = 1'b0;
    reg                 m_axi_rvalid = 1'b0;
    wire                m_axi_rready;

    reg                 dma_tready = 1'b1;
    wire                dma_tvalid;
    wire [127:0]        dma_tdata;
    wire [15:0]         dma_tkeep;
    wire                dma_tlast;

    integer             dma_beats;
    integer             tlast_count;
    integer             timeout_cycles;
    integer             expected_beats;
    integer             expected_tlasts;

    always #5 radio_clk = ~radio_clk;
    always #4 bus_clk = ~bus_clk;
    always #5 pcie_sys_clk_p = ~pcie_sys_clk_p;
    always @* pcie_sys_clk_n = ~pcie_sys_clk_p;

    sample_big_record dut (
        .radio_clk(radio_clk),
        .rst(rst),
        .ch0_adc_i(ch0_adc_i),
        .ch0_adc_q(ch0_adc_q),
        .ch2_adc_i(ch2_adc_i),
        .ch2_adc_q(ch2_adc_q),
        .ch4_adc_i(ch4_adc_i),
        .ch4_adc_q(ch4_adc_q),
        .ch6_adc_i(ch6_adc_i),
        .ch6_adc_q(ch6_adc_q),
        .ssd_exist(ssd_exist),
        .record_enable_chan(record_enable_chan),
        .record_byte_len(record_byte_len),
        .record_start(record_start),
        .record_done(record_done),
        .dma_block_size(dma_block_size),
        .led(led),
        .perstn(perstn),
        .ssd_en(ssd_en),
        .pcie_sys_clk_p(pcie_sys_clk_p),
        .pcie_sys_clk_n(pcie_sys_clk_n),
        .pcie_sys_rst_n(pcie_sys_rst_n),
        .pci_exp_txp(pci_exp_txp),
        .pci_exp_txn(pci_exp_txn),
        .pci_exp_rxp(pci_exp_rxp),
        .pci_exp_rxn(pci_exp_rxn),
        .m_axi_awid(m_axi_awid),
        .m_axi_awaddr(m_axi_awaddr),
        .m_axi_awlen(m_axi_awlen),
        .m_axi_awsize(m_axi_awsize),
        .m_axi_awburst(m_axi_awburst),
        .m_axi_awlock(m_axi_awlock),
        .m_axi_awcache(m_axi_awcache),
        .m_axi_awprot(m_axi_awprot),
        .m_axi_awqos(m_axi_awqos),
        .m_axi_awuser(m_axi_awuser),
        .m_axi_awvalid(m_axi_awvalid),
        .m_axi_awready(m_axi_awready),
        .m_axi_wdata(m_axi_wdata),
        .m_axi_wstrb(m_axi_wstrb),
        .m_axi_wlast(m_axi_wlast),
        .m_axi_wuser(m_axi_wuser),
        .m_axi_wvalid(m_axi_wvalid),
        .m_axi_wready(m_axi_wready),
        .m_axi_bid(m_axi_bid),
        .m_axi_bresp(m_axi_bresp),
        .m_axi_buser(m_axi_buser),
        .m_axi_bvalid(m_axi_bvalid),
        .m_axi_bready(m_axi_bready),
        .m_axi_arid(m_axi_arid),
        .m_axi_araddr(m_axi_araddr),
        .m_axi_arlen(m_axi_arlen),
        .m_axi_arsize(m_axi_arsize),
        .m_axi_arburst(m_axi_arburst),
        .m_axi_arlock(m_axi_arlock),
        .m_axi_arcache(m_axi_arcache),
        .m_axi_arprot(m_axi_arprot),
        .m_axi_arqos(m_axi_arqos),
        .m_axi_aruser(m_axi_aruser),
        .m_axi_arvalid(m_axi_arvalid),
        .m_axi_arready(m_axi_arready),
        .m_axi_rid(m_axi_rid),
        .m_axi_rdata(m_axi_rdata),
        .m_axi_rresp(m_axi_rresp),
        .m_axi_rlast(m_axi_rlast),
        .m_axi_ruser(m_axi_ruser),
        .m_axi_rvalid(m_axi_rvalid),
        .m_axi_rready(m_axi_rready),
        .bus_clk(bus_clk),
        .dma_tready(dma_tready),
        .dma_tvalid(dma_tvalid),
        .dma_tdata(dma_tdata),
        .dma_tkeep(dma_tkeep),
        .dma_tlast(dma_tlast)
    );

    always @(posedge radio_clk) begin
        if (rst) begin
            ch0_adc_i <= 16'sd0;
            ch0_adc_q <= 16'sd100;
            ch2_adc_i <= 16'sd200;
            ch2_adc_q <= 16'sd300;
            ch4_adc_i <= 16'sd400;
            ch4_adc_q <= 16'sd500;
            ch6_adc_i <= 16'sd600;
            ch6_adc_q <= 16'sd700;
        end else begin
            ch0_adc_i <= ch0_adc_i + 16'sd1;
            ch0_adc_q <= ch0_adc_q + 16'sd1;
            ch2_adc_i <= ch2_adc_i + 16'sd1;
            ch2_adc_q <= ch2_adc_q + 16'sd1;
            ch4_adc_i <= ch4_adc_i + 16'sd1;
            ch4_adc_q <= ch4_adc_q + 16'sd1;
            ch6_adc_i <= ch6_adc_i + 16'sd1;
            ch6_adc_q <= ch6_adc_q + 16'sd1;
        end
    end

    always @(posedge bus_clk) begin
        if (rst) begin
            dma_beats <= 0;
            tlast_count <= 0;
        end else if (dma_tvalid && dma_tready) begin
            dma_beats <= dma_beats + 1;
            if (dma_tkeep !== 16'hffff) begin
                $display("ERROR: unexpected dma_tkeep=%h at beat %0d", dma_tkeep, dma_beats);
                $finish;
            end
            if (dma_tlast) begin
                tlast_count <= tlast_count + 1;
                if ((((dma_beats + 1) * BYTES_PER_BEAT) % DMA_BLOCK_SIZE) != 0) begin
                    $display("ERROR: premature dma_tlast at beat %0d", dma_beats);
                    $finish;
                end
            end
        end
    end

    task automatic pulse_record_start;
        begin
            @(posedge radio_clk);
            record_start = 1'b1;
            @(posedge radio_clk);
            record_start = 1'b0;
        end
    endtask

    task automatic run_case;
        input use_ssd;
        input [8*16-1:0] name;
        begin
            expected_beats = RECORD_BYTES / BYTES_PER_BEAT;
            expected_tlasts = RECORD_BYTES / DMA_BLOCK_SIZE;
            dma_beats = 0;
            tlast_count = 0;
            timeout_cycles = 0;
            ssd_exist = use_ssd;
            record_byte_len = RECORD_BYTES;
            dma_block_size = DMA_BLOCK_SIZE;

            repeat (20) @(posedge radio_clk);
            pulse_record_start();

            while (!record_done && timeout_cycles < 5000) begin
                @(posedge radio_clk);
                timeout_cycles = timeout_cycles + 1;
            end

            if (!record_done) begin
                $display("ERROR: %0s did not assert record_done", name);
                $finish;
            end

            timeout_cycles = 0;
            while (dma_beats < expected_beats && timeout_cycles < 10000) begin
                @(posedge bus_clk);
                timeout_cycles = timeout_cycles + 1;
            end

            repeat (20) @(posedge bus_clk);

            if (dma_beats != expected_beats) begin
                $display("ERROR: %0s dma_beats=%0d expected=%0d", name, dma_beats, expected_beats);
                $finish;
            end
            if (tlast_count != expected_tlasts) begin
                $display("ERROR: %0s tlast_count=%0d expected=%0d", name, tlast_count, expected_tlasts);
                $finish;
            end

            $display("PASS: %0s record_done=1 dma_beats=%0d tlast_count=%0d", name, dma_beats, tlast_count);
        end
    endtask

    initial begin
        repeat (20) @(posedge radio_clk);
        rst = 1'b0;
        repeat (50) @(posedge radio_clk);

        run_case(1'b0, "DDR path");
        run_case(1'b1, "SSD path");

        $display("PASS: sample_big_record main function simulation completed");
        $finish;
    end
endmodule

module util_cpack2_0 (
    input  wire         clk,
    input  wire         reset,
    input  wire         enable_0,
    input  wire         enable_1,
    input  wire         enable_2,
    input  wire         enable_3,
    input  wire         fifo_wr_en,
    output wire         fifo_wr_overflow,
    input  wire [31:0]  fifo_wr_data_0,
    input  wire [31:0]  fifo_wr_data_1,
    input  wire [31:0]  fifo_wr_data_2,
    input  wire [31:0]  fifo_wr_data_3,
    output reg          packed_fifo_wr_en,
    input  wire         packed_fifo_wr_overflow,
    output wire         packed_fifo_wr_sync,
    output reg  [127:0] packed_fifo_wr_data
);
    assign fifo_wr_overflow = packed_fifo_wr_overflow;
    assign packed_fifo_wr_sync = 1'b0;

    always @(posedge clk) begin
        if (reset) begin
            packed_fifo_wr_en <= 1'b0;
            packed_fifo_wr_data <= 128'd0;
        end else begin
            packed_fifo_wr_en <= fifo_wr_en;
            if (fifo_wr_en) begin
                packed_fifo_wr_data <= {
                    enable_3 ? fifo_wr_data_3 : 32'd0,
                    enable_2 ? fifo_wr_data_2 : 32'd0,
                    enable_1 ? fifo_wr_data_1 : 32'd0,
                    enable_0 ? fifo_wr_data_0 : 32'd0
                };
            end
        end
    end
endmodule

module cross_clk_fifo (
    input  wire         rst,
    input  wire         wr_clk,
    input  wire         rd_clk,
    input  wire [128:0] din,
    input  wire         wr_en,
    input  wire         rd_en,
    output wire [128:0] dout,
    output wire         full,
    output wire         empty,
    output wire [9:0]   wr_data_count,
    output wire         wr_rst_busy,
    output wire         rd_rst_busy
);
    reg [128:0] mem [0:1023];
    integer wr_ptr;
    integer rd_ptr;
    integer count;

    assign dout = mem[rd_ptr];
    assign full = (count >= 1020);
    assign empty = (count == 0);
    assign wr_data_count = count[9:0];
    assign wr_rst_busy = 1'b0;
    assign rd_rst_busy = 1'b0;

    always @(posedge wr_clk) begin
        if (rst) begin
            wr_ptr <= 0;
        end else if (wr_en && !full) begin
            mem[wr_ptr] <= din;
            wr_ptr <= (wr_ptr == 1023) ? 0 : wr_ptr + 1;
        end
    end

    always @(posedge rd_clk) begin
        if (rst) begin
            rd_ptr <= 0;
        end else if (rd_en && !empty) begin
            rd_ptr <= (rd_ptr == 1023) ? 0 : rd_ptr + 1;
        end
    end

    always @(posedge wr_clk or posedge rst) begin
        if (rst) begin
            count <= 0;
        end else begin
            case ({wr_en && !full, rd_en && !empty})
                2'b10: count <= count + 1;
                2'b01: count <= count - 1;
                default: count <= count;
            endcase
        end
    end
endmodule

module axis_data_fifo (
    input  wire         s_axis_aresetn,
    input  wire         s_axis_aclk,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,
    input  wire [255:0] s_axis_tdata,
    input  wire [31:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    output reg          m_axis_tvalid,
    input  wire         m_axis_tready,
    output reg  [255:0] m_axis_tdata,
    output reg  [31:0]  m_axis_tkeep,
    output reg          m_axis_tlast,
    output wire [31:0]  axis_wr_data_count,
    output wire [31:0]  axis_rd_data_count,
    output wire         almost_empty,
    output wire         almost_full
);
    assign s_axis_tready = !m_axis_tvalid || m_axis_tready;
    assign axis_wr_data_count = 32'd0;
    assign axis_rd_data_count = 32'd0;
    assign almost_empty = !m_axis_tvalid;
    assign almost_full = 1'b0;

    always @(posedge s_axis_aclk) begin
        if (!s_axis_aresetn) begin
            m_axis_tvalid <= 1'b0;
            m_axis_tdata <= 256'd0;
            m_axis_tkeep <= 32'd0;
            m_axis_tlast <= 1'b0;
        end else begin
            if (m_axis_tvalid && m_axis_tready) begin
                m_axis_tvalid <= 1'b0;
            end
            if (s_axis_tvalid && s_axis_tready) begin
                m_axis_tvalid <= 1'b1;
                m_axis_tdata <= s_axis_tdata;
                m_axis_tkeep <= s_axis_tkeep;
                m_axis_tlast <= s_axis_tlast;
            end
        end
    end
endmodule

module nvme_top (
    input  wire         clk_125m,
    output wire         led,
    output wire         perstn,
    output wire         ssd_en,
    input  wire         pcie_sys_clk_p,
    input  wire         pcie_sys_clk_n,
    input  wire         pcie_sys_rst_n,
    output wire [3:0]   pci_exp_txp,
    output wire [3:0]   pci_exp_txn,
    input  wire [3:0]   pci_exp_rxp,
    input  wire [3:0]   pci_exp_rxn,
    input  wire         rd_start,
    input  wire [63:0]  rd_start_lba,
    input  wire [31:0]  rd_byte_len,
    input  wire [63:0]  rd_buf_base,
    output reg          rd_busy,
    output reg          rd_done,
    output wire         rd_error,
    input  wire         wr_start,
    input  wire [63:0]  wr_start_lba,
    input  wire [31:0]  wr_byte_len,
    input  wire [63:0]  wr_buf_base,
    output reg          wr_busy,
    output reg          wr_done,
    output wire         wr_error,
    input  wire         tx_axis_tvalid,
    output wire         tx_axis_tready,
    input  wire [255:0] tx_axis_tdata,
    input  wire [31:0]  tx_axis_tkeep,
    input  wire         tx_axis_tlast,
    output reg          rx_axis_tvalid,
    input  wire         rx_axis_tready,
    output reg  [255:0] rx_axis_tdata,
    output reg  [31:0]  rx_axis_tkeep,
    output reg          rx_axis_tlast
);
    integer wr_bytes_left;
    integer rd_bytes_left;
    integer rd_block_count;
    integer seed;
    localparam integer MODEL_DMA_BLOCK_BYTES = 64;

    assign led = 1'b1;
    assign perstn = pcie_sys_rst_n;
    assign ssd_en = 1'b1;
    assign pci_exp_txp = 4'd0;
    assign pci_exp_txn = 4'd0;
    assign wr_error = 1'b0;
    assign rd_error = 1'b0;
    assign tx_axis_tready = wr_busy;

    initial seed = 32'h1234_5678;

    always @(posedge clk_125m) begin
        wr_done <= 1'b0;
        rd_done <= 1'b0;

        if (wr_start) begin
            wr_busy <= 1'b1;
            wr_bytes_left <= wr_byte_len;
        end else if (wr_busy && tx_axis_tvalid && tx_axis_tready) begin
            if (wr_bytes_left <= 32) begin
                wr_busy <= 1'b0;
                wr_done <= 1'b1;
            end else begin
                wr_bytes_left <= wr_bytes_left - 32;
            end
        end

        if (rd_start) begin
            rd_busy <= 1'b1;
            rd_bytes_left <= rd_byte_len;
            rd_block_count <= 0;
            rx_axis_tvalid <= 1'b0;
        end else if (rd_busy) begin
            if (!rx_axis_tvalid || rx_axis_tready) begin
                rx_axis_tvalid <= 1'b1;
                rx_axis_tdata <= {seed, seed, seed, seed, seed, seed, seed, seed};
                rx_axis_tkeep <= 32'hffff_ffff;
                rx_axis_tlast <= (rd_bytes_left <= 32) || (rd_block_count + 32 >= MODEL_DMA_BLOCK_BYTES);
                seed <= seed + 1;
                if (rd_bytes_left <= 32) begin
                    rd_busy <= 1'b0;
                    rd_done <= 1'b1;
                    rd_bytes_left <= 0;
                    rd_block_count <= 0;
                end else begin
                    rd_bytes_left <= rd_bytes_left - 32;
                    rd_block_count <= (rd_block_count + 32 >= MODEL_DMA_BLOCK_BYTES) ? 0 : rd_block_count + 32;
                end
            end
        end else if (rx_axis_tvalid && rx_axis_tready) begin
            rx_axis_tvalid <= 1'b0;
        end
    end
endmodule

module axi_sample_buffer_v1_0_M00_AXI (
    input  wire         radio_clk,
    input  wire         radio_rst,
    input  wire [127:0] tx_to_ram_tdata,
    input  wire         tx_to_ram_tvalid,
    output wire         tx_to_ram_tready,
    output reg          dram_is_empty,
    output wire         dram_is_ready,
    input  wire         dma_clk,
    input  wire         dma_tready,
    output reg          dma_tvalid,
    output reg          dma_tlast,
    output reg  [127:0] dma_tdata,
    output wire [15:0]  dma_tkeep,
    input  wire [31:0]  dma_block_size,
    output reg  [31:0]  transfered_len,
    input  wire [31:0]  cyclic_length,
    input  wire         cyclic_update,
    input  wire         cyclic_mode_en,
    input  wire         M_AXI_ACLK,
    input  wire         M_AXI_ARESETN,
    output wire [0:0]   M_AXI_AWID,
    output wire [31:0]  M_AXI_AWADDR,
    output wire [7:0]   M_AXI_AWLEN,
    output wire [2:0]   M_AXI_AWSIZE,
    output wire [1:0]   M_AXI_AWBURST,
    output wire         M_AXI_AWLOCK,
    output wire [3:0]   M_AXI_AWCACHE,
    output wire [2:0]   M_AXI_AWPROT,
    output wire [3:0]   M_AXI_AWQOS,
    output wire [0:0]   M_AXI_AWUSER,
    output wire         M_AXI_AWVALID,
    input  wire         M_AXI_AWREADY,
    output wire [127:0] M_AXI_WDATA,
    output wire [15:0]  M_AXI_WSTRB,
    output wire         M_AXI_WLAST,
    output wire [0:0]   M_AXI_WUSER,
    output wire         M_AXI_WVALID,
    input  wire         M_AXI_WREADY,
    input  wire [0:0]   M_AXI_BID,
    input  wire [1:0]   M_AXI_BRESP,
    input  wire [0:0]   M_AXI_BUSER,
    input  wire         M_AXI_BVALID,
    output wire         M_AXI_BREADY,
    output wire [0:0]   M_AXI_ARID,
    output wire [31:0]  M_AXI_ARADDR,
    output wire [7:0]   M_AXI_ARLEN,
    output wire [2:0]   M_AXI_ARSIZE,
    output wire [1:0]   M_AXI_ARBURST,
    output wire         M_AXI_ARLOCK,
    output wire [3:0]   M_AXI_ARCACHE,
    output wire [2:0]   M_AXI_ARPROT,
    output wire [3:0]   M_AXI_ARQOS,
    output wire [0:0]   M_AXI_ARUSER,
    output wire         M_AXI_ARVALID,
    input  wire         M_AXI_ARREADY,
    input  wire [0:0]   M_AXI_RID,
    input  wire [127:0] M_AXI_RDATA,
    input  wire [1:0]   M_AXI_RRESP,
    input  wire         M_AXI_RLAST,
    input  wire [0:0]   M_AXI_RUSER,
    input  wire         M_AXI_RVALID,
    output wire         M_AXI_RREADY
);
    integer write_count;
    integer read_count;
    integer block_count;
    reg ready_r;

    assign tx_to_ram_tready = cyclic_mode_en && !ready_r;
    assign dram_is_ready = ready_r;
    assign dma_tkeep = dma_tvalid ? 16'hffff : 16'h0000;
    assign M_AXI_AWID = 1'b0;
    assign M_AXI_AWADDR = 32'd0;
    assign M_AXI_AWLEN = 8'd0;
    assign M_AXI_AWSIZE = 3'd0;
    assign M_AXI_AWBURST = 2'd0;
    assign M_AXI_AWLOCK = 1'b0;
    assign M_AXI_AWCACHE = 4'd0;
    assign M_AXI_AWPROT = 3'd0;
    assign M_AXI_AWQOS = 4'd0;
    assign M_AXI_AWUSER = 1'b0;
    assign M_AXI_AWVALID = 1'b0;
    assign M_AXI_WDATA = 128'd0;
    assign M_AXI_WSTRB = 16'd0;
    assign M_AXI_WLAST = 1'b0;
    assign M_AXI_WUSER = 1'b0;
    assign M_AXI_WVALID = 1'b0;
    assign M_AXI_BREADY = 1'b1;
    assign M_AXI_ARID = 1'b0;
    assign M_AXI_ARADDR = 32'd0;
    assign M_AXI_ARLEN = 8'd0;
    assign M_AXI_ARSIZE = 3'd0;
    assign M_AXI_ARBURST = 2'd0;
    assign M_AXI_ARLOCK = 1'b0;
    assign M_AXI_ARCACHE = 4'd0;
    assign M_AXI_ARPROT = 3'd0;
    assign M_AXI_ARQOS = 4'd0;
    assign M_AXI_ARUSER = 1'b0;
    assign M_AXI_ARVALID = 1'b0;
    assign M_AXI_RREADY = 1'b1;

    always @(posedge radio_clk) begin
        if (radio_rst || cyclic_update) begin
            write_count <= 0;
            ready_r <= 1'b0;
            dram_is_empty <= 1'b1;
        end else if (tx_to_ram_tvalid && tx_to_ram_tready) begin
            dram_is_empty <= 1'b0;
            if (write_count + 16 >= cyclic_length) begin
                ready_r <= 1'b1;
            end
            write_count <= write_count + 16;
        end
    end

    always @(posedge dma_clk) begin
        if (!M_AXI_ARESETN) begin
            dma_tvalid <= 1'b0;
            dma_tlast <= 1'b0;
            dma_tdata <= 128'd0;
            transfered_len <= 32'd0;
            read_count <= 0;
            block_count <= 0;
        end else if (ready_r) begin
            if (!dma_tvalid || dma_tready) begin
                if (read_count < cyclic_length) begin
                    dma_tvalid <= 1'b1;
                    dma_tdata <= {read_count[31:0], read_count[31:0], read_count[31:0], read_count[31:0]};
                    dma_tlast <= (block_count + 16 >= dma_block_size);
                    transfered_len <= read_count + 16;
                    read_count <= read_count + 16;
                    block_count <= (block_count + 16 >= dma_block_size) ? 0 : block_count + 16;
                end else begin
                    dma_tvalid <= 1'b0;
                    dma_tlast <= 1'b0;
                end
            end
        end
    end
endmodule

`default_nettype wire
