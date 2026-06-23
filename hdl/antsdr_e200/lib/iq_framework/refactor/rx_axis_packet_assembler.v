`default_nettype none
`timescale 1 ns / 1 ps

module rx_axis_packet_assembler (
    input  wire        clk,
    input  wire        rst,
    input  wire        clear,
    input  wire [63:0] head_fifo_data,
    input  wire        head_fifo_empty,
    output wire        head_fifo_rd,
    input  wire [63:0] time_fifo_data,
    input  wire        time_fifo_empty,
    output wire        time_fifo_rd,
    input  wire [65:0] data_fifo_data,
    input  wire        data_fifo_empty,
    output wire        data_fifo_rd,
    output wire [63:0] m_tdata,
    output wire        m_tvalid,
    output wire        m_tlast,
    output wire        m_terror,
    input  wire        m_tready
);
    localparam [1:0] OUT_IDLE = 2'd0;
    localparam [1:0] OUT_HEAD = 2'd1;
    localparam [1:0] OUT_TIME = 2'd2;
    localparam [1:0] OUT_BODY = 2'd3;

    reg [1:0] state = OUT_IDLE;
    wire body_last = data_fifo_data[64];
    wire transfer = m_tvalid && m_tready;

    always @(posedge clk) begin
        if (rst || clear) begin
            state <= OUT_IDLE;
        end else begin
            case (state)
                OUT_IDLE: begin
                    if (!head_fifo_empty && !time_fifo_empty && !data_fifo_empty) begin
                        state <= OUT_HEAD;
                    end
                end
                OUT_HEAD: begin
                    if (transfer) begin
                        state <= OUT_TIME;
                    end
                end
                OUT_TIME: begin
                    if (transfer) begin
                        state <= OUT_BODY;
                    end
                end
                OUT_BODY: begin
                    if (transfer && body_last) begin
                        state <= OUT_IDLE;
                    end
                end
                default: begin
                    state <= OUT_IDLE;
                end
            endcase
        end
    end

    assign m_tvalid = (state == OUT_HEAD) ? !head_fifo_empty :
                      (state == OUT_TIME) ? !time_fifo_empty :
                      (state == OUT_BODY) ? !data_fifo_empty : 1'b0;

    assign m_tdata = (state == OUT_HEAD) ? head_fifo_data :
                     (state == OUT_TIME) ? time_fifo_data :
                     (state == OUT_BODY) ? data_fifo_data[63:0] : 64'd0;

    assign m_tlast = (state == OUT_BODY) && body_last;
    assign m_terror = (state == OUT_BODY) && data_fifo_data[65];

    assign head_fifo_rd = (state == OUT_HEAD) && transfer;
    assign time_fifo_rd = (state == OUT_TIME) && transfer;
    assign data_fifo_rd = (state == OUT_BODY) && transfer;
endmodule

`default_nettype wire
