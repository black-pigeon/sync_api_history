`default_nettype none
`timescale 1ns / 1ps

// Small asynchronous AXI4-Stream FIFO.
//
// Write side is intended for the NVMe user clock domain. Read side is intended
// for the bus clock domain. The FIFO stores one 128-bit AXIS beat plus tkeep
// and tlast: {tlast, tkeep[15:0], tdata[127:0]}.
module axis_fifo_async_small #(
    parameter integer DATA_WIDTH = 128,
    parameter integer KEEP_WIDTH = 16,
    parameter integer ADDR_WIDTH = 4
) (
    input  wire                    s_axis_aclk,
    input  wire                    s_axis_aresetn,
    input  wire                    s_axis_tvalid,
    output wire                    s_axis_tready,
    input  wire [DATA_WIDTH-1:0]   s_axis_tdata,
    input  wire [KEEP_WIDTH-1:0]   s_axis_tkeep,
    input  wire                    s_axis_tlast,

    input  wire                    m_axis_aclk,
    input  wire                    m_axis_aresetn,
    output wire                    m_axis_tvalid,
    input  wire                    m_axis_tready,
    output wire [DATA_WIDTH-1:0]   m_axis_tdata,
    output wire [KEEP_WIDTH-1:0]   m_axis_tkeep,
    output wire                    m_axis_tlast,

    output wire                    s_fifo_full,
    output wire                    m_fifo_empty
);

    localparam integer FIFO_DEPTH = (1 << ADDR_WIDTH);
    localparam integer PAYLOAD_WIDTH = DATA_WIDTH + KEEP_WIDTH + 1;

    (* ram_style = "distributed" *) reg [PAYLOAD_WIDTH-1:0] fifo_mem [0:FIFO_DEPTH-1];

    reg  [ADDR_WIDTH:0] s_wr_bin;
    reg  [ADDR_WIDTH:0] s_wr_gray;
    reg  [ADDR_WIDTH:0] s_rd_gray_d0;
    reg  [ADDR_WIDTH:0] s_rd_gray_d1;

    reg  [ADDR_WIDTH:0] m_rd_bin;
    reg  [ADDR_WIDTH:0] m_rd_gray;
    reg  [ADDR_WIDTH:0] m_wr_gray_d0;
    reg  [ADDR_WIDTH:0] m_wr_gray_d1;
    reg                 m_axis_tvalid_r;
    reg  [PAYLOAD_WIDTH-1:0] m_payload_r;

    wire [PAYLOAD_WIDTH-1:0] s_payload;
    wire [ADDR_WIDTH:0]      s_wr_bin_next;
    wire [ADDR_WIDTH:0]      s_wr_gray_next;
    wire [ADDR_WIDTH:0]      m_rd_bin_next;
    wire [ADDR_WIDTH:0]      m_rd_gray_next;
    wire                     s_axis_fire;
    wire                     m_load_next;

    function [ADDR_WIDTH:0] bin_to_gray;
        input [ADDR_WIDTH:0] bin_value;
        begin
            bin_to_gray = (bin_value >> 1) ^ bin_value;
        end
    endfunction

    assign s_payload = {s_axis_tlast, s_axis_tkeep, s_axis_tdata};

    assign s_wr_bin_next  = s_wr_bin + {{ADDR_WIDTH{1'b0}}, 1'b1};
    assign s_wr_gray_next = bin_to_gray(s_wr_bin_next);
    assign s_fifo_full    = (s_wr_gray_next ==
                            {~s_rd_gray_d1[ADDR_WIDTH:ADDR_WIDTH-1],
                              s_rd_gray_d1[ADDR_WIDTH-2:0]});
    assign s_axis_tready  = ~s_fifo_full;
    assign s_axis_fire    = s_axis_tvalid && s_axis_tready;

    assign m_fifo_empty   = (m_rd_gray == m_wr_gray_d1);
    assign m_load_next    = (~m_axis_tvalid_r || m_axis_tready) && ~m_fifo_empty;
    assign m_rd_bin_next  = m_rd_bin + {{ADDR_WIDTH{1'b0}}, 1'b1};
    assign m_rd_gray_next = bin_to_gray(m_rd_bin_next);

    assign m_axis_tvalid = m_axis_tvalid_r;
    assign m_axis_tdata  = m_payload_r[DATA_WIDTH-1:0];
    assign m_axis_tkeep  = m_payload_r[DATA_WIDTH + KEEP_WIDTH - 1:DATA_WIDTH];
    assign m_axis_tlast  = m_payload_r[PAYLOAD_WIDTH-1];

    always @(posedge s_axis_aclk) begin
        if (s_axis_aresetn == 1'b0) begin
            s_wr_bin     <= {ADDR_WIDTH+1{1'b0}};
            s_wr_gray    <= {ADDR_WIDTH+1{1'b0}};
            s_rd_gray_d0 <= {ADDR_WIDTH+1{1'b0}};
            s_rd_gray_d1 <= {ADDR_WIDTH+1{1'b0}};
        end else begin
            s_rd_gray_d0 <= m_rd_gray;
            s_rd_gray_d1 <= s_rd_gray_d0;

            if (s_axis_fire) begin
                fifo_mem[s_wr_bin[ADDR_WIDTH-1:0]] <= s_payload;
                s_wr_bin  <= s_wr_bin_next;
                s_wr_gray <= s_wr_gray_next;
            end
        end
    end

    always @(posedge m_axis_aclk) begin
        if (m_axis_aresetn == 1'b0) begin
            m_rd_bin        <= {ADDR_WIDTH+1{1'b0}};
            m_rd_gray       <= {ADDR_WIDTH+1{1'b0}};
            m_wr_gray_d0    <= {ADDR_WIDTH+1{1'b0}};
            m_wr_gray_d1    <= {ADDR_WIDTH+1{1'b0}};
            m_axis_tvalid_r <= 1'b0;
            m_payload_r     <= {PAYLOAD_WIDTH{1'b0}};
        end else begin
            m_wr_gray_d0 <= s_wr_gray;
            m_wr_gray_d1 <= m_wr_gray_d0;

            if (m_load_next) begin
                m_payload_r     <= fifo_mem[m_rd_bin[ADDR_WIDTH-1:0]];
                m_axis_tvalid_r <= 1'b1;
                m_rd_bin        <= m_rd_bin_next;
                m_rd_gray       <= m_rd_gray_next;
            end else if (m_axis_tready) begin
                m_axis_tvalid_r <= 1'b0;
            end
        end
    end

endmodule

`default_nettype wire
