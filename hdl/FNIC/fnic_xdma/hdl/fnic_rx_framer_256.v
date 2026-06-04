`timescale 1ns / 1ps

module fnic_rx_framer_256(
    input  wire         clk,
    input  wire         rst,
    input  wire         user_lnk_up,
    input  wire         cfg_enable,
    input  wire         cfg_restart,
    input  wire [23:0]  cfg_packet_bytes,
    input  wire [7:0]   cfg_sid,
    input  wire [63:0]  cfg_timestamp,

    output wire [255:0] m_axis_tdata,
    output wire [31:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
    );

    localparam S_IDLE = 2'd0;
    localparam S_DATA = 2'd1;
    localparam S_GAP  = 2'd2;

    localparam GAP_TIME = 5;
    localparam BYTES_PER_BEAT = 32;
    localparam HEADER_BYTES = 8;
    localparam TIMESTAMP_BYTES = 8;
    localparam MAGIC_TYPE_RX_DATA = 16'h5503;
    localparam DEFAULT_PACKET_BYTES = 24'd17024;

    reg [1:0] state;
    reg [31:0] beat_cnt;
    reg [31:0] cnt_gap;
    reg [15:0] seq;
    reg [23:0] packet_length;
    reg [7:0]  packet_sid;
    reg [63:0] packet_timestamp;

    wire axis_fire;
    wire last_fire;
    wire [23:0] start_packet_length;
    wire [31:0] packet_beats;
    wire [31:0] last_beat;
    wire [5:0] last_bytes;
    wire [31:0] packet_byte_base;
    wire [31:0] payload_byte_base;
    wire [63:0] packet_header;
    wire [255:0] packet_tdata;
    wire [31:0] packet_length_ext;

    assign start_packet_length = (cfg_packet_bytes >= 24'd16) ?
                                 cfg_packet_bytes : DEFAULT_PACKET_BYTES;
    assign packet_length_ext = {8'd0, packet_length};
    assign packet_beats = (packet_length_ext + BYTES_PER_BEAT - 1) >> 5;
    assign last_beat = packet_beats - 1'b1;
    assign last_bytes = (packet_length[4:0] == 5'd0) ? 6'd32 :
                        {1'b0, packet_length[4:0]};

    assign m_axis_tvalid = (state == S_DATA);
    assign axis_fire = m_axis_tvalid & m_axis_tready;
    assign last_fire = axis_fire & (beat_cnt == last_beat);

    assign packet_header = {MAGIC_TYPE_RX_DATA, seq, packet_sid, packet_length};
    assign packet_byte_base = beat_cnt << 5;
    assign payload_byte_base = packet_byte_base - HEADER_BYTES - TIMESTAMP_BYTES;
    assign packet_tdata = (beat_cnt == 32'd0) ?
                          {32'd12, 32'd8, 32'd4, 32'd0,
                           packet_timestamp, packet_header} :
                          {payload_byte_base + 32'd28, payload_byte_base + 32'd24,
                           payload_byte_base + 32'd20, payload_byte_base + 32'd16,
                           payload_byte_base + 32'd12, payload_byte_base + 32'd8,
                           payload_byte_base + 32'd4, payload_byte_base};

    assign m_axis_tdata = packet_tdata;
    assign m_axis_tkeep = m_axis_tvalid ?
                          ((beat_cnt == last_beat) ? keep_mask(last_bytes) : 32'hffff_ffff) :
                          32'd0;
    assign m_axis_tlast = m_axis_tvalid & (beat_cnt == last_beat);

    function [31:0] keep_mask;
        input [5:0] valid_bytes;
        begin
            case (valid_bytes)
            6'd1:  keep_mask = 32'h0000_0001;
            6'd2:  keep_mask = 32'h0000_0003;
            6'd3:  keep_mask = 32'h0000_0007;
            6'd4:  keep_mask = 32'h0000_000f;
            6'd5:  keep_mask = 32'h0000_001f;
            6'd6:  keep_mask = 32'h0000_003f;
            6'd7:  keep_mask = 32'h0000_007f;
            6'd8:  keep_mask = 32'h0000_00ff;
            6'd9:  keep_mask = 32'h0000_01ff;
            6'd10: keep_mask = 32'h0000_03ff;
            6'd11: keep_mask = 32'h0000_07ff;
            6'd12: keep_mask = 32'h0000_0fff;
            6'd13: keep_mask = 32'h0000_1fff;
            6'd14: keep_mask = 32'h0000_3fff;
            6'd15: keep_mask = 32'h0000_7fff;
            6'd16: keep_mask = 32'h0000_ffff;
            6'd17: keep_mask = 32'h0001_ffff;
            6'd18: keep_mask = 32'h0003_ffff;
            6'd19: keep_mask = 32'h0007_ffff;
            6'd20: keep_mask = 32'h000f_ffff;
            6'd21: keep_mask = 32'h001f_ffff;
            6'd22: keep_mask = 32'h003f_ffff;
            6'd23: keep_mask = 32'h007f_ffff;
            6'd24: keep_mask = 32'h00ff_ffff;
            6'd25: keep_mask = 32'h01ff_ffff;
            6'd26: keep_mask = 32'h03ff_ffff;
            6'd27: keep_mask = 32'h07ff_ffff;
            6'd28: keep_mask = 32'h0fff_ffff;
            6'd29: keep_mask = 32'h1fff_ffff;
            6'd30: keep_mask = 32'h3fff_ffff;
            6'd31: keep_mask = 32'h7fff_ffff;
            default: keep_mask = 32'hffff_ffff;
            endcase
        end
    endfunction

    always @(posedge clk) begin
        if (rst) begin
            state <= S_IDLE;
            packet_length <= DEFAULT_PACKET_BYTES;
            packet_sid <= 8'd0;
            packet_timestamp <= 64'd0;
        end else if (cfg_restart) begin
            state <= S_IDLE;
            packet_length <= start_packet_length;
            packet_sid <= cfg_sid;
            packet_timestamp <= cfg_timestamp;
        end else begin
            case (state)
            S_IDLE: begin
                if (cfg_enable && user_lnk_up) begin
                    packet_length <= start_packet_length;
                    packet_sid <= cfg_sid;
                    packet_timestamp <= cfg_timestamp;
                    state <= S_DATA;
                end
            end

            S_DATA: begin
                if (last_fire) begin
                    if (cfg_enable && user_lnk_up)
                        state <= S_GAP;
                    else
                        state <= S_IDLE;
                end
            end

            S_GAP: begin
                if (!cfg_enable || !user_lnk_up) begin
                    state <= S_IDLE;
                end else if (cnt_gap == GAP_TIME - 1'b1) begin
                    packet_length <= start_packet_length;
                    packet_sid <= cfg_sid;
                    packet_timestamp <= cfg_timestamp;
                    state <= S_DATA;
                end
            end

            default: begin
                state <= S_IDLE;
            end
            endcase
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            beat_cnt <= 32'd0;
        end else if (cfg_restart) begin
            beat_cnt <= 32'd0;
        end else if (last_fire) begin
            beat_cnt <= 32'd0;
        end else if (axis_fire) begin
            beat_cnt <= beat_cnt + 1'b1;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            seq <= 16'd0;
        end else if (cfg_restart) begin
            seq <= 16'd0;
        end else if (last_fire) begin
            seq <= seq + 1'b1;
        end
    end

    always @(posedge clk) begin
        if (rst) begin
            cnt_gap <= 32'd0;
        end else if (cfg_restart) begin
            cnt_gap <= 32'd0;
        end else if (state != S_GAP) begin
            cnt_gap <= 32'd0;
        end else if (cnt_gap == GAP_TIME - 1'b1) begin
            cnt_gap <= 32'd0;
        end else begin
            cnt_gap <= cnt_gap + 1'b1;
        end
    end



    // ila_0 u_ila_0 (
    //     .clk(clk), // input wire clk


    //     .probe0({

    //         cfg_enable,
    //         cfg_restart,
    //         cfg_packet_bytes,
    //         cfg_sid,

    //         state,
    //         user_lnk_up,
    //         m_axis_tdata,
    //         m_axis_tlast,
    //         m_axis_tvalid,
    //         m_axis_tready,
    //         seq

    //     }) // input wire [511:0] probe0
    // );

endmodule
