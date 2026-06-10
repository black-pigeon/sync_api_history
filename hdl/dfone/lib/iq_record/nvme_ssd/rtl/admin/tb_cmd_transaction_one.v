`timescale 1ns / 1ps

module tb_cmd_transaction_one;

localparam [3:0] CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0] CQ_TYPE_MEM_WR = 4'b0001;
localparam [3:0] RQ_TYPE_MEM_WR = 4'b0001;

localparam [7:0]  CMD_CID       = 8'h5A;
localparam [63:0] SQ_ADDR       = 64'h0000_0001_0000_1000;
localparam [63:0] PRP1_ADDR     = 64'h0000_0001_0000_2000;
localparam [31:0] PRP1_LEN      = 32'd512;
localparam [63:0] SQ_DB_ADDR    = 64'h0000_0000_6000_1000;
localparam [31:0] SQ_DB_DATA    = 32'h0000_0001;
localparam [63:0] CQ_DB_ADDR    = 64'h0000_0000_6000_1004;
localparam [31:0] CQ_DB_DATA    = 32'h0000_0001;
localparam [511:0] CMD_CONTEXT  = {
    128'hF0F1_F2F3_F4F5_F6F7_F8F9_FAFA_FBFB_FCFC,
    128'hD0D1_D2D3_D4D5_D6D7_D8D9_DADA_DBDB_DCDC,
    128'hB0B1_B2B3_B4B5_B6B7_B8B9_BABA_BBBB_BCBC,
    128'hA0A1_A2A3_A4A5_A6A7_A8A9_AAAA_ABAB_ACAC
};

reg          clk;
reg          rst_n;
reg          cmd_valid;
wire         cmd_ready;
reg  [7:0]   cmd_cid;
reg  [63:0]  cmd_sq_addr;
reg  [63:0]  cmd_prp1_addr;
reg  [31:0]  cmd_prp1_len;
reg  [63:0]  sq_tail_db_addr;
reg  [31:0]  sq_tail_db_data;
reg  [63:0]  cq_head_db_addr;
reg  [31:0]  cq_head_db_data;
reg  [511:0] cmd_context;
wire         cmd_done;
wire         cmd_error;
wire [15:0]  cpl_sq_head;
wire [15:0]  cpl_status;
wire [15:0]  cpl_cid;
wire         prp_valid;
wire [63:0]  prp_addr;
wire [255:0] prp_data;
wire [31:0]  prp_keep;
wire         prp_last;

wire [255:0] s_axis_rq_tdata;
wire [61:0]  s_axis_rq_tuser;
wire         s_axis_rq_tlast;
wire [7:0]   s_axis_rq_tkeep;
wire         s_axis_rq_tvalid;
reg  [3:0]   s_axis_rq_tready;

reg  [255:0] m_axis_cq_tdata;
reg          m_axis_cq_tlast;
reg          m_axis_cq_tvalid;
reg  [87:0]  m_axis_cq_tuser;
reg  [7:0]   m_axis_cq_tkeep;
wire         m_axis_cq_tready;

wire [255:0] s_axis_cc_tdata;
wire [7:0]   s_axis_cc_tkeep;
wire         s_axis_cc_tlast;
wire         s_axis_cc_tvalid;
wire [32:0]  s_axis_cc_tuser;
reg          s_axis_cc_tready;
wire [7:0]   debug_state;

integer error_count;
integer prp_beat_count;

cmd_transaction_one dut (
    .clk              (clk),
    .rst_n            (rst_n),
    .cmd_valid        (cmd_valid),
    .cmd_ready        (cmd_ready),
    .cmd_cid          (cmd_cid),
    .cmd_sq_addr      (cmd_sq_addr),
    .cmd_prp1_addr    (cmd_prp1_addr),
    .cmd_prp1_len     (cmd_prp1_len),
    .sq_tail_db_addr  (sq_tail_db_addr),
    .sq_tail_db_data  (sq_tail_db_data),
    .cq_head_db_addr  (cq_head_db_addr),
    .cq_head_db_data  (cq_head_db_data),
    .cmd_context      (cmd_context),
    .cmd_done         (cmd_done),
    .cmd_error        (cmd_error),
    .cpl_sq_head      (cpl_sq_head),
    .cpl_status       (cpl_status),
    .cpl_cid          (cpl_cid),
    .prp_valid        (prp_valid),
    .prp_addr         (prp_addr),
    .prp_data         (prp_data),
    .prp_keep         (prp_keep),
    .prp_last         (prp_last),
    .s_axis_rq_tdata  (s_axis_rq_tdata),
    .s_axis_rq_tuser  (s_axis_rq_tuser),
    .s_axis_rq_tlast  (s_axis_rq_tlast),
    .s_axis_rq_tkeep  (s_axis_rq_tkeep),
    .s_axis_rq_tvalid (s_axis_rq_tvalid),
    .s_axis_rq_tready (s_axis_rq_tready),
    .m_axis_cq_tdata  (m_axis_cq_tdata),
    .m_axis_cq_tlast  (m_axis_cq_tlast),
    .m_axis_cq_tvalid (m_axis_cq_tvalid),
    .m_axis_cq_tuser  (m_axis_cq_tuser),
    .m_axis_cq_tkeep  (m_axis_cq_tkeep),
    .m_axis_cq_tready (m_axis_cq_tready),
    .s_axis_cc_tdata  (s_axis_cc_tdata),
    .s_axis_cc_tkeep  (s_axis_cc_tkeep),
    .s_axis_cc_tlast  (s_axis_cc_tlast),
    .s_axis_cc_tvalid (s_axis_cc_tvalid),
    .s_axis_cc_tuser  (s_axis_cc_tuser),
    .s_axis_cc_tready (s_axis_cc_tready),
    .debug_state      (debug_state)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    cmd_valid        = 1'b0;
    cmd_cid          = 8'd0;
    cmd_sq_addr      = 64'd0;
    cmd_prp1_addr    = 64'd0;
    cmd_prp1_len     = 32'd0;
    sq_tail_db_addr  = 64'd0;
    sq_tail_db_data  = 32'd0;
    cq_head_db_addr  = 64'd0;
    cq_head_db_data  = 32'd0;
    cmd_context      = 512'd0;
    s_axis_rq_tready = 4'h1;
    m_axis_cq_tdata  = 256'd0;
    m_axis_cq_tlast  = 1'b0;
    m_axis_cq_tvalid = 1'b0;
    m_axis_cq_tuser  = 88'd0;
    m_axis_cq_tkeep  = 8'd0;
    s_axis_cc_tready = 1'b1;
    error_count      = 0;
    prp_beat_count   = 0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    start_command;
    wait_and_check_rq_mwr("SQ_TAIL_DB", SQ_DB_ADDR, SQ_DB_DATA, 8'h1F);

    drive_cq_mrd(SQ_ADDR, 10'd16, 8'h33);
    wait_and_check_cc_context;

    fork
        drive_cq_mwr_prp_4096bit;
        wait_and_check_prp_4096bit;
    join

    drive_cq_mwr_1beat(64'h0000_0001_0000_3000, 10'd4,
                       {32'h0000_005A, 16'h0007, 16'h0002, 32'd0, 32'd0});

    wait_and_check_rq_mwr("CQ_HEAD_DB", CQ_DB_ADDR, CQ_DB_DATA, 8'h1F);
    wait (cmd_done == 1'b1);
    #1;
    check_equal_1 ("cmd_error", cmd_error, 1'b0);
    check_equal_16("cpl_sq_head", cpl_sq_head, 16'h0002);
    check_equal_16("cpl_cid", cpl_cid, 16'h005A);
    check_equal_16("cpl_status", cpl_status, 16'h0000);

    repeat (5) @(posedge clk);

    if (error_count == 0) begin
        $display("TB PASS: cmd_transaction_one full PRP transaction");
    end
    else begin
        $display("TB FAIL: cmd_transaction_one error_count=%0d", error_count);
    end

    $finish;
end

task start_command;
    begin
        @(posedge clk);
        cmd_cid         <= CMD_CID;
        cmd_sq_addr     <= SQ_ADDR;
        cmd_prp1_addr   <= PRP1_ADDR;
        cmd_prp1_len    <= PRP1_LEN;
        sq_tail_db_addr <= SQ_DB_ADDR;
        sq_tail_db_data <= SQ_DB_DATA;
        cq_head_db_addr <= CQ_DB_ADDR;
        cq_head_db_data <= CQ_DB_DATA;
        cmd_context     <= CMD_CONTEXT;
        cmd_valid       <= 1'b1;
        @(posedge clk);
        cmd_valid       <= 1'b0;
    end
endtask

task wait_and_check_rq_mwr;
    input [8*24-1:0] name;
    input [63:0]     exp_addr;
    input [31:0]     exp_data;
    input [7:0]      exp_keep;
    begin
        wait (s_axis_rq_tvalid == 1'b1);
        #1;
        check_equal_4 ({name, "_type"}, s_axis_rq_tdata[78:75], RQ_TYPE_MEM_WR);
        check_equal_64({name, "_addr"}, s_axis_rq_tdata[63:0], {exp_addr[63:2], 2'b00});
        check_equal_8 ({name, "_tag"}, s_axis_rq_tdata[103:96], CMD_CID);
        check_equal_8 ({name, "_keep"}, s_axis_rq_tkeep, exp_keep);
        check_equal_32({name, "_data"}, s_axis_rq_tdata[159:128], exp_data);
        check_equal_1 ({name, "_last"}, s_axis_rq_tlast, 1'b1);
        @(posedge clk);
    end
endtask

task wait_and_check_cc_context;
    begin
        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_160("CC_CONTEXT_0", s_axis_cc_tdata[255:96], CMD_CONTEXT[159:0]);
        check_equal_8("CC_KEEP_0", s_axis_cc_tkeep, 8'hFF);
        check_equal_1("CC_LAST_0", s_axis_cc_tlast, 1'b0);
        @(posedge clk);

        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_256("CC_CONTEXT_1", s_axis_cc_tdata, {CMD_CONTEXT[415:256], CMD_CONTEXT[255:160]});
        check_equal_8("CC_KEEP_1", s_axis_cc_tkeep, 8'hFF);
        check_equal_1("CC_LAST_1", s_axis_cc_tlast, 1'b0);
        @(posedge clk);

        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_96("CC_CONTEXT_2", s_axis_cc_tdata[95:0], CMD_CONTEXT[511:416]);
        check_equal_8("CC_KEEP_2", s_axis_cc_tkeep, 8'h07);
        check_equal_1("CC_LAST_2", s_axis_cc_tlast, 1'b1);
        @(posedge clk);
    end
endtask

task wait_and_check_prp_4096bit;
    begin
        prp_beat_count = 0;
        while (prp_beat_count < 16) begin
            wait (prp_valid == 1'b1);
            #1;
            check_equal_64("PRP_ADDR", prp_addr, PRP1_ADDR);
            check_equal_32("PRP_KEEP", prp_keep, 32'hFFFF_FFFF);
            if (prp_beat_count == 15) begin
                check_equal_1("PRP_LAST", prp_last, 1'b1);
            end
            else begin
                check_equal_1("PRP_NOT_LAST", prp_last, 1'b0);
            end
            prp_beat_count = prp_beat_count + 1;
            @(posedge clk);
        end
    end
endtask

task drive_cq_header;
    input [63:0] addr;
    input [10:0] len_dw;
    input [3:0]  req_type;
    input [7:0]  tag;
    begin
        m_axis_cq_tdata[63:0]   <= {addr[63:2], 2'b00};
        m_axis_cq_tdata[74:64]  <= len_dw;
        m_axis_cq_tdata[78:75]  <= req_type;
        m_axis_cq_tdata[103:96] <= tag;
    end
endtask

task drive_cq_idle;
    begin
        @(negedge clk);
        m_axis_cq_tdata  <= 256'd0;
        m_axis_cq_tlast  <= 1'b0;
        m_axis_cq_tvalid <= 1'b0;
        m_axis_cq_tuser  <= 88'd0;
        m_axis_cq_tkeep  <= 8'd0;
    end
endtask

task drive_cq_mrd;
    input [63:0] addr;
    input [9:0]  len_dw;
    input [7:0]  tag;
    begin
        @(negedge clk);
        m_axis_cq_tdata  <= 256'd0;
        drive_cq_header(addr, {1'b0, len_dw}, CQ_TYPE_MEM_RD, tag);
        m_axis_cq_tlast  <= 1'b1;
        m_axis_cq_tvalid <= 1'b1;
        m_axis_cq_tuser  <= 88'd0;
        m_axis_cq_tuser[40] <= 1'b1;
        m_axis_cq_tkeep  <= 8'h0F;
        drive_cq_idle;
    end
endtask

task drive_cq_mwr_1beat;
    input [63:0]  addr;
    input [9:0]   len_dw;
    input [127:0] payload;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= 256'd0;
        drive_cq_header(addr, {1'b0, len_dw}, CQ_TYPE_MEM_WR, 8'h00);
        m_axis_cq_tdata[255:128] <= payload;
        m_axis_cq_tlast          <= 1'b1;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= 88'd0;
        m_axis_cq_tuser[40]      <= 1'b1;
        m_axis_cq_tkeep          <= 8'hFF;
        drive_cq_idle;
    end
endtask

task drive_cq_mwr_prp_4096bit;
    integer i;
    begin
        drive_cq_mwr_first(PRP1_ADDR, 10'd128,
                           128'h0000_0000_0000_0000_0000_0000_0000_0000,
                           1'b0);
        for (i = 1; i <= 16; i = i + 1) begin
            drive_cq_mwr_next({120'd0, i[7:0]},
                              (i == 16) ? 128'd0 : {120'd0, (i + 1) & 8'hFF},
                              (i == 16) ? 8'h0F : 8'hFF,
                              (i == 16));
        end
        drive_cq_idle;
    end
endtask

task drive_cq_mwr_first;
    input [63:0]  addr;
    input [9:0]   len_dw;
    input [127:0] payload;
    input         last;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= 256'd0;
        drive_cq_header(addr, {1'b0, len_dw}, CQ_TYPE_MEM_WR, 8'h00);
        m_axis_cq_tdata[255:128] <= payload;
        m_axis_cq_tlast          <= last;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= 88'd0;
        m_axis_cq_tuser[40]      <= 1'b1;
        m_axis_cq_tkeep          <= 8'hFF;
    end
endtask

task drive_cq_mwr_next;
    input [127:0] low_payload;
    input [127:0] high_payload;
    input [7:0]   keep;
    input         last;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= 256'd0;
        m_axis_cq_tdata[127:0]   <= low_payload;
        m_axis_cq_tdata[255:128] <= high_payload;
        m_axis_cq_tlast          <= last;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= 88'd0;
        m_axis_cq_tkeep          <= keep;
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

task check_equal_4;
    input [8*32-1:0] name;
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

task check_equal_96;
    input [8*32-1:0] name;
    input [95:0]     got;
    input [95:0]     exp;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_128;
    input [8*32-1:0] name;
    input [127:0]    got;
    input [127:0]    exp;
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
