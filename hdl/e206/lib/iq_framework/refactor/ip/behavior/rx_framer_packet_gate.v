`default_nettype none
`timescale 1 ns / 1 ps

module rx_framer_packet_gate #(
    parameter WIDTH = 64,
    parameter SIZE = 10,
    parameter MIN_PKT_SIZE = 1
) (
    input  wire             clk,
    input  wire             rst,
    input  wire             clear,
    input  wire [WIDTH-1:0] i_tdata,
    input  wire             i_tlast,
    input  wire             i_terror,
    input  wire             i_tvalid,
    output wire             i_tready,
    output wire [WIDTH-1:0] o_tdata,
    output wire             o_tlast,
    output wire             o_tvalid,
    input  wire             o_tready
);
    axi_packet_gate #(
        .WIDTH(WIDTH),
        .SIZE(SIZE),
        .USE_AS_BUFF(1),
        .MIN_PKT_SIZE(MIN_PKT_SIZE)
    ) u_packet_gate (
        .clk(clk),
        .reset(rst),
        .clear(clear),
        .i_tdata(i_tdata),
        .i_tlast(i_tlast),
        .i_terror(i_terror),
        .i_tvalid(i_tvalid),
        .i_tready(i_tready),
        .o_tdata(o_tdata),
        .o_tlast(o_tlast),
        .o_tvalid(o_tvalid),
        .o_tready(o_tready)
    );
endmodule

`default_nettype wire
