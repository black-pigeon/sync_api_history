`timescale 1ns / 1ps

module tb_axis_cq;

localparam integer DATA_WIDTH  = 256;
localparam integer TUSER_WIDTH = 88;
localparam integer KEEP_WIDTH  = DATA_WIDTH / 32;

localparam [3:0] CQ_TYPE_MEM_RD = 4'b0000;
localparam [3:0] CQ_TYPE_MEM_WR = 4'b0001;

reg                         clk;
reg                         rst_n;
reg  [DATA_WIDTH-1:0]       m_axis_cq_tdata;
reg                         m_axis_cq_tlast;
reg                         m_axis_cq_tvalid;
reg  [TUSER_WIDTH-1:0]      m_axis_cq_tuser;
reg  [KEEP_WIDTH-1:0]       m_axis_cq_tkeep;
wire                        m_axis_cq_tready;

wire                        cq_mrd_valid;
wire [63:0]                 cq_mrd_addr;
wire [9:0]                  cq_mrd_len_dw;
wire [7:0]                  cq_mrd_tag;

wire                        cq_mwr_valid;
wire [63:0]                 cq_mwr_addr;
wire [9:0]                  cq_mwr_len_dw;
wire [255:0]                cq_mwr_data;
wire [31:0]                 cq_mwr_keep;
wire                        cq_mwr_last;

integer error_count;

axis_cq dut (
    .clk             (clk),
    .rst_n           (rst_n),
    .m_axis_cq_tdata (m_axis_cq_tdata),
    .m_axis_cq_tlast (m_axis_cq_tlast),
    .m_axis_cq_tvalid(m_axis_cq_tvalid),
    .m_axis_cq_tuser (m_axis_cq_tuser),
    .m_axis_cq_tkeep (m_axis_cq_tkeep),
    .m_axis_cq_tready(m_axis_cq_tready),
    .cq_mrd_valid    (cq_mrd_valid),
    .cq_mrd_addr     (cq_mrd_addr),
    .cq_mrd_len_dw   (cq_mrd_len_dw),
    .cq_mrd_tag      (cq_mrd_tag),
    .cq_mwr_valid    (cq_mwr_valid),
    .cq_mwr_addr     (cq_mwr_addr),
    .cq_mwr_len_dw   (cq_mwr_len_dw),
    .cq_mwr_data     (cq_mwr_data),
    .cq_mwr_keep     (cq_mwr_keep),
    .cq_mwr_last     (cq_mwr_last)
);

initial begin
    clk = 1'b0;
    forever #5 clk = ~clk;
end

initial begin
    rst_n            = 1'b0;
    m_axis_cq_tdata  = {DATA_WIDTH{1'b0}};
    m_axis_cq_tlast  = 1'b0;
    m_axis_cq_tvalid = 1'b0;
    m_axis_cq_tuser  = {TUSER_WIDTH{1'b0}};
    m_axis_cq_tkeep  = {KEEP_WIDTH{1'b0}};
    error_count      = 0;

    repeat (5) @(posedge clk);
    rst_n = 1'b1;
    repeat (2) @(posedge clk);

    check_equal_1("ready_after_reset", m_axis_cq_tready, 1'b1);

    send_mrd_and_check("MRD", 64'h0000_0000_4000_1234, 10'd8, 8'h31);
    send_mwr_1beat_and_check("MWR_1BEAT_4DW", 64'h0000_0000_5000_0000,
                             10'd4, 128'h1122_3344_5566_7788_99AA_BBCC_DDEE_F001);
    send_mwr_2beat_and_check("MWR_2BEAT_8DW", 64'h0000_0000_5000_0100,
                             10'd8,
                             128'h1111_2222_3333_4444_5555_6666_7777_8888,
                             128'h9999_AAAA_BBBB_CCCC_DDDD_EEEE_FFFF_0001);
    send_mwr_3piece_and_check("MWR_FLUSH_12DW", 64'h0000_0000_5000_0200,
                              10'd12,
                              128'h0001_0002_0003_0004_0005_0006_0007_0008,
                              128'h1001_1002_1003_1004_1005_1006_1007_1008,
                              128'h2001_2002_2003_2004_2005_2006_2007_2008);

    repeat (5) @(posedge clk);

    if (error_count == 0) begin
        $display("TB PASS: axis_cq covered MRd and MWr payload alignment");
    end
    else begin
        $display("TB FAIL: axis_cq error_count=%0d", error_count);
    end

    $finish;
end

task drive_header;
    input [63:0] addr;
    input [10:0] len_dw;
    input [3:0]  req_type;
    input [7:0]  tag;
    begin
        m_axis_cq_tdata[63:0]    <= {addr[63:2], 2'b00};
        m_axis_cq_tdata[74:64]   <= len_dw;
        m_axis_cq_tdata[78:75]   <= req_type;
        m_axis_cq_tdata[103:96]  <= tag;
    end
endtask

task drive_idle;
    begin
        @(negedge clk);
        m_axis_cq_tdata  <= {DATA_WIDTH{1'b0}};
        m_axis_cq_tlast  <= 1'b0;
        m_axis_cq_tvalid <= 1'b0;
        m_axis_cq_tuser  <= {TUSER_WIDTH{1'b0}};
        m_axis_cq_tkeep  <= {KEEP_WIDTH{1'b0}};
    end
endtask

task drive_mrd;
    input [63:0] addr;
    input [10:0] len_dw;
    input [7:0]  tag;
    begin
        @(negedge clk);
        m_axis_cq_tdata  <= {DATA_WIDTH{1'b0}};
        drive_header(addr, len_dw, CQ_TYPE_MEM_RD, tag);
        m_axis_cq_tlast  <= 1'b1;
        m_axis_cq_tvalid <= 1'b1;
        m_axis_cq_tuser  <= {TUSER_WIDTH{1'b0}};
        m_axis_cq_tuser[40] <= 1'b1;
        m_axis_cq_tkeep  <= 8'h0F;
        drive_idle();
    end
endtask

task drive_mwr_first;
    input [63:0]  addr;
    input [10:0]  len_dw;
    input [127:0] payload;
    input         last;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= {DATA_WIDTH{1'b0}};
        drive_header(addr, len_dw, CQ_TYPE_MEM_WR, 8'h00);
        m_axis_cq_tdata[255:128] <= payload;
        m_axis_cq_tlast          <= last;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= {TUSER_WIDTH{1'b0}};
        m_axis_cq_tuser[40]      <= 1'b1;
        m_axis_cq_tkeep          <= 8'hFF;
    end
endtask

task drive_mwr_next;
    input [127:0] low_payload;
    input [127:0] high_payload;
    input [7:0]   keep;
    input         last;
    begin
        @(negedge clk);
        m_axis_cq_tdata          <= {DATA_WIDTH{1'b0}};
        m_axis_cq_tdata[127:0]   <= low_payload;
        m_axis_cq_tdata[255:128] <= high_payload;
        m_axis_cq_tlast          <= last;
        m_axis_cq_tvalid         <= 1'b1;
        m_axis_cq_tuser          <= {TUSER_WIDTH{1'b0}};
        m_axis_cq_tkeep          <= keep;
    end
endtask

task send_mrd_and_check;
    input [8*24-1:0] name;
    input [63:0]     addr;
    input [9:0]      len_dw;
    input [7:0]      tag;
    begin
        drive_mrd(addr, {1'b0, len_dw}, tag);
        #1;
        check_equal_1 ({name, "_valid"}, cq_mrd_valid, 1'b1);
        check_equal_64({name, "_addr"},  cq_mrd_addr, {addr[63:2], 2'b00});
        check_equal_10({name, "_len"},   cq_mrd_len_dw, len_dw);
        check_equal_8 ({name, "_tag"},   cq_mrd_tag, tag);
        check_equal_1 ({name, "_mwr_valid"}, cq_mwr_valid, 1'b0);
        @(posedge clk);
        #1;
        check_equal_1({name, "_valid_drop"}, cq_mrd_valid, 1'b0);
    end
endtask

task send_mwr_1beat_and_check;
    input [8*24-1:0] name;
    input [63:0]     addr;
    input [9:0]      len_dw;
    input [127:0]    payload0;
    begin
        drive_mwr_first(addr, {1'b0, len_dw}, payload0, 1'b1);
        drive_idle();
        #1;
        check_equal_1  ({name, "_valid"}, cq_mwr_valid, 1'b1);
        check_equal_1  ({name, "_last"},  cq_mwr_last, 1'b1);
        check_equal_64 ({name, "_addr"},  cq_mwr_addr, {addr[63:2], 2'b00});
        check_equal_10 ({name, "_len"},   cq_mwr_len_dw, len_dw);
        check_equal_256({name, "_data"},  cq_mwr_data, {128'd0, payload0});
        check_equal_32 ({name, "_keep"},  cq_mwr_keep, 32'h0000_FFFF);
    end
endtask

task send_mwr_2beat_and_check;
    input [8*24-1:0] name;
    input [63:0]     addr;
    input [9:0]      len_dw;
    input [127:0]    payload0;
    input [127:0]    payload1;
    begin
        drive_mwr_first(addr, {1'b0, len_dw}, payload0, 1'b0);
        drive_mwr_next(payload1, 128'd0, 8'h0F, 1'b1);
        drive_idle();
        #1;
        check_equal_1  ({name, "_valid"}, cq_mwr_valid, 1'b1);
        check_equal_1  ({name, "_last"},  cq_mwr_last, 1'b1);
        check_equal_64 ({name, "_addr"},  cq_mwr_addr, {addr[63:2], 2'b00});
        check_equal_10 ({name, "_len"},   cq_mwr_len_dw, len_dw);
        check_equal_256({name, "_data"},  cq_mwr_data, {payload1, payload0});
        check_equal_32 ({name, "_keep"},  cq_mwr_keep, 32'hFFFF_FFFF);
    end
endtask

task send_mwr_3piece_and_check;
    input [8*24-1:0] name;
    input [63:0]     addr;
    input [9:0]      len_dw;
    input [127:0]    payload0;
    input [127:0]    payload1;
    input [127:0]    payload2;
    begin
        drive_mwr_first(addr, {1'b0, len_dw}, payload0, 1'b0);
        drive_mwr_next(payload1, payload2, 8'hFF, 1'b1);
        @(posedge clk);
        #1;
        check_equal_1  ({name, "_beat0_valid"}, cq_mwr_valid, 1'b1);
        check_equal_1  ({name, "_beat0_last"},  cq_mwr_last, 1'b0);
        check_equal_256({name, "_beat0_data"},  cq_mwr_data, {payload1, payload0});
        check_equal_32 ({name, "_beat0_keep"},  cq_mwr_keep, 32'hFFFF_FFFF);

        @(posedge clk);
        #1;
        check_equal_1  ({name, "_flush_valid"}, cq_mwr_valid, 1'b1);
        check_equal_1  ({name, "_flush_last"},  cq_mwr_last, 1'b1);
        check_equal_64 ({name, "_flush_addr"},  cq_mwr_addr, {addr[63:2], 2'b00});
        check_equal_10 ({name, "_flush_len"},   cq_mwr_len_dw, len_dw);
        check_equal_256({name, "_flush_data"},  cq_mwr_data, {128'd0, payload2});
        check_equal_32 ({name, "_flush_keep"},  cq_mwr_keep, 32'h0000_FFFF);

        drive_idle();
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
