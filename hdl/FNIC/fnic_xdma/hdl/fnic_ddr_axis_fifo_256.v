`timescale 1ns / 1ps
`default_nettype none

module fnic_ddr_axis_fifo_256 #(
    parameter AXI_ADDR_WIDTH       = 32,
    parameter AXI_ID_WIDTH         = 4,
    parameter FIFO_PTR_WIDTH       = 22,
    parameter WR_FIFO_ADDR_WIDTH   = 11,
    parameter RD_FIFO_ADDR_WIDTH   = 11,
    parameter MAX_BURST_BEATS      = 64,
    parameter FRAME_GUARD_BEATS    = 16,
    parameter [31:0] DDR_BASE_ADDR = 32'h0000_0000,
    parameter [15:0] XDMA_MAGIC_RX_DATA = 16'h5503,
    parameter [23:0] MAX_PACKET_BYTES   = 24'hfffff0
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

    output wire                         ddr_fifo_ready,
    output wire [31:0]                  used_beats,
    output wire [31:0]                  free_beats,
    output reg  [31:0]                  used_peak_beats,
    output reg  [31:0]                  wr_frame_count,
    output reg  [31:0]                  rd_frame_count,
    output reg  [31:0]                  drop_frame_count,
    output reg  [31:0]                  overflow_count,
    output reg  [31:0]                  bad_magic_count,
    output reg  [31:0]                  bad_length_count,
    output reg  [31:0]                  underflow_count,
    output reg  [31:0]                  axi_wr_error_count,
    output reg  [31:0]                  axi_rd_error_count,
    output reg  [31:0]                  axi_wr_stall_count,
    output reg  [31:0]                  axi_rd_stall_count,
    output wire [127:0]                 debug_probe_out
);

    localparam integer DATA_BYTES = 32;
    localparam integer AXI_SIZE = 5;
    localparam integer FIFO_BEATS = (1 << FIFO_PTR_WIDTH);
    localparam [1:0] AXI_BURST_INCR = 2'b01;
    localparam [1:0] RESP_OKAY = 2'b00;

    localparam [1:0] IN_IDLE = 2'd0;
    localparam [1:0] IN_ACCEPT = 2'd1;
    localparam [1:0] IN_DROP = 2'd2;

    localparam [1:0] WR_IDLE = 2'd0;
    localparam [1:0] WR_AW = 2'd1;
    localparam [1:0] WR_W = 2'd2;
    localparam [1:0] WR_B = 2'd3;

    localparam [1:0] RD_IDLE = 2'd0;
    localparam [1:0] RD_AR = 2'd1;
    localparam [1:0] RD_R = 2'd2;

    localparam integer RD_FIFO_DEPTH = (1 << RD_FIFO_ADDR_WIDTH);
    localparam [31:0] RD_FIFO_PREFETCH_LIMIT =
        (RD_FIFO_DEPTH > MAX_BURST_BEATS) ? (RD_FIFO_DEPTH - MAX_BURST_BEATS) : 0;

    reg [1:0] in_state = IN_IDLE;
    reg [31:0] in_beats_remaining = 32'd0;

    reg [1:0] wr_state = WR_IDLE;
    reg [FIFO_PTR_WIDTH-1:0] wr_ptr = {FIFO_PTR_WIDTH{1'b0}};
    reg [8:0] wr_burst_beats = 9'd0;
    reg [8:0] wr_beat_index = 9'd0;

    reg [1:0] rd_state = RD_IDLE;
    reg [FIFO_PTR_WIDTH-1:0] rd_ptr = {FIFO_PTR_WIDTH{1'b0}};
    reg [8:0] rd_burst_beats = 9'd0;
    reg [8:0] rd_beat_index = 9'd0;

    reg [31:0] used_beats_r = 32'd0;
    reg [31:0] reserved_beats_r = 32'd0;
    reg [31:0] input_frame_beats_remaining = 32'd0;
    reg [31:0] rd_out_beats_remaining = 32'd0;
    reg        rd_out_in_frame = 1'b0;
    reg [255:0] in_pipe_tdata = 256'd0;
    reg         in_pipe_tvalid = 1'b0;
    reg         soft_reset = 1'b1;
    reg         wr_start_valid_r = 1'b0;
    reg [8:0]   wr_start_beats_r = 9'd0;
    reg         rd_prefetch_room_r = 1'b0;
    reg         rd_start_valid_r = 1'b0;
    reg [8:0]   rd_start_beats_r = 9'd0;
    (* keep = "true", mark_debug = "true" *)
    wire [127:0] probe0;

    wire [255:0] wr_fifo_tdata;
    wire         wr_fifo_tvalid;
    wire         wr_fifo_tready;
    wire [255:0] wr_fifo_s_tdata;
    wire         wr_fifo_s_tvalid;
    wire         wr_fifo_s_tready;
    wire [15:0]  wr_fifo_occupancy;
    wire [15:0]  wr_fifo_space;

    wire [255:0] rd_fifo_s_tdata;
    wire         rd_fifo_s_tvalid;
    wire         rd_fifo_s_tready;
    wire [15:0]  rd_fifo_occupancy;
    wire [15:0]  rd_fifo_space;

    wire [63:0] header = s_axis_tdata[63:0];
    wire [15:0] magic_type = header[63:48];
    wire [23:0] length = header[23:0];
    wire [31:0] length_ext = {8'd0, length};
    wire [31:0] packet_beats = (length_ext + DATA_BYTES - 1) >> AXI_SIZE;
    wire        magic_ok = (magic_type == XDMA_MAGIC_RX_DATA);
    wire        length_ok = (length >= 24'd16) &&
                            (length <= MAX_PACKET_BYTES) &&
                            (packet_beats != 32'd0);
    wire [31:0] free_beats_r =
        (FIFO_BEATS[31:0] > (used_beats_r + reserved_beats_r)) ?
        (FIFO_BEATS[31:0] - used_beats_r - reserved_beats_r) : 32'd0;
    wire ddr_frame_space_ok =
        (packet_beats + FRAME_GUARD_BEATS) <= free_beats_r;
    wire local_wr_frame_space_ok =
        (packet_beats + FRAME_GUARD_BEATS) <= {16'd0, wr_fifo_space};
    wire frame_space_ok = ddr_frame_space_ok;
    wire in_pipe_to_fifo_fire = in_pipe_tvalid && wr_fifo_s_tready;
    wire in_pipe_ready = !in_pipe_tvalid || in_pipe_to_fifo_fire;

    wire input_active = enable && s_axis_tvalid && s_axis_tready;
    wire accept_input_beat = input_active &&
                             ((in_state == IN_ACCEPT) ||
                              ((in_state == IN_IDLE) && magic_ok &&
                               length_ok && frame_space_ok));
    wire [31:0] reservation_add_beats =
        (input_active && (in_state == IN_IDLE) && magic_ok &&
         length_ok && frame_space_ok) ? packet_beats : 32'd0;

    wire [31:0] wr_contig_beats =
        FIFO_BEATS[31:0] - {{(32-FIFO_PTR_WIDTH){1'b0}}, wr_ptr};
    wire [31:0] rd_contig_beats =
        FIFO_BEATS[31:0] - {{(32-FIFO_PTR_WIDTH){1'b0}}, rd_ptr};
    wire [31:0] wr_4k_boundary_beats =
        32'd128 - {25'd0, wr_ptr[6:0]};
    wire [31:0] rd_4k_boundary_beats =
        32'd128 - {25'd0, rd_ptr[6:0]};
    wire [8:0] wr_contig_beats_9 = limit64_32(wr_contig_beats);
    wire [8:0] rd_contig_beats_9 = limit64_32(rd_contig_beats);
    wire [8:0] wr_4k_boundary_beats_9 = limit64_32(wr_4k_boundary_beats);
    wire [8:0] rd_4k_boundary_beats_9 = limit64_32(rd_4k_boundary_beats);
    wire [8:0] wr_candidate_beats_9 =
        min4_9(MAX_BURST_BEATS[8:0], limit64_16(wr_fifo_occupancy),
               wr_contig_beats_9, wr_4k_boundary_beats_9);
    wire [8:0] rd_candidate_beats_9 =
        min4_9(MAX_BURST_BEATS[8:0], limit64_32(used_beats_r),
               rd_contig_beats_9, rd_4k_boundary_beats_9);
    wire [31:0] wr_candidate_beats = {23'd0, wr_candidate_beats_9};
    wire [31:0] rd_candidate_beats = {23'd0, rd_candidate_beats_9};
    wire wr_short_boundary_burst =
        (wr_candidate_beats_9 != 9'd0) &&
        (wr_candidate_beats_9 < MAX_BURST_BEATS[8:0]) &&
        ((wr_candidate_beats_9 == wr_contig_beats_9) ||
         (wr_candidate_beats_9 == wr_4k_boundary_beats_9));
    wire wr_can_start_burst =
        (wr_candidate_beats_9 >= MAX_BURST_BEATS[8:0]) ||
        wr_short_boundary_burst ||
        ((input_frame_beats_remaining == 32'd0) &&
         (wr_candidate_beats == reserved_beats_r) &&
         (wr_candidate_beats != 32'd0));
    wire rd_can_start_burst = (rd_candidate_beats_9 != 9'd0) && rd_prefetch_room_r;

    wire [AXI_ADDR_WIDTH-1:0] wr_axi_addr =
        DDR_BASE_ADDR[AXI_ADDR_WIDTH-1:0] +
        ({{(AXI_ADDR_WIDTH-FIFO_PTR_WIDTH){1'b0}}, wr_ptr} << AXI_SIZE);
    wire [AXI_ADDR_WIDTH-1:0] rd_axi_addr =
        DDR_BASE_ADDR[AXI_ADDR_WIDTH-1:0] +
        ({{(AXI_ADDR_WIDTH-FIFO_PTR_WIDTH){1'b0}}, rd_ptr} << AXI_SIZE);

    wire aw_fire = m_axi_awvalid && m_axi_awready;
    wire w_fire = m_axi_wvalid && m_axi_wready;
    wire b_fire = m_axi_bvalid && m_axi_bready;
    wire ar_fire = m_axi_arvalid && m_axi_arready;
    wire r_fire = m_axi_rvalid && m_axi_rready;
    wire [31:0] wr_commit_beats = b_fire ? {23'd0, wr_burst_beats} : 32'd0;
    wire [31:0] rd_commit_beats = r_fire ? 32'd1 : 32'd0;
    wire [FIFO_PTR_WIDTH-1:0] wr_burst_ptr_inc =
        {{(FIFO_PTR_WIDTH-9){1'b0}}, wr_burst_beats};
    wire axi_idle = (wr_state == WR_IDLE) && (rd_state == RD_IDLE);
    wire fifo_soft_reset = soft_reset && axi_idle;
    wire active_enable = enable && !soft_reset;

    assign ddr_fifo_ready = active_enable && !rst;
    assign used_beats = used_beats_r;
    assign free_beats = free_beats_r;
    assign debug_probe_out = probe0;

    assign s_axis_tready = active_enable &&
                           ((in_state == IN_DROP) ||
                            ((in_state == IN_IDLE) && (!magic_ok || !length_ok || !frame_space_ok)) ||
                            in_pipe_ready);
    assign wr_fifo_s_tdata = in_pipe_tdata;
    assign wr_fifo_s_tvalid = in_pipe_tvalid;

    assign m_axi_awid = {AXI_ID_WIDTH{1'b0}};
    assign m_axi_awaddr = wr_axi_addr;
    assign m_axi_awlen = wr_burst_beats[7:0] - 1'b1;
    assign m_axi_awsize = AXI_SIZE[2:0];
    assign m_axi_awburst = AXI_BURST_INCR;
    assign m_axi_awvalid = (wr_state == WR_AW);

    assign m_axi_wdata = wr_fifo_tdata;
    assign m_axi_wstrb = 32'hffff_ffff;
    assign m_axi_wlast = (wr_beat_index == (wr_burst_beats - 1'b1));
    assign m_axi_wvalid = (wr_state == WR_W) && wr_fifo_tvalid;
    assign wr_fifo_tready = (wr_state == WR_W) && m_axi_wready;
    assign m_axi_bready = 1'b1;

    assign m_axi_arid = {AXI_ID_WIDTH{1'b0}};
    assign m_axi_araddr = rd_axi_addr;
    assign m_axi_arlen = rd_burst_beats[7:0] - 1'b1;
    assign m_axi_arsize = AXI_SIZE[2:0];
    assign m_axi_arburst = AXI_BURST_INCR;
    assign m_axi_arvalid = (rd_state == RD_AR);

    assign rd_fifo_s_tdata = m_axi_rdata;
    assign rd_fifo_s_tvalid = (rd_state == RD_R) && m_axi_rvalid;
    assign m_axi_rready = (rd_state == RD_R) && rd_fifo_s_tready;

    fnic_axis_fifo_256 #(
        .ADDR_WIDTH(WR_FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_wr_fifo (
        .clk           (clk),
        .rst           (rst || fifo_soft_reset),
        .s_axis_tdata  (wr_fifo_s_tdata),
        .s_axis_tvalid (wr_fifo_s_tvalid),
        .s_axis_tready (wr_fifo_s_tready),
        .m_axis_tdata  (wr_fifo_tdata),
        .m_axis_tvalid (wr_fifo_tvalid),
        .m_axis_tready (wr_fifo_tready),
        .occupancy     (wr_fifo_occupancy),
        .space         (wr_fifo_space)
    );

    fnic_axis_fifo_256 #(
        .ADDR_WIDTH(RD_FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_rd_fifo (
        .clk           (clk),
        .rst           (rst || fifo_soft_reset),
        .s_axis_tdata  (rd_fifo_s_tdata),
        .s_axis_tvalid (rd_fifo_s_tvalid),
        .s_axis_tready (rd_fifo_s_tready),
        .m_axis_tdata  (m_axis_tdata),
        .m_axis_tvalid (m_axis_tvalid),
        .m_axis_tready (m_axis_tready),
        .occupancy     (rd_fifo_occupancy),
        .space         (rd_fifo_space)
    );

    always @(posedge clk) begin
        if (rst)
            soft_reset <= 1'b1;
        else if (!enable)
            soft_reset <= 1'b1;
        else if (axi_idle)
            soft_reset <= 1'b0;
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            in_pipe_tdata <= 256'd0;
            in_pipe_tvalid <= 1'b0;
        end else begin
            case ({accept_input_beat, in_pipe_to_fifo_fire})
            2'b10: begin
                in_pipe_tdata <= s_axis_tdata;
                in_pipe_tvalid <= 1'b1;
            end

            2'b01: begin
                in_pipe_tdata <= 256'd0;
                in_pipe_tvalid <= 1'b0;
            end

            2'b11: begin
                in_pipe_tdata <= s_axis_tdata;
                in_pipe_tvalid <= 1'b1;
            end

            default: begin
                in_pipe_tdata <= in_pipe_tdata;
                in_pipe_tvalid <= in_pipe_tvalid;
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            in_state <= IN_IDLE;
            in_beats_remaining <= 32'd0;
            input_frame_beats_remaining <= 32'd0;
            wr_frame_count <= 32'd0;
            drop_frame_count <= 32'd0;
            overflow_count <= 32'd0;
            bad_magic_count <= 32'd0;
            bad_length_count <= 32'd0;
        end else if (input_active) begin
            case (in_state)
            IN_IDLE: begin
                if (!magic_ok) begin
                    bad_magic_count <= bad_magic_count + 1'b1;
                    drop_frame_count <= drop_frame_count + 1'b1;
                end else if (!length_ok) begin
                    bad_length_count <= bad_length_count + 1'b1;
                    drop_frame_count <= drop_frame_count + 1'b1;
                end else if (!frame_space_ok) begin
                    overflow_count <= overflow_count + 1'b1;
                    drop_frame_count <= drop_frame_count + 1'b1;
                    if (packet_beats > 32'd1) begin
                        in_state <= IN_DROP;
                        in_beats_remaining <= packet_beats - 1'b1;
                    end
                end else begin
                    input_frame_beats_remaining <=
                        (packet_beats > 32'd1) ? (packet_beats - 1'b1) : 32'd0;
                    wr_frame_count <= wr_frame_count + 1'b1;
                    if (packet_beats > 32'd1) begin
                        in_state <= IN_ACCEPT;
                        in_beats_remaining <= packet_beats - 1'b1;
                    end
                end
            end

            IN_ACCEPT: begin
                if (in_beats_remaining <= 32'd1) begin
                    in_state <= IN_IDLE;
                    in_beats_remaining <= 32'd0;
                    input_frame_beats_remaining <= 32'd0;
                end else begin
                    in_beats_remaining <= in_beats_remaining - 1'b1;
                    input_frame_beats_remaining <= input_frame_beats_remaining - 1'b1;
                end
            end

            IN_DROP: begin
                if (in_beats_remaining <= 32'd1) begin
                    in_state <= IN_IDLE;
                    in_beats_remaining <= 32'd0;
                end else begin
                    in_beats_remaining <= in_beats_remaining - 1'b1;
                end
            end

            default: begin
                in_state <= IN_IDLE;
                in_beats_remaining <= 32'd0;
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            wr_start_valid_r <= 1'b0;
            wr_start_beats_r <= 9'd0;
            rd_prefetch_room_r <= 1'b0;
            rd_start_valid_r <= 1'b0;
            rd_start_beats_r <= 9'd0;
        end else begin
            rd_prefetch_room_r <= ({16'd0, rd_fifo_occupancy} <= RD_FIFO_PREFETCH_LIMIT);

            if (wr_state == WR_IDLE) begin
                wr_start_valid_r <= active_enable && wr_can_start_burst;
                wr_start_beats_r <= wr_candidate_beats_9;
            end else begin
                wr_start_valid_r <= 1'b0;
                wr_start_beats_r <= 9'd0;
            end

            if (rd_state == RD_IDLE) begin
                rd_start_valid_r <= active_enable && rd_can_start_burst;
                rd_start_beats_r <= rd_candidate_beats_9;
            end else begin
                rd_start_valid_r <= 1'b0;
                rd_start_beats_r <= 9'd0;
            end
        end
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            wr_state <= WR_IDLE;
            wr_ptr <= {FIFO_PTR_WIDTH{1'b0}};
            wr_burst_beats <= 9'd0;
            wr_beat_index <= 9'd0;
            axi_wr_error_count <= 32'd0;
            axi_wr_stall_count <= 32'd0;
        end else begin
            if ((m_axi_awvalid && !m_axi_awready) ||
                (m_axi_wvalid && !m_axi_wready))
                axi_wr_stall_count <= axi_wr_stall_count + 1'b1;

            case (wr_state)
            WR_IDLE: begin
                wr_beat_index <= 9'd0;
                if (wr_start_valid_r) begin
                    wr_burst_beats <= wr_start_beats_r;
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
                    wr_ptr <= wr_ptr + wr_burst_ptr_inc;
                    wr_state <= WR_IDLE;
                end
            end

            default: begin
                wr_state <= WR_IDLE;
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            rd_state <= RD_IDLE;
            rd_ptr <= {FIFO_PTR_WIDTH{1'b0}};
            rd_burst_beats <= 9'd0;
            rd_beat_index <= 9'd0;
            axi_rd_error_count <= 32'd0;
            axi_rd_stall_count <= 32'd0;
        end else begin
            if ((m_axi_arvalid && !m_axi_arready) ||
                (m_axi_rvalid && !m_axi_rready))
                axi_rd_stall_count <= axi_rd_stall_count + 1'b1;

            case (rd_state)
            RD_IDLE: begin
                rd_beat_index <= 9'd0;
                if (rd_start_valid_r) begin
                    rd_burst_beats <= rd_start_beats_r;
                    rd_state <= RD_AR;
                end
            end

            RD_AR: begin
                if (ar_fire)
                    rd_state <= RD_R;
            end

            RD_R: begin
                if (r_fire) begin
                    if (m_axi_rresp != RESP_OKAY)
                        axi_rd_error_count <= axi_rd_error_count + 1'b1;
                    if (m_axi_rlast != (rd_beat_index == (rd_burst_beats - 1'b1)))
                        axi_rd_error_count <= axi_rd_error_count + 1'b1;
                    rd_ptr <= rd_ptr + 1'b1;
                    if (rd_beat_index == (rd_burst_beats - 1'b1))
                        rd_state <= RD_IDLE;
                    else
                        rd_beat_index <= rd_beat_index + 1'b1;
                end
            end

            default: begin
                rd_state <= RD_IDLE;
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            used_beats_r <= 32'd0;
            reserved_beats_r <= 32'd0;
            used_peak_beats <= 32'd0;
        end else begin
            used_beats_r <= used_beats_r + wr_commit_beats - rd_commit_beats;
            reserved_beats_r <= reserved_beats_r + reservation_add_beats - wr_commit_beats;
            if ((used_beats_r + wr_commit_beats - rd_commit_beats) > used_peak_beats)
                used_peak_beats <= used_beats_r + wr_commit_beats - rd_commit_beats;
        end
    end

    always @(posedge clk) begin
        if (rst || fifo_soft_reset) begin
            rd_frame_count <= 32'd0;
            underflow_count <= 32'd0;
            rd_out_beats_remaining <= 32'd0;
            rd_out_in_frame <= 1'b0;
        end else begin
            if (m_axis_tready && !m_axis_tvalid &&
                (used_beats_r == 32'd0) && (reserved_beats_r == 32'd0))
                underflow_count <= underflow_count + 1'b1;

            if (m_axis_tvalid && m_axis_tready) begin
                if (!rd_out_in_frame) begin
                    rd_frame_count <= rd_frame_count + 1'b1;
                    rd_out_beats_remaining <=
                        ((({8'd0, m_axis_tdata[23:0]} + DATA_BYTES - 1) >> AXI_SIZE) > 32'd1) ?
                        ((({8'd0, m_axis_tdata[23:0]} + DATA_BYTES - 1) >> AXI_SIZE) - 1'b1) :
                        32'd0;
                    rd_out_in_frame <=
                        ((({8'd0, m_axis_tdata[23:0]} + DATA_BYTES - 1) >> AXI_SIZE) > 32'd1);
                end else begin
                    if (rd_out_beats_remaining <= 32'd1) begin
                        rd_out_in_frame <= 1'b0;
                        rd_out_beats_remaining <= 32'd0;
                    end else begin
                        rd_out_beats_remaining <= rd_out_beats_remaining - 1'b1;
                    end
                end
            end
        end
    end

    function [8:0] limit64_16;
        input [15:0] x;
        begin
            limit64_16 = (x[15:6] != 10'd0) ? 9'd64 : {3'd0, x[5:0]};
        end
    endfunction

    function [8:0] limit64_32;
        input [31:0] x;
        begin
            limit64_32 = (x[31:6] != 26'd0) ? 9'd64 : {3'd0, x[5:0]};
        end
    endfunction

    function [8:0] min4_9;
        input [8:0] a;
        input [8:0] b;
        input [8:0] c;
        input [8:0] d;
        reg [8:0] t0;
        reg [8:0] t1;
        begin
            t0 = (a < b) ? a : b;
            t1 = (c < d) ? c : d;
            min4_9 = (t0 < t1) ? t0 : t1;
        end
    endfunction

    function [8:0] min5_9;
        input [8:0] a;
        input [8:0] b;
        input [8:0] c;
        input [8:0] d;
        input [8:0] e;
        reg [8:0] t;
        begin
            t = min4_9(a, b, c, d);
            min5_9 = (t < e) ? t : e;
        end
    endfunction


    assign probe0 = {
        14'd0,                  // [127:114]
        soft_reset,             // [113]
        fifo_soft_reset,        // [112]
        axi_idle,               // [111]
        active_enable,          // [110]
        ddr_frame_space_ok,     // [109]
        local_wr_frame_space_ok,// [108]
        frame_space_ok,         // [107]
        in_pipe_tvalid,         // [106]
        in_pipe_ready,          // [105]
        wr_fifo_s_tready,       // [104]
        wr_fifo_tvalid,         // [103]
        wr_fifo_tready,         // [102]
        aw_fire,                // [101]
        w_fire,                 // [100]
        b_fire,                 // [99]
        ar_fire,                // [98]
        r_fire,                 // [97]
        in_state,               // [96:95]
        wr_state,               // [94:93]
        rd_state,               // [92:91]
        wr_fifo_occupancy,      // [90:75]
        wr_fifo_space,          // [74:59]
        rd_fifo_occupancy,      // [58:43]
        rd_fifo_space,          // [42:27]
        wr_candidate_beats[8:0],// [26:18]
        rd_candidate_beats[8:0],// [17:9]
        wr_start_valid_r,       // [8]
        rd_start_valid_r,       // [7]
        7'd0                    // [6:0]
    };
    
    ila_1 u_ila_ddr_fifo(
        .clk    (clk),
        .probe0 ({
            soft_reset,             // [113]
            fifo_soft_reset,        // [112]
            axi_idle,               // [111]
            active_enable,          // [110]
            ddr_frame_space_ok,     // [109]
            local_wr_frame_space_ok,// [108]
            frame_space_ok,         // [107]
            in_pipe_tvalid,         // [106]
            in_pipe_ready,          // [105]
            wr_fifo_s_tready,       // [104]
            wr_fifo_tvalid,         // [103]
            wr_fifo_tready,         // [102]
            aw_fire,                // [101]
            w_fire,                 // [100]
            b_fire,                 // [99]
            ar_fire,                // [98]
            r_fire,                 // [97]
            in_state,               // [96:95]
            wr_state,               // [94:93]
            rd_state,               // [92:91]
            wr_fifo_occupancy,      // [90:75]
            wr_fifo_space,          // [74:59]
            rd_fifo_occupancy,      // [58:43]
            rd_fifo_space,          // [42:27]
            wr_candidate_beats[8:0],// [26:18]
            rd_candidate_beats[8:0],// [17:9]
            wr_start_valid_r,       // [8]
            rd_start_valid_r       // [7]
        })
    );

endmodule

`default_nettype wire
