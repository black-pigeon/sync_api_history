`timescale 1ns / 1ps

module tb_axis_rc;

localparam integer DATA_WIDTH  = 256;
localparam integer TUSER_WIDTH = 75;
localparam integer KEEP_WIDTH  = DATA_WIDTH / 32;

reg                         clk;
reg                         rst_n;
reg  [DATA_WIDTH-1:0]       m_axis_rc_tdata;
reg  [KEEP_WIDTH-1:0]       m_axis_rc_tkeep;
reg                         m_axis_rc_tlast;
reg                         m_axis_rc_tvalid;
wire                        m_axis_rc_tready;
reg  [TUSER_WIDTH-1:0]      m_axis_rc_tuser;

wire                        cpl_valid;
wire [7:0]                  cpl_tag;
wire [2:0]                  cpl_status;
wire                        cpl_succeed;
wire [63:0]                 cpl_data;

integer error_count;

axis_rc dut (
    .clk             (clk),
    .rst_n           (rst_n),
    .m_axis_rc_tdata (m_axis_rc_tdata),
    .m_axis_rc_tkeep (m_axis_rc_tkeep),
    .m_axis_rc_tlast (m_axis_rc_tlast),
    .m_axis_rc_tvalid(m_axis_rc_tvalid),
    .m_axis_rc_tready(m_axis_rc_tready),
    .m_axis_rc_tuser (m_axis_rc_tuser),
    .cpl_valid       (cpl_valid),
    .cpl_tag         (cpl_tag),
    .cpl_status      (cpl_status),
    .cpl_succeed     (cpl_succeed),
    .cpl_data        (cpl_data)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    m_axis_rc_tdata  = {DATA_WIDTH{1'b0}};
    m_axis_rc_tkeep  = {KEEP_WIDTH{1'b0}};
    m_axis_rc_tlast  = 1'b0;
    m_axis_rc_tvalid = 1'b0;
    m_axis_rc_tuser  = {TUSER_WIDTH{1'b0}};
    error_count      = 0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    check_equal_1("ready", m_axis_rc_tready, 1'b1);

    send_cpld_and_check("CPLD_32_SUCCESS", 11'd1, 8'h21, 3'b000,
                        64'h0000_0000_A5A5_5A5A, 1'b1, 64'h0000_0000_A5A5_5A5A);

    send_cpld_and_check("CPLD_64_SUCCESS", 11'd2, 8'h22, 3'b000,
                        64'h1122_3344_5566_7788, 1'b1, 64'h1122_3344_5566_7788);

    send_cpld_and_check("CPLD_32_UR", 11'd1, 8'h23, 3'b001,
                        64'h0000_0000_DEAD_BEEF, 1'b0, 64'h0000_0000_DEAD_BEEF);

    send_cpld_and_check("CPLD_64_CRS", 11'd2, 8'h24, 3'b010,
                        64'hCAFE_BABE_1234_5678, 1'b0, 64'hCAFE_BABE_1234_5678);

    send_cpld_and_check("CPLD_64_CA", 11'd2, 8'h25, 3'b100,
                        64'h8877_6655_4433_2211, 1'b0, 64'h8877_6655_4433_2211);

    send_ignored_cpld("CPLD_LEN3_IGNORE", 11'd3, 8'h26, 3'b000,
                      64'h0123_4567_89AB_CDEF, 1'b0);

    send_ignored_cpld("CPLD_DISCONTINUE_IGNORE", 11'd1, 8'h27, 3'b000,
                      64'h0000_0000_1357_2468, 1'b1);

    repeat (5) @(posedge clk);

    if (error_count == 0) begin
        $display("TB PASS: axis_rc covered 32/64-bit CplD status parsing");
    end
    else begin
        $display("TB FAIL: axis_rc error_count=%0d", error_count);
    end

    $finish;
end

task drive_cpld;
    input [10:0] len_dw;
    input [7:0]  tag;
    input [2:0]  status;
    input [63:0] payload;
    input        discontinue;
    begin
        @(negedge clk);
        m_axis_rc_tdata             <= {DATA_WIDTH{1'b0}};
        m_axis_rc_tdata[42:32]      <= len_dw;
        m_axis_rc_tdata[45:43]      <= status;
        m_axis_rc_tdata[71:64]      <= tag;
        m_axis_rc_tdata[159:96]     <= payload;
        m_axis_rc_tkeep             <= 8'h1F;
        m_axis_rc_tlast             <= 1'b1;
        m_axis_rc_tvalid            <= 1'b1;
        m_axis_rc_tuser             <= {TUSER_WIDTH{1'b0}};
        m_axis_rc_tuser[32]         <= 1'b1;
        m_axis_rc_tuser[42]         <= discontinue;

        @(negedge clk);
        m_axis_rc_tdata             <= {DATA_WIDTH{1'b0}};
        m_axis_rc_tkeep             <= {KEEP_WIDTH{1'b0}};
        m_axis_rc_tlast             <= 1'b0;
        m_axis_rc_tvalid            <= 1'b0;
        m_axis_rc_tuser             <= {TUSER_WIDTH{1'b0}};
    end
endtask

task send_cpld_and_check;
    input [8*24-1:0] name;
    input [10:0]     len_dw;
    input [7:0]      tag;
    input [2:0]      status;
    input [63:0]     payload;
    input            exp_succeed;
    input [63:0]     exp_data;
    begin
        drive_cpld(len_dw, tag, status, payload, 1'b0);
        #1;

        check_equal_1 ({name, "_valid"},   cpl_valid,   1'b1);
        check_equal_8 ({name, "_tag"},     cpl_tag,     tag);
        check_equal_3 ({name, "_status"},  cpl_status,  status);
        check_equal_1 ({name, "_succeed"}, cpl_succeed, exp_succeed);
        check_equal_64({name, "_data"},    cpl_data,    exp_data);

        @(posedge clk);
        #1;
        check_equal_1({name, "_valid_drop"}, cpl_valid, 1'b0);
    end
endtask

task send_ignored_cpld;
    input [8*24-1:0] name;
    input [10:0]     len_dw;
    input [7:0]      tag;
    input [2:0]      status;
    input [63:0]     payload;
    input            discontinue;
    begin
        drive_cpld(len_dw, tag, status, payload, discontinue);
        #1;
        check_equal_1({name, "_valid"}, cpl_valid, 1'b0);
        check_equal_1({name, "_succeed"}, cpl_succeed, 1'b0);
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

task check_equal_3;
    input [8*32-1:0] name;
    input [2:0]      got;
    input [2:0]      exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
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
