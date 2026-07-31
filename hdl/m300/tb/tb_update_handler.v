`timescale 1ns / 1ps
`default_nettype none

module tb_update_handler;
    reg         clk = 1'b0;
    reg         rst = 1'b1;
    reg         mode = 1'b0;
    reg [13:0]  buffer_count = 14'd0;
    reg [31:0]  erase_addr = 32'h00a0_0000;
    reg [31:0]  erase_count = 32'd2;
    reg         erase_start = 1'b0;
    reg         erase_spi_done = 1'b0;
    wire        erase_done;
    reg [31:0]  program_addr = 32'h00a0_0000;
    reg         program_start = 1'b0;
    reg         program_stop = 1'b0;
    reg         ack_4k = 1'b0;
    reg         pp_done = 1'b0;
    reg         controller_ready = 1'b0;
    wire        done_4k;
    wire        erase_issue;
    wire [31:0] erase_issue_addr;
    wire        program_issue;
    wire [31:0] program_issue_addr;
    wire        busy;
    integer     errors = 0;
    integer     page;

    update_handler dut (
        .clk(clk), .rst(rst), .flash_update_mode(mode),
        .flash_buffer_count(buffer_count),
        .erase_block_base_addr(erase_addr),
        .erase_block_num(erase_count), .erase_start(erase_start),
        .spi_block_erase_done(erase_spi_done), .erase_done(erase_done),
        .update_base_addr(program_addr), .update_start(program_start),
        .update_stop(program_stop), .update_4k_ack(ack_4k),
        .spi_pp256_done(pp_done),
        .spi_controller_ready(controller_ready),
        .update_4k_done(done_4k),
        .spi_sector_erase_start(erase_issue),
        .spi_block_erase_addr(erase_issue_addr),
        .spi_page_program_start(program_issue),
        .spi_sector_pp_addr(program_issue_addr), .busy(busy)
    );

    always #5 clk = ~clk;

    task pulse_erase_done;
        begin
            @(negedge clk); erase_spi_done = 1'b1;
            @(negedge clk); erase_spi_done = 1'b0;
        end
    endtask

    task complete_page;
        input [31:0] expected_addr;
        begin
            while (!program_issue)
                @(negedge clk);
            if (program_issue_addr !== expected_addr) begin
                $display("FAIL page address expected=%08x actual=%08x",
                         expected_addr, program_issue_addr);
                errors = errors + 1;
            end
            @(negedge clk); pp_done = 1'b1;
            @(negedge clk); pp_done = 1'b0;
        end
    endtask

    initial begin
        repeat (3) @(posedge clk);
        @(negedge clk); rst = 1'b0; mode = 1'b1;

        // An erase request must wait until the SPI controller can accept it.
        @(negedge clk); erase_start = 1'b1;
        @(negedge clk); erase_start = 1'b0;
        repeat (3) begin
            @(negedge clk);
            if (erase_issue) begin
                $display("FAIL erase issued before controller ready");
                errors = errors + 1;
            end
        end
        controller_ready = 1'b1;
        while (!erase_issue) @(negedge clk);
        if (erase_issue_addr !== 32'h00a0_0000) begin
            $display("FAIL first erase address=%08x", erase_issue_addr);
            errors = errors + 1;
        end
        controller_ready = 1'b0;
        pulse_erase_done();
        controller_ready = 1'b1;
        while (!erase_issue) @(negedge clk);
        if (erase_issue_addr !== 32'h00a1_0000) begin
            $display("FAIL second erase address=%08x", erase_issue_addr);
            errors = errors + 1;
        end
        controller_ready = 1'b0;
        pulse_erase_done();
        @(negedge clk);
        if (!erase_done || busy) begin
            $display("FAIL erase completion done=%b busy=%b", erase_done, busy);
            errors = errors + 1;
        end

        // Sixteen pages form one 4 KiB acknowledgement boundary.
        buffer_count = 14'd256;
        controller_ready = 1'b1;
        @(negedge clk); program_start = 1'b1;
        @(negedge clk); program_start = 1'b0;
        for (page = 0; page < 16; page = page + 1)
            complete_page(32'h00a0_0000 + page * 256);
        while (!done_4k) @(negedge clk);
        repeat (3) begin
            @(negedge clk);
            if (program_issue) begin
                $display("FAIL page issued while waiting for ACK4");
                errors = errors + 1;
            end
        end
        ack_4k = 1'b1;
        @(negedge clk); ack_4k = 1'b0;
        complete_page(32'h00a0_1000);

        // STOP waits for an in-flight page and then returns to idle.
        while (!program_issue) @(negedge clk);
        program_stop = 1'b1;
        @(negedge clk); program_stop = 1'b0; pp_done = 1'b1;
        @(negedge clk); pp_done = 1'b0;
        repeat (4) @(negedge clk);
        if (busy) begin
            $display("FAIL handler did not stop");
            errors = errors + 1;
        end

        if (errors == 0)
            $display("PASS tb_update_handler");
        else
            $fatal(1, "tb_update_handler: %0d errors", errors);
        $finish;
    end
endmodule

`default_nettype wire
