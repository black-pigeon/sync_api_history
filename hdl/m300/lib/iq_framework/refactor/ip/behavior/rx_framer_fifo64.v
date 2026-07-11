`default_nettype none
`timescale 1 ns / 1 ps

module rx_framer_fifo64 (
    input  wire        clk,
    input  wire        rst,
    input  wire        clear,
    input  wire        wr_en,
    input  wire [63:0] wr_data,
    input  wire        rd_en,
    output wire [63:0] rd_data,
    output wire        full,
    output wire        almost_full,
    output wire        empty,
    output wire [5:0]  usedw
);
    rx_simple_fifo #(
        .DATA_WIDTH(64),
        .ADDR_WIDTH(5),
        .ALMOST_FULL_LEVEL(28)
    ) u_fifo (
        .clk(clk),
        .rst(rst),
        .clear(clear),
        .wr_en(wr_en),
        .wr_data(wr_data),
        .rd_en(rd_en),
        .rd_data(rd_data),
        .full(full),
        .almost_full(almost_full),
        .empty(empty),
        .usedw(usedw)
    );
endmodule

`default_nettype wire
