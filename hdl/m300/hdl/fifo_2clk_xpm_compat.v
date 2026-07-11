`timescale 1ns / 1ps
`default_nettype none

module fifo_4k_2clk (
    input  wire        rst,
    input  wire        wr_clk,
    input  wire        rd_clk,
    input  wire [71:0] din,
    input  wire        wr_en,
    input  wire        rd_en,
    output wire [71:0] dout,
    output wire        full,
    output wire        empty,
    output wire [8:0]  rd_data_count,
    output wire [8:0]  wr_data_count
);

    xpm_fifo_async #(
        .FIFO_MEMORY_TYPE("block"),
        .ECC_MODE("no_ecc"),
        .RELATED_CLOCKS(0),
        .FIFO_WRITE_DEPTH(512),
        .WRITE_DATA_WIDTH(72),
        .WR_DATA_COUNT_WIDTH(9),
        .PROG_FULL_THRESH(500),
        .FULL_RESET_VALUE(0),
        .USE_ADV_FEATURES("0707"),
        .READ_MODE("fwft"),
        .FIFO_READ_LATENCY(0),
        .READ_DATA_WIDTH(72),
        .RD_DATA_COUNT_WIDTH(9),
        .PROG_EMPTY_THRESH(8),
        .DOUT_RESET_VALUE("0"),
        .CDC_SYNC_STAGES(2),
        .WAKEUP_TIME(0)
    ) u_xpm_fifo_async (
        .sleep(1'b0),
        .rst(rst),
        .wr_clk(wr_clk),
        .wr_en(wr_en),
        .din(din),
        .full(full),
        .prog_full(),
        .wr_data_count(wr_data_count),
        .overflow(),
        .wr_rst_busy(),
        .almost_full(),
        .wr_ack(),
        .rd_clk(rd_clk),
        .rd_en(rd_en),
        .dout(dout),
        .empty(empty),
        .prog_empty(),
        .rd_data_count(rd_data_count),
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

module fifo_short_2clk (
    input  wire        rst,
    input  wire        wr_clk,
    input  wire        rd_clk,
    input  wire [71:0] din,
    input  wire        wr_en,
    input  wire        rd_en,
    output wire [71:0] dout,
    output wire        full,
    output wire        empty,
    output wire [5:0]  rd_data_count,
    output wire [5:0]  wr_data_count
);

    xpm_fifo_async #(
        .FIFO_MEMORY_TYPE("distributed"),
        .ECC_MODE("no_ecc"),
        .RELATED_CLOCKS(0),
        .FIFO_WRITE_DEPTH(32),
        .WRITE_DATA_WIDTH(72),
        .WR_DATA_COUNT_WIDTH(6),
        .PROG_FULL_THRESH(24),
        .FULL_RESET_VALUE(0),
        .USE_ADV_FEATURES("0707"),
        .READ_MODE("fwft"),
        .FIFO_READ_LATENCY(0),
        .READ_DATA_WIDTH(72),
        .RD_DATA_COUNT_WIDTH(6),
        .PROG_EMPTY_THRESH(8),
        .DOUT_RESET_VALUE("0"),
        .CDC_SYNC_STAGES(2),
        .WAKEUP_TIME(0)
    ) u_xpm_fifo_async (
        .sleep(1'b0),
        .rst(rst),
        .wr_clk(wr_clk),
        .wr_en(wr_en),
        .din(din),
        .full(full),
        .prog_full(),
        .wr_data_count(wr_data_count),
        .overflow(),
        .wr_rst_busy(),
        .almost_full(),
        .wr_ack(),
        .rd_clk(rd_clk),
        .rd_en(rd_en),
        .dout(dout),
        .empty(empty),
        .prog_empty(),
        .rd_data_count(rd_data_count),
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
