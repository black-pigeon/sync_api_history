`timescale 1ns / 1ps
`default_nettype none
module xport_to_axidma(
    input   wire        clk     ,
    input   wire        rst     ,

    input   wire [31:0]     x2b_tdata,
    input   wire [3:0]      x2b_tkeep,
    input   wire            x2b_tlast,
    input   wire            x2b_tvalid,
    output  wire            x2b_tready,

    input   wire [31:0]     rxc_x2b_tdata,
    input   wire [3:0]      rxc_x2b_tkeep,
    input   wire            rxc_x2b_tlast,
    input   wire            rxc_x2b_tvalid,
    output  wire            rxc_x2b_tready,

    // xport to arm cpu
    output  wire [31:0]     x2c_tdata,
    output  wire [3:0]      x2c_tkeep,
    output  wire            x2c_tlast,
    input   wire            x2c_tready,
    output  wire            x2c_tvalid,

    output  wire [31:0]     rxc_x2c_tdata,
    output  wire [3:0]      rxc_x2c_tkeep,
    output  wire            rxc_x2c_tlast,
    output  wire            rxc_x2c_tvalid,
    input   wire            rxc_x2c_tready

    );

    //====================================================
    //paramter define
    //====================================================
    localparam  IDLE            = 4'b0001;
    localparam  POP_RXC         = 4'b0010;
    localparam  POP_RXC_DATA    = 4'b0100;
    localparam  POP_DATA        = 4'b1000;

    //====================================================
    //internal signals and registers
    //====================================================
    wire    rxc_x2c_buf_tvalid  ;
    wire    rxc_x2c_buf_tready  ;
    wire    x2c_buf_tvalid      ;
    wire    x2c_buf_tready      ;

    reg     [3:0]   state;
    reg     [3:0]   cnt_pop_rxc ;

	axi_fifo #(
		.WIDTH(32+4+1),.SIZE(7)
    ) axi_rxc_buffer_to_axidma (
		.clk(clk), .reset(rst), .clear(1'b0),
		.i_tdata({rxc_x2b_tlast, rxc_x2b_tkeep, rxc_x2b_tdata}),
		.i_tvalid(rxc_x2b_tvalid), .i_tready(rxc_x2b_tready),
		.o_tdata({rxc_x2c_tlast, rxc_x2c_tkeep, rxc_x2c_tdata}),
		.o_tvalid(rxc_x2c_buf_tvalid), .o_tready(rxc_x2c_buf_tready),
		.space(), .occupied()
	);

    axi_fifo #(
		.WIDTH(32+4+1),.SIZE(10)
    ) axi_buffer_to_axidma (
		.clk(clk), .reset(rst), .clear(1'b0),
		.i_tdata({x2b_tlast, x2b_tkeep, x2b_tdata}),
		.i_tvalid(x2b_tvalid), .i_tready(x2b_tready),
		.o_tdata({x2c_tlast, x2c_tkeep, x2c_tdata}),
		.o_tvalid(x2c_buf_tvalid), .o_tready(x2c_buf_tready),
		.space(), .occupied()
	);

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    if (x2c_buf_tvalid & rxc_x2c_buf_tvalid) begin
                        state <= POP_RXC;
                    end
                end

                POP_RXC : begin
                    if (rxc_x2c_buf_tready & rxc_x2c_buf_tvalid & (cnt_pop_rxc == 'd3)) begin
                        state <= POP_RXC_DATA;
                    end
                end

                POP_RXC_DATA : begin
                    if (rxc_x2c_buf_tready & rxc_x2c_buf_tvalid & rxc_x2c_tlast) begin
                        state <= POP_DATA;
                    end
                end

                POP_DATA : begin
                    if (x2c_buf_tready & x2c_buf_tvalid & x2c_tlast) begin
                        state <= IDLE;
                    end
                end

                default : state <= IDLE;
            endcase
        end
    end

    assign rxc_x2c_tvalid = ((state == POP_RXC) || (state == POP_RXC_DATA)) & rxc_x2c_buf_tvalid;
    assign rxc_x2c_buf_tready = ((state == POP_RXC) || (state == POP_RXC_DATA)) & rxc_x2c_tready;

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_pop_rxc <= 'd0;
        end else if (rxc_x2c_buf_tready & rxc_x2c_buf_tvalid & rxc_x2c_tlast) begin
            cnt_pop_rxc <= 'd0;
        end else if (rxc_x2c_buf_tready & rxc_x2c_buf_tvalid) begin
            cnt_pop_rxc <=  cnt_pop_rxc + 1'b1;
        end
    end

    assign x2c_tvalid = ((state == POP_DATA) || (state == POP_RXC_DATA)) & x2c_buf_tvalid;
    assign x2c_buf_tready = ((state == POP_DATA) || (state == POP_RXC_DATA)) & x2c_tready;

endmodule
`default_nettype wire