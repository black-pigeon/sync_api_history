`timescale 1ns / 1ps

module dds_source(
    input   wire            clk                     ,
    input   wire            rst                     ,
    input   wire   [31:0]   tx_dds_freq_ctrl_word   ,

    output  wire            tx_dds_valid            ,
    output  wire   [15:0]   tx_dds_real             ,
    output  wire   [15:0]   tx_dds_imag
    );

    reg [31:0] phase_acc = 32'd0;

    always @(posedge clk) begin
        if (rst) begin
            phase_acc <= 32'd0;
        end else begin
            phase_acc <= phase_acc + tx_dds_freq_ctrl_word;
        end
    end

    function [15:0] tri_sin;
        input [15:0] phase;
        reg   [15:0] amp;
        begin
            amp = {1'b0, phase[13:0], 1'b0};
            case (phase[15:14])
                2'b00: tri_sin = amp;
                2'b01: tri_sin = {1'b0, ~phase[13:0], 1'b0};
                2'b10: tri_sin = (~amp) + 16'd1;
                default: tri_sin = (~{1'b0, ~phase[13:0], 1'b0}) + 16'd1;
            endcase
        end
    endfunction

    assign tx_dds_valid = ~rst;
    assign tx_dds_real = tri_sin(phase_acc[31:16] + 16'h4000);
    assign tx_dds_imag = tri_sin(phase_acc[31:16]);

endmodule
