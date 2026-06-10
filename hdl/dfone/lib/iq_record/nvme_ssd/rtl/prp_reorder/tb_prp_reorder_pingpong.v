`timescale 1ns / 1ps

module tb_prp_reorder_pingpong;

localparam [63:0] BASE0 = 64'h0000_0001_3000_0000;
localparam [63:0] BASE1 = 64'h0000_0001_3001_0000;

reg          clk;
reg          rst_n;
reg          cmd_start;
wire         cmd_ready;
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

integer error_count;
integer ping_write_count;
integer pong_write_count;
integer ping_read_count;
integer pong_read_count;

prp_reorder_pingpong #(
    .DATA_WIDTH    (256),
    .KEEP_WIDTH    (32),
    .MAX_CMD_BYTES (32'd131072),
    .ADDR_WIDTH    (12)
) dut (
    .clk              (clk),
    .rst_n            (rst_n),
    .cmd_start        (cmd_start),
    .cmd_ready        (cmd_ready),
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
    .reorder_error    (reorder_error)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    error_count = 0;
    init_inputs;
    reset_dut;

    run_single_cmd_out_of_order;
    reset_dut;

    run_axis_incremental_data_order;
    reset_dut;

    run_pingpong_overlap;
    reset_dut;

    run_partial_last_beat;
    reset_dut;

    run_axis_stream_efficiency;
    reset_dut;

    run_unaligned_addr_error;
    reset_dut;

    run_too_large_cmd_error;

    repeat (10) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: prp_reorder_pingpong");
    end
    else begin
        $display("TB FAIL: prp_reorder_pingpong error_count=%0d", error_count);
    end
    $finish;
end

always @(posedge clk) begin
    if (!rst_n) begin
        ping_write_count <= 0;
        pong_write_count <= 0;
        ping_read_count  <= 0;
        pong_read_count  <= 0;
    end
    else begin
        if (dut.ping_ena_w && dut.ping_wea_w[0]) begin
            ping_write_count <= ping_write_count + 1;
        end
        if (dut.pong_ena_w && dut.pong_wea_w[0]) begin
            pong_write_count <= pong_write_count + 1;
        end
        if (dut.ping_ena_w && !dut.ping_wea_w[0]) begin
            ping_read_count <= ping_read_count + 1;
        end
        if (dut.pong_ena_w && !dut.pong_wea_w[0]) begin
            pong_read_count <= pong_read_count + 1;
        end
    end
end

task init_inputs;
    begin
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
    end
endtask

task reset_dut;
    begin
        rst_n         = 1'b0;
        cmd_start     = 1'b0;
        prp_valid     = 1'b0;
        m_axis_tready = 1'b1;
        repeat (8) @(posedge clk);
        rst_n = 1'b1;
        repeat (4) @(posedge clk);
    end
endtask

task run_single_cmd_out_of_order;
    begin
        $display("CASE: single_cmd_out_of_order");
        start_cmd(BASE0, 32'd128);
        drive_prp(BASE0 + 64'd64, make_data(32'd2), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0,          make_data(32'd0), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'd96, make_data(32'd3), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'd32, make_data(32'd1), 32'hFFFF_FFFF, 1'b1);

        wait (cmd_recv_done == 1'b1);
        check_axis_beat("single_out0", make_data(32'd0), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("single_out1", make_data(32'd1), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("single_out2", make_data(32'd2), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("single_out3", make_data(32'd3), 32'hFFFF_FFFF, 1'b1);
        wait (cmd_out_done == 1'b1);
        check_equal_1("single_no_error", reorder_error, 1'b0);
    end
endtask

task run_axis_incremental_data_order;
    begin
        $display("CASE: axis_incremental_data_order");
        start_cmd(BASE0 + 64'h1000, 32'd256);
        drive_prp(BASE0 + 64'h1000 + 64'd160, make_increment_data(32'd5), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd32,  make_increment_data(32'd1), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd224, make_increment_data(32'd7), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd0,   make_increment_data(32'd0), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd96,  make_increment_data(32'd3), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd64,  make_increment_data(32'd2), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd192, make_increment_data(32'd6), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h1000 + 64'd128, make_increment_data(32'd4), 32'hFFFF_FFFF, 1'b1);

        wait (cmd_recv_done == 1'b1);
        check_axis_increment_beat("inc_out0", 32'd0, 1'b0);
        check_axis_increment_beat("inc_out1", 32'd1, 1'b0);
        check_axis_increment_beat("inc_out2", 32'd2, 1'b0);
        check_axis_increment_beat("inc_out3", 32'd3, 1'b0);
        check_axis_increment_beat("inc_out4", 32'd4, 1'b0);
        check_axis_increment_beat("inc_out5", 32'd5, 1'b0);
        check_axis_increment_beat("inc_out6", 32'd6, 1'b0);
        check_axis_increment_beat("inc_out7", 32'd7, 1'b1);
        wait (cmd_out_done == 1'b1);
        check_equal_1("incremental_no_error", reorder_error, 1'b0);
    end
endtask
task run_pingpong_overlap;
    integer ping_w_before;
    integer pong_w_before;
    integer ping_r_before;
    integer pong_r_before;
    begin
        $display("CASE: pingpong_overlap");
        m_axis_tready = 1'b0;
        ping_w_before = ping_write_count;
        pong_w_before = pong_write_count;
        ping_r_before = ping_read_count;
        pong_r_before = pong_read_count;

        start_cmd(BASE0, 32'd128);
        drive_prp(BASE0 + 64'd96, make_data(32'd103), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0,          make_data(32'd100), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'd64, make_data(32'd102), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'd32, make_data(32'd101), 32'hFFFF_FFFF, 1'b1);
        wait (cmd_recv_done == 1'b1);
        check_equal_1("overlap_bank0_full", dut.bank_full_reg[0], 1'b1);

        repeat (8) @(posedge clk);
        check_equal_1("overlap_cmd_ready", cmd_ready, 1'b1);

        start_cmd(BASE1, 32'd96);
        drive_prp(BASE1 + 64'd32, make_data(32'd201), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE1 + 64'd64, make_data(32'd202), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE1,          make_data(32'd200), 32'hFFFF_FFFF, 1'b1);
        wait (cmd_recv_done == 1'b1);
        check_equal_1("overlap_bank1_full", dut.bank_full_reg[1], 1'b1);

        if ((ping_write_count - ping_w_before) == 0) begin
            $display("ERROR overlap_ping_write_count no ping write");
            error_count = error_count + 1;
        end
        if ((pong_write_count - pong_w_before) == 0) begin
            $display("ERROR overlap_pong_write_count no pong write");
            error_count = error_count + 1;
        end

        m_axis_tready = 1'b1;
        check_axis_beat("overlap_cmd0_out0", make_data(32'd100), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("overlap_cmd0_out1", make_data(32'd101), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("overlap_cmd0_out2", make_data(32'd102), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("overlap_cmd0_out3", make_data(32'd103), 32'hFFFF_FFFF, 1'b1);
        wait (cmd_out_done == 1'b1);

        check_axis_beat("overlap_cmd1_out0", make_data(32'd200), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("overlap_cmd1_out1", make_data(32'd201), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("overlap_cmd1_out2", make_data(32'd202), 32'hFFFF_FFFF, 1'b1);
        wait (cmd_out_done == 1'b1);

        if ((ping_read_count - ping_r_before) == 0) begin
            $display("ERROR overlap_ping_read_count no ping read");
            error_count = error_count + 1;
        end
        if ((pong_read_count - pong_r_before) == 0) begin
            $display("ERROR overlap_pong_read_count no pong read");
            error_count = error_count + 1;
        end
        check_equal_1("overlap_no_error", reorder_error, 1'b0);
    end
endtask

task run_partial_last_beat;
    begin
        $display("CASE: partial_last_beat");
        start_cmd(BASE0 + 64'h2000, 32'd80);
        drive_prp(BASE0 + 64'h2000 + 64'd32, make_data(32'd11), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h2000,          make_data(32'd10), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h2000 + 64'd64, make_data(32'd12), 32'h0000_FFFF, 1'b1);

        wait (cmd_recv_done == 1'b1);
        check_axis_beat("partial_out0", make_data(32'd10), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("partial_out1", make_data(32'd11), 32'hFFFF_FFFF, 1'b0);
        check_axis_beat("partial_out2", make_data(32'd12), 32'h0000_FFFF, 1'b1);
        wait (cmd_out_done == 1'b1);
        check_equal_1("partial_no_error", reorder_error, 1'b0);
    end
endtask

task run_axis_stream_efficiency;
    integer beats;
    integer valid_cycles;
    integer start_cycle;
    integer end_cycle;
    begin
        $display("CASE: axis_stream_efficiency");
        start_cmd(BASE0 + 64'h4000, 32'd4096);

        for (beats = 0; beats < 128; beats = beats + 1) begin
            drive_prp(BASE0 + 64'h4000 + (beats * 32),
                      make_data(32'd300 + beats),
                      32'hFFFF_FFFF,
                      (beats == 127));
        end

        wait (cmd_recv_done == 1'b1);
        wait (m_axis_tvalid == 1'b1);
        start_cycle = $time / 10;
        valid_cycles = 0;

        while (cmd_out_done != 1'b1) begin
            @(posedge clk);
            if (m_axis_tvalid && m_axis_tready) begin
                valid_cycles = valid_cycles + 1;
            end
        end

        end_cycle = $time / 10;
        check_equal_32("stream_beats", valid_cycles, 32'd128);

        if ((end_cycle - start_cycle) > 132) begin
            $display("ERROR stream_efficiency cycles=%0d exp<=132", end_cycle - start_cycle);
            error_count = error_count + 1;
        end

        check_equal_1("stream_no_error", reorder_error, 1'b0);
    end
endtask

task run_duplicate_write_error;
    begin
        $display("CASE: duplicate_write_error");
        start_cmd(BASE0 + 64'h4000, 32'd64);
        drive_prp(BASE0 + 64'h4000, make_data(32'd20), 32'hFFFF_FFFF, 1'b0);
        drive_prp(BASE0 + 64'h4000, make_data(32'd21), 32'hFFFF_FFFF, 1'b0);
        repeat (3) @(posedge clk);
        check_equal_1("dup_error", reorder_error, 1'b1);
    end
endtask

task run_unaligned_addr_error;
    begin
        $display("CASE: unaligned_addr_error");
        start_cmd(BASE0 + 64'h6000, 32'd64);
        drive_prp(BASE0 + 64'h6004, make_data(32'd30), 32'hFFFF_FFFF, 1'b0);
        repeat (3) @(posedge clk);
        check_equal_1("unaligned_error", reorder_error, 1'b1);
    end
endtask

task run_too_large_cmd_error;
    begin
        $display("CASE: too_large_cmd_error");
        @(posedge clk);
        cmd_prp_base <= BASE0 + 64'h8000;
        cmd_bytes    <= 32'd131104;
        cmd_start    <= 1'b1;
        @(posedge clk);
        cmd_start    <= 1'b0;
        repeat (3) @(posedge clk);
        check_equal_1("too_large_error", reorder_error, 1'b1);
    end
endtask

task start_cmd;
    input [63:0] base;
    input [31:0] bytes;
    begin
        wait (cmd_ready == 1'b1);
        @(posedge clk);
        cmd_prp_base <= base;
        cmd_bytes    <= bytes;
        cmd_start    <= 1'b1;
        @(posedge clk);
        cmd_start    <= 1'b0;
        cmd_prp_base <= 64'd0;
        cmd_bytes    <= 32'd0;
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
    input [8*40-1:0] name;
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

task check_axis_increment_beat;
    input [8*40-1:0] name;
    input [31:0]     exp_index;
    input            exp_last;
    begin
        check_axis_beat(name, make_increment_data(exp_index), 32'hFFFF_FFFF, exp_last);
    end
endtask

function [255:0] make_increment_data;
    input [31:0] idx;
    begin
        make_increment_data = {
            idx + 32'd7,
            idx + 32'd6,
            idx + 32'd5,
            idx + 32'd4,
            idx + 32'd3,
            idx + 32'd2,
            idx + 32'd1,
            idx
        };
    end
endfunction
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
    input [8*48-1:0] name;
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
    input [8*48-1:0] name;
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
    input [8*48-1:0] name;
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


