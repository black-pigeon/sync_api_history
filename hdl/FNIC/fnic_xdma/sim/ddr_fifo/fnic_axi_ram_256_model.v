`timescale 1ns/1ps

module fnic_axi_ram_256_model #(
    parameter ADDR_WIDTH = 32,
    parameter ID_WIDTH = 4,
    parameter DATA_WIDTH = 256,
    parameter MEM_ADDR_WIDTH = 16,
    parameter READ_LATENCY = 8,
    parameter READ_LATENCY_JITTER = 0,
    parameter AW_STALL_PERCENT = 0,
    parameter W_STALL_PERCENT = 0,
    parameter AR_STALL_PERCENT = 0,
    parameter R_STALL_PERCENT = 0
) (
    input  wire                    clk,
    input  wire                    rst,

    input  wire [ID_WIDTH-1:0]     s_axi_awid,
    input  wire [ADDR_WIDTH-1:0]   s_axi_awaddr,
    input  wire [7:0]              s_axi_awlen,
    input  wire [2:0]              s_axi_awsize,
    input  wire [1:0]              s_axi_awburst,
    input  wire                    s_axi_awvalid,
    output reg                     s_axi_awready,

    input  wire [DATA_WIDTH-1:0]   s_axi_wdata,
    input  wire [DATA_WIDTH/8-1:0] s_axi_wstrb,
    input  wire                    s_axi_wlast,
    input  wire                    s_axi_wvalid,
    output reg                     s_axi_wready,

    output reg  [ID_WIDTH-1:0]     s_axi_bid,
    output reg  [1:0]              s_axi_bresp,
    output reg                     s_axi_bvalid,
    input  wire                    s_axi_bready,

    input  wire [ID_WIDTH-1:0]     s_axi_arid,
    input  wire [ADDR_WIDTH-1:0]   s_axi_araddr,
    input  wire [7:0]              s_axi_arlen,
    input  wire [2:0]              s_axi_arsize,
    input  wire [1:0]              s_axi_arburst,
    input  wire                    s_axi_arvalid,
    output reg                     s_axi_arready,

    output reg  [ID_WIDTH-1:0]     s_axi_rid,
    output reg  [DATA_WIDTH-1:0]   s_axi_rdata,
    output reg  [1:0]              s_axi_rresp,
    output reg                     s_axi_rlast,
    output reg                     s_axi_rvalid,
    input  wire                    s_axi_rready
);

    localparam STRB_WIDTH = DATA_WIDTH / 8;
    localparam ADDR_LSB = 5;
    localparam RESP_OKAY = 2'b00;
    localparam RESP_SLVERR = 2'b10;

    reg [DATA_WIDTH-1:0] mem [0:(1 << MEM_ADDR_WIDTH)-1];

    reg                  wr_active = 1'b0;
    reg [ID_WIDTH-1:0]   wr_id = {ID_WIDTH{1'b0}};
    reg [ADDR_WIDTH-1:0] wr_addr = {ADDR_WIDTH{1'b0}};
    reg [7:0]            wr_left = 8'd0;
    reg                  wr_error = 1'b0;

    reg                  rd_active = 1'b0;
    reg [ID_WIDTH-1:0]   rd_id = {ID_WIDTH{1'b0}};
    reg [ADDR_WIDTH-1:0] rd_addr = {ADDR_WIDTH{1'b0}};
    reg [7:0]            rd_left = 8'd0;
    reg [7:0]            rd_delay = 8'd0;
    reg                  rd_error = 1'b0;

    integer byte_idx;
    reg [MEM_ADDR_WIDTH-1:0] word_addr;

    function stall_hit;
        input integer percent;
        integer sample;
        begin
            if (percent <= 0) begin
                stall_hit = 1'b0;
            end else if (percent >= 100) begin
                stall_hit = 1'b1;
            end else begin
                sample = $random;
                if (sample < 0)
                    sample = -sample;
                stall_hit = ((sample % 100) < percent);
            end
        end
    endfunction

    function [7:0] read_delay_value;
        integer sample;
        begin
            read_delay_value = READ_LATENCY[7:0];
            if (READ_LATENCY_JITTER > 0) begin
                sample = $random;
                if (sample < 0)
                    sample = -sample;
                read_delay_value = READ_LATENCY[7:0] + (sample % (READ_LATENCY_JITTER + 1));
            end
        end
    endfunction

    always @(posedge clk) begin
        if (rst) begin
            s_axi_awready <= 1'b0;
            s_axi_wready  <= 1'b0;
            s_axi_bid     <= {ID_WIDTH{1'b0}};
            s_axi_bresp   <= RESP_OKAY;
            s_axi_bvalid  <= 1'b0;
            s_axi_arready <= 1'b0;
            s_axi_rid     <= {ID_WIDTH{1'b0}};
            s_axi_rdata   <= {DATA_WIDTH{1'b0}};
            s_axi_rresp   <= RESP_OKAY;
            s_axi_rlast   <= 1'b0;
            s_axi_rvalid  <= 1'b0;
            wr_active     <= 1'b0;
            wr_id         <= {ID_WIDTH{1'b0}};
            wr_addr       <= {ADDR_WIDTH{1'b0}};
            wr_left       <= 8'd0;
            wr_error      <= 1'b0;
            rd_active     <= 1'b0;
            rd_id         <= {ID_WIDTH{1'b0}};
            rd_addr       <= {ADDR_WIDTH{1'b0}};
            rd_left       <= 8'd0;
            rd_delay      <= 8'd0;
            rd_error      <= 1'b0;
        end else begin
            s_axi_awready <= !wr_active && !s_axi_bvalid && !stall_hit(AW_STALL_PERCENT);
            s_axi_arready <= !rd_active && !s_axi_rvalid && !stall_hit(AR_STALL_PERCENT);
            s_axi_wready  <= wr_active && !stall_hit(W_STALL_PERCENT);

            if (s_axi_bvalid && s_axi_bready) begin
                s_axi_bvalid <= 1'b0;
            end

            if (s_axi_awvalid && s_axi_awready) begin
                wr_active <= 1'b1;
                wr_id     <= s_axi_awid;
                wr_addr   <= s_axi_awaddr;
                wr_left   <= s_axi_awlen;
                wr_error  <= (s_axi_awsize != ADDR_LSB[2:0]) ||
                             (s_axi_awburst != 2'b01);
            end

            if (s_axi_wvalid && s_axi_wready) begin
                word_addr = wr_addr[ADDR_LSB + MEM_ADDR_WIDTH - 1:ADDR_LSB];
                for (byte_idx = 0; byte_idx < STRB_WIDTH; byte_idx = byte_idx + 1) begin
                    if (s_axi_wstrb[byte_idx]) begin
                        mem[word_addr][byte_idx*8 +: 8] <= s_axi_wdata[byte_idx*8 +: 8];
                    end
                end

                wr_error <= wr_error || (s_axi_wlast != (wr_left == 8'd0));
                wr_addr  <= wr_addr + STRB_WIDTH;

                if (wr_left == 8'd0) begin
                    wr_active    <= 1'b0;
                    s_axi_bid    <= wr_id;
                    s_axi_bresp  <= (wr_error || !s_axi_wlast) ? RESP_SLVERR : RESP_OKAY;
                    s_axi_bvalid <= 1'b1;
                end else begin
                    wr_left <= wr_left - 1'b1;
                end
            end

            if (s_axi_arvalid && s_axi_arready) begin
                rd_active <= 1'b1;
                rd_id     <= s_axi_arid;
                rd_addr   <= s_axi_araddr;
                rd_left   <= s_axi_arlen;
                rd_delay  <= read_delay_value();
                rd_error  <= (s_axi_arsize != ADDR_LSB[2:0]) ||
                             (s_axi_arburst != 2'b01);
            end

            if (rd_active && !s_axi_rvalid && !stall_hit(R_STALL_PERCENT)) begin
                if (rd_delay != 8'd0) begin
                    rd_delay <= rd_delay - 1'b1;
                end else begin
                    word_addr = rd_addr[ADDR_LSB + MEM_ADDR_WIDTH - 1:ADDR_LSB];
                    s_axi_rid    <= rd_id;
                    s_axi_rdata  <= mem[word_addr];
                    s_axi_rresp  <= rd_error ? RESP_SLVERR : RESP_OKAY;
                    s_axi_rlast  <= (rd_left == 8'd0);
                    s_axi_rvalid <= 1'b1;
                end
            end

            if (s_axi_rvalid && s_axi_rready) begin
                s_axi_rvalid <= 1'b0;
                rd_addr      <= rd_addr + STRB_WIDTH;
                if (rd_left == 8'd0) begin
                    rd_active <= 1'b0;
                end else begin
                    rd_left  <= rd_left - 1'b1;
                    rd_delay <= read_delay_value();
                end
            end
        end
    end

endmodule
