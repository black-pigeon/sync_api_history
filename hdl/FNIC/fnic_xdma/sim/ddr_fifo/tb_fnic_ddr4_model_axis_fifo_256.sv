`timescale 1ps/1ps
`default_nettype none

module tb_fnic_ddr4_model_axis_fifo_256;

    localparam integer ADDR_WIDTH = 17;
    localparam integer DQ_WIDTH = 72;
    localparam integer DQS_WIDTH = 9;
    localparam integer DM_WIDTH = 9;
    localparam integer DRAM_WIDTH = 16;
    localparam integer tCK = 833;
    localparam real CLKIN_PERIOD_PS = 4998.0;

    localparam [2:0] MRS = 3'b000;
    localparam [2:0] REF = 3'b001;
    localparam [2:0] PRE = 3'b010;
    localparam [2:0] ACT = 3'b011;
    localparam [2:0] WR  = 3'b100;
    localparam [2:0] RD  = 3'b101;
    localparam [2:0] ZQC = 3'b110;
    localparam [2:0] NOP = 3'b111;

    reg sys_clk_i = 1'b0;
    reg sys_rst = 1'b1;

    wire c0_sys_clk_p = sys_clk_i;
    wire c0_sys_clk_n = ~sys_clk_i;

    wire c0_ddr4_act_n;
    wire [ADDR_WIDTH-1:0] c0_ddr4_adr;
    wire [1:0] c0_ddr4_ba;
    wire [0:0] c0_ddr4_bg;
    wire [0:0] c0_ddr4_cke;
    wire [0:0] c0_ddr4_odt;
    wire [0:0] c0_ddr4_cs_n;
    wire [0:0] c0_ddr4_ck_t;
    wire [0:0] c0_ddr4_ck_c;
    wire c0_ddr4_reset_n;
    wire [DM_WIDTH-1:0] c0_ddr4_dm_dbi_n_dut;
    wire [DQ_WIDTH-1:0] c0_ddr4_dq_dut;
    wire [DQS_WIDTH-1:0] c0_ddr4_dqs_c_dut;
    wire [DQS_WIDTH-1:0] c0_ddr4_dqs_t_dut;
    wire [DM_WIDTH-1:0] c0_ddr4_dm_dbi_n_mem;
    wire [DQ_WIDTH-1:0] c0_ddr4_dq_mem;
    wire [DQS_WIDTH-1:0] c0_ddr4_dqs_c_mem;
    wire [DQS_WIDTH-1:0] c0_ddr4_dqs_t_mem;

    wire c0_init_calib_complete;
    wire c0_ddr4_ui_clk;
    wire c0_ddr4_ui_clk_sync_rst;
    wire dbg_clk;
    wire c0_ddr4_aresetn;

    wire [3:0] m_axi_awid;
    wire [31:0] m_axi_awaddr;
    wire [7:0] m_axi_awlen;
    wire [2:0] m_axi_awsize;
    wire [1:0] m_axi_awburst;
    wire m_axi_awvalid;
    wire m_axi_awready;
    wire [255:0] m_axi_wdata;
    wire [31:0] m_axi_wstrb;
    wire m_axi_wlast;
    wire m_axi_wvalid;
    wire m_axi_wready;
    wire [3:0] m_axi_bid;
    wire [1:0] m_axi_bresp;
    wire m_axi_bvalid;
    wire m_axi_bready;
    wire [3:0] m_axi_arid;
    wire [31:0] m_axi_araddr;
    wire [7:0] m_axi_arlen;
    wire [2:0] m_axi_arsize;
    wire [1:0] m_axi_arburst;
    wire m_axi_arvalid;
    wire m_axi_arready;
    wire [3:0] m_axi_rid;
    wire [255:0] m_axi_rdata;
    wire [1:0] m_axi_rresp;
    wire m_axi_rlast;
    wire m_axi_rvalid;
    wire m_axi_rready;

    reg [255:0] s_axis_tdata = 256'd0;
    reg s_axis_tvalid = 1'b0;
    wire s_axis_tready;
    wire [255:0] m_axis_tdata;
    wire m_axis_tvalid;
    reg m_axis_tready = 1'b0;

    wire [31:0] used_beats;
    wire [31:0] free_beats;
    wire [31:0] used_peak_beats;
    wire [31:0] wr_frame_count;
    wire [31:0] rd_frame_count;
    wire [31:0] drop_frame_count;
    wire [31:0] overflow_count;
    wire [31:0] bad_magic_count;
    wire [31:0] bad_length_count;
    wire [31:0] underflow_count;
    wire [31:0] axi_wr_error_count;
    wire [31:0] axi_rd_error_count;
    wire [31:0] axi_wr_stall_count;
    wire [31:0] axi_rd_stall_count;

    reg [31:0] cmdName = 32'd0;
    reg [ADDR_WIDTH-1:0] DDR4_ADRMOD = {ADDR_WIDTH{1'b0}};
    reg wr_en = 1'b0;
    tri model_enable = 1'b1;

    integer total_bytes = 4 * 1024 * 1024;
    integer packet_bytes = 32768;
    integer total_frames;
    integer tx_frames = 0;
    integer tx_beats = 0;
    integer rx_frames = 0;
    integer rx_beats = 0;
    integer cur_rx_seq = 0;
    integer cur_rx_frame_beats = 0;
    integer cur_rx_beat_idx = 0;
    integer timeout_cycles = 0;

    always #(CLKIN_PERIOD_PS/2.0) sys_clk_i = ~sys_clk_i;

    initial begin
        if (!$value$plusargs("TOTAL_BYTES=%d", total_bytes))
            total_bytes = 4 * 1024 * 1024;
        if (!$value$plusargs("PACKET_BYTES=%d", packet_bytes))
            packet_bytes = 32768;
        total_frames = (total_bytes + packet_bytes - 1) / packet_bytes;
        $display("DDR4 model FIFO test: TOTAL_BYTES=%0d PACKET_BYTES=%0d FRAMES=%0d",
                 total_bytes, packet_bytes, total_frames);

        #200000;
        sys_rst = 1'b0;
    end

    initial begin
        wait (c0_init_calib_complete === 1'b1);
        wait (c0_ddr4_ui_clk_sync_rst === 1'b0);
        repeat (20) @(posedge c0_ddr4_ui_clk);
        fork
            begin
                send_frames(total_frames, packet_bytes);
                s_axis_tvalid <= 1'b0;
            end
            begin
                drain_timeout(total_frames);
            end
        join

        if (wr_frame_count !== total_frames[31:0])
            fail("write frame count mismatch");
        if (rd_frame_count !== total_frames[31:0])
            fail("read frame count mismatch");
        if (drop_frame_count !== 32'd0 || overflow_count !== 32'd0)
            fail("unexpected drop or overflow");
        if (bad_magic_count !== 32'd0 || bad_length_count !== 32'd0)
            fail("unexpected bad input frame");
        if (axi_wr_error_count !== 32'd0 || axi_rd_error_count !== 32'd0)
            fail("unexpected AXI response error");
        if (rx_beats !== tx_beats)
            fail("beat count mismatch");

        $display("PASS DDR4 model FIFO: frames=%0d bytes=%0d beats=%0d used_peak=%0d wr_stall=%0d rd_stall=%0d",
                 rx_frames, total_bytes, rx_beats, used_peak_beats,
                 axi_wr_stall_count, axi_rd_stall_count);
        $finish;
    end

    always @(posedge c0_ddr4_ui_clk) begin
        if (c0_ddr4_ui_clk_sync_rst)
            m_axis_tready <= 1'b0;
        else
            m_axis_tready <= (($random % 17) != 0);
    end

    always @(posedge c0_ddr4_ui_clk) begin
        if (!c0_ddr4_ui_clk_sync_rst && m_axis_tvalid && m_axis_tready) begin
            check_rx_beat(m_axis_tdata);
            rx_beats <= rx_beats + 1;
        end
    end

    design_1_ddr4_0_0 u_ddr4 (
        .sys_rst                         (sys_rst),
        .c0_sys_clk_p                    (c0_sys_clk_p),
        .c0_sys_clk_n                    (c0_sys_clk_n),
        .c0_ddr4_act_n                   (c0_ddr4_act_n),
        .c0_ddr4_adr                     (c0_ddr4_adr),
        .c0_ddr4_ba                      (c0_ddr4_ba),
        .c0_ddr4_bg                      (c0_ddr4_bg),
        .c0_ddr4_cke                     (c0_ddr4_cke),
        .c0_ddr4_odt                     (c0_ddr4_odt),
        .c0_ddr4_cs_n                    (c0_ddr4_cs_n),
        .c0_ddr4_ck_t                    (c0_ddr4_ck_t),
        .c0_ddr4_ck_c                    (c0_ddr4_ck_c),
        .c0_ddr4_reset_n                 (c0_ddr4_reset_n),
        .c0_ddr4_dm_dbi_n                (c0_ddr4_dm_dbi_n_dut),
        .c0_ddr4_dq                      (c0_ddr4_dq_dut),
        .c0_ddr4_dqs_c                   (c0_ddr4_dqs_c_dut),
        .c0_ddr4_dqs_t                   (c0_ddr4_dqs_t_dut),
        .c0_init_calib_complete          (c0_init_calib_complete),
        .c0_ddr4_ui_clk                  (c0_ddr4_ui_clk),
        .c0_ddr4_ui_clk_sync_rst         (c0_ddr4_ui_clk_sync_rst),
        .dbg_clk                         (dbg_clk),
        .c0_ddr4_s_axi_ctrl_awvalid      (1'b0),
        .c0_ddr4_s_axi_ctrl_awready      (),
        .c0_ddr4_s_axi_ctrl_awaddr       (32'd0),
        .c0_ddr4_s_axi_ctrl_wvalid       (1'b0),
        .c0_ddr4_s_axi_ctrl_wready       (),
        .c0_ddr4_s_axi_ctrl_wdata        (32'd0),
        .c0_ddr4_s_axi_ctrl_bvalid       (),
        .c0_ddr4_s_axi_ctrl_bready       (1'b1),
        .c0_ddr4_s_axi_ctrl_bresp        (),
        .c0_ddr4_s_axi_ctrl_arvalid      (1'b0),
        .c0_ddr4_s_axi_ctrl_arready      (),
        .c0_ddr4_s_axi_ctrl_araddr       (32'd0),
        .c0_ddr4_s_axi_ctrl_rvalid       (),
        .c0_ddr4_s_axi_ctrl_rready       (1'b1),
        .c0_ddr4_s_axi_ctrl_rdata        (),
        .c0_ddr4_s_axi_ctrl_rresp        (),
        .c0_ddr4_interrupt               (),
        .c0_ddr4_aresetn                 (c0_ddr4_aresetn),
        .c0_ddr4_s_axi_awid              (m_axi_awid),
        .c0_ddr4_s_axi_awaddr            (m_axi_awaddr),
        .c0_ddr4_s_axi_awlen             (m_axi_awlen),
        .c0_ddr4_s_axi_awsize            (m_axi_awsize),
        .c0_ddr4_s_axi_awburst           (m_axi_awburst),
        .c0_ddr4_s_axi_awlock            (1'b0),
        .c0_ddr4_s_axi_awcache           (4'b0011),
        .c0_ddr4_s_axi_awprot            (3'b000),
        .c0_ddr4_s_axi_awqos             (4'd0),
        .c0_ddr4_s_axi_awvalid           (m_axi_awvalid),
        .c0_ddr4_s_axi_awready           (m_axi_awready),
        .c0_ddr4_s_axi_wdata             (m_axi_wdata),
        .c0_ddr4_s_axi_wstrb             (m_axi_wstrb),
        .c0_ddr4_s_axi_wlast             (m_axi_wlast),
        .c0_ddr4_s_axi_wvalid            (m_axi_wvalid),
        .c0_ddr4_s_axi_wready            (m_axi_wready),
        .c0_ddr4_s_axi_bready            (m_axi_bready),
        .c0_ddr4_s_axi_bid               (m_axi_bid),
        .c0_ddr4_s_axi_bresp             (m_axi_bresp),
        .c0_ddr4_s_axi_bvalid            (m_axi_bvalid),
        .c0_ddr4_s_axi_arid              (m_axi_arid),
        .c0_ddr4_s_axi_araddr            (m_axi_araddr),
        .c0_ddr4_s_axi_arlen             (m_axi_arlen),
        .c0_ddr4_s_axi_arsize            (m_axi_arsize),
        .c0_ddr4_s_axi_arburst           (m_axi_arburst),
        .c0_ddr4_s_axi_arlock            (1'b0),
        .c0_ddr4_s_axi_arcache           (4'b0011),
        .c0_ddr4_s_axi_arprot            (3'b000),
        .c0_ddr4_s_axi_arqos             (4'd0),
        .c0_ddr4_s_axi_arvalid           (m_axi_arvalid),
        .c0_ddr4_s_axi_arready           (m_axi_arready),
        .c0_ddr4_s_axi_rready            (m_axi_rready),
        .c0_ddr4_s_axi_rid               (m_axi_rid),
        .c0_ddr4_s_axi_rdata             (m_axi_rdata),
        .c0_ddr4_s_axi_rresp             (m_axi_rresp),
        .c0_ddr4_s_axi_rlast             (m_axi_rlast),
        .c0_ddr4_s_axi_rvalid            (m_axi_rvalid),
        .dbg_bus                         ()
    );

    assign c0_ddr4_aresetn = c0_init_calib_complete && !c0_ddr4_ui_clk_sync_rst;

    fnic_ddr_axis_fifo_256 #(
        .AXI_ADDR_WIDTH      (32),
        .AXI_ID_WIDTH        (4),
        .FIFO_PTR_WIDTH      (18),
        .WR_FIFO_ADDR_WIDTH  (11),
        .RD_FIFO_ADDR_WIDTH  (11),
        .MAX_BURST_BEATS     (64),
        .FRAME_GUARD_BEATS   (16),
        .DDR_BASE_ADDR       (32'h0000_0000)
    ) u_fifo (
        .clk                 (c0_ddr4_ui_clk),
        .rst                 (c0_ddr4_ui_clk_sync_rst || !c0_init_calib_complete),
        .enable              (1'b1),
        .s_axis_tdata        (s_axis_tdata),
        .s_axis_tvalid       (s_axis_tvalid),
        .s_axis_tready       (s_axis_tready),
        .m_axis_tdata        (m_axis_tdata),
        .m_axis_tvalid       (m_axis_tvalid),
        .m_axis_tready       (m_axis_tready),
        .m_axi_awid          (m_axi_awid),
        .m_axi_awaddr        (m_axi_awaddr),
        .m_axi_awlen         (m_axi_awlen),
        .m_axi_awsize        (m_axi_awsize),
        .m_axi_awburst       (m_axi_awburst),
        .m_axi_awvalid       (m_axi_awvalid),
        .m_axi_awready       (m_axi_awready),
        .m_axi_wdata         (m_axi_wdata),
        .m_axi_wstrb         (m_axi_wstrb),
        .m_axi_wlast         (m_axi_wlast),
        .m_axi_wvalid        (m_axi_wvalid),
        .m_axi_wready        (m_axi_wready),
        .m_axi_bid           (m_axi_bid),
        .m_axi_bresp         (m_axi_bresp),
        .m_axi_bvalid        (m_axi_bvalid),
        .m_axi_bready        (m_axi_bready),
        .m_axi_arid          (m_axi_arid),
        .m_axi_araddr        (m_axi_araddr),
        .m_axi_arlen         (m_axi_arlen),
        .m_axi_arsize        (m_axi_arsize),
        .m_axi_arburst       (m_axi_arburst),
        .m_axi_arvalid       (m_axi_arvalid),
        .m_axi_arready       (m_axi_arready),
        .m_axi_rid           (m_axi_rid),
        .m_axi_rdata         (m_axi_rdata),
        .m_axi_rresp         (m_axi_rresp),
        .m_axi_rlast         (m_axi_rlast),
        .m_axi_rvalid        (m_axi_rvalid),
        .m_axi_rready        (m_axi_rready),
        .ddr_fifo_ready      (),
        .used_beats          (used_beats),
        .free_beats          (free_beats),
        .used_peak_beats     (used_peak_beats),
        .wr_frame_count      (wr_frame_count),
        .rd_frame_count      (rd_frame_count),
        .drop_frame_count    (drop_frame_count),
        .overflow_count      (overflow_count),
        .bad_magic_count     (bad_magic_count),
        .bad_length_count    (bad_length_count),
        .underflow_count     (underflow_count),
        .axi_wr_error_count  (axi_wr_error_count),
        .axi_rd_error_count  (axi_rd_error_count),
        .axi_wr_stall_count  (axi_wr_stall_count),
        .axi_rd_stall_count  (axi_rd_stall_count)
    );

    always @(*) begin
        if (c0_ddr4_cs_n == 1'b1)
            cmdName = "DSEL";
        else if (c0_ddr4_act_n) begin
            casez (DDR4_ADRMOD[16:14])
            MRS: cmdName = "MRS";
            REF: cmdName = "REF";
            PRE: cmdName = "PRE";
            WR:  cmdName = "WR";
            RD:  cmdName = "RD";
            ZQC: cmdName = "ZQC";
            NOP: cmdName = "NOP";
            default: cmdName = "***";
            endcase
        end else begin
            cmdName = "ACT";
        end
    end

    always @(posedge c0_ddr4_ck_t[0]) begin
        if (!c0_ddr4_reset_n)
            wr_en <= #(100) 1'b0;
        else if (cmdName == "WR")
            wr_en <= #(100) 1'b1;
        else if (cmdName == "RD")
            wr_en <= #(100) 1'b0;
    end

    assign #((tCK/4) - 90) c0_ddr4_dq_mem = wr_en ? c0_ddr4_dq_dut : {DQ_WIDTH{1'bz}};
    assign c0_ddr4_dm_dbi_n_dut = wr_en ? {DM_WIDTH{1'bz}} : c0_ddr4_dm_dbi_n_mem;
    assign c0_ddr4_dm_dbi_n_mem = wr_en ? {DM_WIDTH{1'b1}} : {DM_WIDTH{1'bz}};
    assign c0_ddr4_dq_dut = wr_en ? {DQ_WIDTH{1'bz}} : c0_ddr4_dq_mem;
    assign c0_ddr4_dqs_t_dut = wr_en ? {DQS_WIDTH{1'bz}} : c0_ddr4_dqs_t_mem;
    assign #(100) c0_ddr4_dqs_t_mem = wr_en ? c0_ddr4_dqs_t_dut : {DQS_WIDTH{1'bz}};
    assign c0_ddr4_dqs_c_dut = wr_en ? {DQS_WIDTH{1'bz}} : c0_ddr4_dqs_c_mem;
    assign #(100) c0_ddr4_dqs_c_mem = wr_en ? c0_ddr4_dqs_c_dut : {DQS_WIDTH{1'bz}};

    always @(*) begin
        if (c0_ddr4_act_n) begin
            casez (c0_ddr4_adr[16:14])
            WR, RD: DDR4_ADRMOD = c0_ddr4_adr & 17'h1c7ff;
            default: DDR4_ADRMOD = c0_ddr4_adr;
            endcase
        end else begin
            DDR4_ADRMOD = c0_ddr4_adr;
        end
    end

    genvar i;
    genvar j;
    generate
        for (i = 0; i < (DQ_WIDTH/DRAM_WIDTH); i = i + 1) begin : mem_model
            DDR4_if #(.CONFIGURED_DQ_BITS(16)) iDDR4();
            ddr4_model ddr4_model(
                .model_enable(model_enable),
                .iDDR4(iDDR4)
            );

            for (j = 0; j < 16; j = j + 1) begin : dq_alias
                alias iDDR4.DQ[j] = c0_ddr4_dq_mem[i*16 + j];
            end

            alias iDDR4.DQS_t[0] = c0_ddr4_dqs_t_mem[2*i];
            alias iDDR4.DQS_c[0] = c0_ddr4_dqs_c_mem[2*i];
            alias iDDR4.DM_n[0]  = c0_ddr4_dm_dbi_n_mem[2*i];
            alias iDDR4.DQS_t[1] = c0_ddr4_dqs_t_mem[(2*(i+1))-1];
            alias iDDR4.DQS_c[1] = c0_ddr4_dqs_c_mem[(2*(i+1))-1];
            alias iDDR4.DM_n[1]  = c0_ddr4_dm_dbi_n_mem[(2*(i+1))-1];

            assign iDDR4.CK = {c0_ddr4_ck_t[0], c0_ddr4_ck_c[0]};
            assign iDDR4.ACT_n = c0_ddr4_act_n;
            assign iDDR4.RAS_n_A16 = DDR4_ADRMOD[16];
            assign iDDR4.CAS_n_A15 = DDR4_ADRMOD[15];
            assign iDDR4.WE_n_A14 = DDR4_ADRMOD[14];
            assign iDDR4.PARITY = 1'b0;
            assign iDDR4.RESET_n = c0_ddr4_reset_n;
            assign iDDR4.CS_n = c0_ddr4_cs_n[0];
            assign iDDR4.CKE = c0_ddr4_cke[0];
            assign iDDR4.ODT = c0_ddr4_odt[0];
            assign iDDR4.BG = c0_ddr4_bg;
            assign iDDR4.BA = c0_ddr4_ba;
            assign iDDR4.ADDR_17 = 1'b0;
            assign iDDR4.ADDR = DDR4_ADRMOD[13:0];
        end

        if (DQ_WIDTH % DRAM_WIDTH) begin : mem_extra_bits
            DDR4_if #(.CONFIGURED_DQ_BITS(8)) iDDR4();
            ddr4_model ddr4_model(
                .model_enable(model_enable),
                .iDDR4(iDDR4)
            );

            for (i = (DQ_WIDTH/DRAM_WIDTH)*16; i < DQ_WIDTH; i = i + 1) begin : tranDQ
                alias iDDR4.DQ[i%8] = c0_ddr4_dq_mem[i];
            end

            alias iDDR4.DQS_t[0] = c0_ddr4_dqs_t_mem[DQS_WIDTH-1];
            alias iDDR4.DQS_c[0] = c0_ddr4_dqs_c_mem[DQS_WIDTH-1];
            alias iDDR4.DM_n[0]  = c0_ddr4_dm_dbi_n_mem[DM_WIDTH-1];

            assign iDDR4.CK = {c0_ddr4_ck_t[0], c0_ddr4_ck_c[0]};
            assign iDDR4.ACT_n = c0_ddr4_act_n;
            assign iDDR4.RAS_n_A16 = DDR4_ADRMOD[16];
            assign iDDR4.CAS_n_A15 = DDR4_ADRMOD[15];
            assign iDDR4.WE_n_A14 = DDR4_ADRMOD[14];
            assign iDDR4.PARITY = 1'b0;
            assign iDDR4.RESET_n = c0_ddr4_reset_n;
            assign iDDR4.CS_n = c0_ddr4_cs_n[0];
            assign iDDR4.CKE = c0_ddr4_cke[0];
            assign iDDR4.ODT = c0_ddr4_odt[0];
            assign iDDR4.BG = c0_ddr4_bg;
            assign iDDR4.BA = c0_ddr4_ba;
            assign iDDR4.ADDR_17 = 1'b0;
            assign iDDR4.ADDR = DDR4_ADRMOD[13:0];
        end
    endgenerate

    task send_frames;
        input integer frames;
        input integer length;
        integer frame;
        integer beat;
        integer beats;
        integer sent;
        begin
            beats = (length + 31) / 32;
            for (frame = 0; frame < frames; frame = frame + 1) begin
                s_axis_tvalid <= 1'b1;
                for (beat = 0; beat < beats; beat = beat + 1) begin
                    s_axis_tdata <= make_beat(frame[15:0], length[23:0], beat);
                    sent = 0;
                    while (!sent) begin
                        @(posedge c0_ddr4_ui_clk);
                        if (s_axis_tready)
                            sent = 1;
                    end
                    tx_beats = tx_beats + 1;
                end
                tx_frames = tx_frames + 1;
                s_axis_tvalid <= 1'b0;
                @(posedge c0_ddr4_ui_clk);
            end
        end
    endtask

    task drain_timeout;
        input integer expected_frames;
        begin
            timeout_cycles = 0;
            while (rx_frames < expected_frames) begin
                @(posedge c0_ddr4_ui_clk);
                timeout_cycles = timeout_cycles + 1;
                if ((timeout_cycles % 100000) == 0)
                    $display("progress: rx_frames=%0d/%0d used=%0d free=%0d",
                             rx_frames, expected_frames, used_beats, free_beats);
                if (timeout_cycles > 20000000)
                    fail("timeout waiting for DDR4 FIFO output");
            end
            repeat (200) @(posedge c0_ddr4_ui_clk);
        end
    endtask

    task check_rx_beat;
        input [255:0] beat;
        reg [255:0] expected;
        begin
            if (cur_rx_beat_idx == 0) begin
                if (beat[63:48] !== 16'h5503)
                    fail("bad output magic");
                cur_rx_seq = beat[47:32];
                cur_rx_frame_beats = ({8'd0, beat[23:0]} + 31) / 32;
                if (cur_rx_seq !== rx_frames)
                    fail("bad output sequence");
                rx_frames <= rx_frames + 1;
            end

            expected = make_beat(cur_rx_seq[15:0], packet_bytes[23:0], cur_rx_beat_idx);
            if (beat !== expected)
                fail("output data mismatch");

            if (cur_rx_beat_idx == (cur_rx_frame_beats - 1))
                cur_rx_beat_idx <= 0;
            else
                cur_rx_beat_idx <= cur_rx_beat_idx + 1;
        end
    endtask

    function [255:0] make_beat;
        input [15:0] seq;
        input [23:0] length;
        input integer beat_idx;
        integer lane;
        reg [255:0] value;
        begin
            value = 256'd0;
            value[63:0] = {16'h5503, seq, 8'h2a, length};
            value[127:64] = {32'h2026_0521, seq, beat_idx[15:0]};
            for (lane = 16; lane < 32; lane = lane + 1)
                value[lane*8 +: 8] = seq[7:0] + beat_idx[7:0] + lane[7:0];
            if (beat_idx != 0) begin
                for (lane = 0; lane < 32; lane = lane + 1)
                    value[lane*8 +: 8] = seq[7:0] ^ beat_idx[7:0] ^ lane[7:0];
            end
            make_beat = value;
        end
    endfunction

    task fail;
        input [8*96-1:0] msg;
        begin
            $display("FAIL: %0s at %0t", msg, $time);
            $display("state: tx_frames=%0d rx_frames=%0d tx_beats=%0d rx_beats=%0d used=%0d free=%0d wr_err=%0d rd_err=%0d",
                     tx_frames, rx_frames, tx_beats, rx_beats,
                     used_beats, free_beats, axi_wr_error_count, axi_rd_error_count);
            $finish;
        end
    endtask

endmodule

`default_nettype wire
