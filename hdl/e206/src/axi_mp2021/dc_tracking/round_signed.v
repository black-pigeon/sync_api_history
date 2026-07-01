module round_signed(
d_in,
d_out
);
parameter WIDTH_IN = 8;
parameter TRUNC    = 2; //attention TRUNC must >=2

input  signed [WIDTH_IN-1:0] d_in;
output signed [WIDTH_IN-TRUNC-1:0] d_out;

reg    signed [WIDTH_IN-TRUNC-1:0] d_out;

always @(*) begin
    if(d_in[WIDTH_IN-1] == 1'b1 ) begin
        if(d_in[TRUNC-1] == 1'b1 && ((|d_in[TRUNC-2:0]) == 1'b1)) begin
            d_out = d_in[WIDTH_IN-1:TRUNC] + {{(WIDTH_IN-TRUNC-1){1'b0}},1'b1};
        end
        else begin
            d_out = d_in[WIDTH_IN-1:TRUNC];
        end
    end
    else begin
        if(d_in[WIDTH_IN-2:TRUNC] == {(WIDTH_IN-TRUNC-1){1'b1}}) begin
            d_out = {1'b0,{(WIDTH_IN-TRUNC-1){1'b1}}};
        end
        else begin
            d_out = d_in[WIDTH_IN-1:TRUNC] + {{(WIDTH_IN-TRUNC-1){1'b0}},d_in[TRUNC-1]};
        end
    end
end

endmodule
