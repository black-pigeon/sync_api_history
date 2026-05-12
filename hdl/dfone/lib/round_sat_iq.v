module round_sat_iq #(
    parameter integer DIN_WIDTH  = 33,
    parameter integer DOUT_WIDTH = 16,
    parameter integer SHIFT      = 15
)(
    input  wire signed [DIN_WIDTH-1:0]  din_i,
    input  wire signed [DIN_WIDTH-1:0]  din_q,
    output wire  signed [DOUT_WIDTH-1:0] dout_i,
    output wire  signed [DOUT_WIDTH-1:0] dout_q
    
);

    round_sat # (
        .DIN_WIDTH(DIN_WIDTH),
        .DOUT_WIDTH(DOUT_WIDTH),
        .SHIFT(SHIFT)
    )
    round_sat_i_inst (
        .din(din_i),
        .dout(dout_i)
    );

    round_sat # (
        .DIN_WIDTH(DIN_WIDTH),
        .DOUT_WIDTH(DOUT_WIDTH),
        .SHIFT(SHIFT)
    )
    round_sat_q_inst (
        .din(din_q),
        .dout(dout_q)
    );
    

endmodule