`timescale 1ns / 1ps

module tb_admin_cmds;

localparam [7:0] CMD_IDENTIFY_CTRL    = 8'd0;
localparam [7:0] CMD_IDENTIFY_NS_LIST = 8'd1;
localparam [7:0] CMD_IDENTIFY_NS      = 8'd2;
localparam [7:0] CMD_SET_FEATURE_QCNT = 8'd3;
localparam [7:0] CMD_CREATE_IO_CQ     = 8'd4;
localparam [7:0] CMD_CREATE_IO_SQ     = 8'd5;

localparam [7:0] NVME_ADMIN_CREATE_IO_SQ = 8'h01;
localparam [7:0] NVME_ADMIN_CREATE_IO_CQ = 8'h05;
localparam [7:0] NVME_ADMIN_IDENTIFY     = 8'h06;
localparam [7:0] NVME_ADMIN_SET_FEATURES = 8'h09;

localparam [7:0] MDTS_EXP              = 8'h0A;
localparam [31:0] NS_COUNT_EXP         = 32'd3;
localparam [63:0] NS_SIZE_EXP          = 64'h0000_0000_0010_0000;
localparam [7:0] FLBAS_EXP             = 8'h00;
localparam [7:0] LBADS_EXP             = 8'd9;
localparam [31:0] LBA_SIZE_BYTES_EXP   = 32'd512;
localparam [63:0] ACTIVE_NS_MASK_EXP   = 64'h0000_0000_0000_0025;

reg          clk;
reg          rst_n;
reg          admin_start;
wire         admin_busy;
wire         admin_done;
wire         admin_error;
wire [7:0]   mdts;
wire [31:0]  namespace_count;
wire [63:0]  active_namespace_id;
wire [63:0]  namespace_size;
wire [7:0]   formatted_lba_size;
wire [7:0]   lbads;
wire [31:0]  lba_size_bytes;
wire [15:0]  last_cpl_status;
wire [7:0]   debug_state;
wire [7:0]   debug_cmd_index;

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

integer error_count;
integer timeout_count;

admin_cmds dut (
    .clk                 (clk),
    .rst_n               (rst_n),
    .admin_start         (admin_start),
    .admin_busy          (admin_busy),
    .admin_done          (admin_done),
    .admin_error         (admin_error),
    .mdts                (mdts),
    .namespace_count     (namespace_count),
    .active_namespace_id (active_namespace_id),
    .namespace_size      (namespace_size),
    .formatted_lba_size  (formatted_lba_size),
    .lbads               (lbads),
    .lba_size_bytes      (lba_size_bytes),
    .last_cpl_status     (last_cpl_status),
    .debug_state         (debug_state),
    .debug_cmd_index     (debug_cmd_index),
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
    .s_axis_cc_tready    (s_axis_cc_tready)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    admin_start      = 1'b0;
    s_axis_rq_tready = 4'hF;
    m_axis_cq_tdata  = 256'd0;
    m_axis_cq_tlast  = 1'b0;
    m_axis_cq_tvalid = 1'b0;
    m_axis_cq_tuser  = 88'd0;
    m_axis_cq_tkeep  = 8'd0;
    s_axis_cc_tready = 1'b1;
    error_count      = 0;
    timeout_count    = 0;

    force dut.txn_cmd_ready = 1'b1;
    force dut.txn_cmd_done  = 1'b0;
    force dut.txn_cmd_error = 1'b0;
    force dut.txn_cpl_status = 16'd0;
    force dut.txn_prp_valid = 1'b0;
    force dut.txn_prp_data  = 256'd0;
    force dut.txn_prp_keep  = 32'd0;
    force dut.txn_prp_last  = 1'b0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    run_success_sequence;
    check_success_results;

    reset_dut;
    run_error_sequence;
    check_error_results;

    if (error_count == 0) begin
        $display("TB PASS: admin_cmds");
    end
    else begin
        $display("TB FAIL: admin_cmds error_count=%0d", error_count);
    end

    $finish;
end

task reset_dut;
    begin
        admin_start <= 1'b0;
        rst_n       <= 1'b0;
        repeat (4) @(posedge clk);
        rst_n       <= 1'b1;
        repeat (2) @(posedge clk);
    end
endtask

task start_admin;
    begin
        @(posedge clk);
        admin_start <= 1'b1;
        @(posedge clk);
        admin_start <= 1'b0;
    end
endtask

task run_success_sequence;
    begin
        start_admin;
        service_command(CMD_IDENTIFY_CTRL,    NVME_ADMIN_IDENTIFY,     16'd0, 1'b0);
        service_command(CMD_IDENTIFY_NS_LIST, NVME_ADMIN_IDENTIFY,     16'd0, 1'b0);
        service_command(CMD_IDENTIFY_NS,      NVME_ADMIN_IDENTIFY,     16'd0, 1'b0);
        service_command(CMD_SET_FEATURE_QCNT, NVME_ADMIN_SET_FEATURES, 16'd0, 1'b0);
        service_command(CMD_CREATE_IO_CQ,     NVME_ADMIN_CREATE_IO_CQ, 16'd0, 1'b0);
        service_command(CMD_CREATE_IO_SQ,     NVME_ADMIN_CREATE_IO_SQ, 16'd0, 1'b0);
        wait_for_done;
    end
endtask

task run_error_sequence;
    begin
        start_admin;
        service_command(CMD_IDENTIFY_CTRL, NVME_ADMIN_IDENTIFY, 16'h0001, 1'b0);
        repeat (4) @(posedge clk);
    end
endtask

task service_command;
    input [7:0]  exp_index;
    input [7:0]  exp_opcode;
    input [15:0] cpl_status;
    input        cmd_error;
    begin
        wait_for_cmd_valid(exp_index);
        #1;
        check_equal_8 ("cmd_index", dut.current_cmd_index, exp_index);
        check_equal_8 ("cmd_cid", dut.txn_cmd_cid, exp_index);
        check_equal_8 ("cmd_opcode", dut.txn_cmd_context[7:0], exp_opcode);
        check_equal_16("cmd_context_cid", dut.txn_cmd_context[31:16], {8'd0, exp_index});

        if ((cpl_status == 16'd0) && (cmd_error == 1'b0)) begin
            case (exp_index)
                CMD_IDENTIFY_CTRL:    drive_identify_ctrl_prp;
                CMD_IDENTIFY_NS_LIST: drive_identify_ns_list_prp;
                CMD_IDENTIFY_NS:      drive_identify_ns_prp;
                default: begin
                end
            endcase
        end

        pulse_done(cpl_status, cmd_error);
        repeat (2) @(posedge clk);
    end
endtask

task wait_for_cmd_valid;
    input [7:0] exp_index;
    begin
        timeout_count = 0;
        while ((dut.txn_cmd_valid !== 1'b1) && (timeout_count < 100)) begin
            timeout_count = timeout_count + 1;
            @(posedge clk);
        end

        if (timeout_count >= 100) begin
            $display("ERROR timeout waiting command index=%0d", exp_index);
            error_count = error_count + 1;
        end
    end
endtask

task wait_for_done;
    begin
        timeout_count = 0;
        while ((admin_done !== 1'b1) && (timeout_count < 100)) begin
            timeout_count = timeout_count + 1;
            @(posedge clk);
        end

        if (timeout_count >= 100) begin
            $display("ERROR timeout waiting admin_done");
            error_count = error_count + 1;
        end
    end
endtask

task drive_identify_ctrl_prp;
    reg [255:0] data;
    begin
        pulse_prp(256'd0, 32'hFFFF_FFFF, 1'b0);
        pulse_prp(256'd0, 32'hFFFF_FFFF, 1'b0);

        data = 256'd0;
        data[111:104] = MDTS_EXP;
        pulse_prp(data, 32'hFFFF_FFFF, 1'b0);

        repeat (13) begin
            pulse_prp(256'd0, 32'hFFFF_FFFF, 1'b0);
        end

        data = 256'd0;
        data[63:32] = NS_COUNT_EXP;
        pulse_prp(data, 32'hFFFF_FFFF, 1'b1);
    end
endtask

task drive_identify_ns_list_prp;
    reg [255:0] data;
    begin
        data = 256'd0;
        data[31:0]    = 32'd1;
        data[95:64]   = 32'd3;
        data[191:160] = 32'd6;
        pulse_prp(data, 32'hFFFF_FFFF, 1'b1);
    end
endtask

task drive_identify_ns_prp;
    reg [255:0] data;
    begin
        data = 256'd0;
        data[63:0]    = NS_SIZE_EXP;
        data[215:208] = FLBAS_EXP;
        pulse_prp(data, 32'hFFFF_FFFF, 1'b0);

        repeat (3) begin
            pulse_prp(256'd0, 32'hFFFF_FFFF, 1'b0);
        end

        data = 256'd0;
        data[23:16] = LBADS_EXP;
        pulse_prp(data, 32'hFFFF_FFFF, 1'b0);
        pulse_prp(256'd0, 32'hFFFF_FFFF, 1'b1);
    end
endtask

task pulse_prp;
    input [255:0] data;
    input [31:0]  keep;
    input         last;
    begin
        @(negedge clk);
        force dut.txn_prp_data  = data;
        force dut.txn_prp_keep  = keep;
        force dut.txn_prp_last  = last;
        force dut.txn_prp_valid = 1'b1;
        @(posedge clk);
        @(negedge clk);
        force dut.txn_prp_valid = 1'b0;
        force dut.txn_prp_last  = 1'b0;
        force dut.txn_prp_data  = 256'd0;
        force dut.txn_prp_keep  = 32'd0;
    end
endtask

task pulse_done;
    input [15:0] cpl_status;
    input        cmd_error;
    begin
        @(negedge clk);
        force dut.txn_cpl_status = cpl_status;
        force dut.txn_cmd_error  = cmd_error;
        force dut.txn_cmd_done   = 1'b1;
        @(posedge clk);
        @(negedge clk);
        force dut.txn_cmd_done   = 1'b0;
        force dut.txn_cmd_error  = 1'b0;
        force dut.txn_cpl_status = 16'd0;
    end
endtask

task check_success_results;
    begin
        #1;
        check_equal_1 ("admin_error", admin_error, 1'b0);
        check_equal_8 ("mdts", mdts, MDTS_EXP);
        check_equal_32("namespace_count", namespace_count, NS_COUNT_EXP);
        check_equal_64("active_namespace_id", active_namespace_id, ACTIVE_NS_MASK_EXP);
        check_equal_64("namespace_size", namespace_size, NS_SIZE_EXP);
        check_equal_8 ("formatted_lba_size", formatted_lba_size, FLBAS_EXP);
        check_equal_8 ("lbads", lbads, LBADS_EXP);
        check_equal_32("lba_size_bytes", lba_size_bytes, LBA_SIZE_BYTES_EXP);
        check_equal_16("last_cpl_status", last_cpl_status, 16'd0);
    end
endtask

task check_error_results;
    begin
        #1;
        check_equal_1 ("admin_error_after_bad_cpl", admin_error, 1'b1);
        check_equal_16("last_cpl_status_after_bad_cpl", last_cpl_status, 16'h0001);
        check_equal_1 ("admin_done_after_bad_cpl", admin_done, 1'b0);
    end
endtask

task check_equal_1;
    input [8*40-1:0] name;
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
    input [8*40-1:0] name;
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
    input [8*40-1:0] name;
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
    input [8*40-1:0] name;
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
    input [8*40-1:0] name;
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
