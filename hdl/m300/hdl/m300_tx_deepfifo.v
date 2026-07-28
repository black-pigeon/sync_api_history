`timescale 1ns / 1ps
`default_nettype none

// DDR-backed data FIFO for the M300 128-bit H2C path. Packet framing is
// intentionally handled downstream by m300_h2c_packet_splitter_128.
module m300_tx_deepfifo #(
    parameter [31:0] RAM_SIZE_BYTES = 32'h0200_0000,
    parameter integer FIFO_DEPTH = 512,
    parameter integer FIFO_COUNT_WIDTH = 9,
    parameter integer AXI_BURST_LEN = 256
) (
    input  wire         fifo_clk,
    input  wire         fifo_rst,

    input  wire [127:0] s_axis_tdata,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [127:0] m_axis_tdata,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    output wire [31:0]  buffer_used,
    output wire [15:0]  debug_status,

    input  wire         m_axi_aclk,
    input  wire         m_axi_aresetn,
    output wire [31:0]  m_axi_awaddr,
    output wire [7:0]   m_axi_awlen,
    output wire [2:0]   m_axi_awsize,
    output wire [1:0]   m_axi_awburst,
    output wire         m_axi_awlock,
    output wire [3:0]   m_axi_awcache,
    output wire [2:0]   m_axi_awprot,
    output wire [3:0]   m_axi_awqos,
    output wire         m_axi_awvalid,
    input  wire         m_axi_awready,
    output wire [127:0] m_axi_wdata,
    output wire [15:0]  m_axi_wstrb,
    output wire         m_axi_wlast,
    output wire         m_axi_wvalid,
    input  wire         m_axi_wready,
    input  wire [1:0]   m_axi_bresp,
    input  wire         m_axi_bvalid,
    output wire         m_axi_bready,
    output wire [31:0]  m_axi_araddr,
    output wire [7:0]   m_axi_arlen,
    output wire [2:0]   m_axi_arsize,
    output wire [1:0]   m_axi_arburst,
    output wire         m_axi_arlock,
    output wire [3:0]   m_axi_arcache,
    output wire [2:0]   m_axi_arprot,
    output wire [3:0]   m_axi_arqos,
    output wire         m_axi_arvalid,
    input  wire         m_axi_arready,
    input  wire [127:0] m_axi_rdata,
    input  wire [1:0]   m_axi_rresp,
    input  wire         m_axi_rlast,
    input  wire         m_axi_rvalid,
    output wire         m_axi_rready
);

    wire [127:0] pre_fifo_dout;
    wire         pre_fifo_full;
    wire         pre_fifo_empty;
    wire         pre_fifo_rd_en;
    wire [FIFO_COUNT_WIDTH-1:0] pre_fifo_wr_count;
    wire [FIFO_COUNT_WIDTH-1:0] pre_fifo_rd_count;

    wire [127:0] post_fifo_din;
    wire [127:0] post_fifo_dout;
    wire         post_fifo_full;
    wire         post_fifo_empty;
    wire         post_fifo_wr_en;
    wire         post_fifo_rd_en;
    wire [FIFO_COUNT_WIDTH-1:0] post_fifo_wr_count;
    wire [FIFO_COUNT_WIDTH-1:0] post_fifo_rd_count;

    wire         core_idle;
    wire         unused_awid;
    wire         unused_awuser;
    wire         unused_wuser;
    wire         unused_arid;
    wire         unused_aruser;

    assign s_axis_tready = ~pre_fifo_full;
    assign m_axis_tdata = post_fifo_dout;
    assign m_axis_tvalid = ~post_fifo_empty;
    assign post_fifo_rd_en = m_axis_tvalid && m_axis_tready;

    xpm_fifo_async #(
        .CDC_SYNC_STAGES(2),
        .DOUT_RESET_VALUE("0"),
        .ECC_MODE("no_ecc"),
        .FIFO_MEMORY_TYPE("block"),
        .FIFO_READ_LATENCY(0),
        .FIFO_WRITE_DEPTH(FIFO_DEPTH),
        .FULL_RESET_VALUE(0),
        .PROG_FULL_THRESH(FIFO_DEPTH - 16),
        .RD_DATA_COUNT_WIDTH(FIFO_COUNT_WIDTH),
        .READ_DATA_WIDTH(128),
        .READ_MODE("fwft"),
        .RELATED_CLOCKS(0),
        .USE_ADV_FEATURES("0707"),
        .WAKEUP_TIME(0),
        .WRITE_DATA_WIDTH(128),
        .WR_DATA_COUNT_WIDTH(FIFO_COUNT_WIDTH)
    ) u_pre_fifo (
        .sleep(1'b0),
        .rst(fifo_rst),
        .wr_clk(fifo_clk),
        .wr_en(s_axis_tvalid && s_axis_tready),
        .din(s_axis_tdata),
        .full(pre_fifo_full),
        .prog_full(),
        .wr_data_count(pre_fifo_wr_count),
        .overflow(),
        .wr_rst_busy(),
        .almost_full(),
        .wr_ack(),
        .rd_clk(m_axi_aclk),
        .rd_en(pre_fifo_rd_en),
        .dout(pre_fifo_dout),
        .empty(pre_fifo_empty),
        .prog_empty(),
        .rd_data_count(pre_fifo_rd_count),
        .underflow(),
        .rd_rst_busy(),
        .almost_empty(),
        .data_valid(),
        .injectsbiterr(1'b0),
        .injectdbiterr(1'b0),
        .sbiterr(),
        .dbiterr()
    );

    deep_fifo_core #(
        .log2_ram_size_addr(25),
        .RAM_SIZE_BYTES(RAM_SIZE_BYTES),
        .FIFO_POST_WR_DATA_COUNT_WIDTH(FIFO_COUNT_WIDTH),
        .fifo_pre_threshold(AXI_BURST_LEN),
        .fifo_post_threshold(128),
        .C_M_AXI_TARGET_SLAVE_BASE_ADDR(32'h0000_0000),
        .C_M_AXI_BURST_LEN(AXI_BURST_LEN),
        .C_M_AXI_ID_WIDTH(1),
        .C_M_AXI_ADDR_WIDTH(32),
        .C_M_AXI_DATA_WIDTH(128),
        .C_M_AXI_AWUSER_WIDTH(1),
        .C_M_AXI_ARUSER_WIDTH(1),
        .C_M_AXI_WUSER_WIDTH(1),
        .C_M_AXI_RUSER_WIDTH(1),
        .C_M_AXI_BUSER_WIDTH(1)
    ) u_deep_fifo_core (
        .fifo_pre_rd_en(pre_fifo_rd_en),
        .fifo_pre_empty(pre_fifo_empty),
        .fifo_pre_dout(pre_fifo_dout),
        .fifo_pre_rd_count(pre_fifo_rd_count),
        .fifo_post_wr_en(post_fifo_wr_en),
        .fifo_post_full(post_fifo_full),
        .fifo_post_din(post_fifo_din),
        .fifo_post_wr_count(post_fifo_wr_count),
        .buffer_used(buffer_used),
        .flush_request(1'b0),
        .core_idle(core_idle),
        .debug_status(debug_status),
        .M_AXI_ACLK(m_axi_aclk),
        .M_AXI_ARESETN(m_axi_aresetn),
        .M_AXI_AWID(unused_awid),
        .M_AXI_AWADDR(m_axi_awaddr),
        .M_AXI_AWLEN(m_axi_awlen),
        .M_AXI_AWSIZE(m_axi_awsize),
        .M_AXI_AWBURST(m_axi_awburst),
        .M_AXI_AWLOCK(m_axi_awlock),
        .M_AXI_AWCACHE(m_axi_awcache),
        .M_AXI_AWPROT(m_axi_awprot),
        .M_AXI_AWQOS(m_axi_awqos),
        .M_AXI_AWUSER(unused_awuser),
        .M_AXI_AWVALID(m_axi_awvalid),
        .M_AXI_AWREADY(m_axi_awready),
        .M_AXI_WDATA(m_axi_wdata),
        .M_AXI_WSTRB(m_axi_wstrb),
        .M_AXI_WLAST(m_axi_wlast),
        .M_AXI_WUSER(unused_wuser),
        .M_AXI_WVALID(m_axi_wvalid),
        .M_AXI_WREADY(m_axi_wready),
        .M_AXI_BID(1'b0),
        .M_AXI_BRESP(m_axi_bresp),
        .M_AXI_BUSER(1'b0),
        .M_AXI_BVALID(m_axi_bvalid),
        .M_AXI_BREADY(m_axi_bready),
        .M_AXI_ARID(unused_arid),
        .M_AXI_ARADDR(m_axi_araddr),
        .M_AXI_ARLEN(m_axi_arlen),
        .M_AXI_ARSIZE(m_axi_arsize),
        .M_AXI_ARBURST(m_axi_arburst),
        .M_AXI_ARLOCK(m_axi_arlock),
        .M_AXI_ARCACHE(m_axi_arcache),
        .M_AXI_ARPROT(m_axi_arprot),
        .M_AXI_ARQOS(m_axi_arqos),
        .M_AXI_ARUSER(unused_aruser),
        .M_AXI_ARVALID(m_axi_arvalid),
        .M_AXI_ARREADY(m_axi_arready),
        .M_AXI_RID(1'b0),
        .M_AXI_RDATA(m_axi_rdata),
        .M_AXI_RRESP(m_axi_rresp),
        .M_AXI_RLAST(m_axi_rlast),
        .M_AXI_RUSER(1'b0),
        .M_AXI_RVALID(m_axi_rvalid),
        .M_AXI_RREADY(m_axi_rready)
    );

    xpm_fifo_async #(
        .CDC_SYNC_STAGES(2),
        .DOUT_RESET_VALUE("0"),
        .ECC_MODE("no_ecc"),
        .FIFO_MEMORY_TYPE("block"),
        .FIFO_READ_LATENCY(0),
        .FIFO_WRITE_DEPTH(FIFO_DEPTH),
        .FULL_RESET_VALUE(0),
        .PROG_FULL_THRESH(FIFO_DEPTH - 16),
        .RD_DATA_COUNT_WIDTH(FIFO_COUNT_WIDTH),
        .READ_DATA_WIDTH(128),
        .READ_MODE("fwft"),
        .RELATED_CLOCKS(0),
        .USE_ADV_FEATURES("0707"),
        .WAKEUP_TIME(0),
        .WRITE_DATA_WIDTH(128),
        .WR_DATA_COUNT_WIDTH(FIFO_COUNT_WIDTH)
    ) u_post_fifo (
        .sleep(1'b0),
        .rst(fifo_rst),
        .wr_clk(m_axi_aclk),
        .wr_en(post_fifo_wr_en),
        .din(post_fifo_din),
        .full(post_fifo_full),
        .prog_full(),
        .wr_data_count(post_fifo_wr_count),
        .overflow(),
        .wr_rst_busy(),
        .almost_full(),
        .wr_ack(),
        .rd_clk(fifo_clk),
        .rd_en(post_fifo_rd_en),
        .dout(post_fifo_dout),
        .empty(post_fifo_empty),
        .prog_empty(),
        .rd_data_count(post_fifo_rd_count),
        .underflow(),
        .rd_rst_busy(),
        .almost_empty(),
        .data_valid(),
        .injectsbiterr(1'b0),
        .injectdbiterr(1'b0),
        .sbiterr(),
        .dbiterr()
    );

endmodule

`default_nettype wire
