`timescale 1ns / 1ps
`default_nettype none

module m300_h2c_packet_splitter_128 #(
    parameter [15:0] MAGIC_TX_DATA = 16'h5504,
    parameter [23:0] MAX_PACKET_BYTES = 24'hfffff0
) (
    input  wire         clk,
    input  wire         rst,

    input  wire [127:0] s_axis_tdata,
    input  wire [15:0]  s_axis_tkeep,
    input  wire         s_axis_tlast,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
);

    localparam integer BYTES_PER_BEAT = 16;
    localparam integer PREFIX_BYTES = 16;

    reg [31:0]  beats_left;
    reg [127:0] m_tdata_r;
    reg [15:0]  m_tkeep_r;
    reg         m_tlast_r;
    reg         m_tvalid_r;

    wire [63:0] header = s_axis_tdata[63:0];
    wire [15:0] magic_type = header[63:48];
    wire [23:0] length = header[23:0];
    wire [31:0] length_ext = {8'd0, length};
    wire [31:0] packet_beats = (length_ext + BYTES_PER_BEAT - 1) >> 4;
    wire        expect_header = (beats_left == 32'd0);
    wire        length_ok = (length >= PREFIX_BYTES) &&
                            (length <= MAX_PACKET_BYTES) &&
                            (packet_beats != 32'd0) &&
                            (length[3:0] == 4'd0);
    wire        header_ok = (magic_type == MAGIC_TX_DATA) && length_ok;
    wire        output_slot_ready = !m_tvalid_r || m_axis_tready;
    wire        input_fire = s_axis_tvalid && s_axis_tready;
    wire        generated_tlast =
        expect_header ? (header_ok ? (packet_beats <= 32'd1) : 1'b1) :
                        (beats_left <= 32'd1);

    assign s_axis_tready = output_slot_ready;
    assign m_axis_tdata = m_tdata_r;
    assign m_axis_tkeep = m_tkeep_r;
    assign m_axis_tlast = m_tlast_r;
    assign m_axis_tvalid = m_tvalid_r;

    always @(posedge clk) begin
        if (rst) begin
            beats_left <= 32'd0;
            m_tdata_r <= 128'd0;
            m_tkeep_r <= 16'd0;
            m_tlast_r <= 1'b0;
            m_tvalid_r <= 1'b0;
        end else begin
            if (m_tvalid_r && m_axis_tready)
                m_tvalid_r <= 1'b0;

            if (input_fire) begin
                m_tdata_r <= s_axis_tdata;
                m_tkeep_r <= s_axis_tkeep;
                m_tlast_r <= generated_tlast;
                m_tvalid_r <= 1'b1;

                if (expect_header) begin
                    beats_left <= (header_ok && packet_beats > 32'd1) ?
                                  (packet_beats - 1'b1) : 32'd0;
                end else begin
                    beats_left <= (beats_left > 32'd1) ?
                                  (beats_left - 1'b1) : 32'd0;
                end
            end
        end
    end

endmodule

`default_nettype wire
