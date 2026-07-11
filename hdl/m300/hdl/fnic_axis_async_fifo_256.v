`timescale 1ns / 1ps
`default_nettype none

module fnic_axis_async_fifo_256 #(
    parameter ADDR_WIDTH = 9,
    parameter DATA_WIDTH = 256
) (
    input  wire                  s_clk,
    input  wire                  s_rst,
    input  wire [DATA_WIDTH-1:0] s_axis_tdata,
    input  wire                  s_axis_tvalid,
    output wire                  s_axis_tready,

    input  wire                  m_clk,
    input  wire                  m_rst,
    output wire [DATA_WIDTH-1:0] m_axis_tdata,
    output wire                  m_axis_tvalid,
    input  wire                  m_axis_tready,

    output wire [15:0]           wr_occupancy,
    output wire [15:0]           rd_occupancy
);

    localparam integer FIFO_DEPTH = (1 << ADDR_WIDTH);
    localparam integer COUNT_WIDTH = ADDR_WIDTH + 1;
`ifdef FNIC_USE_BEHAV_ASYNC_FIFO

    // Simulation-only model. Synthesis uses the XPM FIFO below.
    reg [DATA_WIDTH-1:0] mem [0:FIFO_DEPTH-1];
    reg [ADDR_WIDTH:0] wr_ptr_bin = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] wr_ptr_gray = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] rd_ptr_bin = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] rd_ptr_gray = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] rd_ptr_gray_s1 = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] rd_ptr_gray_s2 = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] wr_ptr_gray_s1 = {COUNT_WIDTH{1'b0}};
    reg [ADDR_WIDTH:0] wr_ptr_gray_s2 = {COUNT_WIDTH{1'b0}};
    reg [DATA_WIDTH-1:0] rd_data = {DATA_WIDTH{1'b0}};
    reg rd_valid = 1'b0;

    wire full = (wr_ptr_gray == {~rd_ptr_gray_s2[ADDR_WIDTH:ADDR_WIDTH-1],
                                 rd_ptr_gray_s2[ADDR_WIDTH-2:0]});
    wire empty = (wr_ptr_gray_s2 == rd_ptr_gray);
    wire wr_fire = s_axis_tvalid && !full;
    wire [ADDR_WIDTH:0] wr_ptr_bin_next =
        wr_ptr_bin + {{ADDR_WIDTH{1'b0}}, wr_fire};
    wire [ADDR_WIDTH:0] wr_ptr_gray_next = (wr_ptr_bin_next >> 1) ^ wr_ptr_bin_next;
    wire [ADDR_WIDTH:0] rd_ptr_bin_next =
        rd_ptr_bin + {{ADDR_WIDTH{1'b0}}, (!empty && (!rd_valid || m_axis_tready))};
    wire [ADDR_WIDTH:0] rd_ptr_gray_next = (rd_ptr_bin_next >> 1) ^ rd_ptr_bin_next;
    wire [ADDR_WIDTH:0] rd_ptr_bin_sync = gray_to_bin(rd_ptr_gray_s2);
    wire [ADDR_WIDTH:0] wr_ptr_bin_sync = gray_to_bin(wr_ptr_gray_s2);
    wire [ADDR_WIDTH:0] wr_count = wr_ptr_bin - rd_ptr_bin_sync;
    wire [ADDR_WIDTH:0] rd_count = wr_ptr_bin_sync - rd_ptr_bin;

    assign s_axis_tready = !full;
    assign m_axis_tdata = rd_data;
    assign m_axis_tvalid = rd_valid;
    assign wr_occupancy = {{(16-COUNT_WIDTH){1'b0}}, wr_count};
    assign rd_occupancy = {{(16-COUNT_WIDTH){1'b0}}, rd_count};

    always @(posedge s_clk) begin
        if (s_rst) begin
            wr_ptr_bin <= {COUNT_WIDTH{1'b0}};
            wr_ptr_gray <= {COUNT_WIDTH{1'b0}};
            rd_ptr_gray_s1 <= {COUNT_WIDTH{1'b0}};
            rd_ptr_gray_s2 <= {COUNT_WIDTH{1'b0}};
        end else begin
            rd_ptr_gray_s1 <= rd_ptr_gray;
            rd_ptr_gray_s2 <= rd_ptr_gray_s1;
            if (wr_fire) begin
                mem[wr_ptr_bin[ADDR_WIDTH-1:0]] <= s_axis_tdata;
                wr_ptr_bin <= wr_ptr_bin_next;
                wr_ptr_gray <= wr_ptr_gray_next;
            end
        end
    end

    always @(posedge m_clk) begin
        if (m_rst) begin
            rd_ptr_bin <= {COUNT_WIDTH{1'b0}};
            rd_ptr_gray <= {COUNT_WIDTH{1'b0}};
            wr_ptr_gray_s1 <= {COUNT_WIDTH{1'b0}};
            wr_ptr_gray_s2 <= {COUNT_WIDTH{1'b0}};
            rd_data <= {DATA_WIDTH{1'b0}};
            rd_valid <= 1'b0;
        end else begin
            wr_ptr_gray_s1 <= wr_ptr_gray;
            wr_ptr_gray_s2 <= wr_ptr_gray_s1;
            if (!empty && (!rd_valid || m_axis_tready)) begin
                rd_data <= mem[rd_ptr_bin[ADDR_WIDTH-1:0]];
                rd_ptr_bin <= rd_ptr_bin_next;
                rd_ptr_gray <= rd_ptr_gray_next;
                rd_valid <= 1'b1;
            end else if (rd_valid && m_axis_tready) begin
                rd_valid <= 1'b0;
            end
        end
    end

    function [ADDR_WIDTH:0] gray_to_bin;
        input [ADDR_WIDTH:0] gray;
        integer i;
        begin
            gray_to_bin[ADDR_WIDTH] = gray[ADDR_WIDTH];
            for (i = ADDR_WIDTH - 1; i >= 0; i = i - 1)
                gray_to_bin[i] = gray_to_bin[i + 1] ^ gray[i];
        end
    endfunction

`else

    wire                  fifo_full;
    wire                  fifo_empty;
    wire                  wr_rst_busy;
    wire                  rd_rst_busy;
    wire [ADDR_WIDTH-1:0] wr_data_count;
    wire [ADDR_WIDTH-1:0] rd_data_count;
    wire                  rd_en;
    wire                  fifo_rst;

    assign s_axis_tready = !fifo_full && !wr_rst_busy;
    assign m_axis_tvalid = !fifo_empty && !rd_rst_busy;
    assign rd_en = m_axis_tready && m_axis_tvalid;
    assign fifo_rst = s_rst || m_rst;
    assign wr_occupancy = {{(16-ADDR_WIDTH){1'b0}}, wr_data_count};
    assign rd_occupancy = {{(16-ADDR_WIDTH){1'b0}}, rd_data_count};

    xpm_fifo_async #(
        .FIFO_MEMORY_TYPE("block"),
        .ECC_MODE("no_ecc"),
        .RELATED_CLOCKS(0),
        .FIFO_WRITE_DEPTH(FIFO_DEPTH),
        .WRITE_DATA_WIDTH(DATA_WIDTH),
        .WR_DATA_COUNT_WIDTH(ADDR_WIDTH),
        .PROG_FULL_THRESH(FIFO_DEPTH - 8),
        .FULL_RESET_VALUE(0),
        .USE_ADV_FEATURES("0707"),
        .READ_MODE("fwft"),
        .FIFO_READ_LATENCY(0),
        .READ_DATA_WIDTH(DATA_WIDTH),
        .RD_DATA_COUNT_WIDTH(ADDR_WIDTH),
        .PROG_EMPTY_THRESH(8),
        .DOUT_RESET_VALUE("0"),
        .CDC_SYNC_STAGES(2),
        .WAKEUP_TIME(0)
    ) u_xpm_fifo_async (
        .sleep(1'b0),
        .rst(fifo_rst),
        .wr_clk(s_clk),
        .wr_en(s_axis_tvalid && s_axis_tready),
        .din(s_axis_tdata),
        .full(fifo_full),
        .prog_full(),
        .wr_data_count(wr_data_count),
        .overflow(),
        .wr_rst_busy(wr_rst_busy),
        .almost_full(),
        .wr_ack(),
        .rd_clk(m_clk),
        .rd_en(rd_en),
        .dout(m_axis_tdata),
        .empty(fifo_empty),
        .prog_empty(),
        .rd_data_count(rd_data_count),
        .underflow(),
        .rd_rst_busy(rd_rst_busy),
        .almost_empty(),
        .data_valid(),
        .injectsbiterr(1'b0),
        .injectdbiterr(1'b0),
        .sbiterr(),
        .dbiterr()
    );

`endif

endmodule

`default_nettype wire
