`timescale 1ns / 1ps

module tb_rw_engine_wr;

localparam [3:0] CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0] CQ_TYPE_MEM_WR = 4'b0001;
localparam [3:0] RQ_TYPE_MEM_WR = 4'b0001;

localparam [63:0] WR_SQ_BASE_ADDR       = 64'h0000_0001_3000_0000;
localparam [63:0] WR_CQ_BASE_ADDR       = 64'h0000_0001_2000_0000;
localparam [63:0] WR_SQ_TAIL_DB_ADDR    = 64'h0000_0000_6000_1008;
localparam [63:0] WR_CQ_HEAD_DB_ADDR    = 64'h0000_0000_6000_100C;
localparam [63:0] WR_PRP_LIST_BASE_ADDR = 64'h0000_0001_5000_0000;
localparam [63:0] WR_BUF_BASE           = 64'h0000_0002_0000_0000;
localparam [31:0] WR_BYTES              = 32'd32768;
localparam [9:0]  DATA_MRD_DW           = 10'd128;
localparam [31:0] DATA_MRD_BYTES        = 32'd512;

reg          clk;
reg          rst_n;

reg          wr_start;
wire         wr_busy;
wire         wr_done;
wire         wr_error;

wire         wr_prp_tx_req_valid;
wire [63:0]  wr_prp_tx_req_addr;
wire [9:0]   wr_prp_tx_req_len_dw;
reg          s_axis_tvalid;
wire         s_axis_tready;
reg  [255:0] s_axis_tdata;
reg  [31:0]  s_axis_tkeep;
reg          s_axis_tlast;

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

wire [7:0]   debug_wr_planner_state;
wire [7:0]   debug_wr_txn_state;
wire [15:0]  debug_wr_sq_tail;
wire [15:0]  debug_wr_cq_head;

integer error_count;
integer cc_last_seen;
integer mrd_idx;

rw_engine #(
    .WR_SQ_BASE_ADDR       (WR_SQ_BASE_ADDR),
    .WR_CQ_BASE_ADDR       (WR_CQ_BASE_ADDR),
    .WR_SQ_TAIL_DB_ADDR    (WR_SQ_TAIL_DB_ADDR),
    .WR_CQ_HEAD_DB_ADDR    (WR_CQ_HEAD_DB_ADDR),
    .WR_PRP_LIST_BASE_ADDR (WR_PRP_LIST_BASE_ADDR)
) dut (
    .clk                   (clk),
    .rst_n                 (rst_n),
    .rd_start              (1'b0),
    .rd_start_lba          (64'd0),
    .rd_byte_len           (32'd0),
    .rd_buf_base           (64'd0),
    .rd_busy               (),
    .rd_done               (),
    .rd_error              (),
    .wr_start              (wr_start),
    .wr_start_lba          (64'h0000_0000_0000_4000),
    .wr_byte_len           (WR_BYTES),
    .wr_buf_base           (WR_BUF_BASE),
    .wr_cmd_data_ready     (1'b1),
    .wr_busy               (wr_busy),
    .wr_done               (wr_done),
    .wr_error              (wr_error),
    .mode_multi            (1'b0),
    .nsid                  (32'd1),
    .nvme_mdts             (8'd3),
    .nvme_namespace_size   (64'h0000_0000_0100_0000),
    .nvme_lbads            (8'd9),
    .nvme_lba_size_bytes   (32'd512),
    .io_queue_size         (16'd4),
    .m_axis_tvalid         (),
    .m_axis_tready         (1'b1),
    .m_axis_tdata          (),
    .m_axis_tkeep          (),
    .m_axis_tlast          (),
    .s_axis_tvalid         (s_axis_tvalid),
    .s_axis_tready         (s_axis_tready),
    .s_axis_tdata          (s_axis_tdata),
    .s_axis_tkeep          (s_axis_tkeep),
    .s_axis_tlast          (s_axis_tlast),
    .s_axis_rq_tdata       (s_axis_rq_tdata),
    .s_axis_rq_tuser       (s_axis_rq_tuser),
    .s_axis_rq_tlast       (s_axis_rq_tlast),
    .s_axis_rq_tkeep       (s_axis_rq_tkeep),
    .s_axis_rq_tvalid      (s_axis_rq_tvalid),
    .s_axis_rq_tready      (s_axis_rq_tready),
    .m_axis_cq_tdata       (m_axis_cq_tdata),
    .m_axis_cq_tlast       (m_axis_cq_tlast),
    .m_axis_cq_tvalid      (m_axis_cq_tvalid),
    .m_axis_cq_tuser       (m_axis_cq_tuser),
    .m_axis_cq_tkeep       (m_axis_cq_tkeep),
    .m_axis_cq_tready      (m_axis_cq_tready),
    .s_axis_cc_tdata       (s_axis_cc_tdata),
    .s_axis_cc_tkeep       (s_axis_cc_tkeep),
    .s_axis_cc_tlast       (s_axis_cc_tlast),
    .s_axis_cc_tvalid      (s_axis_cc_tvalid),
    .s_axis_cc_tuser       (s_axis_cc_tuser),
    .s_axis_cc_tready      (s_axis_cc_tready),
    .debug_wr_planner_state(debug_wr_planner_state),
    .debug_wr_txn_state    (debug_wr_txn_state),
    .debug_wr_sq_tail      (debug_wr_sq_tail),
    .debug_wr_cq_head      (debug_wr_cq_head)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    repeat (20000) @(posedge clk);
    $display("TB TIMEOUT planner_state=%0d txn_state=%0d wr_busy=%b wr_done=%b wr_error=%b tail=%0d head=%0d prp_req=%b prp_addr=0x%0h prp_len=%0d",
             debug_wr_planner_state, debug_wr_txn_state, wr_busy, wr_done, wr_error,
             debug_wr_sq_tail, debug_wr_cq_head, wr_prp_tx_req_valid,
             wr_prp_tx_req_addr, wr_prp_tx_req_len_dw);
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
    rst_n             = 1'b0;
    wr_start          = 1'b0;
    s_axis_tvalid     = 1'b0;
    s_axis_tdata      = 256'd0;
    s_axis_tkeep      = 32'd0;
    s_axis_tlast      = 1'b0;
    s_axis_rq_tready  = 4'h1;
    m_axis_cq_tdata   = 256'd0;
    m_axis_cq_tlast   = 1'b0;
    m_axis_cq_tvalid  = 1'b0;
    m_axis_cq_tuser   = 88'd0;
    m_axis_cq_tkeep   = 8'd0;
    s_axis_cc_tready  = 1'b1;
    error_count       = 0;

    repeat (8) @(posedge clk);
    rst_n = 1'b1;
    repeat (4) @(posedge clk);

    pulse_wr_start;
    wait_and_check_rq_mwr("sq_tail_db", WR_SQ_TAIL_DB_ADDR, 32'd1, 8'd0);

    drive_cq_mrd(WR_SQ_BASE_ADDR, 10'd16, 8'h30);
    wait_for_cc_last_delta(1);

    drive_cq_mrd(WR_PRP_LIST_BASE_ADDR, 10'd14, 8'h31);
    wait_and_check_prp_list_cc(8'h31, WR_BUF_BASE + 64'd4096,
                               WR_BUF_BASE + 64'd8192);

    drive_data_mrd_burst_then_respond(WR_BYTES / DATA_MRD_BYTES);

    drive_cq_mwr_cqe(WR_CQ_BASE_ADDR, 16'd1, 16'd0, 15'd0, 1'b1);
    wait_and_check_rq_mwr("cq_head_db", WR_CQ_HEAD_DB_ADDR, 32'd1, 8'd0);

    wait (wr_done == 1'b1);
    #1;
    check_equal_1("wr_error", 1'b0, wr_error);
    @(posedge clk);
    #1;
    check_equal_16("debug_tail", 16'd1, debug_wr_sq_tail);
    check_equal_16("debug_head", 16'd1, debug_wr_cq_head);

    repeat (8) @(posedge clk);
    if (error_count == 0) begin
        $display("TB PASS: rw_engine write planner + one_wr PRP list path");
    end
    else begin
        $display("TB FAIL: rw_engine write error_count=%0d", error_count);
    end
    $finish;
end

task pulse_wr_start;
    begin
        @(posedge clk);
        wr_start <= 1'b1;
        @(posedge clk);
        wr_start <= 1'b0;
    end
endtask

task drive_data_mrd_burst_then_respond;
    input integer mrd_count;
    integer i;
    integer start_count;
    reg [63:0] exp_addr;
    begin
        start_count = cc_last_seen;

        for (i = 0; i < mrd_count; i = i + 1) begin
            drive_cq_mrd(WR_BUF_BASE + ({32'd0, i[31:0]} * DATA_MRD_BYTES),
                         DATA_MRD_DW, 8'h40 + i[7:0]);
        end

        for (i = 0; i < mrd_count; i = i + 1) begin
            exp_addr = WR_BUF_BASE + ({32'd0, i[31:0]} * DATA_MRD_BYTES);
            wait_and_respond_prp_tx(exp_addr, DATA_MRD_DW);
            wait_for_cc_last_from(start_count + i + 1);
        end
    end
endtask

task drive_data_mrd_and_respond;
    input [63:0] addr;
    input [9:0]  len_dw;
    input [7:0]  tag;
    integer beats;
    integer beat_idx;
    integer start_count;
    begin
        start_count = cc_last_seen;
        drive_cq_mrd(addr, len_dw, tag);
        wait_and_respond_prp_tx(addr, len_dw);
        wait_for_cc_last_from(start_count + 1);
    end
endtask

task wait_and_respond_prp_tx;
    input [63:0] addr;
    input [9:0]  len_dw;
    integer beats;
    integer beat_idx;
    begin
        beats = (len_dw + 10'd7) >> 3;

        wait (wr_prp_tx_req_valid == 1'b1);
        #1;
        check_equal_64("prp_req_addr", addr, wr_prp_tx_req_addr);
        check_equal_10("prp_req_len_dw", len_dw, wr_prp_tx_req_len_dw);

        wait (s_axis_tready == 1'b1);
        @(negedge clk);
        for (beat_idx = 0; beat_idx < beats; beat_idx = beat_idx + 1) begin
            s_axis_tdata  <= {224'd0, addr[31:0]} + beat_idx;
            s_axis_tkeep  <= 32'hFFFF_FFFF;
            s_axis_tlast  <= (beat_idx == (beats - 1));
            s_axis_tvalid <= 1'b1;
            @(negedge clk);
        end
        s_axis_tvalid <= 1'b0;
        s_axis_tdata  <= 256'd0;
        s_axis_tkeep  <= 32'd0;
        s_axis_tlast  <= 1'b0;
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
        check_equal_4 ({name, "_type"}, RQ_TYPE_MEM_WR, s_axis_rq_tdata[78:75]);
        check_equal_64({name, "_addr"}, {exp_addr[63:2], 2'b00}, s_axis_rq_tdata[63:0]);
        check_equal_8 ({name, "_tag"}, exp_tag, s_axis_rq_tdata[103:96]);
        check_equal_32({name, "_data"}, exp_data, s_axis_rq_tdata[159:128]);
        @(posedge clk);
    end
endtask

task wait_and_check_prp_list_cc;
    input [7:0]  exp_tag;
    input [63:0] exp_entry0;
    input [63:0] exp_entry1;
    integer start_count;
    begin
        start_count = cc_last_seen;
        wait (s_axis_cc_tvalid == 1'b1);
        #1;
        check_equal_8 ("list_cc_tag", exp_tag, s_axis_cc_tdata[71:64]);
        check_equal_64("list_entry0", exp_entry0, s_axis_cc_tdata[159:96]);
        check_equal_64("list_entry1", exp_entry1, s_axis_cc_tdata[223:160]);
        wait_for_cc_last_from(start_count + 1);
    end
endtask

task wait_for_cc_last_delta;
    input integer delta;
    integer start_count;
    begin
        start_count = cc_last_seen;
        wait_for_cc_last_from(start_count + delta);
    end
endtask

task wait_for_cc_last_from;
    input integer exp_count;
    integer wait_count;
    begin
        wait_count = 0;
        while ((cc_last_seen < exp_count) && (wait_count < 1000)) begin
            @(posedge clk);
            wait_count = wait_count + 1;
        end
        if (cc_last_seen < exp_count) begin
            $display("ERROR cc_last timeout got=%0d exp=%0d", cc_last_seen, exp_count);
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
    input            exp;
    input            got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=%b exp=%b", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_4;
    input [8*32-1:0] name;
    input [3:0]      exp;
    input [3:0]      got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_8;
    input [8*32-1:0] name;
    input [7:0]      exp;
    input [7:0]      got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_10;
    input [8*32-1:0] name;
    input [9:0]      exp;
    input [9:0]      got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_16;
    input [8*32-1:0] name;
    input [15:0]     exp;
    input [15:0]     got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_32;
    input [8*32-1:0] name;
    input [31:0]     exp;
    input [31:0]     got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

task check_equal_64;
    input [8*32-1:0] name;
    input [63:0]     exp;
    input [63:0]     got;
    begin
        if (got !== exp) begin
            $display("ERROR %0s got=0x%0h exp=0x%0h", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

endmodule
