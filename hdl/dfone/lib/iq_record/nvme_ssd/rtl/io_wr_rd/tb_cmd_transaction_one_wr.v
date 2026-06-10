`timescale 1ns / 1ps

module tb_cmd_transaction_one_wr;

localparam [3:0] CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0] CQ_TYPE_MEM_WR = 4'b0001;
localparam [3:0] RQ_TYPE_MEM_WR = 4'b0001;

localparam [7:0]   CMD_CID     = 8'h21;
localparam [7:0]   CMD_CID_LIST = 8'h22;
localparam [63:0]  SQ_ADDR     = 64'h0000_0001_0000_1000;
localparam [63:0]  PRP_ADDR    = 64'h0000_0001_0000_2000;
localparam [31:0]  PRP_LEN     = 32'd64;
localparam [63:0]  LIST_SQ_ADDR = 64'h0000_0001_0000_1040;
localparam [63:0]  LIST_PRP1_ADDR = 64'h0000_0002_0000_0000;
localparam [63:0]  LIST_PRP2_ADDR = 64'h0000_0001_5000_0000;
localparam [31:0]  LIST_DATA_BYTES = 32'd32768;
localparam [31:0]  LIST_ENTRY_COUNT = 32'd7;
localparam [63:0]  SQ_DB_ADDR  = 64'h0000_0000_6000_1000;
localparam [31:0]  SQ_DB_DATA  = 32'h0000_0001;
localparam [63:0]  CQ_DB_ADDR  = 64'h0000_0000_6000_1004;
localparam [31:0]  CQ_DB_DATA  = 32'h0000_0001;
localparam [255:0] PRP_BEAT0   = 256'h1111_0000_1111_0001_1111_0002_1111_0003_1111_0004_1111_0005_1111_0006_1111_0007;
localparam [255:0] PRP_BEAT1   = 256'h2222_0000_2222_0001_2222_0002_2222_0003_2222_0004_2222_0005_2222_0006_2222_0007;

reg          clk;
reg          rst_n;
reg          cmd_valid;
wire         cmd_ready;
reg  [7:0]   cmd_cid;
reg  [63:0]  cmd_sq_addr;
reg  [31:0]  cmd_data_bytes;
reg          cmd_use_prp_list;
reg  [31:0]  cmd_prp_list_entry_count;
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

wire         prp_tx_req_valid;
wire [63:0]  prp_tx_req_addr;
wire [9:0]   prp_tx_req_len_dw;
reg          prp_tx_valid;
reg  [255:0] prp_tx_data;
wire         prp_tx_ready;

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
integer cc_last_seen;

cmd_transaction_one_wr dut (
    .clk                (clk),
    .rst_n              (rst_n),
    .cmd_valid          (cmd_valid),
    .cmd_ready          (cmd_ready),
    .cmd_cid            (cmd_cid),
    .cmd_sq_addr        (cmd_sq_addr),
    .cmd_data_bytes     (cmd_data_bytes),
    .cmd_use_prp_list   (cmd_use_prp_list),
    .cmd_prp_list_entry_count(cmd_prp_list_entry_count),
    .sq_tail_db_addr    (sq_tail_db_addr),
    .sq_tail_db_data    (sq_tail_db_data),
    .cq_head_db_addr    (cq_head_db_addr),
    .cq_head_db_data    (cq_head_db_data),
    .cmd_context        (cmd_context),
    .cmd_done           (cmd_done),
    .cmd_error          (cmd_error),
    .cpl_sq_head        (cpl_sq_head),
    .cpl_status         (cpl_status),
    .cpl_cid            (cpl_cid),
    .prp_tx_req_valid   (prp_tx_req_valid),
    .prp_tx_req_addr    (prp_tx_req_addr),
    .prp_tx_req_len_dw  (prp_tx_req_len_dw),
    .prp_tx_valid       (prp_tx_valid),
    .prp_tx_data        (prp_tx_data),
    .prp_tx_ready       (prp_tx_ready),
    .s_axis_rq_tdata    (s_axis_rq_tdata),
    .s_axis_rq_tuser    (s_axis_rq_tuser),
    .s_axis_rq_tlast    (s_axis_rq_tlast),
    .s_axis_rq_tkeep    (s_axis_rq_tkeep),
    .s_axis_rq_tvalid   (s_axis_rq_tvalid),
    .s_axis_rq_tready   (s_axis_rq_tready),
    .m_axis_cq_tdata    (m_axis_cq_tdata),
    .m_axis_cq_tlast    (m_axis_cq_tlast),
    .m_axis_cq_tvalid   (m_axis_cq_tvalid),
    .m_axis_cq_tuser    (m_axis_cq_tuser),
    .m_axis_cq_tkeep    (m_axis_cq_tkeep),
    .m_axis_cq_tready   (m_axis_cq_tready),
    .s_axis_cc_tdata    (s_axis_cc_tdata),
    .s_axis_cc_tkeep    (s_axis_cc_tkeep),
    .s_axis_cc_tlast    (s_axis_cc_tlast),
    .s_axis_cc_tvalid   (s_axis_cc_tvalid),
    .s_axis_cc_tuser    (s_axis_cc_tuser),
    .s_axis_cc_tready   (s_axis_cc_tready),
    .debug_state        (debug_state)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    repeat (5000) @(posedge clk);
    $display("TB TIMEOUT state=%0d cmd_valid=%b cmd_ready=%b rq_valid=%b cq_valid=%b cc_valid=%b prp_req=%b prp_ready=%b cmd_done=%b cmd_error=%b",
             debug_state, cmd_valid, cmd_ready, s_axis_rq_tvalid, m_axis_cq_tvalid,
             s_axis_cc_tvalid, prp_tx_req_valid, prp_tx_ready, cmd_done, cmd_error);
    $finish;
end

always @(posedge clk) begin
    if (!rst_n) begin
        cc_last_seen <= 0;
    end
    else if (s_axis_cc_tvalid && s_axis_cc_tready && s_axis_cc_tlast) begin
        cc_last_seen <= cc_last_seen + 1;
    end
end

initial begin
    rst_n            = 1'b0;
    cmd_valid        = 1'b0;
    cmd_cid          = 8'd0;
    cmd_sq_addr      = 64'd0;
    cmd_data_bytes   = 32'd0;
    cmd_use_prp_list = 1'b0;
    cmd_prp_list_entry_count = 32'd0;
    sq_tail_db_addr  = 64'd0;
    sq_tail_db_data  = 32'd0;
    cq_head_db_addr  = 64'd0;
    cq_head_db_data  = 32'd0;
    cmd_context      = 512'd0;
    prp_tx_valid     = 1'b0;
    prp_tx_data      = 256'd0;
    s_axis_rq_tready = 4'h1;
    m_axis_cq_tdata  = 256'd0;
    m_axis_cq_tlast  = 1'b0;
    m_axis_cq_tvalid = 1'b0;
    m_axis_cq_tuser  = 88'd0;
    m_axis_cq_tkeep  = 8'd0;
    s_axis_cc_tready = 1'b1;
    error_count      = 0;

    repeat (6) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    start_command(CMD_CID, SQ_ADDR, PRP_ADDR, 64'd0, PRP_LEN, 1'b0, 32'd0,
                  SQ_DB_DATA, CQ_DB_DATA, 64'h1234, 16'd31);
    wait_and_check_rq_mwr("sq_tail_db", SQ_DB_ADDR, SQ_DB_DATA, CMD_CID);

    drive_cq_mrd(SQ_ADDR, 10'd16, 8'h33);
    wait_and_check_sq_entry_cc(8'h33);

    drive_cq_mrd(PRP_ADDR, 10'd16, 8'h44);
    wait_and_drive_prp_tx_data(PRP_ADDR, 10'd16);
    wait_for_cc_last_delta(1);

    drive_cq_mwr_cqe(CQ_DB_ADDR + 64'h1000, 16'd1, {8'd0, CMD_CID}, 15'd0, 1'b1);
    wait_and_check_rq_mwr("cq_head_db", CQ_DB_ADDR, CQ_DB_DATA, CMD_CID);
    wait (cmd_done == 1'b1);
    #1;
    check_equal_1 ("cmd_error", cmd_error, 1'b0);
    check_equal_16("cpl_cid", cpl_cid, {8'd0, CMD_CID});
    check_equal_16("cpl_status", cpl_status, 16'd0);

    start_command(CMD_CID_LIST, LIST_SQ_ADDR, LIST_PRP1_ADDR, LIST_PRP2_ADDR,
                  LIST_DATA_BYTES, 1'b0, 32'd0,
                  32'h0000_0002, 32'h0000_0002, 64'h2000, 16'd63);
    #1;
    check_equal_1 ("tb_list_sideband_use_prp_list", cmd_use_prp_list, 1'b0);
    check_equal_32("tb_list_sideband_entry_count", cmd_prp_list_entry_count, 32'd0);
    wait_and_check_rq_mwr("list_sq_tail_db", SQ_DB_ADDR, 32'h0000_0002, CMD_CID_LIST);

    drive_cq_mrd(LIST_SQ_ADDR, 10'd16, 8'h53);
    wait_and_check_sq_entry_cc(8'h53);

    drive_cq_mrd(LIST_PRP2_ADDR, 10'd64, 8'h54);
    wait_and_check_prp_list_cc(8'h54, LIST_PRP1_ADDR + 64'd4096,
                               LIST_PRP1_ADDR + 64'd8192);

    drive_cq_mrd(LIST_PRP1_ADDR + 64'd4096, 10'd16, 8'h55);
    wait_and_drive_prp_tx_data(LIST_PRP1_ADDR + 64'd4096, 10'd16);
    wait_for_cc_last_delta(1);

    drive_cq_mwr_cqe(CQ_DB_ADDR + 64'h1000, 16'd2, {8'd0, CMD_CID_LIST}, 15'd0, 1'b1);
    wait_and_check_rq_mwr("list_cq_head_db", CQ_DB_ADDR, 32'h0000_0002, CMD_CID_LIST);
    wait (cmd_done == 1'b1);
    #1;
    check_equal_16("list_cpl_cid", cpl_cid, {8'd0, CMD_CID_LIST});

    repeat (8) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: cmd_transaction_one_wr direct prp + prp list path");
    end
    else begin
        $display("TB FAIL: cmd_transaction_one_wr error_count=%0d", error_count);
    end
    $finish;
end

task start_command;
    input [7:0]   cid;
    input [63:0]  sq_addr;
    input [63:0]  prp1_addr;
    input [63:0]  prp2_addr;
    input [31:0]  data_bytes;
    input         use_prp_list;
    input [31:0]  prp_list_entry_count;
    input [31:0]  sq_db_data;
    input [31:0]  cq_db_data;
    input [63:0]  slba;
    input [15:0]  nlb;
    begin
        wait (cmd_ready == 1'b1);
        @(negedge clk);
        $display("TB start_command cid=0x%0h use_prp_list=%0b time=%0t", cid, use_prp_list, $time);
        cmd_cid         <= cid;
        cmd_sq_addr     <= sq_addr;
        cmd_data_bytes  <= data_bytes;
        cmd_use_prp_list <= use_prp_list;
        cmd_prp_list_entry_count <= prp_list_entry_count;
        sq_tail_db_addr <= SQ_DB_ADDR;
        sq_tail_db_data <= sq_db_data;
        cq_head_db_addr <= CQ_DB_ADDR;
        cq_head_db_data <= cq_db_data;
        cmd_context     <= build_cmd_context(8'h01, {8'd0, cid}, 32'd1,
                                             prp1_addr, prp2_addr, slba, nlb);
        cmd_valid       <= 1'b1;
        while (cmd_ready == 1'b1) begin
            @(posedge clk);
        end
        $display("TB command accepted cid=0x%0h time=%0t", cid, $time);
        @(negedge clk);
        cmd_valid       <= 1'b0;
    end
endtask

task wait_and_check_prp_list_cc;
    input [7:0]  exp_tag;
    input [63:0] exp_entry0;
    input [63:0] exp_entry1;
    integer start_count;
    begin
        start_count = cc_last_seen;
        repeat (2) @(posedge clk);
        check_equal_1("list_no_prp_tx_req", prp_tx_req_valid, 1'b0);

        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_8 ("list_cc_tag", s_axis_cc_tdata[71:64], exp_tag);
        check_equal_64("list_entry0", s_axis_cc_tdata[159:96], exp_entry0);
        check_equal_64("list_entry1", s_axis_cc_tdata[223:160], exp_entry1);

        wait (cc_last_seen >= (start_count + 1));
        repeat (2) @(posedge clk);
        check_equal_1("list_prp_tx_req_after", prp_tx_req_valid, 1'b0);
    end
endtask

function [511:0] build_cmd_context;
    input [7:0]   opcode;
    input [15:0]  cid;
    input [31:0]  nsid;
    input [63:0]  prp1;
    input [63:0]  prp2;
    input [63:0]  slba;
    input [15:0]  nlb;
    begin
        build_cmd_context          = 512'd0;
        build_cmd_context[7:0]     = opcode;
        build_cmd_context[31:16]   = cid;
        build_cmd_context[63:32]   = nsid;
        build_cmd_context[255:192] = prp1;
        build_cmd_context[319:256] = prp2;
        build_cmd_context[351:320] = slba[31:0];
        build_cmd_context[383:352] = slba[63:32];
        build_cmd_context[399:384] = nlb;
    end
endfunction

task wait_and_check_rq_mwr;
    input [8*24-1:0] name;
    input [63:0]     exp_addr;
    input [31:0]     exp_data;
    input [7:0]      exp_tag;
    begin
        $display("TB wait RQ %0s time=%0t", name, $time);
        wait (s_axis_rq_tvalid == 1'b1);
        $display("TB got RQ %0s time=%0t", name, $time);
        #1;
        check_equal_4 ({name, "_type"}, s_axis_rq_tdata[78:75], RQ_TYPE_MEM_WR);
        check_equal_64({name, "_addr"}, s_axis_rq_tdata[63:0], {exp_addr[63:2], 2'b00});
        check_equal_8 ({name, "_tag"},  s_axis_rq_tdata[103:96], exp_tag);
        check_equal_32({name, "_data"}, s_axis_rq_tdata[159:128], exp_data);
        check_equal_1 ({name, "_last"}, s_axis_rq_tlast, 1'b1);
        @(posedge clk);
    end
endtask

task wait_and_check_sq_entry_cc;
    input [7:0] exp_tag;
    begin
        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_8("sq_cc_tag0", s_axis_cc_tdata[71:64], exp_tag);
        check_equal_1("sq_cc_last0", s_axis_cc_tlast, 1'b0);
        @(posedge clk);

        wait (s_axis_cc_tvalid == 1'b1);
        @(posedge clk);

        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_1("sq_cc_last2", s_axis_cc_tlast, 1'b1);
        @(posedge clk);
    end
endtask

task wait_and_drive_prp_tx_data;
    input [63:0] exp_addr;
    input [9:0]  exp_len_dw;
    begin
        wait (prp_tx_req_valid == 1'b1);
        #1;
        check_equal_64("prp_req_addr", prp_tx_req_addr, exp_addr);
        check_equal_10("prp_req_len_dw", prp_tx_req_len_dw, exp_len_dw);

        wait (prp_tx_ready == 1'b1);
        @(posedge clk);
        prp_tx_data  <= PRP_BEAT0;
        prp_tx_valid <= 1'b1;
        @(posedge clk);
        prp_tx_data  <= PRP_BEAT1;
        prp_tx_valid <= 1'b1;
        @(posedge clk);
        prp_tx_valid <= 1'b0;
        prp_tx_data  <= 256'd0;
    end
endtask

task wait_for_cc_last_delta;
    input integer delta;
    integer start_count;
    integer wait_count;
    begin
        start_count = cc_last_seen;
        wait_count = 0;
        while ((cc_last_seen < (start_count + delta)) && (wait_count < 1000)) begin
            @(posedge clk);
            wait_count = wait_count + 1;
        end
        if (cc_last_seen < (start_count + delta)) begin
            $display("ERROR wait_for_cc_last_delta timeout got=%0d exp_at_least=%0d",
                     cc_last_seen, start_count + delta);
            error_count = error_count + 1;
        end
        repeat (2) @(posedge clk);
    end
endtask

task drive_cq_mrd;
    input [63:0] addr;
    input [9:0]  len_dw;
    input [7:0]  tag;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= 256'd0;
        m_axis_cq_tdata[63:0]    <= {addr[63:2], 2'b00};
        m_axis_cq_tdata[74:64]   <= {1'b0, len_dw};
        m_axis_cq_tdata[78:75]   <= CQ_TYPE_MEM_RD;
        m_axis_cq_tdata[103:96]  <= tag;
        m_axis_cq_tlast          <= 1'b1;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= 88'd0;
        m_axis_cq_tuser[40]      <= 1'b1;
        m_axis_cq_tkeep          <= 8'h0F;
        drive_cq_idle;
    end
endtask

task drive_cq_mwr_cqe;
    input [63:0] addr;
    input [15:0] sq_head;
    input [15:0] cid;
    input [14:0] status;
    input        phase;
    reg   [127:0] cqe;
    begin
        cqe           = 128'd0;
        cqe[79:64]   = sq_head;
        cqe[95:80]   = 16'd1;
        cqe[111:96]  = cid;
        cqe[127:113] = status;
        cqe[112]     = phase;

        @(negedge clk);
        m_axis_cq_tdata          <= 256'd0;
        m_axis_cq_tdata[63:0]    <= {addr[63:2], 2'b00};
        m_axis_cq_tdata[74:64]   <= 11'd4;
        m_axis_cq_tdata[78:75]   <= CQ_TYPE_MEM_WR;
        m_axis_cq_tdata[255:128] <= cqe;
        m_axis_cq_tlast          <= 1'b1;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= 88'd0;
        m_axis_cq_tuser[40]      <= 1'b1;
        m_axis_cq_tkeep          <= 8'hF0;
        drive_cq_idle;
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

task check_equal_10;
    input [8*32-1:0] name;
    input [9:0]      got;
    input [9:0]      exp;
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
