`default_nettype none
`timescale 1 ns / 1 ps

module rx_simple_fifo #(
    parameter DATA_WIDTH = 64,
    parameter ADDR_WIDTH = 5,
    parameter ALMOST_FULL_LEVEL = ((1 << ADDR_WIDTH) - 4)
) (
    input  wire                     clk,
    input  wire                     rst,
    input  wire                     clear,
    input  wire                     wr_en,
    input  wire [DATA_WIDTH-1:0]    wr_data,
    input  wire                     rd_en,
    output wire [DATA_WIDTH-1:0]    rd_data,
    output wire                     full,
    output wire                     almost_full,
    output wire                     empty,
    output wire [ADDR_WIDTH:0]      usedw
);
    localparam integer FIFO_SIZE = (ADDR_WIDTH <= 5) ? 6 : ADDR_WIDTH;

    wire [15:0] fifo_space;
    wire [15:0] fifo_occupied;
    wire        fifo_i_tready;
    wire        fifo_o_tvalid;

    axi_fifo #(
        .WIDTH(DATA_WIDTH),
        .SIZE(FIFO_SIZE)
    ) u_axi_fifo (
        .clk(clk),
        .reset(rst),
        .clear(clear),
        .i_tdata(wr_data),
        .i_tvalid(wr_en),
        .i_tready(fifo_i_tready),
        .o_tdata(rd_data),
        .o_tvalid(fifo_o_tvalid),
        .o_tready(rd_en),
        .space(fifo_space),
        .occupied(fifo_occupied)
    );

    assign full        = ~fifo_i_tready;
    assign almost_full = (fifo_occupied >= ALMOST_FULL_LEVEL[15:0]);
    assign empty       = ~fifo_o_tvalid;
    assign usedw       = fifo_occupied[ADDR_WIDTH:0];
endmodule

`default_nettype wire
