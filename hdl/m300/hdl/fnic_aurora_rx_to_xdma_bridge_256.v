`timescale 1ns / 1ps
`default_nettype none

module fnic_aurora_rx_to_xdma_bridge_256 #(
    parameter FIFO_ADDR_WIDTH = 10
) (
    input  wire         aurora_clk,
    input  wire         aurora_rst,
    input  wire         aurora_enable,
    input  wire         aurora_channel_up,
    input  wire [255:0] aurora_rx_tdata,
    input  wire         aurora_rx_tvalid,

    input  wire         xdma_clk,
    input  wire         xdma_rst,
    input  wire         xdma_enable,
    output wire [255:0] m_axis_tdata,
    output wire [31:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    output wire [15:0]  fifo_wr_occupancy,
    output wire [15:0]  fifo_rd_occupancy,
    output wire [31:0]  aurora_rx_frame_count,
    output wire [31:0]  aurora_rx_beat_count,
    output wire [31:0]  aurora_rx_bad_magic_count,
    output wire [31:0]  aurora_rx_bad_length_count,
    output wire [31:0]  aurora_rx_seq_jump_count,
    output wire [31:0]  aurora_rx_overflow_count,
    output wire [31:0]  aurora_rx_drop_frame_count,
    output wire [31:0]  xdma_rx_frame_count,
    output wire [31:0]  xdma_rx_beat_count,
    output wire [31:0]  xdma_rx_bad_magic_count,
    output wire [31:0]  xdma_rx_bad_length_count,
    output wire [31:0]  xdma_rx_backpressure_count
);

    wire [255:0] raw_fifo_tdata;
    wire         raw_fifo_tvalid;
    wire         raw_fifo_tready;
    wire         raw_fifo_s_tvalid;
    wire         raw_fifo_s_tready;
    wire [255:0] deframe_tdata;
    wire         deframe_tvalid;
    wire         deframe_tready;
    wire bridge_aurora_enable = aurora_enable && aurora_channel_up;
    wire [31:0] deframer_drop_frame_count;
    wire [31:0] deframer_overflow_count;
    (* keep = "true", mark_debug = "true" *)
    wire [511:0] aurora_debug_probe;

    localparam integer BYTES_PER_BEAT = 32;
    localparam integer PREFIX_BYTES = 16;
    localparam integer FIFO_DEPTH = (1 << FIFO_ADDR_WIDTH);
    localparam integer FIFO_GUARD_BEATS = 16;
    localparam [15:0]  AURORA_MAGIC_RX_DATA = 16'h5603;
    localparam [23:0]  MAX_PACKET_BYTES = 24'hfffff0;
    localparam [1:0]   AURORA_ALIGN_SEARCH = 2'd0;
    localparam [1:0]   AURORA_ALIGN_STREAM = 2'd1;
    localparam [1:0]   AURORA_ALIGN_DROP = 2'd2;

    reg [1:0]  aurora_align_state = AURORA_ALIGN_SEARCH;
    reg [31:0] aurora_align_beats_remaining = 32'd0;
    reg [31:0] aurora_align_drop_frame_count = 32'd0;
    reg [31:0] aurora_align_overflow_count = 32'd0;

    wire [63:0] aurora_header = aurora_rx_tdata[63:0];
    wire [15:0] aurora_magic_type = aurora_header[63:48];
    wire [23:0] aurora_length = aurora_header[23:0];
    wire [31:0] aurora_length_ext = {8'd0, aurora_length};
    wire [31:0] aurora_packet_beats =
        (aurora_length_ext + BYTES_PER_BEAT - 1) >> 5;
    wire aurora_length_ok = (aurora_length >= PREFIX_BYTES) &&
                            (aurora_length <= MAX_PACKET_BYTES) &&
                            (aurora_packet_beats != 32'd0);
    wire aurora_header_ok = (aurora_magic_type == AURORA_MAGIC_RX_DATA) &&
                            aurora_length_ok;
    wire aurora_input_active = bridge_aurora_enable && aurora_rx_tvalid;
    wire [31:0] fifo_space_beats =
        (FIFO_DEPTH > fifo_wr_occupancy) ?
        (FIFO_DEPTH - {16'd0, fifo_wr_occupancy}) : 32'd0;
    wire aurora_frame_fits_fifo =
        (aurora_packet_beats + FIFO_GUARD_BEATS) <= fifo_space_beats;
    wire aurora_header_accept = aurora_header_ok &&
                                aurora_frame_fits_fifo &&
                                raw_fifo_s_tready;

    // This bridge is the RX IQ consumer on FNIC.  It ignores all non-0x5603
    // Aurora traffic so control responses and flow/TX frames can share the
    // same physical link without entering the C2H1 data path.
    assign aurora_rx_drop_frame_count =
        deframer_drop_frame_count + aurora_align_drop_frame_count;
    assign aurora_rx_overflow_count =
        deframer_overflow_count + aurora_align_overflow_count;

    assign raw_fifo_s_tvalid =
        aurora_input_active &&
        (((aurora_align_state == AURORA_ALIGN_SEARCH) &&
          aurora_header_ok && aurora_frame_fits_fifo) ||
         (aurora_align_state == AURORA_ALIGN_STREAM));
    // assign aurora_debug_probe = {
    //     18'd0,                         // [511:494]
    //     aurora_align_overflow_count,   // [493:462]
    //     aurora_align_drop_frame_count, // [461:430]
    //     fifo_rd_occupancy,             // [429:414]
    //     fifo_wr_occupancy,             // [413:398]
    //     xdma_enable,                   // [397]
    //     xdma_rst,                      // [396]
    //     raw_fifo_tready,               // [395]
    //     raw_fifo_tvalid,               // [394]
    //     raw_fifo_s_tready,             // [393]
    //     raw_fifo_s_tvalid,             // [392]
    //     aurora_header_accept,          // [391]
    //     aurora_frame_fits_fifo,        // [390]
    //     aurora_channel_up,             // [389]
    //     aurora_enable,                 // [388]
    //     bridge_aurora_enable,          // [387]
    //     aurora_rx_tvalid,              // [386]
    //     aurora_input_active,           // [385]
    //     aurora_header_ok,              // [384]
    //     aurora_magic_type == AURORA_MAGIC_RX_DATA, // [383]
    //     aurora_length_ok,              // [382]
    //     aurora_align_state,            // [381:380]
    //     aurora_align_beats_remaining[31:0], // [379:348]
    //     aurora_magic_type,             // [347:332]
    //     aurora_length,                 // [331:308]
    //     aurora_packet_beats[15:0],     // [307:292]
    //     aurora_header,                 // [291:228]
    //     aurora_rx_tdata[227:0]         // [227:0]
    // };

    // The align FSM only commits a complete 0x5603 packet when the FIFO has
    // enough room.  If space disappears mid-packet, the rest of that packet
    // is dropped so the next header search starts on a clean boundary.
    always @(posedge aurora_clk) begin
        if (aurora_rst || !bridge_aurora_enable) begin
            aurora_align_state <= AURORA_ALIGN_SEARCH;
            aurora_align_beats_remaining <= 32'd0;
            aurora_align_drop_frame_count <= 32'd0;
            aurora_align_overflow_count <= 32'd0;
        end else if (aurora_input_active) begin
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
                end else if (aurora_header_ok && !aurora_frame_fits_fifo) begin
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

    // Raw 0x5603 Aurora frames cross into the XDMA bus clock before the
    // header is stripped and the host C2H framing is rebuilt.
    fnic_axis_async_fifo_256 #(
        .ADDR_WIDTH(FIFO_ADDR_WIDTH),
        .DATA_WIDTH(256)
    ) u_async_fifo (
        .s_clk          (aurora_clk),
        .s_rst          (aurora_rst),
        .s_axis_tdata   (aurora_rx_tdata),
        .s_axis_tvalid  (raw_fifo_s_tvalid),
        .s_axis_tready  (raw_fifo_s_tready),
        .m_clk          (xdma_clk),
        .m_rst          (xdma_rst),
        .m_axis_tdata   (raw_fifo_tdata),
        .m_axis_tvalid  (raw_fifo_tvalid),
        .m_axis_tready  (raw_fifo_tready),
        .wr_occupancy   (fifo_wr_occupancy),
        .rd_occupancy   (fifo_rd_occupancy)
    );

    (* dont_touch = "true" *)
    // ila_0 u_ila_aurora_raw_fifo (
    //     .clk    (aurora_clk),
    //     .probe0 (aurora_debug_probe)
    // );

    fnic_aurora_rx_deframer_256 u_deframer (
        .clk               (xdma_clk),
        .rst               (xdma_rst),
        .enable            (xdma_enable),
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

    fnic_xdma_rx_framer_256 u_xdma_framer (
        .clk                (xdma_clk),
        .rst                (xdma_rst),
        .enable             (xdma_enable),
        .s_axis_tdata       (deframe_tdata),
        .s_axis_tvalid      (deframe_tvalid),
        .s_axis_tready      (deframe_tready),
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

endmodule

`default_nettype wire
