`timescale 1ns / 1ps

module tb_prp_reorder;

localparam [63:0] BASE_ADDR = 64'h0000_0001_3000_0000;

reg          clk;
reg          rst_n;
reg          cmd_start;
reg  [63:0]  cmd_prp_base;
reg  [31:0]  cmd_bytes;
reg          prp_valid;
reg  [63:0]  prp_addr;
reg  [255:0] prp_data;
reg  [31:0]  prp_keep;
reg          prp_last;
wire         m_axis_tvalid;
reg          m_axis_tready;
wire [255:0] m_axis_tdata;
wire [31:0]  m_axis_tkeep;
wire         m_axis_tlast;
wire         cmd_recv_done;
wire         cmd_out_done;
wire         busy;
wire         reorder_error;
wire [31:0]  debug_recv_bytes;
wire [31:0]  debug_out_bytes;
wire [3:0]   debug_state;

integer error_count;

prp_reorder dut (
    .clk              (clk),
    .rst_n            (rst_n),
    .cmd_start        (cmd_start),
    .cmd_prp_base     (cmd_prp_base),
    .cmd_bytes        (cmd_bytes),
    .prp_valid        (prp_valid),
    .prp_addr         (prp_addr),
    .prp_data         (prp_data),
    .prp_keep         (prp_keep),
    .prp_last         (prp_last),
    .m_axis_tvalid    (m_axis_tvalid),
    .m_axis_tready    (m_axis_tready),
    .m_axis_tdata     (m_axis_tdata),
    .m_axis_tkeep     (m_axis_tkeep),
    .m_axis_tlast     (m_axis_tlast),
    .cmd_recv_done    (cmd_recv_done),
    .cmd_out_done     (cmd_out_done),
    .busy             (busy),
    .reorder_error    (reorder_error),
    .debug_recv_bytes (debug_recv_bytes),
    .debug_out_bytes  (debug_out_bytes),
    .debug_state      (debug_state)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n         = 1'b0;
    cmd_start     = 1'b0;
    cmd_prp_base  = 64'd0;
    cmd_bytes     = 32'd0;
    prp_valid     = 1'b0;
    prp_addr      = 64'd0;
    prp_data      = 256'd0;
    prp_keep      = 32'd0;
    prp_last      = 1'b0;
    m_axis_tready = 1'b1;
    error_count   = 0;

    repeat (8) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    run_out_of_order_full_beats;
    run_partial_last_beat;
    run_duplicate_write_error;
    run_unaligned_addr_error;
    run_too_large_cmd_error;

    repeat (10) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: prp_reorder single cmd reorder");
    end
    else begin
        $display("TB FAIL: prp_reorder error_count=%0d", error_count);
    end
    $finish;
end

task run_out_of_order_full_beats;
    begin
        $display("CASE: out_of_order_full_beats");
        start_cmd(BASE_ADDR, 32'd128);
        drive_prp(BASE_ADDR + 64'd64,  make_data(32'd2), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE_ADDR,           make_data(32'd0), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE_ADDR + 64'd96,  make_data(32'd3), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE_ADDR + 64'd32,  make_data(32'd1), 32'hFFFF_FFFF, 1'b1);

        wait (cmd_recv_done == 1'b1);
        check_equal_32("full_recv_bytes", debug_recv_bytes, 32'd128);
        check_axis_beat("full_out0", make_data(32'd0), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("full_out1", make_data(32'd1), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("full_out2", make_data(32'd2), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("full_out3", make_data(32'd3), 32'hFFFF_FFFF, 1'b1);
        wait (cmd_out_done == 1'b1);
        check_equal_32("full_out_bytes", debug_out_bytes, 32'd128);
        check_equal_1 ("full_no_error", reorder_error, 1'b0);
        repeat (2) @(posedge clk);
    end
endtask

task run_partial_last_beat;
    begin
        $display("CASE: partial_last_beat");
        start_cmd(BASE_ADDR + 64'h1000, 32'd80);
        drive_prp(BASE_ADDR + 64'h1000 + 64'd32, make_data(32'd11), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE_ADDR + 64'h1000,          make_data(32'd10), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE_ADDR + 64'h1000 + 64'd64, make_data(32'd12), 32'h0000_FFFF, 1'b1);

        wait (cmd_recv_done == 1'b1);
        check_axis_beat("partial_out0", make_data(32'd10), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("partial_out1", make_data(32'd11), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("partial_out2", make_data(32'd12), 32'h0000_FFFF, 1'b1);
        wait (cmd_out_done == 1'b1);
        check_equal_32("partial_out_bytes", debug_out_bytes, 32'd80);
        check_equal_1 ("partial_no_error", reorder_error, 1'b0);
        repeat (2) @(posedge clk);
    end
endtask

task run_duplicate_write_error;
    begin
        $display("CASE: duplicate_write_error");
        start_cmd(BASE_ADDR + 64'h2000, 32'd64);
        drive_prp(BASE_ADDR + 64'h2000, make_data(32'd20), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE_ADDR + 64'h2000, make_data(32'd21), 32'hFFFF_FFFF, 1'b0);
        repeat (3) @(posedge clk);
        check_equal_1("dup_error", reorder_error, 1'b1);
    end
endtask

task run_unaligned_addr_error;
    begin
        $display("CASE: unaligned_addr_error");
        start_cmd(BASE_ADDR + 64'h3000, 32'd64);
        drive_prp(BASE_ADDR + 64'h3004, make_data(32'd30), 32'hFFFF_FFFF, 1'b0);
        repeat (3) @(posedge clk);
        check_equal_1("unaligned_error", reorder_error, 1'b1);
    end
endtask

task run_too_large_cmd_error;
    begin
        $display("CASE: too_large_cmd_error");
        start_cmd(BASE_ADDR + 64'h4000, 32'd524320);
        repeat (3) @(posedge clk);
        check_equal_1("too_large_error", reorder_error, 1'b1);
    end
endtask

task start_cmd;
    input [63:0] base;
    input [31:0] bytes;
    begin
        @(posedge clk);
        cmd_prp_base <= base;
        cmd_bytes    <= bytes;
        cmd_start    <= 1'b1;
        @(posedge clk);
        cmd_start    <= 1'b0;
    end
endtask

task drive_prp;
    input [63:0]  addr;
    input [255:0] data;
    input [31:0]  keep;
    input         last;
    begin
        @(posedge clk);
        prp_addr  <= addr;
        prp_data  <= data;
        prp_keep  <= keep;
        prp_last  <= last;
        prp_valid <= 1'b1;
        @(posedge clk);
        prp_valid <= 1'b0;
        prp_addr  <= 64'd0;
        prp_data  <= 256'd0;
        prp_keep  <= 32'd0;
        prp_last  <= 1'b0;
    end
endtask

task check_axis_beat;
    input [8*32-1:0] name;
    input [255:0]    exp_data;
    input [31:0]     exp_keep;
    input            exp_last;
    begin
        wait (m_axis_tvalid == 1'b1);
        #1;
        check_equal_256({name, "_data"}, m_axis_tdata, exp_data);
        check_equal_32 ({name, "_keep"}, m_axis_tkeep, exp_keep);
        check_equal_1  ({name, "_last"}, m_axis_tlast, exp_last);
        @(posedge clk);
        #1;
    end
endtask

function [255:0] make_data;
    input [31:0] idx;
    begin
        make_data = {
            32'hA700_0000 | idx,
            32'hA600_0000 | idx,
            32'hA500_0000 | idx,
            32'hA400_0000 | idx,
            32'hA300_0000 | idx,
            32'hA200_0000 | idx,
            32'hA100_0000 | idx,
            32'hA000_0000 | idx
        };
    end
endfunction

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

task check_equal_32;
    input [8*32-1:0] name;
    input [31:0]     got;
    input [31:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%08h exp=0x%08h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_256;
    input [8*32-1:0] name;
    input [255:0]    got;
    input [255:0]    exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%064h exp=0x%064h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

endmodule

`ifndef USE_BRAM_PING_IP
module bram_ping (
    input  wire         clka,
    input  wire         ena,
    input  wire         wea,
    input  wire [13:0]  addra,
    input  wire [255:0] dina,
    output reg  [255:0] douta
);

reg [255:0] mem [0:16383];

always @(posedge clka) begin
    if (ena) begin
        if (wea) begin
            mem[addra] <= dina;
        end
        douta <= mem[addra];
    end
end

endmodule
`endif
