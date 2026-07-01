`timescale 1 ns / 1 ps

module soft_fifo_2clk (
    input          rst,
    input          clkw,
    input          clkr,
    input          we,
    input  [64:0]  di,
    input          re,
    output [64:0]  dout,
    output         valid,
    output         full_flag,
    output         empty_flag,
    output         afull,
    output         aempty,
    output [9:0]   wrusedw,
    output [9:0]   rdusedw,
    output         wr_rst_done
);

    wire [71:0] fifo_din;
    wire [71:0] fifo_dout;
    wire [8:0]  fifo_wrusedw;
    wire [8:0]  fifo_rdusedw;
    reg         wr_rst_sync0 = 1'b1;
    reg         wr_rst_sync1 = 1'b1;

    assign fifo_din = {7'd0, di};
    assign dout = fifo_dout[64:0];
    assign valid = ~empty_flag;
    assign afull = (fifo_wrusedw >= 9'd500);
    assign aempty = (fifo_rdusedw <= 9'd8);
    assign wrusedw = {1'b0, fifo_wrusedw};
    assign rdusedw = {1'b0, fifo_rdusedw};
    assign wr_rst_done = ~wr_rst_sync1;

    always @(posedge clkw or posedge rst) begin
        if (rst) begin
            wr_rst_sync0 <= 1'b1;
            wr_rst_sync1 <= 1'b1;
        end else begin
            wr_rst_sync0 <= 1'b0;
            wr_rst_sync1 <= wr_rst_sync0;
        end
    end

    fifo_4k_2clk u_fifo (
        .rst(rst),
        .wr_clk(clkw),
        .rd_clk(clkr),
        .din(fifo_din),
        .wr_en(we),
        .rd_en(re),
        .dout(fifo_dout),
        .full(full_flag),
        .empty(empty_flag),
        .rd_data_count(fifo_rdusedw),
        .wr_data_count(fifo_wrusedw)
    );

endmodule
