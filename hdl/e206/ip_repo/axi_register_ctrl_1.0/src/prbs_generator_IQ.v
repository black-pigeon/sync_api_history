module prbs_generator_IQ(
    input  wire        clk,
    input  wire        rst_n,
    input  wire        prbs_gen_en,
    input  wire [15:0] prbs_seq_Q_key,
    output wire [11:0] prbs_data_I,
    output wire [11:0] prbs_data_Q
);

reg    [15:0] prbs_seq_I;
reg    [15:0] prbs_seq_Q_t;

always @(posedge clk or negedge rst_n) begin
    if (~rst_n) begin
        prbs_seq_I <= 16'h0a54;
    end else if (prbs_gen_en) begin
        prbs_seq_I <= {(prbs_seq_I[0] ^ prbs_seq_I[1]^ prbs_seq_I[2] ^ prbs_seq_I[3]^ prbs_seq_I[4] ^
                        prbs_seq_I[5] ^ prbs_seq_I[6] ^ prbs_seq_I[7]^ prbs_seq_I[8] ^ prbs_seq_I[9] ^
                        prbs_seq_I[10] ^ prbs_seq_I[11]^ prbs_seq_I[13] ^ prbs_seq_I[14]), prbs_seq_I[15:1]};
    // end else begin
        // prbs_seq_I <= 16'h0a54;
    end
end

always @( posedge clk or negedge rst_n) begin
    if (~rst_n) begin
        prbs_seq_Q_t <= 16'h546c;
    end else if (prbs_gen_en) begin
        prbs_seq_Q_t <= {(prbs_seq_Q_t[0]^ prbs_seq_Q_t[1] ^ prbs_seq_Q_t[2] ^ prbs_seq_Q_t[3] ^ prbs_seq_Q_t [4]^
                        prbs_seq_Q_t[5] ^ prbs_seq_Q_t[6] ^ prbs_seq_Q_t[7]^ prbs_seq_Q_t[8] ^ prbs_seq_Q_t[9] ^ 
                        prbs_seq_Q_t[10] ^ prbs_seq_Q_t[11] ^ prbs_seq_Q_t[13] ^ prbs_seq_Q_t[ 14]), prbs_seq_Q_t[15:1]};
    // end else begin
        // prbs_seq_Q_t <= prbs_seq_Q_key;
    end
end

wire [15:0] prbs_seq_Q;
assign prbs_seq_Q = {prbs_seq_Q_t[0], prbs_seq_Q_t[1], prbs_seq_Q_t[2], prbs_seq_Q_t[3], prbs_seq_Q_t[4], prbs_seq_Q_t[5], 
                     prbs_seq_Q_t[6], prbs_seq_Q_t[7], prbs_seq_Q_t[8], prbs_seq_Q_t[9], prbs_seq_Q_t[10], prbs_seq_Q_t[11], 
                     prbs_seq_Q_t[12], prbs_seq_Q_t[13], prbs_seq_Q_t[14], prbs_seq_Q_t[15]};

assign prbs_data_I = prbs_seq_I[11:0];
assign prbs_data_Q = prbs_seq_Q[11:0];

endmodule //prbs_generator_IQ