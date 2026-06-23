`default_nettype none
`timescale 1 ns / 1 ps

module rx_header_gen #(
    parameter [15:0] MAGIC_HEAD_RX = 16'h5503
) (
    input  wire [15:0] seq,
    input  wire [31:0] packet_length_in_bytes,
    output wire [63:0] header
);
    assign header = {MAGIC_HEAD_RX, seq, 8'hA0, packet_length_in_bytes[23:0]};
endmodule

`default_nettype wire
