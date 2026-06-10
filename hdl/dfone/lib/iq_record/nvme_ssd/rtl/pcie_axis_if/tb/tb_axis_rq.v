`timescale 1ns / 1ps

module tb_axis_rq;

localparam integer DATA_WIDTH  = 256;
localparam integer TUSER_WIDTH = 62;
localparam integer KEEP_WIDTH  = DATA_WIDTH / 32;
localparam [15:0]  REQUESTER_ID = 16'h0000;
localparam [15:0]  TARGET_BDF   = 16'h0100;

localparam [2:0] REQ_CFG_RD = 3'd0;
localparam [2:0] REQ_CFG_WR = 3'd1;
localparam [2:0] REQ_MRD    = 3'd2;
localparam [2:0] REQ_MWR    = 3'd3;

localparam [3:0] RQ_TYPE_MEM_RD  = 4'b0000;
localparam [3:0] RQ_TYPE_MEM_WR  = 4'b0001;
localparam [3:0] RQ_TYPE0_CFG_RD = 4'b1000;
localparam [3:0] RQ_TYPE0_CFG_WR = 4'b1010;

reg                         clk;
reg                         rst_n;
wire [DATA_WIDTH-1:0]       s_axis_rq_tdata;
wire [TUSER_WIDTH-1:0]      s_axis_rq_tuser;
wire                        s_axis_rq_tlast;
wire [KEEP_WIDTH-1:0]       s_axis_rq_tkeep;
wire                        s_axis_rq_tvalid;
reg  [3:0]                  s_axis_rq_tready;
reg                         req_valid;
reg  [2:0]                  req_type;
reg  [63:0]                 req_addr;
reg  [9:0]                  req_len_dw;
reg  [7:0]                  req_tag;
reg  [63:0]                 req_data;

integer error_count;

axis_rq #(
    .REQUESTER_ID(REQUESTER_ID),
    .TARGET_BDF  (TARGET_BDF)
) dut (
    .clk             (clk),
    .rst_n           (rst_n),
    .s_axis_rq_tdata (s_axis_rq_tdata),
    .s_axis_rq_tuser (s_axis_rq_tuser),
    .s_axis_rq_tlast (s_axis_rq_tlast),
    .s_axis_rq_tkeep (s_axis_rq_tkeep),
    .s_axis_rq_tvalid(s_axis_rq_tvalid),
    .s_axis_rq_tready(s_axis_rq_tready),
    .req_valid       (req_valid),
    .req_type        (req_type),
    .req_addr        (req_addr),
    .req_len_dw      (req_len_dw),
    .req_tag         (req_tag),
    .req_data        (req_data)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    s_axis_rq_tready = 4'h1;
    req_valid        = 1'b0;
    req_type         = 3'd0;
    req_addr         = 64'd0;
    req_len_dw       = 10'd0;
    req_tag          = 8'd0;
    req_data         = 64'd0;
    error_count      = 0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    send_and_check("CFG_RD_32", REQ_CFG_RD, 64'h0000_0000_0000_0008,
                   10'd1, 8'h10, 32'h0000_0000, RQ_TYPE0_CFG_RD,
                   11'd1, 4'hF, 4'h0, 8'h0F, 1'b0);

    send_and_check("CFG_WR_32", REQ_CFG_WR, 64'h0000_0000_0000_0004,
                   10'd1, 8'h11, 32'hDEAD_BEEF, RQ_TYPE0_CFG_WR,
                   11'd1, 4'hF, 4'h0, 8'h1F, 1'b1);

    send_and_check("MRD_64", REQ_MRD, 64'h0000_0000_0400_0000,
                   10'd2, 8'h12, 32'h0000_0000, RQ_TYPE_MEM_RD,
                   11'd2, 4'hF, 4'hF, 8'h0F, 1'b0);

    send_and_check("MWR_32", REQ_MWR, 64'h0000_0000_0400_1000,
                   10'd1, 8'h13, 32'hCAFE_BABE, RQ_TYPE_MEM_WR,
                   11'd1, 4'hF, 4'h0, 8'h1F, 1'b1);

    send_and_check("MWR_64", REQ_MWR, 64'h0000_0000_0400_1008,
                   10'd2, 8'h14, 64'h1122_3344_5566_7788, RQ_TYPE_MEM_WR,
                   11'd2, 4'hF, 4'hF, 8'h3F, 1'b1);

    send_adjacent_and_check_both("MWR_ADJ", REQ_MWR,
                   64'h0000_0000_0400_2000, 10'd1, 8'h20, 64'h0000_0000_A5A5_0001,
                   64'h0000_0000_0400_2004, 10'd1, 8'h21, 64'h0000_0000_A5A5_0002,
                   RQ_TYPE_MEM_WR, 11'd1, 4'hF, 4'h0, 8'h1F, 1'b1);

    send_adjacent_and_check_both("MRD_ADJ", REQ_MRD,
                   64'h0000_0000_0400_3000, 10'd1, 8'h22, 64'h0000_0000_0000_0000,
                   64'h0000_0000_0400_3004, 10'd1, 8'h23, 64'h0000_0000_0000_0000,
                   RQ_TYPE_MEM_RD, 11'd1, 4'hF, 4'h0, 8'h0F, 1'b0);

    repeat (5) @(posedge clk);

    if (error_count == 0) begin
        $display("TB PASS: axis_rq covered CFG_RD/CFG_WR/MRD/MWR and adjacent MWR/MRD req_valid pulses");
    end
    else begin
        $display("TB FAIL: axis_rq error_count=%0d", error_count);
    end

    $finish;
end

task send_and_check;
    input [8*16-1:0] name;
    input [2:0]      in_req_type;
    input [63:0]     in_addr;
    input [9:0]      in_len_dw;
    input [7:0]      in_tag;
    input [63:0]     in_data;
    input [3:0]      exp_type;
    input [10:0]     exp_len_dw;
    input [3:0]      exp_first_be;
    input [3:0]      exp_last_be;
    input [7:0]      exp_keep;
    input            exp_has_payload;
    begin
        @(posedge clk);
        req_type   <= in_req_type;
        req_addr   <= in_addr;
        req_len_dw <= in_len_dw;
        req_tag    <= in_tag;
        req_data   <= in_data;
        req_valid  <= 1'b1;

        @(posedge clk);
        req_valid  <= 1'b0;

        wait (s_axis_rq_tvalid == 1'b1);
        #1;

        check_equal_64({name, "_addr"},  s_axis_rq_tdata[63:0],
                       {in_addr[63:2], 2'b00});
        check_equal_11({name, "_len"},   s_axis_rq_tdata[74:64], exp_len_dw);
        check_equal_4 ({name, "_type"},  s_axis_rq_tdata[78:75], exp_type);
        check_equal_16({name, "_rid"},   s_axis_rq_tdata[95:80], REQUESTER_ID);
        check_equal_8 ({name, "_tag"},   s_axis_rq_tdata[103:96], in_tag);
        check_equal_16({name, "_bdf"},   s_axis_rq_tdata[119:104], TARGET_BDF);
        check_equal_4 ({name, "_first"}, s_axis_rq_tuser[3:0], exp_first_be);
        check_equal_4 ({name, "_last"},  s_axis_rq_tuser[7:4], exp_last_be);
        check_equal_8 ({name, "_keep"},  s_axis_rq_tkeep, exp_keep);
        check_equal_1 ({name, "_lastb"}, s_axis_rq_tlast, 1'b1);

        if (exp_has_payload) begin
            if (in_len_dw == 10'd2) begin
                check_equal_64({name, "_payload"}, s_axis_rq_tdata[191:128], in_data);
            end
            else begin
                check_equal_32({name, "_payload"}, s_axis_rq_tdata[159:128], in_data[31:0]);
            end
        end

        @(posedge clk);
        @(posedge clk);
    end
endtask

task send_adjacent_and_check_both;
    input [8*16-1:0] name;
    input [2:0]      in_req_type;
    input [63:0]     addr0;
    input [9:0]      len_dw0;
    input [7:0]      tag0;
    input [63:0]     data0;
    input [63:0]     addr1;
    input [9:0]      len_dw1;
    input [7:0]      tag1;
    input [63:0]     data1;
    input [3:0]      exp_type;
    input [10:0]     exp_len_dw;
    input [3:0]      exp_first_be;
    input [3:0]      exp_last_be;
    input [7:0]      exp_keep;
    input            exp_has_payload;
    begin
        @(posedge clk);
        req_type   <= in_req_type;
        req_addr   <= addr0;
        req_len_dw <= len_dw0;
        req_tag    <= tag0;
        req_data   <= data0;
        req_valid  <= 1'b1;

        @(posedge clk);
        req_type   <= in_req_type;
        req_addr   <= addr1;
        req_len_dw <= len_dw1;
        req_tag    <= tag1;
        req_data   <= data1;
        req_valid  <= 1'b1;

        wait (s_axis_rq_tvalid == 1'b1);
        #1;

        check_equal_64({name, "_addr0"},  s_axis_rq_tdata[63:0],
                       {addr0[63:2], 2'b00});
        check_equal_11({name, "_len0"},   s_axis_rq_tdata[74:64], exp_len_dw);
        check_equal_4 ({name, "_type0"},  s_axis_rq_tdata[78:75], exp_type);
        check_equal_16({name, "_rid0"},   s_axis_rq_tdata[95:80], REQUESTER_ID);
        check_equal_8 ({name, "_tag0"},   s_axis_rq_tdata[103:96], tag0);
        check_equal_16({name, "_bdf0"},   s_axis_rq_tdata[119:104], TARGET_BDF);
        check_equal_4 ({name, "_first0"}, s_axis_rq_tuser[3:0], exp_first_be);
        check_equal_4 ({name, "_last0"},  s_axis_rq_tuser[7:4], exp_last_be);
        check_equal_8 ({name, "_keep0"},  s_axis_rq_tkeep, exp_keep);
        check_equal_1 ({name, "_lastb0"}, s_axis_rq_tlast, 1'b1);

        if (exp_has_payload) begin
            if (len_dw0 == 10'd2) begin
                check_equal_64({name, "_payload0"}, s_axis_rq_tdata[191:128], data0);
            end
            else begin
                check_equal_32({name, "_payload0"}, s_axis_rq_tdata[159:128], data0[31:0]);
            end
        end

        @(posedge clk);
        req_valid <= 1'b0;

        #1;
        check_equal_64({name, "_addr1"},  s_axis_rq_tdata[63:0],
                       {addr1[63:2], 2'b00});
        check_equal_11({name, "_len1"},   s_axis_rq_tdata[74:64], exp_len_dw);
        check_equal_4 ({name, "_type1"},  s_axis_rq_tdata[78:75], exp_type);
        check_equal_16({name, "_rid1"},   s_axis_rq_tdata[95:80], REQUESTER_ID);
        check_equal_8 ({name, "_tag1"},   s_axis_rq_tdata[103:96], tag1);
        check_equal_16({name, "_bdf1"},   s_axis_rq_tdata[119:104], TARGET_BDF);
        check_equal_4 ({name, "_first1"}, s_axis_rq_tuser[3:0], exp_first_be);
        check_equal_4 ({name, "_last1"},  s_axis_rq_tuser[7:4], exp_last_be);
        check_equal_8 ({name, "_keep1"},  s_axis_rq_tkeep, exp_keep);
        check_equal_1 ({name, "_lastb1"}, s_axis_rq_tlast, 1'b1);

        if (exp_has_payload) begin
            if (len_dw1 == 10'd2) begin
                check_equal_64({name, "_payload1"}, s_axis_rq_tdata[191:128], data1);
            end
            else begin
                check_equal_32({name, "_payload1"}, s_axis_rq_tdata[159:128], data1[31:0]);
            end
        end

        @(posedge clk);
    end
endtask

task check_equal_1;
    input [8*24-1:0] name;
    input            got;
    input            exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=%b exp=%b", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_4;
    input [8*24-1:0] name;
    input [3:0]      got;
    input [3:0]      exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_8;
    input [8*24-1:0] name;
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
    input [8*24-1:0] name;
    input [10:0]     got;
    input [10:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_16;
    input [8*24-1:0] name;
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
    input [8*24-1:0] name;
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
    input [8*24-1:0] name;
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
