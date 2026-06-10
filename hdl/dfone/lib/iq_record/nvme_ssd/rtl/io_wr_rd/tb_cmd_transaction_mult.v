`timescale 1ns / 1ps

module tb_cmd_transaction_mult;

localparam [3:0]  CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0]  CQ_TYPE_MEM_WR = 4'b0001;
localparam [3:0]  RQ_TYPE_MEM_WR = 4'b0001;

localparam [63:0] SQ_BASE_ADDR   = 64'h0000_0001_0000_0000;
localparam [63:0] CQ_BASE_ADDR   = 64'h0000_0001_0001_0000;
localparam [63:0] SQ_DB_ADDR     = 64'h0000_0000_6000_1000;
localparam [63:0] CQ_DB_ADDR     = 64'h0000_0000_6000_1004;
localparam [63:0] PRP_ADDR       = 64'h0000_0001_0010_0000;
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
wire [15:0]  debug_active_count;
wire [15:0]  debug_sq_tail;
wire [15:0]  debug_cq_head;

integer error_count;
integer cc_tlast_count;

cmd_transaction_mult #(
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
    .prp_tx_req_valid    (prp_tx_req_valid),
    .prp_tx_req_addr     (prp_tx_req_addr),
    .prp_tx_req_len_dw   (prp_tx_req_len_dw),
    .prp_tx_valid        (prp_tx_valid),
    .prp_tx_data         (prp_tx_data),
    .prp_tx_ready        (prp_tx_ready),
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

always @(posedge clk) begin
    if (!rst_n) begin
        cc_tlast_count <= 0;
    end
    else if (s_axis_cc_tvalid && s_axis_cc_tready && s_axis_cc_tlast) begin
        cc_tlast_count <= cc_tlast_count + 1;
    end
end

initial begin
    rst_n            = 1'b0;
    enable           = 1'b0;
    cmd_valid        = 1'b0;
    cmd_opcode       = 8'h01;
    cmd_slba         = 64'd0;
    cmd_nlb          = 16'd31;
    cmd_prp1         = PRP_ADDR;
    cmd_prp2         = 64'd0;
    cmd_bytes        = 32'd128;
    cmd_last         = 1'b1;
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

    repeat (8) @(posedge clk);
    rst_n  = 1'b1;
    enable = 1'b1;
    repeat (2) @(posedge clk);

    send_cmd(8'h01, 64'h1234, 16'd31, PRP_ADDR, 64'd0, 32'd128, 1'b1);
    wait (cmd_accept == 1'b1);
    #1;
    check_equal_8("accept_cid", cmd_accept_cid, 8'd0);

    wait_and_check_rq_mwr("sq_tail_db", SQ_DB_ADDR, 32'd1, 8'd0);

    drive_cq_mrd(SQ_BASE_ADDR, 10'd16, 8'h33);
    wait_and_check_sq_cc;

    drive_cq_mrd(PRP_ADDR, 10'd16, 8'h44);
    wait_and_check_prp_tx_req(PRP_ADDR, 10'd16);
    drive_prp_tx_two_beats;
    wait_for_cc_tlast_delta(1);

    drive_cq_mwr_cqe(CQ_BASE_ADDR, 16'd1, 16'd0, 15'd0, 1'b1);
    wait (cpl_valid == 1'b1);
    #1;
    check_equal_1 ("cpl_error", cpl_error, 1'b0);
    check_equal_16("cpl_cid", cpl_cid, 16'd0);
    check_equal_16("cpl_status", cpl_status, 16'd0);

    wait_and_check_rq_mwr("cq_head_db", CQ_DB_ADDR, 32'd1, 8'd0);

    repeat (10) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: cmd_transaction_mult sq decode + prp tx burst");
    end
    else begin
        $display("TB FAIL: cmd_transaction_mult error_count=%0d", error_count);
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
    begin
        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_8("sq_cc_tag0", s_axis_cc_tdata[71:64], 8'h33);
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

task wait_and_check_prp_tx_req;
    input [63:0] exp_addr;
    input [9:0]  exp_len_dw;
    begin
        wait (prp_tx_req_valid == 1'b1);
        #1;
        check_equal_64("prp_tx_req_addr", prp_tx_req_addr, exp_addr);
        check_equal_10("prp_tx_req_len",  prp_tx_req_len_dw, exp_len_dw);
        check_equal_1 ("prp_tx_ready",    prp_tx_ready, 1'b1);
    end
endtask

task drive_prp_tx_two_beats;
    begin
        @(posedge clk);
        prp_tx_data  <= 256'h1111_0000_1111_0001_1111_0002_1111_0003_1111_0004_1111_0005_1111_0006_1111_0007;
        prp_tx_valid <= 1'b1;
        @(posedge clk);
        prp_tx_data  <= 256'h2222_0000_2222_0001_2222_0002_2222_0003_2222_0004_2222_0005_2222_0006_2222_0007;
        prp_tx_valid <= 1'b1;
        @(posedge clk);
        prp_tx_valid <= 1'b0;
        prp_tx_data  <= 256'd0;
    end
endtask

task wait_for_cc_tlast_delta;
    input integer delta;
    integer start_count;
    begin
        start_count = cc_tlast_count;
        wait (cc_tlast_count >= (start_count + delta));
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
        cqe          = 128'd0;
        cqe[79:64]  = sq_head;
        cqe[95:80]  = 16'd1;
        cqe[111:96] = cid;
        cqe[127:113] = status;
        cqe[112]    = phase;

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
        m_axis_cq_tkeep          <= 8'hFF;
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
