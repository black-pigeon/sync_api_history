`timescale 1ns / 1ps

module tb_prp_tx_stream;

localparam DATA_WIDTH = 256;
localparam KEEP_WIDTH = 32;
localparam [63:0] BASE_ADDR = 64'h0000_0001_5000_0000;

reg                    clk;
reg                    rst_n;
reg                    enable;
reg                    stat_clear;
reg                    wr_prp_tx_req_valid;
reg  [63:0]            wr_prp_tx_req_addr;
reg  [9:0]             wr_prp_tx_req_len_dw;
wire                   wr_prp_tx_valid;
wire [DATA_WIDTH-1:0]  wr_prp_tx_data;
reg                    wr_prp_tx_ready;
reg                    s_axis_tvalid;
wire                   s_axis_tready;
reg  [DATA_WIDTH-1:0]  s_axis_tdata;
reg  [KEEP_WIDTH-1:0]  s_axis_tkeep;
reg                    s_axis_tlast;
wire                   busy;
wire                   error;
wire [31:0]            req_count;
wire [31:0]            done_count;
wire [63:0]            beat_count;
wire [63:0]            byte_count;
wire [63:0]            last_req_addr;
wire [9:0]             last_req_len_dw;
wire [DATA_WIDTH-1:0]  last_stream_data;
wire [KEEP_WIDTH-1:0]  last_stream_keep;
wire                   last_stream_last;
wire [2:0]             debug_state;

integer error_count;

prp_tx_stream #(
    .DATA_WIDTH(DATA_WIDTH),
    .KEEP_WIDTH(KEEP_WIDTH)
) dut (
    .clk                 (clk),
    .rst_n               (rst_n),
    .enable              (enable),
    .stat_clear          (stat_clear),
    .wr_prp_tx_req_valid (wr_prp_tx_req_valid),
    .wr_prp_tx_req_addr  (wr_prp_tx_req_addr),
    .wr_prp_tx_req_len_dw(wr_prp_tx_req_len_dw),
    .wr_prp_tx_valid     (wr_prp_tx_valid),
    .wr_prp_tx_data      (wr_prp_tx_data),
    .wr_prp_tx_ready     (wr_prp_tx_ready),
    .s_axis_tvalid       (s_axis_tvalid),
    .s_axis_tready       (s_axis_tready),
    .s_axis_tdata        (s_axis_tdata),
    .s_axis_tkeep        (s_axis_tkeep),
    .s_axis_tlast        (s_axis_tlast),
    .busy                (busy),
    .error               (error),
    .req_count           (req_count),
    .done_count          (done_count),
    .beat_count          (beat_count),
    .byte_count          (byte_count),
    .last_req_addr       (last_req_addr),
    .last_req_len_dw     (last_req_len_dw),
    .last_stream_data    (last_stream_data),
    .last_stream_keep    (last_stream_keep),
    .last_stream_last    (last_stream_last),
    .debug_state         (debug_state)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    error_count = 0;
    init_inputs;
    reset_dut;

    run_full_two_beat;
    reset_dut;

    run_partial_one_beat;
    reset_dut;

    run_prp_backpressure;
    reset_dut;

    run_keep_short_error;
    reset_dut;

    run_stat_clear;

    repeat (10) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: prp_tx_stream");
    end
    else begin
        $display("TB FAIL: prp_tx_stream error_count=%0d", error_count);
    end
    $finish;
end

task init_inputs;
    begin
        rst_n                = 1'b0;
        enable               = 1'b1;
        stat_clear           = 1'b0;
        wr_prp_tx_req_valid  = 1'b0;
        wr_prp_tx_req_addr   = 64'd0;
        wr_prp_tx_req_len_dw = 10'd0;
        wr_prp_tx_ready      = 1'b1;
        s_axis_tvalid        = 1'b0;
        s_axis_tdata         = {DATA_WIDTH{1'b0}};
        s_axis_tkeep         = {KEEP_WIDTH{1'b0}};
        s_axis_tlast         = 1'b0;
    end
endtask

task reset_dut;
    begin
        rst_n               = 1'b0;
        stat_clear          = 1'b0;
        wr_prp_tx_req_valid = 1'b0;
        wr_prp_tx_ready     = 1'b1;
        s_axis_tvalid       = 1'b0;
        repeat (8) @(posedge clk);
        rst_n = 1'b1;
        repeat (4) @(posedge clk);
    end
endtask

task run_full_two_beat;
    begin
        $display("CASE: full_two_beat");
        start_req(BASE_ADDR, 10'd16);
        send_stream_beat(make_data(32'd0), 32'hFFFF_FFFF, 1'b0);
        check_prp_beat("full0", make_data(32'd0));
        send_stream_beat(make_data(32'd1), 32'hFFFF_FFFF, 1'b1);
        check_prp_beat("full1", make_data(32'd1));
        drop_req;

        wait_idle;
        check_equal_32("full_req_count", req_count, 32'd1);
        check_equal_32("full_done_count", done_count, 32'd1);
        check_equal_64("full_beat_count", beat_count, 64'd2);
        check_equal_64("full_byte_count", byte_count, 64'd64);
        check_equal_1("full_no_error", error, 1'b0);
    end
endtask

task run_partial_one_beat;
    begin
        $display("CASE: partial_one_beat");
        start_req(BASE_ADDR + 64'h1000, 10'd4);
        send_stream_beat(make_data(32'd10), 32'h0000_FFFF, 1'b1);
        check_prp_beat("partial0", make_data(32'd10));
        drop_req;

        wait_idle;
        check_equal_32("partial_done_count", done_count, 32'd1);
        check_equal_64("partial_beat_count", beat_count, 64'd1);
        check_equal_64("partial_byte_count", byte_count, 64'd16);
        check_equal_64("partial_addr", last_req_addr, BASE_ADDR + 64'h1000);
        check_equal_10("partial_len_dw", last_req_len_dw, 10'd4);
        check_equal_1("partial_no_error", error, 1'b0);
    end
endtask

task run_prp_backpressure;
    begin
        $display("CASE: prp_backpressure");
        start_req(BASE_ADDR + 64'h2000, 10'd8);
        wr_prp_tx_ready <= 1'b0;
        send_stream_beat(make_data(32'd20), 32'hFFFF_FFFF, 1'b0);
        repeat (4) @(posedge clk);
        check_equal_1("bp_valid_hold", wr_prp_tx_valid, 1'b1);
        check_equal_256("bp_data_hold", wr_prp_tx_data, make_data(32'd20));
        wr_prp_tx_ready <= 1'b1;
        check_prp_beat("bp0", make_data(32'd20));
        drop_req;

        wait_idle;
        check_equal_32("bp_done_count", done_count, 32'd1);
        check_equal_64("bp_byte_count", byte_count, 64'd32);
        check_equal_1("bp_no_error", error, 1'b0);
    end
endtask

task run_keep_short_error;
    begin
        $display("CASE: keep_short_error");
        start_req(BASE_ADDR + 64'h3000, 10'd8);
        send_stream_beat(make_data(32'd30), 32'h0000_FFFF, 1'b1);
        repeat (5) @(posedge clk);
        check_equal_1("short_error", error, 1'b1);
        check_equal_1("short_no_prp_valid", wr_prp_tx_valid, 1'b0);
        drop_req;
        wait_idle;
    end
endtask

task run_stat_clear;
    begin
        $display("CASE: stat_clear");
        start_req(BASE_ADDR + 64'h4000, 10'd8);
        send_stream_beat(make_data(32'd40), 32'hFFFF_FFFF, 1'b1);
        check_prp_beat("clear0", make_data(32'd40));
        drop_req;
        wait_idle;

        stat_clear <= 1'b1;
        @(posedge clk);
        stat_clear <= 1'b0;
        repeat (2) @(posedge clk);

        check_equal_1("clear_error", error, 1'b0);
        check_equal_32("clear_req_count", req_count, 32'd0);
        check_equal_32("clear_done_count", done_count, 32'd0);
        check_equal_64("clear_beat_count", beat_count, 64'd0);
        check_equal_64("clear_byte_count", byte_count, 64'd0);
    end
endtask

task start_req;
    input [63:0] addr;
    input [9:0]  len_dw;
    begin
        @(posedge clk);
        wr_prp_tx_req_addr   <= addr;
        wr_prp_tx_req_len_dw <= len_dw;
        wr_prp_tx_req_valid  <= 1'b1;
        wait (busy == 1'b1);
        @(posedge clk);
    end
endtask

task drop_req;
    begin
        @(posedge clk);
        wr_prp_tx_req_valid  <= 1'b0;
        wr_prp_tx_req_addr   <= 64'd0;
        wr_prp_tx_req_len_dw <= 10'd0;
    end
endtask

task send_stream_beat;
    input [DATA_WIDTH-1:0] data;
    input [KEEP_WIDTH-1:0] keep;
    input                  last;
    begin
        wait (s_axis_tready == 1'b1);
        @(posedge clk);
        s_axis_tdata  <= data;
        s_axis_tkeep  <= keep;
        s_axis_tlast  <= last;
        s_axis_tvalid <= 1'b1;
        @(posedge clk);
        s_axis_tvalid <= 1'b0;
        s_axis_tdata  <= {DATA_WIDTH{1'b0}};
        s_axis_tkeep  <= {KEEP_WIDTH{1'b0}};
        s_axis_tlast  <= 1'b0;
    end
endtask

task check_prp_beat;
    input [8*32-1:0]    name;
    input [DATA_WIDTH-1:0] exp_data;
    begin
        wait (wr_prp_tx_valid == 1'b1);
        #1;
        check_equal_256({name, "_data"}, wr_prp_tx_data, exp_data);
        @(posedge clk);
        #1;
    end
endtask

task wait_idle;
    begin
        wait (busy == 1'b0);
        repeat (2) @(posedge clk);
    end
endtask

function [DATA_WIDTH-1:0] make_data;
    input [31:0] idx;
    begin
        make_data = {
            32'hB700_0000 | idx,
            32'hB600_0000 | idx,
            32'hB500_0000 | idx,
            32'hB400_0000 | idx,
            32'hB300_0000 | idx,
            32'hB200_0000 | idx,
            32'hB100_0000 | idx,
            32'hB000_0000 | idx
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

task check_equal_10;
    input [8*48-1:0] name;
    input [9:0]      got;
    input [9:0]      exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%03h exp=0x%03h", name, got, exp);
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

task check_equal_64;
    input [8*48-1:0] name;
    input [63:0]     got;
    input [63:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%016h exp=0x%016h", name, got, exp);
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
