`timescale 1ns / 1ps

module tb_cmd_transaction_mult_rd;

localparam [3:0]  CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0]  CQ_TYPE_MEM_WR = 4'b0001;
localparam [3:0]  RQ_TYPE_MEM_WR = 4'b0001;

localparam [63:0] SQ_BASE_ADDR   = 64'h0000_0001_0000_0000;
localparam [63:0] CQ_BASE_ADDR   = 64'h0000_0001_0001_0000;
localparam [63:0] SQ_DB_ADDR     = 64'h0000_0000_6000_1000;
localparam [63:0] CQ_DB_ADDR     = 64'h0000_0000_6000_1004;
localparam [63:0] PRP0_ADDR      = 64'h0000_0001_0010_0000;
localparam [63:0] PRP1_ADDR      = 64'h0000_0001_0011_0000;
localparam [31:0] NSID           = 32'd1;

reg          clk;
reg          rst_n;
reg          enable;

reg          cmd_valid;
wire         cmd_ready;
reg  [7:0]   cmd_opcode;
reg  [63:0]  cmd_slba;
reg  [15:0]  cmd_nlb;
reg  [63:0]  cmd_prp1;
reg  [63:0]  cmd_prp2;
reg  [31:0]  cmd_bytes;
reg          cmd_last;

wire         all_done;
wire         cmd_accept;
wire [7:0]   cmd_accept_cid;
wire         cpl_valid;
wire         cpl_error;
wire [15:0]  cpl_sq_head;
wire [15:0]  cpl_status;
wire [15:0]  cpl_cid;

wire         prp_rx_valid;
wire [63:0]  prp_rx_addr;
wire [255:0] prp_rx_data;
wire [31:0]  prp_rx_keep;
wire         prp_rx_last;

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
wire [15:0]  debug_active_count;
wire [15:0]  debug_sq_tail;
wire [15:0]  debug_cq_head;

integer error_count;

cmd_transaction_mult_rd #(
    .QDEPTH          (4),
    .QUEUE_SIZE      (4),
    .PRP_LIST_ENABLE (1'b0)
) dut (
    .clk                 (clk),
    .rst_n               (rst_n),
    .enable              (enable),
    .cmd_valid           (cmd_valid),
    .cmd_ready           (cmd_ready),
    .cmd_opcode          (cmd_opcode),
    .cmd_slba            (cmd_slba),
    .cmd_nlb             (cmd_nlb),
    .cmd_prp1            (cmd_prp1),
    .cmd_prp2            (cmd_prp2),
    .cmd_bytes           (cmd_bytes),
    .cmd_last            (cmd_last),
    .nsid                (NSID),
    .sq_base_addr        (SQ_BASE_ADDR),
    .cq_base_addr        (CQ_BASE_ADDR),
    .sq_tail_db_addr     (SQ_DB_ADDR),
    .cq_head_db_addr     (CQ_DB_ADDR),
    .all_done            (all_done),
    .cmd_accept          (cmd_accept),
    .cmd_accept_cid      (cmd_accept_cid),
    .cpl_valid           (cpl_valid),
    .cpl_error           (cpl_error),
    .cpl_sq_head         (cpl_sq_head),
    .cpl_status          (cpl_status),
    .cpl_cid             (cpl_cid),
    .prp_rx_valid        (prp_rx_valid),
    .prp_rx_addr         (prp_rx_addr),
    .prp_rx_data         (prp_rx_data),
    .prp_rx_keep         (prp_rx_keep),
    .prp_rx_last         (prp_rx_last),
    .s_axis_rq_tdata     (s_axis_rq_tdata),
    .s_axis_rq_tuser     (s_axis_rq_tuser),
    .s_axis_rq_tlast     (s_axis_rq_tlast),
    .s_axis_rq_tkeep     (s_axis_rq_tkeep),
    .s_axis_rq_tvalid    (s_axis_rq_tvalid),
    .s_axis_rq_tready    (s_axis_rq_tready),
    .m_axis_cq_tdata     (m_axis_cq_tdata),
    .m_axis_cq_tlast     (m_axis_cq_tlast),
    .m_axis_cq_tvalid    (m_axis_cq_tvalid),
    .m_axis_cq_tuser     (m_axis_cq_tuser),
    .m_axis_cq_tkeep     (m_axis_cq_tkeep),
    .m_axis_cq_tready    (m_axis_cq_tready),
    .s_axis_cc_tdata     (s_axis_cc_tdata),
    .s_axis_cc_tkeep     (s_axis_cc_tkeep),
    .s_axis_cc_tlast     (s_axis_cc_tlast),
    .s_axis_cc_tvalid    (s_axis_cc_tvalid),
    .s_axis_cc_tuser     (s_axis_cc_tuser),
    .s_axis_cc_tready    (s_axis_cc_tready),
    .debug_state         (debug_state),
    .debug_active_count  (debug_active_count),
    .debug_sq_tail       (debug_sq_tail),
    .debug_cq_head       (debug_cq_head)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    enable           = 1'b0;
    cmd_valid        = 1'b0;
    cmd_opcode       = 8'h02;
    cmd_slba         = 64'd0;
    cmd_nlb          = 16'd15;
    cmd_prp1         = PRP0_ADDR;
    cmd_prp2         = 64'd0;
    cmd_bytes        = 32'd64;
    cmd_last         = 1'b1;
    s_axis_rq_tready = 4'h1;
    m_axis_cq_tdata  = 256'd0;
    m_axis_cq_tlast  = 1'b0;
    m_axis_cq_tvalid = 1'b0;
    m_axis_cq_tuser  = 88'd0;
    m_axis_cq_tkeep  = 8'd0;
    s_axis_cc_tready = 1'b1;
    error_count      = 0;

    repeat (8) @(posedge clk);
    rst_n  = 1'b1;
    enable = 1'b1;
    repeat (2) @(posedge clk);

    send_cmd(8'h02, 64'h1234, 16'd15, PRP0_ADDR, 64'd0, 32'd64, 1'b0);
    wait (cmd_accept == 1'b1);
    #1;
    check_equal_8("accept_cid", cmd_accept_cid, 8'd0);
    wait_and_check_rq_mwr("sq_tail_db0", SQ_DB_ADDR, 32'd1, 8'd0);

    send_cmd(8'h02, 64'h2234, 16'd15, PRP1_ADDR, 64'd0, 32'd64, 1'b1);
    wait (cmd_accept == 1'b1);
    #1;
    check_equal_8("accept_cid", cmd_accept_cid, 8'd1);
    wait_and_check_rq_mwr("sq_tail_db1", SQ_DB_ADDR, 32'd2, 8'd1);

    drive_cq_mrd(SQ_BASE_ADDR, 10'd16, 8'h33);
    wait_and_check_sq_cc(8'h33);

    drive_cq_mrd(SQ_BASE_ADDR + 64'd64, 10'd16, 8'h34);
    wait_and_check_sq_cc(8'h34);

    drive_cq_mwr_prp(PRP0_ADDR, 10'd4, 128'hCAFE_0000_CAFE_0001_CAFE_0002_CAFE_0003);
    wait (prp_rx_valid == 1'b1);
    #1;
    check_equal_64("prp0_rx_addr", prp_rx_addr, PRP0_ADDR);
    check_equal_32("prp0_rx_keep", prp_rx_keep, 32'h0000_FFFF);
    check_equal_1 ("prp0_rx_last", prp_rx_last, 1'b1);

    drive_cq_mwr_prp(PRP1_ADDR, 10'd4, 128'hFACE_0000_FACE_0001_FACE_0002_FACE_0003);
    wait (prp_rx_valid == 1'b1);
    #1;
    check_equal_64("prp1_rx_addr", prp_rx_addr, PRP1_ADDR);
    check_equal_32("prp1_rx_keep", prp_rx_keep, 32'h0000_FFFF);
    check_equal_1 ("prp1_rx_last", prp_rx_last, 1'b1);

    drive_cq_mwr_cqe(CQ_BASE_ADDR, 16'd1, 16'd0, 15'd0, 1'b1);
    wait (cpl_valid == 1'b1);
    #1;
    check_equal_1 ("cpl0_error", cpl_error, 1'b0);
    check_equal_16("cpl0_cid", cpl_cid, 16'd0);
    check_equal_16("cpl0_status", cpl_status, 16'd0);
    wait_and_check_rq_mwr("cq_head_db0", CQ_DB_ADDR, 32'd1, 8'd0);

    drive_cq_mwr_cqe(CQ_BASE_ADDR + 64'd16, 16'd2, 16'd1, 15'd0, 1'b1);
    wait (cpl_valid == 1'b1);
    #1;
    check_equal_1 ("cpl1_error", cpl_error, 1'b0);
    check_equal_16("cpl1_cid", cpl_cid, 16'd1);
    check_equal_16("cpl1_status", cpl_status, 16'd0);
    wait_and_check_rq_mwr("cq_head_db1", CQ_DB_ADDR, 32'd2, 8'd1);

    repeat (10) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: cmd_transaction_mult_rd multi cmd sq decode + prp rx");
    end
    else begin
        $display("TB FAIL: cmd_transaction_mult_rd error_count=%0d", error_count);
    end

    $finish;
end

task send_cmd;
    input [7:0]  opcode;
    input [63:0] slba;
    input [15:0] nlb;
    input [63:0] prp1;
    input [63:0] prp2;
    input [31:0] bytes;
    input        last;
    begin
        @(posedge clk);
        cmd_opcode <= opcode;
        cmd_slba   <= slba;
        cmd_nlb    <= nlb;
        cmd_prp1   <= prp1;
        cmd_prp2   <= prp2;
        cmd_bytes  <= bytes;
        cmd_last   <= last;
        cmd_valid  <= 1'b1;
        while (!cmd_ready) begin
            @(posedge clk);
        end
        @(posedge clk);
        cmd_valid  <= 1'b0;
    end
endtask

task wait_and_check_rq_mwr;
    input [8*24-1:0] name;
    input [63:0]     exp_addr;
    input [31:0]     exp_data;
    input [7:0]      exp_tag;
    begin
        wait (s_axis_rq_tvalid == 1'b1);
        #1;
        check_equal_4 ({name, "_type"}, s_axis_rq_tdata[78:75], RQ_TYPE_MEM_WR);
        check_equal_64({name, "_addr"}, s_axis_rq_tdata[63:0], {exp_addr[63:2], 2'b00});
        check_equal_8 ({name, "_tag"},  s_axis_rq_tdata[103:96], exp_tag);
        check_equal_32({name, "_data"}, s_axis_rq_tdata[159:128], exp_data);
        check_equal_1 ({name, "_last"}, s_axis_rq_tlast, 1'b1);
        @(posedge clk);
    end
endtask

task wait_and_check_sq_cc;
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

task drive_cq_mwr_prp;
    input [63:0]  addr;
    input [9:0]   len_dw;
    input [127:0] payload;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= 256'd0;
        m_axis_cq_tdata[63:0]    <= {addr[63:2], 2'b00};
        m_axis_cq_tdata[74:64]   <= {1'b0, len_dw};
        m_axis_cq_tdata[78:75]   <= CQ_TYPE_MEM_WR;
        m_axis_cq_tdata[255:128] <= payload;
        m_axis_cq_tlast          <= 1'b1;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= 88'd0;
        m_axis_cq_tuser[40]      <= 1'b1;
        m_axis_cq_tkeep          <= 8'hF0;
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
