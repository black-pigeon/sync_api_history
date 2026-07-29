`timescale 1ns / 1ps
`default_nettype none

module ICAPE2 #(
    parameter [31:0] DEVICE_ID = 32'd0,
    parameter ICAP_WIDTH = "X32",
    parameter SIM_CFG_FILE_NAME = "NONE"
) (
    output wire [31:0] O,
    input  wire        CLK,
    input  wire        CSIB,
    input  wire [31:0] I,
    input  wire        RDWRB
);
    assign O = 32'd0;
endmodule

module tb_multiboot_ctrl;
    reg         clk = 1'b0;
    reg         rst_n = 1'b0;
    reg         start = 1'b0;
    reg  [31:0] address = 32'h00a0_007f;
    wire        busy;
    integer     errors = 0;

    multiboot_ctrl dut (
        .clk(clk),
        .rst_n(rst_n),
        .multiboot_start(start),
        .multiboot_addr(address),
        .busy(busy)
    );

    always #5 clk = ~clk;

    task expect_word;
        input [3:0] expected_state;
        input [31:0] expected_word;
        begin
            @(negedge clk);
            if (dut.state !== expected_state || dut.icap_word !== expected_word ||
                dut.icap_csib !== 1'b0 || dut.icap_rdwrb !== 1'b0) begin
                $display("FAIL state=%0d word=%08x", dut.state, dut.icap_word);
                errors = errors + 1;
            end
        end
    endtask

    initial begin
        repeat (2) @(posedge clk);
        rst_n <= 1'b1;
        @(posedge clk);
        start <= 1'b1;
        @(posedge clk);
        start <= 1'b0;

        expect_word(4'd1, 32'hffff_ffff);
        expect_word(4'd2, 32'haa99_5566);
        expect_word(4'd3, 32'h2000_0000);
        expect_word(4'd4, 32'h3002_0001);
        // The controller must discard the unrepresentable low address byte.
        expect_word(4'd5, 32'h0000_a000);
        expect_word(4'd6, 32'h3000_8001);
        expect_word(4'd7, 32'h0000_000f);
        expect_word(4'd8, 32'h2000_0000);

        repeat (2) @(negedge clk);
        if (busy !== 1'b0) begin
            $display("FAIL busy did not clear");
            errors = errors + 1;
        end

        if (errors == 0)
            $display("PASS tb_multiboot_ctrl");
        else
            $fatal(1, "tb_multiboot_ctrl: %0d errors", errors);
        $finish;
    end
endmodule

`default_nettype wire
