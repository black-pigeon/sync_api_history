`timescale 1ns / 1ps

module tb_rd_request_planner;

localparam [63:0] SQ_BASE_ADDR = 64'h0000_0001_0000_0000;
localparam [63:0] CQ_BASE_ADDR = 64'h0000_0001_0001_0000;
localparam [63:0] SQ_DB_ADDR   = 64'h0000_0000_6000_1000;
localparam [63:0] CQ_DB_ADDR   = 64'h0000_0000_6000_1004;
localparam [63:0] BUF_BASE     = 64'h0000_0001_0010_0000;

reg          clk;
reg          rst_n;
reg          rd_start;
reg  [63:0]  rd_start_lba;
reg  [31:0]  rd_byte_len;
reg  [63:0]  rd_buf_base;
wire         rd_busy;
wire         rd_done;
wire         rd_error;

wire         cmd_valid;
reg          cmd_ready;
wire [7:0]   cmd_cid;
wire [63:0]  cmd_sq_addr;
wire [63:0]  cmd_prp1_addr;
wire [31:0]  cmd_prp1_len;
wire [63:0]  sq_tail_db_addr;
wire [31:0]  sq_tail_db_data;
wire [63:0]  cq_head_db_addr;
wire [31:0]  cq_head_db_data;
wire [511:0] cmd_context;

reg          txn_cmd_done;
reg          txn_cmd_error;
wire [7:0]   debug_state;
wire [15:0]  debug_sq_tail;
wire [15:0]  debug_cq_head;

integer error_count;

rd_request_planner #(
    .SQ_BASE_ADDR(SQ_BASE_ADDR),
    .CQ_BASE_ADDR(CQ_BASE_ADDR),
    .SQ_TAIL_DB_ADDR(SQ_DB_ADDR),
    .CQ_HEAD_DB_ADDR(CQ_DB_ADDR)
) dut (
    .clk               (clk),
    .rst_n             (rst_n),
    .rd_start          (rd_start),
    .rd_start_lba      (rd_start_lba),
    .rd_byte_len       (rd_byte_len),
    .rd_buf_base       (rd_buf_base),
    .rd_busy           (rd_busy),
    .rd_done           (rd_done),
    .rd_error          (rd_error),
    .nsid              (32'd1),
    .nvme_mdts         (8'd1),
    .nvme_namespace_size(64'h0000_0000_0001_0000),
    .nvme_lbads        (8'd9),
    .nvme_lba_size_bytes(32'd512),
    .io_queue_size     (16'd4),
    .cmd_valid         (cmd_valid),
    .cmd_ready         (cmd_ready),
    .cmd_cid           (cmd_cid),
    .cmd_sq_addr       (cmd_sq_addr),
    .cmd_prp1_addr     (cmd_prp1_addr),
    .cmd_prp1_len      (cmd_prp1_len),
    .sq_tail_db_addr   (sq_tail_db_addr),
    .sq_tail_db_data   (sq_tail_db_data),
    .cq_head_db_addr   (cq_head_db_addr),
    .cq_head_db_data   (cq_head_db_data),
    .cmd_context       (cmd_context),
    .txn_cmd_done      (txn_cmd_done),
    .txn_cmd_error     (txn_cmd_error),
    .debug_state       (debug_state),
    .debug_sq_tail     (debug_sq_tail),
    .debug_cq_head     (debug_cq_head)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n         = 1'b0;
    rd_start     = 1'b0;
    rd_start_lba = 64'd0;
    rd_byte_len  = 32'd0;
    rd_buf_base  = 64'd0;
    cmd_ready    = 1'b0;
    txn_cmd_done = 1'b0;
    txn_cmd_error = 1'b0;
    error_count  = 0;

    repeat (6) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    start_write(64'h1234, 32'd4096, BUF_BASE);
    wait (cmd_valid == 1'b1);
    #1;
    check_equal_8 ("cmd_cid", cmd_cid, 8'd0);
    check_equal_64("cmd_sq_addr", cmd_sq_addr, SQ_BASE_ADDR);
    check_equal_64("cmd_prp1_addr", cmd_prp1_addr, BUF_BASE);
    check_equal_32("cmd_prp1_len", cmd_prp1_len, 32'd4096);
    check_equal_64("sq_tail_db_addr", sq_tail_db_addr, SQ_DB_ADDR);
    check_equal_32("sq_tail_db_data", sq_tail_db_data, 32'd1);
    check_equal_64("cq_head_db_addr", cq_head_db_addr, CQ_DB_ADDR);
    check_equal_32("cq_head_db_data", cq_head_db_data, 32'd1);
    check_equal_8 ("opcode", cmd_context[7:0], 8'h02);
    check_equal_16("cid", cmd_context[31:16], 16'd0);
    check_equal_32("nsid", cmd_context[63:32], 32'd1);
    check_equal_64("prp1", cmd_context[191:128], BUF_BASE);
    check_equal_64("prp2", cmd_context[255:192], 64'd0);
    check_equal_64("slba", {cmd_context[383:352], cmd_context[351:320]}, 64'h1234);
    check_equal_16("nlb", cmd_context[399:384], 16'd7);

    @(posedge clk);
    cmd_ready <= 1'b1;
    @(posedge clk);
    cmd_ready <= 1'b0;

    repeat (4) @(posedge clk);
    txn_cmd_done <= 1'b1;
    txn_cmd_error <= 1'b0;
    @(posedge clk);
    txn_cmd_done <= 1'b0;

    wait (rd_done == 1'b1);
    #1;
    check_equal_1("rd_error", rd_error, 1'b0);

    start_write(64'h2000, 32'd16384, BUF_BASE);
    wait (cmd_valid == 1'b1);
    #1;
    check_equal_8 ("cmd1_cid", cmd_cid, 8'd1);
    check_equal_64("cmd1_sq_addr", cmd_sq_addr, SQ_BASE_ADDR + 64'd64);
    check_equal_64("cmd1_prp1_addr", cmd_prp1_addr, BUF_BASE);
    check_equal_32("cmd1_prp1_len", cmd_prp1_len, 32'd8192);
    check_equal_32("cmd1_sq_tail_db_data", sq_tail_db_data, 32'd2);
    check_equal_32("cmd1_cq_head_db_data", cq_head_db_data, 32'd2);
    check_equal_64("cmd1_prp2", cmd_context[255:192], BUF_BASE + 64'd4096);
    check_equal_64("cmd1_slba", {cmd_context[383:352], cmd_context[351:320]}, 64'h2000);
    check_equal_16("cmd1_nlb", cmd_context[399:384], 16'd15);

    @(posedge clk);
    cmd_ready <= 1'b1;
    @(posedge clk);
    cmd_ready <= 1'b0;

    repeat (4) @(posedge clk);
    txn_cmd_done <= 1'b1;
    txn_cmd_error <= 1'b0;
    @(posedge clk);
    txn_cmd_done <= 1'b0;

    wait (cmd_valid == 1'b1);
    #1;
    check_equal_8 ("cmd2_cid", cmd_cid, 8'd2);
    check_equal_64("cmd2_sq_addr", cmd_sq_addr, SQ_BASE_ADDR + 64'd128);
    check_equal_64("cmd2_prp1_addr", cmd_prp1_addr, BUF_BASE + 64'd8192);
    check_equal_32("cmd2_prp1_len", cmd_prp1_len, 32'd8192);
    check_equal_32("cmd2_sq_tail_db_data", sq_tail_db_data, 32'd3);
    check_equal_32("cmd2_cq_head_db_data", cq_head_db_data, 32'd3);
    check_equal_64("cmd2_prp2", cmd_context[255:192], BUF_BASE + 64'd12288);
    check_equal_64("cmd2_slba", {cmd_context[383:352], cmd_context[351:320]}, 64'h2010);
    check_equal_16("cmd2_nlb", cmd_context[399:384], 16'd15);

    @(posedge clk);
    cmd_ready <= 1'b1;
    @(posedge clk);
    cmd_ready <= 1'b0;

    repeat (4) @(posedge clk);
    txn_cmd_done <= 1'b1;
    txn_cmd_error <= 1'b0;
    @(posedge clk);
    txn_cmd_done <= 1'b0;

    wait (rd_done == 1'b1);
    #1;
    check_equal_1("split_read_error", rd_error, 1'b0);

    repeat (5) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: rd_request_planner one_rd descriptor");
    end
    else begin
        $display("TB FAIL: rd_request_planner error_count=%0d", error_count);
    end
    $finish;
end

task start_write;
    input [63:0] lba;
    input [31:0] bytes;
    input [63:0] buf_addr;
    begin
        @(posedge clk);
        rd_start_lba <= lba;
        rd_byte_len  <= bytes;
        rd_buf_base  <= buf_addr;
        rd_start     <= 1'b1;
        @(posedge clk);
        rd_start     <= 1'b0;
    end
endtask

task check_equal_1;
    input [8*32-1:0] name;
    input            got;
    input            exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=%b exp=%b", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_8;
    input [8*32-1:0] name;
    input [7:0]      got;
    input [7:0]      exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_16;
    input [8*32-1:0] name;
    input [15:0]     got;
    input [15:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_32;
    input [8*32-1:0] name;
    input [31:0]     got;
    input [31:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_64;
    input [8*32-1:0] name;
    input [63:0]     got;
    input [63:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

endmodule
