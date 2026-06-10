`timescale 1ns / 1ps

module tb_axis_cc;

localparam integer DATA_WIDTH  = 256;
localparam integer TUSER_WIDTH = 33;
localparam integer KEEP_WIDTH  = DATA_WIDTH / 32;
localparam [15:0]  COMPLETER_ID = 16'h0100;

reg                         clk;
reg                         rst_n;

wire [DATA_WIDTH-1:0]       s_axis_cc_tdata;
wire [KEEP_WIDTH-1:0]       s_axis_cc_tkeep;
wire                        s_axis_cc_tlast;
wire                        s_axis_cc_tvalid;
wire [TUSER_WIDTH-1:0]      s_axis_cc_tuser;
reg                         s_axis_cc_tready;

reg                         cpld_valid;
reg  [7:0]                  cpld_tag;
reg  [9:0]                  cpld_len_dw;
reg  [255:0]                cpld_data;

integer error_count;

axis_cc dut (
    .clk              (clk),
    .rst_n            (rst_n),
    .s_axis_cc_tdata  (s_axis_cc_tdata),
    .s_axis_cc_tkeep  (s_axis_cc_tkeep),
    .s_axis_cc_tlast  (s_axis_cc_tlast),
    .s_axis_cc_tvalid (s_axis_cc_tvalid),
    .s_axis_cc_tuser  (s_axis_cc_tuser),
    .s_axis_cc_tready (s_axis_cc_tready),
    .cpld_valid       (cpld_valid),
    .cpld_tag         (cpld_tag),
    .cpld_len_dw      (cpld_len_dw),
    .cpld_data        (cpld_data)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n              = 1'b0;
    s_axis_cc_tready   = 1'b1;
    cpld_valid         = 1'b0;
    cpld_tag           = 8'd0;
    cpld_len_dw        = 10'd0;
    cpld_data          = 256'd0;
    error_count        = 0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    check_equal_33("tuser_zero", s_axis_cc_tuser, 33'd0);

    send_1dw_single;
    send_1dw_adjacent;
    send_8dw_single;
    send_8dw_adjacent;
    send_13dw_gap;
    send_13dw_continuous;

    repeat (5) @(posedge clk);

    if (error_count == 0) begin
        $display("TB PASS: axis_cc covered 1DW, adjacent 1DW, 8DW, adjacent 8DW, 13DW gap and 13DW continuous");
    end
    else begin
        $display("TB FAIL: axis_cc error_count=%0d", error_count);
    end

    $finish;
end

task drive_cpld;
    input [7:0]   in_tag;
    input [9:0]   in_len_dw;
    input [255:0] in_data;
    begin
        cpld_tag    <= in_tag;
        cpld_len_dw <= in_len_dw;
        cpld_data   <= in_data;
        cpld_valid  <= 1'b1;
    end
endtask

task drive_idle;
    begin
        cpld_valid  <= 1'b0;
        cpld_tag    <= 8'd0;
        cpld_len_dw <= 10'd0;
        cpld_data   <= 256'd0;
    end
endtask

task send_1dw_single;
    reg [255:0] data0;
    begin
        data0 = 256'h0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_1111_0001;
        @(posedge clk);
        drive_cpld(8'h51, 10'd1, data0);
        @(posedge clk);
        drive_idle;
        #1;
        check_first_now("CPLD_1DW", 8'h51, 10'd1, data0, 8'h0F, 1'b1);
        @(posedge clk);
    end
endtask

task send_1dw_adjacent;
    reg [255:0] data0;
    reg [255:0] data1;
    begin
        data0 = 256'h0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_2222_0001;
        data1 = 256'h0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_0000_2222_0002;
        @(posedge clk);
        drive_cpld(8'h52, 10'd1, data0);
        @(posedge clk);
        drive_cpld(8'h53, 10'd1, data1);
        #1;
        check_first_now("CPLD_1DW_ADJ_0", 8'h52, 10'd1, data0, 8'h0F, 1'b1);
        @(posedge clk);
        drive_idle;
        #1;
        check_first_now("CPLD_1DW_ADJ_1", 8'h53, 10'd1, data1, 8'h0F, 1'b1);
        @(posedge clk);
    end
endtask

task send_8dw_single;
    reg [255:0] data0;
    begin
        data0 = 256'h8700_0007_8600_0006_8500_0005_8400_0004_8300_0003_8200_0002_8100_0001_8000_0000;
        @(posedge clk);
        drive_cpld(8'h54, 10'd8, data0);
        @(posedge clk);
        drive_idle;
        #1;
        check_first_now("CPLD_8DW_0", 8'h54, 10'd8, data0, 8'hFF, 1'b0);
        @(posedge clk);
        #1;
        check_payload_now("CPLD_8DW_FLUSH", {160'd0, data0[255:160]}, 8'h07, 1'b1);
        @(posedge clk);
    end
endtask

task send_8dw_adjacent;
    reg [255:0] data0;
    reg [255:0] data1;
    begin
        data0 = 256'h9700_0007_9600_0006_9500_0005_9400_0004_9300_0003_9200_0002_9100_0001_9000_0000;
        data1 = 256'ha700_0007_a600_0006_a500_0005_a400_0004_a300_0003_a200_0002_a100_0001_a000_0000;
        @(posedge clk);
        drive_cpld(8'h55, 10'd8, data0);
        @(posedge clk);
        drive_cpld(8'h56, 10'd8, data1);
        #1;
        check_first_now("CPLD_8DW_ADJ_0", 8'h55, 10'd8, data0, 8'hFF, 1'b0);
        @(posedge clk);
        drive_idle;
        #1;
        check_payload_now("CPLD_8DW_ADJ_0_FLUSH", {160'd0, data0[255:160]}, 8'h07, 1'b1);
        @(posedge clk);
        #1;
        check_first_now("CPLD_8DW_ADJ_1", 8'h56, 10'd8, data1, 8'hFF, 1'b0);
        @(posedge clk);
        #1;
        check_payload_now("CPLD_8DW_ADJ_1_FLUSH", {160'd0, data1[255:160]}, 8'h07, 1'b1);
        @(posedge clk);
    end
endtask

task send_13dw_gap;
    reg [255:0] data0;
    reg [255:0] data1;
    begin
        data0 = 256'hb700_0007_b600_0006_b500_0005_b400_0004_b300_0003_b200_0002_b100_0001_b000_0000;
        data1 = 256'h0000_0000_0000_0000_0000_0000_bc00_000c_bb00_000b_ba00_000a_b900_0009_b800_0008;
        @(posedge clk);
        drive_cpld(8'h57, 10'd13, data0);
        @(posedge clk);
        drive_idle;
        #1;
        check_first_now("CPLD_13DW_GAP_0", 8'h57, 10'd13, data0, 8'hFF, 1'b0);
        @(posedge clk);
        #1;
        check_equal_1("CPLD_13DW_GAP_BUBBLE", s_axis_cc_tvalid, 1'b0);
        @(posedge clk);
        drive_cpld(8'h57, 10'd13, data1);
        @(posedge clk);
        drive_idle;
        #1;
        check_payload_now("CPLD_13DW_GAP_1", {data1[159:0], data0[255:160]}, 8'hFF, 1'b1);
        @(posedge clk);
    end
endtask

task send_13dw_continuous;
    reg [255:0] data0;
    reg [255:0] data1;
    begin
        data0 = 256'hc700_0007_c600_0006_c500_0005_c400_0004_c300_0003_c200_0002_c100_0001_c000_0000;
        data1 = 256'h0000_0000_0000_0000_0000_0000_cc00_000c_cb00_000b_ca00_000a_c900_0009_c800_0008;
        @(posedge clk);
        drive_cpld(8'h58, 10'd13, data0);
        @(posedge clk);
        drive_cpld(8'h58, 10'd13, data1);
        #1;
        check_first_now("CPLD_13DW_CONT_0", 8'h58, 10'd13, data0, 8'hFF, 1'b0);
        @(posedge clk);
        drive_idle;
        #1;
        check_payload_now("CPLD_13DW_CONT_1", {data1[159:0], data0[255:160]}, 8'hFF, 1'b1);
        @(posedge clk);
    end
endtask

task check_first_now;
    input [8*24-1:0] name;
    input [7:0]      in_tag;
    input [9:0]      in_len_dw;
    input [255:0]    in_data;
    input [7:0]      exp_keep;
    input            exp_last;
    begin
        check_equal_1  ({name, "_valid"}, s_axis_cc_tvalid, 1'b1);
        check_equal_160({name, "_payload"}, s_axis_cc_tdata[255:96], in_data[159:0]);
        check_equal_8  ({name, "_keep"}, s_axis_cc_tkeep, exp_keep);
        check_equal_1  ({name, "_last"}, s_axis_cc_tlast, exp_last);
        check_equal_12 ({name, "_lower"}, s_axis_cc_tdata[11:0], 12'd0);
        check_equal_13 ({name, "_bcnt"},  s_axis_cc_tdata[28:16], {1'b0, in_len_dw, 2'b00});
        check_equal_11 ({name, "_len"},   s_axis_cc_tdata[42:32], {1'b0, in_len_dw});
        check_equal_16 ({name, "_reqid"}, s_axis_cc_tdata[63:48], 16'd0);
        check_equal_8  ({name, "_tag"},   s_axis_cc_tdata[71:64], in_tag);
        check_equal_16 ({name, "_cid"},   s_axis_cc_tdata[87:72], COMPLETER_ID);
    end
endtask

task check_payload_now;
    input [8*24-1:0] name;
    input [255:0]    exp_data;
    input [7:0]      exp_keep;
    input            exp_last;
    begin
        check_equal_1  ({name, "_valid"}, s_axis_cc_tvalid, 1'b1);
        check_equal_256({name, "_data"}, s_axis_cc_tdata, exp_data);
        check_equal_8  ({name, "_keep"}, s_axis_cc_tkeep, exp_keep);
        check_equal_1  ({name, "_last"}, s_axis_cc_tlast, exp_last);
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

task check_equal_11;
    input [8*32-1:0] name;
    input [10:0]     got;
    input [10:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_12;
    input [8*32-1:0] name;
    input [11:0]     got;
    input [11:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_13;
    input [8*32-1:0] name;
    input [12:0]     got;
    input [12:0]     exp;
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

task check_equal_33;
    input [8*32-1:0] name;
    input [32:0]     got;
    input [32:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_160;
    input [8*32-1:0] name;
    input [159:0]    got;
    input [159:0]    exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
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
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

endmodule
