module round_sat #(
    parameter integer DIN_WIDTH  = 33,
    parameter integer DOUT_WIDTH = 16,
    parameter integer SHIFT      = 15
)(
    input  wire signed [DIN_WIDTH-1:0]  din,
    output reg  signed [DOUT_WIDTH-1:0] dout
);

    wire signed [DIN_WIDTH:0] din_ext;
    assign din_ext = {din[DIN_WIDTH-1], din};

    generate
        if (SHIFT > 0) begin : GEN_ROUND_SAT

            wire signed [DIN_WIDTH:0] round_bias;
            wire signed [DIN_WIDTH:0] din_round;
            wire signed [DIN_WIDTH:0] din_shift;

            wire upper_all_zero;
            wire upper_all_one;
            wire overflow;

            assign round_bias = {{DIN_WIDTH{1'b0}}, 1'b1} <<< (SHIFT-1);
            assign din_round  = din_ext + round_bias;
            assign din_shift  = din_round >>> SHIFT;

            assign upper_all_zero = (din_shift[DIN_WIDTH:DOUT_WIDTH] == {(DIN_WIDTH-DOUT_WIDTH+1){1'b0}});
            assign upper_all_one  = (din_shift[DIN_WIDTH:DOUT_WIDTH] == {(DIN_WIDTH-DOUT_WIDTH+1){1'b1}});
            assign overflow       = ~(upper_all_zero | upper_all_one);

            always @(*) begin
                if (!overflow)
                    dout = din_shift[DOUT_WIDTH-1:0];
                else if (din_shift[DIN_WIDTH] == 1'b0)
                    dout = {1'b0, {(DOUT_WIDTH-1){1'b1}}};
                else
                    dout = {1'b1, {(DOUT_WIDTH-1){1'b0}}};
            end

        end
        else begin : GEN_NO_SHIFT
            always @(*) begin
                if (DIN_WIDTH >= DOUT_WIDTH)
                    dout = din[DOUT_WIDTH-1:0];
                else
                    dout = {{(DOUT_WIDTH-DIN_WIDTH){din[DIN_WIDTH-1]}}, din};
            end
        end
    endgenerate

endmodule