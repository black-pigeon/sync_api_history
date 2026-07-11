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

    output reg  [127:0] m_axis_tdata,
    output wire [15:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready
    );

    localparam MAGIC_TYPE_RESP = 16'h5502;
    localparam RESP_BYTES = 24'd32;

    localparam [1:0] S_IDLE  = 2'd0;
    localparam [1:0] S_WORD0 = 2'd1;
    localparam [1:0] S_WORD1 = 2'd2;

    reg [1:0] state;
    reg [127:0] resp_word1;

    wire [63:0] header_word;
    wire axis_fire;

    assign header_word = {MAGIC_TYPE_RESP, resp_seq, resp_sid, RESP_BYTES};
    assign axis_fire = m_axis_tvalid & m_axis_tready;

    assign resp_ready = (state == S_IDLE);
    assign m_axis_tvalid = (state != S_IDLE);
    assign m_axis_tkeep = m_axis_tvalid ? 16'hffff : 16'd0;
    assign m_axis_tlast = (state == S_WORD1);

    always @(posedge clk) begin
        if (rst) begin
            state <= S_IDLE;
            m_axis_tdata <= 128'd0;
            resp_word1 <= 128'd0;
        end else begin
            if (resp_ready && resp_valid) begin
                state <= S_WORD0;
                m_axis_tdata <= {
                    resp_timestamp,
                    header_word
                };
                resp_word1 <= {
                    resp_value2,
                    resp_value1,
                    resp_value0,
                    resp_status,
                    resp_cmd_id
                };
            end else if (axis_fire) begin
                if (state == S_WORD0) begin
                    state <= S_WORD1;
                    m_axis_tdata <= resp_word1;
                end else begin
                    state <= S_IDLE;
                    m_axis_tdata <= 128'd0;
                end
            end
        end
    end

endmodule
