`timescale 1ns / 1ps

module fnic_resp_builder_256(
    input  wire         clk,
    input  wire         rst,

    input  wire         resp_valid,
    output wire         resp_ready,
    input  wire [15:0]  resp_seq,
    input  wire [7:0]   resp_sid,
    input  wire [63:0]  resp_timestamp,
    input  wire [15:0]  resp_cmd_id,
    input  wire [15:0]  resp_status,
    input  wire [31:0]  resp_value0,
    input  wire [31:0]  resp_value1,
    input  wire [31:0]  resp_value2,

    output reg  [255:0] m_axis_tdata,
    output wire [31:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
    );

    localparam MAGIC_TYPE_RESP = 16'h5502;
    localparam RESP_BYTES = 24'd32;

    reg valid_r;

    wire [63:0] header_word;
    wire axis_fire;

    assign header_word = {MAGIC_TYPE_RESP, resp_seq, resp_sid, RESP_BYTES};
    assign axis_fire = m_axis_tvalid & m_axis_tready;

    assign resp_ready = ~valid_r | axis_fire;
    assign m_axis_tvalid = valid_r;
    assign m_axis_tkeep = valid_r ? 32'hffff_ffff : 32'd0;
    assign m_axis_tlast = valid_r;

    always @(posedge clk) begin
        if (rst) begin
            valid_r <= 1'b0;
            m_axis_tdata <= 256'd0;
        end else begin
            if (resp_ready && resp_valid) begin
                valid_r <= 1'b1;
                m_axis_tdata <= {
                    resp_value2,
                    resp_value1,
                    resp_value0,
                    resp_status,
                    resp_cmd_id,
                    resp_timestamp,
                    header_word
                };
            end else if (axis_fire) begin
                valid_r <= 1'b0;
            end
        end
    end

endmodule
