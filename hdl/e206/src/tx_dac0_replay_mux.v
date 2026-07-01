`default_nettype none
`timescale 1ns / 1ps

module tx_dac0_replay_mux (
    input  wire        clk,
    input  wire        rst,

    input  wire        replay_start,
    input  wire        replay_stop,

    input  wire [15:0] replay_i,
    input  wire [15:0] replay_q,
    input  wire        replay_valid,

    input  wire [15:0] uoe_i,
    input  wire [15:0] uoe_q,
    input  wire        uoe_valid,

    output wire [15:0] tx_i,
    output wire [15:0] tx_q,
    output wire        tx_valid
);

    reg [1:0] replay_start_del;
    reg [1:0] replay_stop_del;
    reg       replay_tx_path;

    always @(posedge clk) begin
        if (rst) begin
            replay_start_del <= 2'b00;
            replay_stop_del <= 2'b00;
            replay_tx_path <= 1'b0;
        end else begin
            replay_start_del <= {replay_start_del[0], replay_start};
            replay_stop_del <= {replay_stop_del[0], replay_stop};

            if (replay_start_del == 2'b01) begin
                replay_tx_path <= 1'b1;
            end else if (replay_stop_del == 2'b01) begin
                replay_tx_path <= 1'b0;
            end
        end
    end

    assign tx_i = replay_tx_path ? replay_i : uoe_i;
    assign tx_q = replay_tx_path ? replay_q : uoe_q;
    assign tx_valid = replay_tx_path ? replay_valid : uoe_valid;

endmodule

`default_nettype wire
