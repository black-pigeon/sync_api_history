`timescale 1ns / 1ps

module tb_nvme_init_rq;

localparam [63:0] NVME_BAR_BASE = 64'h0000_0000_6000_0000;
localparam [7:0]  REQ_TAG       = 8'hA0;

localparam [3:0] RQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0] RQ_TYPE_MEM_WR = 4'b0001;

reg          clk;
reg          rst_n;
reg          init_start;
wire         init_done;
wire         init_busy;
wire         init_error;

wire [255:0] s_axis_rq_tdata;
wire [61:0]  s_axis_rq_tuser;
wire         s_axis_rq_tlast;
wire [7:0]   s_axis_rq_tkeep;
wire         s_axis_rq_tvalid;
reg  [3:0]   s_axis_rq_tready;

reg  [255:0] m_axis_rc_tdata;
reg  [7:0]   m_axis_rc_tkeep;
reg          m_axis_rc_tlast;
reg          m_axis_rc_tvalid;
wire         m_axis_rc_tready;
reg  [74:0]  m_axis_rc_tuser;

wire [15:0]  nvme_mqes;
wire [3:0]   nvme_mpsmin;
wire [7:0]   debug_state;

integer error_count;
integer mwr_count;
integer cycle_count;
reg     saw_gap_after_mwr;
reg [63:0] last_mwr_addr;

nvme_init #(
    .EP_BAR0_ADDR (32'h6000_0004),
    .EP_BAR1_ADDR (32'h0000_0000),
    .POLL_TIMEOUT (32'd64)
) dut (
    .clk              (clk),
    .rst_n            (rst_n),
    .init_start       (init_start),
    .init_done        (init_done),
    .init_busy        (init_busy),
    .init_error       (init_error),
    .s_axis_rq_tdata  (s_axis_rq_tdata),
    .s_axis_rq_tuser  (s_axis_rq_tuser),
    .s_axis_rq_tlast  (s_axis_rq_tlast),
    .s_axis_rq_tkeep  (s_axis_rq_tkeep),
    .s_axis_rq_tvalid (s_axis_rq_tvalid),
    .s_axis_rq_tready (s_axis_rq_tready),
    .m_axis_rc_tdata  (m_axis_rc_tdata),
    .m_axis_rc_tkeep  (m_axis_rc_tkeep),
    .m_axis_rc_tlast  (m_axis_rc_tlast),
    .m_axis_rc_tvalid (m_axis_rc_tvalid),
    .m_axis_rc_tready (m_axis_rc_tready),
    .m_axis_rc_tuser  (m_axis_rc_tuser),
    .nvme_mqes        (nvme_mqes),
    .nvme_mpsmin      (nvme_mpsmin),
    .debug_state      (debug_state)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    init_start       = 1'b0;
    s_axis_rq_tready = 4'h1;
    m_axis_rc_tdata  = 256'd0;
    m_axis_rc_tkeep  = 8'd0;
    m_axis_rc_tlast  = 1'b0;
    m_axis_rc_tvalid = 1'b0;
    m_axis_rc_tuser  = 75'd0;
    error_count      = 0;
    mwr_count        = 0;
    cycle_count      = 0;
    saw_gap_after_mwr = 1'b1;
    last_mwr_addr    = 64'd0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    @(posedge clk);
    init_start <= 1'b1;
    @(posedge clk);
    init_start <= 1'b0;

    while (!init_done && !init_error && cycle_count < 500) begin
        @(posedge clk);
        cycle_count = cycle_count + 1;
        #1;
        observe_rq_and_reply;
    end

    check_equal_1("init_error", init_error, 1'b0);
    check_equal_1("init_done", init_done, 1'b1);
    check_equal_int("mwr_count", mwr_count, 4);

    repeat (3) @(posedge clk);

    if (error_count == 0) begin
        $display("TB PASS: nvme_init RQ waits for AXIS handshake before AQA/ASQ/ACQ/CC_ENABLE");
    end
    else begin
        $display("TB FAIL: nvme_init RQ error_count=%0d", error_count);
    end

    $finish;
end

task observe_rq_and_reply;
    reg [3:0]  rq_type;
    reg [63:0] rq_addr;
    reg [9:0]  rq_len_dw;
    reg [7:0]  rq_tag;
    begin
        if (s_axis_rq_tvalid && s_axis_rq_tready[0]) begin
            rq_type   = s_axis_rq_tdata[78:75];
            rq_addr   = s_axis_rq_tdata[63:0];
            rq_len_dw = s_axis_rq_tdata[73:64];
            rq_tag    = s_axis_rq_tdata[103:96];

            check_equal_1("rq_tlast", s_axis_rq_tlast, 1'b1);

            if (rq_type == RQ_TYPE_MEM_RD) begin
                send_cpld_next_cycle(rq_tag, rq_len_dw, completion_data_for_addr(rq_addr));
                saw_gap_after_mwr = 1'b1;
            end
            else if (rq_type == RQ_TYPE_MEM_WR) begin
                if (!saw_gap_after_mwr) begin
                    $display("ERROR adjacent MWR issued without an idle AXIS cycle addr=0x%0h last_addr=0x%0h",
                             rq_addr, last_mwr_addr);
                    error_count = error_count + 1;
                end

                check_expected_mwr(rq_addr);
                last_mwr_addr = rq_addr;
                mwr_count = mwr_count + 1;
                saw_gap_after_mwr = 1'b0;
            end
        end
        else begin
            saw_gap_after_mwr = 1'b1;
        end
    end
endtask

function [63:0] completion_data_for_addr;
    input [63:0] addr;
    begin
        case (addr[7:0])
            8'h00: completion_data_for_addr = 64'h0000_0000_0000_003F;
            8'h08: completion_data_for_addr = 64'h0000_0000_0001_0300;
            8'h14: completion_data_for_addr = 64'h0000_0000_0000_0000;
            8'h1C: completion_data_for_addr = (mwr_count >= 4) ? 64'h1 : 64'h0;
            8'h3C: completion_data_for_addr = 64'h0000_0000_0000_0000;
            default: completion_data_for_addr = 64'h0;
        endcase
    end
endfunction

task send_cpld_next_cycle;
    input [7:0]  tag;
    input [9:0]  len_dw;
    input [63:0] payload;
    begin
        @(posedge clk);
        m_axis_rc_tdata         <= 256'd0;
        m_axis_rc_tdata[42:32]  <= {1'b0, len_dw};
        m_axis_rc_tdata[45:43]  <= 3'b000;
        m_axis_rc_tdata[71:64]  <= tag;
        m_axis_rc_tdata[159:96] <= payload;
        m_axis_rc_tkeep         <= (len_dw == 10'd2) ? 8'h3F : 8'h1F;
        m_axis_rc_tlast         <= 1'b1;
        m_axis_rc_tvalid        <= 1'b1;
        m_axis_rc_tuser         <= 75'd0;
        m_axis_rc_tuser[32]     <= 1'b1;

        @(posedge clk);
        m_axis_rc_tdata         <= 256'd0;
        m_axis_rc_tkeep         <= 8'd0;
        m_axis_rc_tlast         <= 1'b0;
        m_axis_rc_tvalid        <= 1'b0;
        m_axis_rc_tuser         <= 75'd0;
    end
endtask

task check_expected_mwr;
    input [63:0] addr;
    begin
        case (mwr_count)
            0: check_equal_64("mwr_aqa_addr", addr, NVME_BAR_BASE + 64'h24);
            1: check_equal_64("mwr_asq_addr", addr, NVME_BAR_BASE + 64'h28);
            2: check_equal_64("mwr_acq_addr", addr, NVME_BAR_BASE + 64'h30);
            3: check_equal_64("mwr_cc_enable_addr", addr, NVME_BAR_BASE + 64'h14);
            default: begin
                $display("ERROR unexpected extra MWR addr=0x%0h", addr);
                error_count = error_count + 1;
            end
        endcase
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

task check_equal_int;
    input [8*32-1:0] name;
    input integer    got;
    input integer    exp;
    begin
        if (got != exp) begin
            $display("ERROR %0s got=%0d exp=%0d", name, got, exp);
            error_count = error_count + 1;
        end
    end
endtask

endmodule
