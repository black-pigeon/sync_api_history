`timescale 1ns / 1ps
`default_nettype none

module fnic_rx_ddr_deep_fifo_bridge_256 #(
    parameter RAW_FIFO_ADDR_WIDTH = 11,
    parameter OUT_FIFO_ADDR_WIDTH = 11,
    parameter DDR_FIFO_PTR_WIDTH = 22,
    parameter AXI_ADDR_WIDTH = 32,
    parameter AXI_ID_WIDTH = 4
) (
    input  wire                         aurora_clk,
    input  wire                         aurora_rst,
    input  wire                         aurora_enable,
    input  wire                         aurora_channel_up,
    input  wire [255:0]                 aurora_rx_tdata,
    input  wire                         aurora_rx_tvalid,
    input  wire [23:0]                  aurora_expected_length,

    input  wire                         ddr_clk,
    input  wire                         ddr_rst,
    input  wire                         ddr_enable,
    input  wire                         ddr_init_done,
    input  wire [7:0]                   ddr_debug_inputs,

    input  wire                         xdma_clk,
    input  wire                         xdma_rst,
    input  wire                         xdma_enable,
    output wire [255:0]                 m_axis_tdata,
    output wire [31:0]                  m_axis_tkeep,
    output wire                         m_axis_tlast,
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

    output wire [15:0]                  aurora_raw_fifo_wr_occupancy,
    output wire [15:0]                  aurora_raw_fifo_rd_occupancy,
    output wire [15:0]                  xdma_out_fifo_wr_occupancy,
    output wire [15:0]                  xdma_out_fifo_rd_occupancy,

    output wire [31:0]                  aurora_rx_frame_count,
    output wire [31:0]                  aurora_rx_beat_count,
    output wire [31:0]                  aurora_rx_bad_magic_count,
    output wire [31:0]                  aurora_rx_bad_length_count,
    output wire [31:0]                  aurora_rx_seq_jump_count,
    output wire [31:0]                  aurora_rx_overflow_count,
    output wire [31:0]                  aurora_rx_drop_frame_count,

    output wire [31:0]                  ddr_fifo_used_beats,
    output wire [31:0]                  ddr_fifo_free_beats,
    output wire [31:0]                  ddr_fifo_used_peak_beats,
    output wire [31:0]                  ddr_fifo_wr_frame_count,
    output wire [31:0]                  ddr_fifo_rd_frame_count,
    output wire [31:0]                  ddr_fifo_drop_frame_count,
    output wire [31:0]                  ddr_fifo_overflow_count,
    output wire [31:0]                  ddr_fifo_bad_magic_count,
    output wire [31:0]                  ddr_fifo_bad_length_count,
    output wire [31:0]                  ddr_fifo_underflow_count,
    output wire [31:0]                  ddr_fifo_axi_wr_error_count,
    output wire [31:0]                  ddr_fifo_axi_rd_error_count,
    output wire [31:0]                  ddr_fifo_axi_wr_stall_count,
    output wire [31:0]                  ddr_fifo_axi_rd_stall_count,

    output wire [31:0]                  xdma_rx_frame_count,
    output wire [31:0]                  xdma_rx_beat_count,
    output wire [31:0]                  xdma_rx_bad_magic_count,
    output wire [31:0]                  xdma_rx_bad_length_count,
    output wire [31:0]                  xdma_rx_backpressure_count,
    output wire                         rx_bridge_empty,

    output reg  [19:0]                  debug_status
);

    localparam integer BYTES_PER_BEAT = 32;
    localparam integer PREFIX_BYTES = 16;
    localparam integer RAW_FIFO_DEPTH = (1 << RAW_FIFO_ADDR_WIDTH);
    localparam integer RAW_FIFO_GUARD_BEATS = 16;
    localparam [15:0]  AURORA_MAGIC_RX_DATA = 16'h5603;
    localparam [23:0]  MAX_PACKET_BYTES = 24'hfffff0;
    localparam [1:0]   AURORA_ALIGN_SEARCH = 2'd0;
    localparam [1:0]   AURORA_ALIGN_STREAM = 2'd1;
    localparam [1:0]   AURORA_ALIGN_DROP = 2'd2;
    localparam [1:0]   DDR_GATE_IDLE = 2'd0;
    localparam [1:0]   DDR_GATE_PASS = 2'd1;
    localparam [1:0]   DDR_GATE_DROP = 2'd2;
    localparam integer DDR_FIFO_BEATS = (1 << DDR_FIFO_PTR_WIDTH);
    localparam integer DDR_FIFO_GUARD_BEATS = 4096;

    wire [255:0] raw_fifo_tdata;
    wire         raw_fifo_tvalid;
    wire         raw_fifo_tready;
    wire         raw_fifo_s_tvalid;
    wire         raw_fifo_s_tready;

    wire [255:0] deframe_tdata;
    wire         deframe_tvalid;
    wire         deframe_tready;

    wire [255:0] ddr_fifo_tdata;
    wire         ddr_fifo_tvalid;
    wire         ddr_fifo_tready;
    wire [255:0] ddr_fifo_s_tdata;
    wire         ddr_fifo_s_tvalid;
    wire         ddr_fifo_s_tready;

    wire [255:0] out_fifo_tdata;
    wire         out_fifo_tvalid;
    wire         out_fifo_tready;
    reg [7:0] ddr_path_ready_aurora_sync = 8'd0;
    (* keep = "true", mark_debug = "true" *)
    wire [511:0] ila_aurora_probe0;
    wire [127:0] ddr_fifo_debug_probe;
    wire [31:0] ddr_fifo_pre_level;
    wire [31:0] ddr_fifo_out_level;
    wire [31:0] ddr_fifo_bypass_beat_count;
    wire [31:0] ddr_fifo_ddr_write_beat_count;
    wire [31:0] ddr_fifo_ddr_read_beat_count;
    wire [31:0] ddr_fifo_burst_write_count;
    wire [31:0] ddr_fifo_burst_read_count;
    wire [31:0] ddr_fifo_mode_switch_count;
    wire [3:0]  ddr_fifo_mode;
    reg [2:0]   xdma_sink_ready_aurora_sync = 3'b000;
    reg         aurora_capture_armed = 1'b0;

    wire bridge_ddr_enable = ddr_enable && ddr_init_done;
    wire ddr_path_ready = bridge_ddr_enable && !ddr_rst;
    wire bridge_aurora_enable =
        aurora_enable && aurora_channel_up && ddr_path_ready_aurora_sync[7];
    wire raw_fifo_s_rst = aurora_rst || !bridge_aurora_enable;
    wire raw_fifo_m_rst = ddr_rst || !bridge_ddr_enable;

    reg [1:0]  aurora_align_state = AURORA_ALIGN_SEARCH;
    reg [31:0] aurora_align_beats_remaining = 32'd0;
    reg [31:0] aurora_align_drop_frame_count = 32'd0;
    reg [31:0] aurora_align_overflow_count = 32'd0;

    wire [31:0] deframer_drop_frame_count;
    wire [31:0] deframer_overflow_count;

    wire [63:0] aurora_header = aurora_rx_tdata[63:0];
    wire [15:0] aurora_magic_type = aurora_header[63:48];
    wire [23:0] aurora_length = aurora_header[23:0];
    wire [31:0] aurora_length_ext = {8'd0, aurora_length};
    wire [31:0] aurora_packet_beats =
        (aurora_length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire aurora_length_ok = (aurora_length >= PREFIX_BYTES) &&
                            (aurora_length <= MAX_PACKET_BYTES) &&
                            (aurora_packet_beats != 32'd0);
    wire aurora_expected_length_ok =
        (aurora_expected_length < PREFIX_BYTES) ||
        (aurora_length == aurora_expected_length);
    wire aurora_header_ok = (aurora_magic_type == AURORA_MAGIC_RX_DATA) &&
                            aurora_length_ok && aurora_expected_length_ok;
    wire aurora_input_active = bridge_aurora_enable && aurora_rx_tvalid;
    wire xdma_sink_ready = xdma_enable && !xdma_rst && m_axis_tready;
    wire xdma_sink_ready_aurora = xdma_sink_ready_aurora_sync[2];
    wire aurora_capture_active =
        aurora_input_active &&
        (aurora_capture_armed ||
         xdma_sink_ready_aurora ||
         (aurora_align_state != AURORA_ALIGN_SEARCH));
    wire [31:0] raw_fifo_space_beats =
        (RAW_FIFO_DEPTH > aurora_raw_fifo_wr_occupancy) ?
        (RAW_FIFO_DEPTH - {16'd0, aurora_raw_fifo_wr_occupancy}) : 32'd0;
    wire aurora_frame_fits_fifo =
        (aurora_packet_beats + RAW_FIFO_GUARD_BEATS) <= raw_fifo_space_beats;
    wire aurora_header_accept = aurora_header_ok &&
                                aurora_frame_fits_fifo &&
                                raw_fifo_s_tready;
    wire raw_fifo_write_fire = raw_fifo_s_tvalid && raw_fifo_s_tready;
    wire raw_fifo_overflow =
        aurora_capture_active &&
        (((aurora_align_state == AURORA_ALIGN_SEARCH) && aurora_header_ok &&
          !aurora_header_accept) ||
         ((aurora_align_state == AURORA_ALIGN_STREAM) && !raw_fifo_s_tready));
    wire debug_rx_enable_ddr = ddr_debug_inputs[0];
    wire debug_rx_restart_ddr = ddr_debug_inputs[1];
    wire debug_ddr_axi_aresetn = ddr_debug_inputs[2];
    wire debug_ddr_ui_clk_sync_rst = ddr_debug_inputs[3];
    wire debug_rx_enable_bus = ddr_debug_inputs[4];
    wire debug_user_lnk_up = ddr_debug_inputs[5];
    wire debug_rx_use_ddr_fifo = ddr_debug_inputs[6];
    wire deframe_fire = deframe_tvalid && deframe_tready;
    wire ddr_fifo_fire = ddr_fifo_tvalid && ddr_fifo_tready;
    wire [31:0] deframe_length_ext = {8'd0, deframe_tdata[23:0]};
    wire [31:0] deframe_packet_beats =
        (deframe_length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire [31:0] ddr_fifo_length_ext = {8'd0, ddr_fifo_tdata[23:0]};
    wire [31:0] ddr_fifo_packet_beats =
        (ddr_fifo_length_ext + BYTES_PER_BEAT - 1) >> 5;

    reg [31:0] ddr_fifo_used_peak_beats_r = 32'd0;
    reg [31:0] ddr_fifo_wr_frame_count_r = 32'd0;
    reg [31:0] ddr_fifo_rd_frame_count_r = 32'd0;
    reg [31:0] ddr_fifo_axi_wr_stall_count_r = 32'd0;
    reg [31:0] ddr_fifo_axi_rd_stall_count_r = 32'd0;
    reg [31:0] ddr_fifo_wr_beats_remaining = 32'd0;
    reg [31:0] ddr_fifo_rd_beats_remaining = 32'd0;
    reg        ddr_fifo_wr_in_frame = 1'b0;
    reg        ddr_fifo_rd_in_frame = 1'b0;
    reg [1:0]  ddr_gate_state = DDR_GATE_IDLE;
    reg [31:0] ddr_gate_beats_remaining = 32'd0;
    reg [31:0] ddr_gate_drop_frame_count_r = 32'd0;
    reg [31:0] ddr_gate_overflow_count_r = 32'd0;
    reg [31:0] ddr_gate_bad_length_count_r = 32'd0;

    wire [31:0] ddr_fifo_core_overflow_count;
    wire        deframe_length_ok = (deframe_length_ext >= PREFIX_BYTES) &&
                                    (deframe_length_ext <= MAX_PACKET_BYTES) &&
                                    (deframe_packet_beats != 32'd0);
    wire [31:0] ddr_gate_reserved_beats =
                    ddr_fifo_used_beats + ddr_fifo_pre_level;
    wire [31:0] ddr_gate_free_beats =
                    (DDR_FIFO_BEATS[31:0] > ddr_gate_reserved_beats) ?
                    (DDR_FIFO_BEATS[31:0] - ddr_gate_reserved_beats) : 32'd0;
    wire        ddr_gate_frame_space_ok =
                    (deframe_packet_beats + DDR_FIFO_GUARD_BEATS[31:0]) <=
                    ddr_gate_free_beats;
    wire        ddr_gate_accept_start =
                    (ddr_gate_state == DDR_GATE_IDLE) &&
                    deframe_tvalid && deframe_length_ok &&
                    ddr_gate_frame_space_ok;
    wire        ddr_gate_drop_start =
                    (ddr_gate_state == DDR_GATE_IDLE) &&
                    deframe_tvalid &&
                    (!deframe_length_ok || !ddr_gate_frame_space_ok);
    wire        deframe_gate_fire = deframe_tvalid && deframe_tready;
    wire        ddr_fifo_s_fire = ddr_fifo_s_tvalid && ddr_fifo_s_tready;

    assign aurora_rx_drop_frame_count =
        deframer_drop_frame_count + aurora_align_drop_frame_count;
    assign aurora_rx_overflow_count =
        deframer_overflow_count + aurora_align_overflow_count;
    assign ddr_fifo_free_beats =
        (DDR_FIFO_BEATS[31:0] > ddr_fifo_used_beats) ?
        (DDR_FIFO_BEATS[31:0] - ddr_fifo_used_beats) : 32'd0;
    assign ddr_fifo_used_peak_beats = ddr_fifo_used_peak_beats_r;
    assign ddr_fifo_wr_frame_count = ddr_fifo_wr_frame_count_r;
    assign ddr_fifo_rd_frame_count = ddr_fifo_rd_frame_count_r;
    assign ddr_fifo_drop_frame_count = ddr_gate_drop_frame_count_r;
    assign ddr_fifo_bad_magic_count = 32'd0;
    assign ddr_fifo_bad_length_count = ddr_gate_bad_length_count_r;
    assign ddr_fifo_overflow_count =
        ddr_fifo_core_overflow_count + ddr_gate_overflow_count_r;
    assign ddr_fifo_axi_wr_stall_count = ddr_fifo_axi_wr_stall_count_r;
    assign ddr_fifo_axi_rd_stall_count = ddr_fifo_axi_rd_stall_count_r;
    assign rx_bridge_empty =
	        (aurora_raw_fifo_wr_occupancy == 16'd0) &&
	        (aurora_raw_fifo_rd_occupancy == 16'd0) &&
	        (ddr_fifo_pre_level == 32'd0) &&
	        (ddr_fifo_out_level == 32'd0) &&
	        (ddr_fifo_used_beats == 32'd0) &&
	        (xdma_out_fifo_wr_occupancy == 16'd0) &&
	        (xdma_out_fifo_rd_occupancy == 16'd0) &&
	        (ddr_gate_state == DDR_GATE_IDLE) &&
	        (ddr_gate_beats_remaining == 32'd0) &&
	        !ddr_fifo_s_tvalid &&
	        !ddr_fifo_mode[1] &&
	        !deframe_tvalid &&
	        !ddr_fifo_tvalid &&
        !out_fifo_tvalid &&
        !m_axis_tvalid;
    assign ddr_fifo_debug_probe = {
        25'd0,                         // [127:103]
        ddr_fifo_mode,                 // [102:99]
        ddr_fifo_mode_switch_count[15:0], // [98:83]
        ddr_fifo_burst_write_count[15:0], // [82:67]
        ddr_fifo_burst_read_count[15:0],  // [66:51]
        ddr_fifo_pre_level[15:0],      // [50:35]
        ddr_fifo_out_level[15:0],      // [34:19]
        ddr_fifo_bypass_beat_count[18:0] // [18:0]
    };

    assign raw_fifo_s_tvalid =
        aurora_capture_active &&
        (((aurora_align_state == AURORA_ALIGN_SEARCH) &&
          aurora_header_ok && aurora_frame_fits_fifo) ||
         (aurora_align_state == AURORA_ALIGN_STREAM));
    assign deframe_tready =
        (ddr_gate_state == DDR_GATE_DROP) ? 1'b1 :
        (ddr_gate_state == DDR_GATE_PASS) ? ddr_fifo_s_tready :
        (ddr_gate_accept_start ? ddr_fifo_s_tready :
         (ddr_gate_drop_start ? 1'b1 : 1'b0));
    assign ddr_fifo_s_tdata = deframe_tdata;
    assign ddr_fifo_s_tvalid =
        deframe_tvalid &&
        ((ddr_gate_state == DDR_GATE_PASS) || ddr_gate_accept_start);

    always @(posedge aurora_clk) begin
        if (aurora_rst || !bridge_aurora_enable) begin
            xdma_sink_ready_aurora_sync <= 3'b000;
            aurora_capture_armed <= 1'b0;
        end else begin
            xdma_sink_ready_aurora_sync <=
                {xdma_sink_ready_aurora_sync[1:0], xdma_sink_ready};
            if (xdma_sink_ready_aurora)
                aurora_capture_armed <= 1'b1;
        end
    end

    always @(posedge aurora_clk) begin
        if (aurora_rst || !aurora_enable || !aurora_channel_up)
            ddr_path_ready_aurora_sync <= 8'd0;
        else
            ddr_path_ready_aurora_sync <=
                {ddr_path_ready_aurora_sync[6:0], ddr_path_ready};
    end

    always @(posedge aurora_clk) begin
        if (aurora_rst || !bridge_aurora_enable) begin
            debug_status <= 20'd0;
        end else begin
            debug_status <= {
                aurora_align_state,                    // [19:18]
                bridge_aurora_enable,                  // [17]
                aurora_rx_tvalid,                      // [16]
                aurora_input_active,                   // [15]
                raw_fifo_s_tvalid,                     // [14]
                raw_fifo_s_tready,                     // [13]
                raw_fifo_write_fire,                   // [12]
                raw_fifo_overflow,                     // [11]
                aurora_header_ok,                      // [10]
                aurora_magic_type == AURORA_MAGIC_RX_DATA, // [9]
                aurora_length_ok && aurora_expected_length_ok, // [8]
                aurora_align_drop_frame_count != 32'd0,// [7]
                aurora_align_overflow_count != 32'd0,  // [6]
                aurora_length[5:0]                     // [5:0]
            };
        end
    end

    always @(posedge aurora_clk) begin
        if (aurora_rst || !bridge_aurora_enable) begin
            aurora_align_state <= AURORA_ALIGN_SEARCH;
            aurora_align_beats_remaining <= 32'd0;
            aurora_align_drop_frame_count <= 32'd0;
            aurora_align_overflow_count <= 32'd0;
        end else if (aurora_capture_active) begin
            case (aurora_align_state)
            AURORA_ALIGN_SEARCH: begin
                if (aurora_header_accept) begin
                    if (aurora_packet_beats > 32'd1) begin
                        aurora_align_state <= AURORA_ALIGN_STREAM;
                        aurora_align_beats_remaining <= aurora_packet_beats - 1'b1;
                    end else begin
                        aurora_align_state <= AURORA_ALIGN_SEARCH;
                        aurora_align_beats_remaining <= 32'd0;
                    end
                end else if (aurora_header_ok && !aurora_header_accept) begin
                    aurora_align_drop_frame_count <=
                        aurora_align_drop_frame_count + 1'b1;
                    aurora_align_overflow_count <=
                        aurora_align_overflow_count + 1'b1;
                    if (aurora_packet_beats > 32'd1) begin
                        aurora_align_state <= AURORA_ALIGN_DROP;
                        aurora_align_beats_remaining <= aurora_packet_beats - 1'b1;
                    end else begin
                        aurora_align_state <= AURORA_ALIGN_SEARCH;
                        aurora_align_beats_remaining <= 32'd0;
                    end
                end
            end

            AURORA_ALIGN_STREAM: begin
                if (raw_fifo_s_tready) begin
                    if (aurora_align_beats_remaining <= 32'd1) begin
                        aurora_align_state <= AURORA_ALIGN_SEARCH;
                        aurora_align_beats_remaining <= 32'd0;
                    end else begin
                        aurora_align_beats_remaining <=
                            aurora_align_beats_remaining - 1'b1;
                    end
                end else begin
                    aurora_align_drop_frame_count <=
                        aurora_align_drop_frame_count + 1'b1;
                    aurora_align_overflow_count <=
                        aurora_align_overflow_count + 1'b1;
                    if (aurora_align_beats_remaining <= 32'd1) begin
                        aurora_align_state <= AURORA_ALIGN_SEARCH;
                        aurora_align_beats_remaining <= 32'd0;
                    end else begin
                        aurora_align_state <= AURORA_ALIGN_DROP;
                        aurora_align_beats_remaining <=
                            aurora_align_beats_remaining - 1'b1;
                    end
                end
            end

            AURORA_ALIGN_DROP: begin
                if (aurora_align_beats_remaining <= 32'd1) begin
                    aurora_align_state <= AURORA_ALIGN_SEARCH;
                    aurora_align_beats_remaining <= 32'd0;
                end else begin
                    aurora_align_beats_remaining <=
                        aurora_align_beats_remaining - 1'b1;
                end
            end

            default: begin
                aurora_align_state <= AURORA_ALIGN_SEARCH;
                aurora_align_beats_remaining <= 32'd0;
            end
            endcase
        end
    end

    fnic_axis_async_fifo_256 #(
        .ADDR_WIDTH(RAW_FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_raw_async_fifo (
        .s_clk          (aurora_clk),
        .s_rst          (raw_fifo_s_rst),
        .s_axis_tdata   (aurora_rx_tdata),
        .s_axis_tvalid  (raw_fifo_s_tvalid),
        .s_axis_tready  (raw_fifo_s_tready),
        .m_clk          (ddr_clk),
        .m_rst          (raw_fifo_m_rst),
        .m_axis_tdata   (raw_fifo_tdata),
        .m_axis_tvalid  (raw_fifo_tvalid),
        .m_axis_tready  (raw_fifo_tready),
        .wr_occupancy   (aurora_raw_fifo_wr_occupancy),
        .rd_occupancy   (aurora_raw_fifo_rd_occupancy)
    );

    
    fnic_aurora_rx_deframer_256 u_deframer (
        .clk               (ddr_clk),
        .rst               (ddr_rst),
        .enable            (bridge_ddr_enable),
        .s_axis_tdata      (raw_fifo_tdata),
        .s_axis_tvalid     (raw_fifo_tvalid),
        .s_axis_tready     (raw_fifo_tready),
        .m_axis_tdata      (deframe_tdata),
        .m_axis_tvalid     (deframe_tvalid),
        .m_axis_tready     (deframe_tready),
        .frame_count       (aurora_rx_frame_count),
        .beat_count        (aurora_rx_beat_count),
        .bad_magic_count   (aurora_rx_bad_magic_count),
        .bad_length_count  (aurora_rx_bad_length_count),
        .seq_jump_count    (aurora_rx_seq_jump_count),
        .overflow_count    (deframer_overflow_count),
        .drop_frame_count  (deframer_drop_frame_count),
        .last_header       (),
        .last_timestamp    (),
        .last_seq          (),
        .last_sid          (),
        .last_length       (),
        .frame_active      ()
    );

    fnic_evt_deepfifo_256 #(
        .AXI_ADDR_WIDTH      (AXI_ADDR_WIDTH),
        .AXI_ID_WIDTH        (AXI_ID_WIDTH),
        .DDR_PTR_WIDTH       (DDR_FIFO_PTR_WIDTH),
        .PRE_FIFO_ADDR_WIDTH (12),
        .OUT_FIFO_ADDR_WIDTH (12),
        .BURST_BEATS         (128),
        .DDR_BASE_ADDR       (32'h0000_0000)
    ) u_ddr_fifo (
        .clk                   (ddr_clk),
        .rst                   (ddr_rst),
        .enable                (bridge_ddr_enable),
        .s_axis_tdata          (ddr_fifo_s_tdata),
        .s_axis_tvalid         (ddr_fifo_s_tvalid),
        .s_axis_tready         (ddr_fifo_s_tready),
        .m_axis_tdata          (ddr_fifo_tdata),
        .m_axis_tvalid         (ddr_fifo_tvalid),
        .m_axis_tready         (ddr_fifo_tready),
        .m_axi_awid            (m_axi_awid),
        .m_axi_awaddr          (m_axi_awaddr),
        .m_axi_awlen           (m_axi_awlen),
        .m_axi_awsize          (m_axi_awsize),
        .m_axi_awburst         (m_axi_awburst),
        .m_axi_awvalid         (m_axi_awvalid),
        .m_axi_awready         (m_axi_awready),
        .m_axi_wdata           (m_axi_wdata),
        .m_axi_wstrb           (m_axi_wstrb),
        .m_axi_wlast           (m_axi_wlast),
        .m_axi_wvalid          (m_axi_wvalid),
        .m_axi_wready          (m_axi_wready),
        .m_axi_bid             (m_axi_bid),
        .m_axi_bresp           (m_axi_bresp),
        .m_axi_bvalid          (m_axi_bvalid),
        .m_axi_bready          (m_axi_bready),
        .m_axi_arid            (m_axi_arid),
        .m_axi_araddr          (m_axi_araddr),
        .m_axi_arlen           (m_axi_arlen),
        .m_axi_arsize          (m_axi_arsize),
        .m_axi_arburst         (m_axi_arburst),
        .m_axi_arvalid         (m_axi_arvalid),
        .m_axi_arready         (m_axi_arready),
        .m_axi_rid             (m_axi_rid),
        .m_axi_rdata           (m_axi_rdata),
        .m_axi_rresp           (m_axi_rresp),
        .m_axi_rlast           (m_axi_rlast),
        .m_axi_rvalid          (m_axi_rvalid),
        .m_axi_rready          (m_axi_rready),
        .bypass_beat_count     (ddr_fifo_bypass_beat_count),
        .ddr_write_beat_count  (ddr_fifo_ddr_write_beat_count),
        .ddr_read_beat_count   (ddr_fifo_ddr_read_beat_count),
        .ddr_burst_write_count (ddr_fifo_burst_write_count),
        .ddr_burst_read_count  (ddr_fifo_burst_read_count),
        .mode_switch_count     (ddr_fifo_mode_switch_count),
        .overflow_count        (ddr_fifo_core_overflow_count),
        .underflow_count       (ddr_fifo_underflow_count),
        .axi_wr_error_count    (ddr_fifo_axi_wr_error_count),
        .axi_rd_error_count    (ddr_fifo_axi_rd_error_count),
        .pre_fifo_level        (ddr_fifo_pre_level),
        .out_fifo_level        (ddr_fifo_out_level),
        .ddr_used_beats        (ddr_fifo_used_beats),
        .mode                  (ddr_fifo_mode)
    );

    always @(posedge ddr_clk) begin
        if (ddr_rst || !bridge_ddr_enable) begin
            ddr_gate_state <= DDR_GATE_IDLE;
            ddr_gate_beats_remaining <= 32'd0;
            ddr_gate_drop_frame_count_r <= 32'd0;
            ddr_gate_overflow_count_r <= 32'd0;
            ddr_gate_bad_length_count_r <= 32'd0;
        end else if (deframe_gate_fire) begin
            case (ddr_gate_state)
            DDR_GATE_IDLE: begin
                if (deframe_length_ok && ddr_gate_frame_space_ok) begin
                    if (deframe_packet_beats > 32'd1) begin
                        ddr_gate_state <= DDR_GATE_PASS;
                        ddr_gate_beats_remaining <= deframe_packet_beats - 1'b1;
                    end else begin
                        ddr_gate_state <= DDR_GATE_IDLE;
                        ddr_gate_beats_remaining <= 32'd0;
                    end
                end else begin
                    ddr_gate_drop_frame_count_r <=
                        ddr_gate_drop_frame_count_r + 1'b1;
                    if (!deframe_length_ok)
                        ddr_gate_bad_length_count_r <=
                            ddr_gate_bad_length_count_r + 1'b1;
                    else
                        ddr_gate_overflow_count_r <=
                            ddr_gate_overflow_count_r + 1'b1;

                    if (deframe_packet_beats > 32'd1) begin
                        ddr_gate_state <= DDR_GATE_DROP;
                        ddr_gate_beats_remaining <= deframe_packet_beats - 1'b1;
                    end else begin
                        ddr_gate_state <= DDR_GATE_IDLE;
                        ddr_gate_beats_remaining <= 32'd0;
                    end
                end
            end

            DDR_GATE_PASS: begin
                if (ddr_gate_beats_remaining <= 32'd1) begin
                    ddr_gate_state <= DDR_GATE_IDLE;
                    ddr_gate_beats_remaining <= 32'd0;
                end else begin
                    ddr_gate_beats_remaining <=
                        ddr_gate_beats_remaining - 1'b1;
                end
            end

            DDR_GATE_DROP: begin
                if (ddr_gate_beats_remaining <= 32'd1) begin
                    ddr_gate_state <= DDR_GATE_IDLE;
                    ddr_gate_beats_remaining <= 32'd0;
                end else begin
                    ddr_gate_beats_remaining <=
                        ddr_gate_beats_remaining - 1'b1;
                end
            end

            default: begin
                ddr_gate_state <= DDR_GATE_IDLE;
                ddr_gate_beats_remaining <= 32'd0;
            end
            endcase
        end
    end

    always @(posedge ddr_clk) begin
        if (ddr_rst || !bridge_ddr_enable) begin
            ddr_fifo_used_peak_beats_r <= 32'd0;
            ddr_fifo_wr_frame_count_r <= 32'd0;
            ddr_fifo_rd_frame_count_r <= 32'd0;
            ddr_fifo_axi_wr_stall_count_r <= 32'd0;
            ddr_fifo_axi_rd_stall_count_r <= 32'd0;
            ddr_fifo_wr_beats_remaining <= 32'd0;
            ddr_fifo_rd_beats_remaining <= 32'd0;
            ddr_fifo_wr_in_frame <= 1'b0;
            ddr_fifo_rd_in_frame <= 1'b0;
        end else begin
            if (ddr_fifo_used_beats > ddr_fifo_used_peak_beats_r)
                ddr_fifo_used_peak_beats_r <= ddr_fifo_used_beats;

            if ((m_axi_awvalid && !m_axi_awready) ||
                (m_axi_wvalid && !m_axi_wready))
                ddr_fifo_axi_wr_stall_count_r <=
                    ddr_fifo_axi_wr_stall_count_r + 1'b1;

            if ((m_axi_arvalid && !m_axi_arready) ||
                (m_axi_rvalid && !m_axi_rready))
                ddr_fifo_axi_rd_stall_count_r <=
                    ddr_fifo_axi_rd_stall_count_r + 1'b1;

            if (ddr_fifo_s_fire) begin
                if (!ddr_fifo_wr_in_frame) begin
                    ddr_fifo_wr_frame_count_r <=
                        ddr_fifo_wr_frame_count_r + 1'b1;
                    ddr_fifo_wr_beats_remaining <=
                        (deframe_packet_beats > 32'd1) ?
                        (deframe_packet_beats - 1'b1) : 32'd0;
                    ddr_fifo_wr_in_frame <= (deframe_packet_beats > 32'd1);
                end else if (ddr_fifo_wr_beats_remaining <= 32'd1) begin
                    ddr_fifo_wr_beats_remaining <= 32'd0;
                    ddr_fifo_wr_in_frame <= 1'b0;
                end else begin
                    ddr_fifo_wr_beats_remaining <=
                        ddr_fifo_wr_beats_remaining - 1'b1;
                end
            end

            if (ddr_fifo_fire) begin
                if (!ddr_fifo_rd_in_frame) begin
                    ddr_fifo_rd_frame_count_r <=
                        ddr_fifo_rd_frame_count_r + 1'b1;
                    ddr_fifo_rd_beats_remaining <=
                        (ddr_fifo_packet_beats > 32'd1) ?
                        (ddr_fifo_packet_beats - 1'b1) : 32'd0;
                    ddr_fifo_rd_in_frame <= (ddr_fifo_packet_beats > 32'd1);
                end else if (ddr_fifo_rd_beats_remaining <= 32'd1) begin
                    ddr_fifo_rd_beats_remaining <= 32'd0;
                    ddr_fifo_rd_in_frame <= 1'b0;
                end else begin
                    ddr_fifo_rd_beats_remaining <=
                        ddr_fifo_rd_beats_remaining - 1'b1;
                end
            end
        end
    end

    fnic_axis_async_fifo_256 #(
        .ADDR_WIDTH(OUT_FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_out_async_fifo (
        .s_clk          (ddr_clk),
        .s_rst          (ddr_rst || !bridge_ddr_enable),
        .s_axis_tdata   (ddr_fifo_tdata),
        .s_axis_tvalid  (ddr_fifo_tvalid),
        .s_axis_tready  (ddr_fifo_tready),
        .m_clk          (xdma_clk),
        .m_rst          (xdma_rst),
        .m_axis_tdata   (out_fifo_tdata),
        .m_axis_tvalid  (out_fifo_tvalid),
        .m_axis_tready  (out_fifo_tready),
        .wr_occupancy   (xdma_out_fifo_wr_occupancy),
        .rd_occupancy   (xdma_out_fifo_rd_occupancy)
    );

    fnic_xdma_rx_framer_256 u_xdma_framer (
        .clk                (xdma_clk),
        .rst                (xdma_rst),
        .enable             (xdma_enable),
        .s_axis_tdata       (out_fifo_tdata),
        .s_axis_tvalid      (out_fifo_tvalid),
        .s_axis_tready      (out_fifo_tready),
        .m_axis_tdata       (m_axis_tdata),
        .m_axis_tkeep       (m_axis_tkeep),
        .m_axis_tlast       (m_axis_tlast),
        .m_axis_tvalid      (m_axis_tvalid),
        .m_axis_tready      (m_axis_tready),
        .frame_count        (xdma_rx_frame_count),
        .beat_count         (xdma_rx_beat_count),
        .bad_magic_count    (xdma_rx_bad_magic_count),
        .bad_length_count   (xdma_rx_bad_length_count),
        .backpressure_count (xdma_rx_backpressure_count),
        .last_header        (),
        .last_seq           (),
        .last_sid           (),
        .last_length        ()
    );


    // ila_1 is configured as one 512-bit probe. Keep this packed bus exactly
    // 512 bits so Hardware Manager bit ranges stay stable.

    ila_1 u_ila_aurora_raw_fifo (
        .clk    (aurora_clk),
        .probe0 ({
                154'd0,                         // [511:358]
                debug_rx_use_ddr_fifo,          // [357]
                debug_user_lnk_up,              // [356]
                debug_rx_enable_bus,            // [355]
                debug_ddr_ui_clk_sync_rst,      // [354]
                debug_ddr_axi_aresetn,          // [353]
                debug_rx_restart_ddr,           // [352]
                debug_rx_enable_ddr,            // [351]
                ddr_init_done,                  // [350]
                ddr_enable,                     // [349]
                ddr_rst,                        // [348]
                bridge_ddr_enable,              // [347]
                bridge_aurora_enable,           // [346]
                aurora_rx_tvalid,               // [345]
                aurora_input_active,            // [344]
                aurora_align_state,             // [343:342]
                aurora_header_ok,               // [341]
                aurora_length_ok,               // [340]
                aurora_frame_fits_fifo,         // [339]
                aurora_header_accept,           // [338]
                raw_fifo_s_tvalid,              // [337]
                raw_fifo_s_tready,              // [336]
                raw_fifo_write_fire,            // [335]
                raw_fifo_overflow,              // [334]
                raw_fifo_tvalid,                // [333]
                raw_fifo_tready,                // [332]
                deframe_tvalid,                 // [331]
                deframe_tready,                 // [330]
                ddr_fifo_tvalid,                // [329]
                ddr_fifo_tready,                // [328]
                out_fifo_tvalid,                // [327]
                out_fifo_tready,                // [326]
                m_axi_awvalid,                  // [325]
                m_axi_awready,                  // [324]
                m_axi_wlast,                    // [323]
                m_axi_wvalid,                   // [322]
                m_axi_wready,                   // [321]
                m_axi_bvalid,                   // [320]
                m_axi_bready,                   // [319]
                m_axi_arvalid,                  // [318]
                m_axi_arready,                  // [317]
                m_axi_rlast,                    // [316]
                m_axi_rvalid,                   // [315]
                m_axi_rready,                   // [314]
                aurora_magic_type,              // [313:298]
                aurora_length,                  // [297:274]
                aurora_packet_beats[15:0],      // [273:258]
                aurora_raw_fifo_wr_occupancy,   // [257:242]
                aurora_raw_fifo_rd_occupancy,   // [241:226]
                xdma_out_fifo_wr_occupancy,     // [225:210]
                xdma_out_fifo_rd_occupancy,     // [209:194]
                ddr_fifo_used_beats,            // [193:162]
                ddr_fifo_free_beats,            // [161:130]
                ddr_fifo_wr_frame_count,        // [129:98]
                ddr_fifo_rd_frame_count,        // [97:66]
                ddr_fifo_drop_frame_count,      // [65:34]
                ddr_fifo_overflow_count,        // [33:2]
                aurora_align_overflow_count != 32'd0, // [1]
                aurora_align_drop_frame_count != 32'd0 // [0]
        })
    );

endmodule

`default_nettype wire
