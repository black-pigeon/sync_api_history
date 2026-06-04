`timescale 1ns / 1ps
`default_nettype none

module fnic_evt_deepfifo_256 #(
    parameter AXI_ADDR_WIDTH      = 32,
    parameter AXI_ID_WIDTH        = 4,
    parameter DDR_PTR_WIDTH       = 21,
    parameter PRE_FIFO_ADDR_WIDTH = 10,
    parameter OUT_FIFO_ADDR_WIDTH = 10,
    parameter BURST_BEATS         = 128,
    parameter [31:0] DDR_BASE_ADDR = 32'h0000_0000
) (
    input  wire                         clk,
    input  wire                         rst,
    input  wire                         enable,

    input  wire [255:0]                 s_axis_tdata,
    input  wire                         s_axis_tvalid,
    output wire                         s_axis_tready,

    output wire [255:0]                 m_axis_tdata,
    output wire                         m_axis_tvalid,
    input  wire                         m_axis_tready,

    output wire [AXI_ID_WIDTH-1:0]      m_axi_awid,
    output wire [AXI_ADDR_WIDTH-1:0]    m_axi_awaddr,
    output wire [7:0]                   m_axi_awlen,
    output wire [2:0]                   m_axi_awsize,
    output wire [1:0]                   m_axi_awburst,
    output wire                         m_axi_awvalid,
    input  wire                         m_axi_awready,

    output wire [255:0]                 m_axi_wdata,
    output wire [31:0]                  m_axi_wstrb,
    output wire                         m_axi_wlast,
    output wire                         m_axi_wvalid,
    input  wire                         m_axi_wready,

    input  wire [AXI_ID_WIDTH-1:0]      m_axi_bid,
    input  wire [1:0]                   m_axi_bresp,
    input  wire                         m_axi_bvalid,
    output wire                         m_axi_bready,

    output wire [AXI_ID_WIDTH-1:0]      m_axi_arid,
    output wire [AXI_ADDR_WIDTH-1:0]    m_axi_araddr,
    output wire [7:0]                   m_axi_arlen,
    output wire [2:0]                   m_axi_arsize,
    output wire [1:0]                   m_axi_arburst,
    output wire                         m_axi_arvalid,
    input  wire                         m_axi_arready,

    input  wire [AXI_ID_WIDTH-1:0]      m_axi_rid,
    input  wire [255:0]                 m_axi_rdata,
    input  wire [1:0]                   m_axi_rresp,
    input  wire                         m_axi_rlast,
    input  wire                         m_axi_rvalid,
    output wire                         m_axi_rready,

    output reg  [31:0]                  bypass_beat_count,
    output reg  [31:0]                  ddr_write_beat_count,
    output reg  [31:0]                  ddr_read_beat_count,
    output reg  [31:0]                  ddr_burst_write_count,
    output reg  [31:0]                  ddr_burst_read_count,
    output reg  [31:0]                  mode_switch_count,
    output reg  [31:0]                  overflow_count,
    output reg  [31:0]                  underflow_count,
    output reg  [31:0]                  axi_wr_error_count,
    output reg  [31:0]                  axi_rd_error_count,
    output wire [31:0]                  pre_fifo_level,
    output wire [31:0]                  out_fifo_level,
    output wire [31:0]                  ddr_used_beats,
    output wire [3:0]                   mode
);

    localparam integer AXI_SIZE = 5;
    localparam integer DDR_BEATS = (1 << DDR_PTR_WIDTH);
    localparam [1:0] AXI_BURST_INCR = 2'b01;
    localparam [1:0] RESP_OKAY = 2'b00;
    localparam [1:0] WR_IDLE = 2'd0;
    localparam [1:0] WR_AW = 2'd1;
    localparam [1:0] WR_W = 2'd2;
    localparam [1:0] WR_B = 2'd3;
    localparam [1:0] RD_IDLE = 2'd0;
    localparam [1:0] RD_AR = 2'd1;
    localparam [1:0] RD_R = 2'd2;
    localparam integer DATA_BYTES = 32;

    localparam [31:0] BURST_BEATS_U32 = BURST_BEATS[31:0];
    localparam integer BURST_COUNT_WIDTH = clog2(BURST_BEATS);
    localparam integer PRE_COUNT_WIDTH = PRE_FIFO_ADDR_WIDTH + 1;
    localparam integer OUT_COUNT_WIDTH = OUT_FIFO_ADDR_WIDTH + 1;
    localparam integer SPACE_COUNT_WIDTH =
        (PRE_COUNT_WIDTH > OUT_COUNT_WIDTH) ? PRE_COUNT_WIDTH : OUT_COUNT_WIDTH;
    localparam [DDR_PTR_WIDTH:0] DDR_BEATS_N =
        {1'b1, {DDR_PTR_WIDTH{1'b0}}};
    localparam [DDR_PTR_WIDTH-1:0] BURST_PTR_INC =
        BURST_BEATS[DDR_PTR_WIDTH-1:0];
    localparam [31:0] BYPASS_ENTER_LEVEL = BURST_BEATS_U32;
    localparam [31:0] NO_BYPASS_EXIT_LEVEL = BURST_BEATS_U32;

    reg bypass_mode = 1'b0;
    reg [1:0] wr_state = WR_IDLE;
    reg [1:0] rd_state = RD_IDLE;
    reg [DDR_PTR_WIDTH-1:0] wr_ptr = {DDR_PTR_WIDTH{1'b0}};
    reg [DDR_PTR_WIDTH-1:0] rd_ptr = {DDR_PTR_WIDTH{1'b0}};
    reg [31:0] ddr_used_beats_r = 32'd0;
    reg [31:0] wr_burst_beats = 32'd0;
    reg [31:0] rd_burst_beats = 32'd0;
    reg [31:0] input_beats_remaining = 32'd0;
    reg        input_in_frame = 1'b0;
    reg [BURST_COUNT_WIDTH:0] wr_beat_index = {(BURST_COUNT_WIDTH+1){1'b0}};
    reg [BURST_COUNT_WIDTH:0] rd_beat_index = {(BURST_COUNT_WIDTH+1){1'b0}};

    wire [255:0] pre_fifo_tdata;
    wire         pre_fifo_tvalid;
    wire         pre_fifo_tready;
    wire [31:0] pre_fifo_space;
    wire [255:0] out_fifo_s_tdata;
    wire         out_fifo_s_tvalid;
    wire         out_fifo_s_tready;
    wire [31:0] out_fifo_space;
    wire [31:0] input_length_ext = {8'd0, s_axis_tdata[23:0]};
    wire [31:0] input_packet_beats =
        (input_length_ext + DATA_BYTES - 1) >> AXI_SIZE;
    wire [PRE_COUNT_WIDTH-1:0] pre_fifo_level_n =
        pre_fifo_level[PRE_COUNT_WIDTH-1:0];
    wire [PRE_COUNT_WIDTH-1:0] pre_fifo_space_n =
        pre_fifo_space[PRE_COUNT_WIDTH-1:0];
    wire [OUT_COUNT_WIDTH-1:0] out_fifo_space_n =
        out_fifo_space[OUT_COUNT_WIDTH-1:0];
    wire [SPACE_COUNT_WIDTH-1:0] input_packet_beats_n =
        input_packet_beats[SPACE_COUNT_WIDTH-1:0];
    wire [SPACE_COUNT_WIDTH-1:0] out_fifo_space_cmp = out_fifo_space_n;
    wire [PRE_COUNT_WIDTH-1:0] burst_beats_pre_n =
        BURST_BEATS[PRE_COUNT_WIDTH-1:0];
    wire [OUT_COUNT_WIDTH-1:0] burst_beats_out_n =
        BURST_BEATS[OUT_COUNT_WIDTH-1:0];
    wire [OUT_COUNT_WIDTH-1:0] rd_start_beats_space_n =
        (ddr_used_beats_r >= BURST_BEATS_U32) ?
        burst_beats_out_n : ddr_used_beats_r[OUT_COUNT_WIDTH-1:0];
    wire         input_frame_start = !input_in_frame;
    wire         start_no_bypass =
        bypass_mode && input_frame_start && s_axis_tvalid &&
        (input_packet_beats != 32'd0) &&
        (out_fifo_space_cmp < input_packet_beats_n);
    wire         active_bypass = 1'b0;
    wire         source_fire = s_axis_tvalid && s_axis_tready;
    wire         bypass_fire = active_bypass && source_fire && out_fifo_s_tready;
    wire         pre_fifo_read_fire = pre_fifo_tvalid && pre_fifo_tready;
    wire         r_to_out_fire = m_axi_rvalid && m_axi_rready;
    wire         out_read_fire = m_axis_tvalid && m_axis_tready;
    wire         fifo_reset = rst || !enable;
    wire         wr_busy = (wr_state != WR_IDLE);
    wire         rd_busy = (rd_state != RD_IDLE);
    wire [31:0] wr_start_beats =
        (pre_fifo_level_n >= burst_beats_pre_n) ? BURST_BEATS_U32 : 32'd0;
    wire         can_start_wr = enable && !bypass_mode && !wr_busy &&
                                (wr_start_beats != 32'd0) &&
                                (ddr_used_beats_r <=
                                 (DDR_BEATS[31:0] - BURST_BEATS_U32));
    wire         can_start_rd = enable && !rd_busy &&
                                (ddr_used_beats_r != 32'd0) &&
                                (out_fifo_space_n >= rd_start_beats_space_n);
    wire [31:0] rd_start_beats =
        (ddr_used_beats_r >= BURST_BEATS_U32) ? BURST_BEATS_U32 :
        ddr_used_beats_r;
    wire [AXI_ADDR_WIDTH-1:0] wr_axi_addr =
        DDR_BASE_ADDR[AXI_ADDR_WIDTH-1:0] +
        ({{(AXI_ADDR_WIDTH-DDR_PTR_WIDTH){1'b0}}, wr_ptr} << AXI_SIZE);
    wire [AXI_ADDR_WIDTH-1:0] rd_axi_addr =
        DDR_BASE_ADDR[AXI_ADDR_WIDTH-1:0] +
        ({{(AXI_ADDR_WIDTH-DDR_PTR_WIDTH){1'b0}}, rd_ptr} << AXI_SIZE);
    wire aw_fire = m_axi_awvalid && m_axi_awready;
    wire w_fire = m_axi_wvalid && m_axi_wready;
    wire b_fire = m_axi_bvalid && m_axi_bready;
    wire ar_fire = m_axi_arvalid && m_axi_arready;
    wire r_fire = m_axi_rvalid && m_axi_rready;
    wire [31:0] ddr_used_after_read =
        (r_fire && (ddr_used_beats_r != 32'd0)) ?
        (ddr_used_beats_r - 1'b1) : ddr_used_beats_r;
    wire [31:0] ddr_used_next =
        ddr_used_after_read + (b_fire ? wr_burst_beats : 32'd0);

    assign s_axis_tready = enable &&
                           (active_bypass ? out_fifo_s_tready :
                            (pre_fifo_space_n != {PRE_COUNT_WIDTH{1'b0}}));
    assign pre_fifo_tready = (wr_state == WR_W) && m_axi_wready;
    assign out_fifo_s_tdata = active_bypass ? s_axis_tdata : m_axi_rdata;
    assign out_fifo_s_tvalid = active_bypass ? (s_axis_tvalid && s_axis_tready) :
                               ((rd_state == RD_R) && m_axi_rvalid);
    assign m_axi_rready = (rd_state == RD_R) && out_fifo_s_tready;
    assign m_axi_awid = {AXI_ID_WIDTH{1'b0}};
    assign m_axi_awaddr = wr_axi_addr;
    assign m_axi_awlen = wr_burst_beats[7:0] - 1'b1;
    assign m_axi_awsize = AXI_SIZE[2:0];
    assign m_axi_awburst = AXI_BURST_INCR;
    assign m_axi_awvalid = (wr_state == WR_AW);
    assign m_axi_wdata = pre_fifo_tdata;
    assign m_axi_wstrb = 32'hffff_ffff;
    assign m_axi_wlast = (wr_beat_index == (wr_burst_beats - 1));
    assign m_axi_wvalid = (wr_state == WR_W) && pre_fifo_tvalid;
    assign m_axi_bready = 1'b1;
    assign m_axi_arid = {AXI_ID_WIDTH{1'b0}};
    assign m_axi_araddr = rd_axi_addr;
    assign m_axi_arlen = rd_burst_beats[7:0] - 1'b1;
    assign m_axi_arsize = AXI_SIZE[2:0];
    assign m_axi_arburst = AXI_BURST_INCR;
    assign m_axi_arvalid = (rd_state == RD_AR);
    assign ddr_used_beats = ddr_used_beats_r;
    assign mode = {2'd0, wr_busy || rd_busy, bypass_mode};

    fnic_evt_axis_fifo_256 #(
        .ADDR_WIDTH(PRE_FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_pre_fifo (
        .clk           (clk),
        .rst           (fifo_reset),
        .s_axis_tdata  (s_axis_tdata),
        .s_axis_tvalid (s_axis_tvalid && s_axis_tready && !active_bypass),
        .s_axis_tready (),
        .m_axis_tdata  (pre_fifo_tdata),
        .m_axis_tvalid (pre_fifo_tvalid),
        .m_axis_tready (pre_fifo_tready),
        .occupancy     (pre_fifo_level),
        .space         (pre_fifo_space)
    );

    fnic_evt_axis_fifo_256 #(
        .ADDR_WIDTH(OUT_FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_out_fifo (
        .clk           (clk),
        .rst           (fifo_reset),
        .s_axis_tdata  (out_fifo_s_tdata),
        .s_axis_tvalid (out_fifo_s_tvalid),
        .s_axis_tready (out_fifo_s_tready),
        .m_axis_tdata  (m_axis_tdata),
        .m_axis_tvalid (m_axis_tvalid),
        .m_axis_tready (m_axis_tready),
        .occupancy     (out_fifo_level),
        .space         (out_fifo_space)
    );

    always @(posedge clk) begin
        if (rst || !enable) begin
            bypass_mode <= 1'b0;
            mode_switch_count <= 32'd0;
        end else begin
            bypass_mode <= 1'b0;
        end
    end

    always @(posedge clk) begin
        if (rst || !enable) begin
            input_beats_remaining <= 32'd0;
            input_in_frame <= 1'b0;
        end else if (source_fire) begin
            if (!input_in_frame) begin
                input_beats_remaining <=
                    (input_packet_beats > 32'd1) ?
                    (input_packet_beats - 1'b1) : 32'd0;
                input_in_frame <= (input_packet_beats > 32'd1);
            end else if (input_beats_remaining <= 32'd1) begin
                input_beats_remaining <= 32'd0;
                input_in_frame <= 1'b0;
            end else begin
                input_beats_remaining <= input_beats_remaining - 1'b1;
            end
        end
    end

    always @(posedge clk) begin
        if (rst || !enable) begin
            wr_state <= WR_IDLE;
            wr_ptr <= {DDR_PTR_WIDTH{1'b0}};
            wr_burst_beats <= 32'd0;
            wr_beat_index <= {(BURST_COUNT_WIDTH+1){1'b0}};
            ddr_burst_write_count <= 32'd0;
            axi_wr_error_count <= 32'd0;
            overflow_count <= 32'd0;
        end else begin
            if (!bypass_mode && s_axis_tvalid && !s_axis_tready)
                overflow_count <= overflow_count + 1'b1;

            case (wr_state)
            WR_IDLE: begin
                wr_beat_index <= {(BURST_COUNT_WIDTH+1){1'b0}};
                wr_burst_beats <= 32'd0;
                if (can_start_wr) begin
                    wr_burst_beats <= wr_start_beats;
                    wr_state <= WR_AW;
                end
            end

            WR_AW: begin
                if (aw_fire)
                    wr_state <= WR_W;
            end

            WR_W: begin
                if (w_fire) begin
                    if (m_axi_wlast)
                        wr_state <= WR_B;
                    else
                        wr_beat_index <= wr_beat_index + 1'b1;
                end
            end

            WR_B: begin
                if (b_fire) begin
                    if (m_axi_bresp != RESP_OKAY)
                        axi_wr_error_count <= axi_wr_error_count + 1'b1;
                    wr_ptr <= wr_ptr + wr_burst_beats[DDR_PTR_WIDTH-1:0];
                    ddr_burst_write_count <= ddr_burst_write_count + 1'b1;
                    wr_state <= WR_IDLE;
                end
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || !enable) begin
            rd_state <= RD_IDLE;
            rd_ptr <= {DDR_PTR_WIDTH{1'b0}};
            rd_burst_beats <= 32'd0;
            rd_beat_index <= {(BURST_COUNT_WIDTH+1){1'b0}};
            ddr_burst_read_count <= 32'd0;
            axi_rd_error_count <= 32'd0;
        end else begin
            case (rd_state)
            RD_IDLE: begin
                rd_beat_index <= {(BURST_COUNT_WIDTH+1){1'b0}};
                rd_burst_beats <= 32'd0;
                if (can_start_rd) begin
                    rd_burst_beats <= rd_start_beats;
                    rd_state <= RD_AR;
                end
            end

            RD_AR: begin
                if (ar_fire)
                    rd_state <= RD_R;
            end

            RD_R: begin
                if (r_fire) begin
                    if ((m_axi_rresp != RESP_OKAY) ||
                        (m_axi_rlast != (rd_beat_index == (rd_burst_beats - 1))))
                        axi_rd_error_count <= axi_rd_error_count + 1'b1;
                    rd_ptr <= rd_ptr + 1'b1;
                    if (rd_beat_index == (rd_burst_beats - 1)) begin
                        rd_state <= RD_IDLE;
                        ddr_burst_read_count <= ddr_burst_read_count + 1'b1;
                    end else begin
                        rd_beat_index <= rd_beat_index + 1'b1;
                    end
                end
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || !enable) begin
            ddr_used_beats_r <= 32'd0;
            bypass_beat_count <= 32'd0;
            ddr_write_beat_count <= 32'd0;
            ddr_read_beat_count <= 32'd0;
            underflow_count <= 32'd0;
        end else begin
            if (bypass_fire)
                bypass_beat_count <= bypass_beat_count + 1'b1;
            if (w_fire)
                ddr_write_beat_count <= ddr_write_beat_count + 1'b1;
            if (r_fire)
                ddr_read_beat_count <= ddr_read_beat_count + 1'b1;
            if (m_axis_tready && !m_axis_tvalid && !s_axis_tvalid &&
                !bypass_mode && (ddr_used_beats_r == 32'd0) &&
                (pre_fifo_level == 32'd0))
                underflow_count <= underflow_count + 1'b1;
            if (r_fire && (ddr_used_beats_r == 32'd0))
                underflow_count <= underflow_count + 1'b1;

            ddr_used_beats_r <= ddr_used_next;
        end
    end

    function integer clog2;
        input integer value;
        integer i;
        begin
            clog2 = 0;
            for (i = value - 1; i > 0; i = i >> 1)
                clog2 = clog2 + 1;
        end
    endfunction

endmodule

`default_nettype wire
