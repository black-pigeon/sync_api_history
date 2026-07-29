`timescale 1ns / 1ps
`default_nettype none

module tb_m300_flash_stream_fifo;
    reg          clk = 1'b0;
    reg          rst = 1'b1;
    reg  [127:0] tdata = 128'd0;
    reg  [15:0]  tkeep = 16'd0;
    reg          tvalid = 1'b0;
    wire         tready;
    wire [7:0]   byte_data;
    wire         byte_valid;
    reg          byte_ready = 1'b0;
    wire [5:0]   byte_count;
    integer      errors = 0;
    integer      i;

    m300_flash_stream_fifo #(
        .DEPTH(2),
        .COUNT_WIDTH(6)
    ) dut (
        .clk(clk), .rst(rst),
        .s_axis_tdata(tdata), .s_axis_tkeep(tkeep),
        .s_axis_tvalid(tvalid), .s_axis_tready(tready),
        .byte_data(byte_data), .byte_valid(byte_valid),
        .byte_ready(byte_ready), .byte_count(byte_count)
    );

    always #5 clk = ~clk;

    task send_beat;
        input [127:0] data;
        input [15:0] keep;
        begin
            @(negedge clk);
            while (!tready)
                @(negedge clk);
            tdata = data;
            tkeep = keep;
            tvalid = 1'b1;
            @(negedge clk);
            tvalid = 1'b0;
            tkeep = 16'd0;
        end
    endtask

    task expect_byte;
        input [7:0] expected;
        begin
            @(negedge clk);
            while (!byte_valid)
                @(negedge clk);
            if (byte_data !== expected) begin
                $display("FAIL byte expected=%02x actual=%02x", expected, byte_data);
                errors = errors + 1;
            end
            byte_ready = 1'b1;
            @(negedge clk);
            byte_ready = 1'b0;
        end
    endtask

    function [127:0] sequential_beat;
        input [7:0] base;
        integer lane;
        begin
            sequential_beat = 128'd0;
            for (lane = 0; lane < 16; lane = lane + 1)
                sequential_beat[lane*8 +: 8] = base + lane;
        end
    endfunction

    initial begin
        repeat (3) @(posedge clk);
        @(negedge clk);
        rst = 1'b0;

        // Current word plus two queued words exercises the full boundary.
        send_beat(sequential_beat(8'h00), 16'hffff);
        send_beat(sequential_beat(8'h10), 16'hffff);
        send_beat(sequential_beat(8'h20), 16'hffff);
        @(negedge clk);
        if (byte_count !== 6'd48 || tready !== 1'b0) begin
            $display("FAIL full count=%0d ready=%b", byte_count, tready);
            errors = errors + 1;
        end

        for (i = 0; i < 48; i = i + 1)
            expect_byte(i[7:0]);

        // Sparse tkeep bytes must be packed in ascending AXI byte-lane order.
        send_beat(sequential_beat(8'ha0), 16'h8089);
        expect_byte(8'ha0);
        expect_byte(8'ha3);
        expect_byte(8'ha7);
        expect_byte(8'haf);

        @(negedge clk);
        if (byte_count !== 0) begin
            $display("FAIL final byte_count=%0d", byte_count);
            errors = errors + 1;
        end

        if (errors == 0)
            $display("PASS tb_m300_flash_stream_fifo");
        else
            $fatal(1, "tb_m300_flash_stream_fifo: %0d errors", errors);
        $finish;
    end
endmodule

`default_nettype wire
