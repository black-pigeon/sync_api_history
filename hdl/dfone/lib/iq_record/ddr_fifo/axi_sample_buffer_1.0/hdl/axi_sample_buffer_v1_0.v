
`timescale 1 ns / 1 ps

	module axi_sample_buffer_v1_0 #
	(
		// Users to add parameters here

		// User parameters ends
		// Do not modify the parameters beyond this line


		// Parameters of Axi Slave Bus Interface S00_AXI
		// parameter integer C_S00_AXI_DATA_WIDTH	= 32,
		// parameter integer C_S00_AXI_ADDR_WIDTH	= 6,

		// Parameters of Axi Master Bus Interface M00_AXI
    parameter                           C_M00_AXI_TARGET_SLAVE_BASE_ADDR= 32'h40000000         ,
    parameter                           C_M00_AXI_BURST_LEN         = 16                   ,
    parameter                           C_M00_AXI_ID_WIDTH          = 1                    ,
    parameter                           C_M00_AXI_ADDR_WIDTH        = 32                   ,
    parameter                           C_M00_AXI_DATA_WIDTH        = 32                   ,
    parameter                           C_M00_AXI_AWUSER_WIDTH      = 0                    ,
    parameter                           C_M00_AXI_ARUSER_WIDTH      = 0                    ,
    parameter                           C_M00_AXI_WUSER_WIDTH       = 0                    ,
    parameter                           C_M00_AXI_RUSER_WIDTH       = 0                    ,
    parameter                           C_M00_AXI_BUSER_WIDTH       = 0                    
	)
	(
				// Users to add ports here
		input 	wire 	[31:0]	capture_len		,
		input 	wire 	[31:0]	dma_block_size	,
		input 	wire 			capture_start	,
		output 	wire 			dma_is_ready 	,
		output 	wire 	[31:0]	transfered_len	,

		// Users to add ports here
		input   wire            	radio_clk           ,
		input   wire            	radio_rst           ,
		input   wire            	sample_valid        ,
		input   wire    [15:0]  	sample_i            ,
		input   wire    [15:0]  	sample_q            ,





		input 	wire 				dma_clk 	,	
		input 	wire 				dma_rst_n 	,
		input 	wire 				dma_tready 	,
		output 	wire 				dma_tvalid	,
		output 	wire 	[31:0]		dma_tdata	,
		output 	wire 	[3:0]		dma_tkeep	,
		output 	wire 				dma_tlast	,

		// User ports ends
		// Do not modify the ports beyond this line


		// Ports of Axi Slave Bus Interface S00_AXI
		// input wire  s00_axi_aclk,
		// input wire  s00_axi_aresetn,
		// input wire [C_S00_AXI_ADDR_WIDTH-1 : 0] s00_axi_awaddr,
		// input wire [2 : 0] s00_axi_awprot,
		// input wire  s00_axi_awvalid,
		// output wire  s00_axi_awready,
		// input wire [C_S00_AXI_DATA_WIDTH-1 : 0] s00_axi_wdata,
		// input wire [(C_S00_AXI_DATA_WIDTH/8)-1 : 0] s00_axi_wstrb,
		// input wire  s00_axi_wvalid,
		// output wire  s00_axi_wready,
		// output wire [1 : 0] s00_axi_bresp,
		// output wire  s00_axi_bvalid,
		// input wire  s00_axi_bready,
		// input wire [C_S00_AXI_ADDR_WIDTH-1 : 0] s00_axi_araddr,
		// input wire [2 : 0] s00_axi_arprot,
		// input wire  s00_axi_arvalid,
		// output wire  s00_axi_arready,
		// output wire [C_S00_AXI_DATA_WIDTH-1 : 0] s00_axi_rdata,
		// output wire [1 : 0] s00_axi_rresp,
		// output wire  s00_axi_rvalid,
		// input wire  s00_axi_rready,

		// Ports of Axi Master Bus Interface M00_AXI
		input wire  m00_axi_aclk,
		input wire  m00_axi_aresetn,
		output wire [C_M00_AXI_ID_WIDTH-1 : 0] m00_axi_awid,
		output wire [C_M00_AXI_ADDR_WIDTH-1 : 0] m00_axi_awaddr,
		output wire [7 : 0] m00_axi_awlen,
		output wire [2 : 0] m00_axi_awsize,
		output wire [1 : 0] m00_axi_awburst,
		output wire  m00_axi_awlock,
		output wire [3 : 0] m00_axi_awcache,
		output wire [2 : 0] m00_axi_awprot,
		output wire [3 : 0] m00_axi_awqos,
		output wire [C_M00_AXI_AWUSER_WIDTH-1 : 0] m00_axi_awuser,
		output wire  m00_axi_awvalid,
		input wire  m00_axi_awready,
		output wire [C_M00_AXI_DATA_WIDTH-1 : 0] m00_axi_wdata,
		output wire [C_M00_AXI_DATA_WIDTH/8-1 : 0] m00_axi_wstrb,
		output wire  m00_axi_wlast,
		output wire [C_M00_AXI_WUSER_WIDTH-1 : 0] m00_axi_wuser,
		output wire  m00_axi_wvalid,
		input wire  m00_axi_wready,
		input wire [C_M00_AXI_ID_WIDTH-1 : 0] m00_axi_bid,
		input wire [1 : 0] m00_axi_bresp,
		input wire [C_M00_AXI_BUSER_WIDTH-1 : 0] m00_axi_buser,
		input wire  m00_axi_bvalid,
		output wire  m00_axi_bready,
		output wire [C_M00_AXI_ID_WIDTH-1 : 0] m00_axi_arid,
		output wire [C_M00_AXI_ADDR_WIDTH-1 : 0] m00_axi_araddr,
		output wire [7 : 0] m00_axi_arlen,
		output wire [2 : 0] m00_axi_arsize,
		output wire [1 : 0] m00_axi_arburst,
		output wire  m00_axi_arlock,
		output wire [3 : 0] m00_axi_arcache,
		output wire [2 : 0] m00_axi_arprot,
		output wire [3 : 0] m00_axi_arqos,
		output wire [C_M00_AXI_ARUSER_WIDTH-1 : 0] m00_axi_aruser,
		output wire  m00_axi_arvalid,
		input wire  m00_axi_arready,
		input wire [C_M00_AXI_ID_WIDTH-1 : 0] m00_axi_rid,
		input wire [C_M00_AXI_DATA_WIDTH-1 : 0] m00_axi_rdata,
		input wire [1 : 0] m00_axi_rresp,
		input wire  m00_axi_rlast,
		input wire [C_M00_AXI_RUSER_WIDTH-1 : 0] m00_axi_ruser,
		input wire  m00_axi_rvalid,
		output wire  m00_axi_rready
	);


	reg                 ready_to_fifo   ;
	wire 				to_ram_valid	;
	wire                tx_to_ram_tready;
	wire	[31:0]		to_ram_data		;
	reg     [31:0]      cnt_sample_in   ;
	wire 	[31:0]		sample_len 		; // the length of the samples to capture
	reg 				capture_req 	;
	wire                dram_is_empty   ;
	wire 				dram_is_ready	;
	assign sample_len = capture_len >> 2;
	assign to_ram_data = {sample_q,sample_i};
	assign to_ram_valid = ready_to_fifo & sample_valid;
    assign dma_is_ready=dram_is_ready;
	always @(posedge radio_clk ) begin
        if (radio_rst==1'b1) begin
            capture_req <= 1'b0;
        end else if (ready_to_fifo==1'b1) begin
            capture_req <= 1'b0;
        end else if(capture_start)begin
            capture_req <= 1'b1;
        end
    end


    always @(posedge radio_clk ) begin
        if (radio_rst==1'b1) begin
            ready_to_fifo <= 1'b0;
        end else if (ready_to_fifo & sample_valid & cnt_sample_in == sample_len-1'b1) begin
            ready_to_fifo <= 'd0;
        end else if((tx_to_ram_tready==1'b1)&&capture_req)begin
            ready_to_fifo <=  1'b1;
        end
    end

    always @(posedge radio_clk ) begin
        if (radio_rst==1'b1) begin
            cnt_sample_in <= 'd0;
        end else if (ready_to_fifo & sample_valid & cnt_sample_in == sample_len-1'b1) begin
            cnt_sample_in <= 'd0;
        end else if(ready_to_fifo & sample_valid) begin
            cnt_sample_in <=  cnt_sample_in + 1'b1;
        end
    end


	// wire [255:0] probe0;
	// assign probe0={
	// 	radio_rst,
	// 	sample_valid,
	// 	ready_to_fifo,
	// 	to_ram_valid,
	// 	to_ram_data,
	// 	cnt_sample_in,
	// 	capture_len,
	// 	dma_block_size,
	// 	sample_len,
	// 	transfered_len,
	// 	capture_start,
	// 	capture_req,
		
	// 	dram_is_ready,
	// 	dram_is_empty


	// };

	// ila_sample_buffer u_ila_sample_buffertop (
	// 	.clk(radio_clk), // input wire clk


	// 	.probe0(probe0) // input wire [255:0] probe0
	// );


// Instantiation of Axi Bus Interface M00_AXI
	axi_sample_buffer_v1_0_M00_AXI # ( 
		.C_M_TARGET_SLAVE_BASE_ADDR(C_M00_AXI_TARGET_SLAVE_BASE_ADDR),
		.C_M_AXI_BURST_LEN(C_M00_AXI_BURST_LEN),
		.C_M_AXI_ID_WIDTH(C_M00_AXI_ID_WIDTH),
		.C_M_AXI_ADDR_WIDTH(C_M00_AXI_ADDR_WIDTH),
		.C_M_AXI_DATA_WIDTH(C_M00_AXI_DATA_WIDTH),
		.C_M_AXI_AWUSER_WIDTH(C_M00_AXI_AWUSER_WIDTH),
		.C_M_AXI_ARUSER_WIDTH(C_M00_AXI_ARUSER_WIDTH),
		.C_M_AXI_WUSER_WIDTH(C_M00_AXI_WUSER_WIDTH),
		.C_M_AXI_RUSER_WIDTH(C_M00_AXI_RUSER_WIDTH),
		.C_M_AXI_BUSER_WIDTH(C_M00_AXI_BUSER_WIDTH)
	) axi_sample_buffer_v1_0_M00_AXI_inst (
		.radio_clk(radio_clk),
		.radio_rst(radio_rst),
		.tx_to_ram_tdata(to_ram_data),
		.tx_to_ram_tvalid(to_ram_valid),
		.tx_to_ram_tready(tx_to_ram_tready),
		.dma_clk(dma_clk),	
		.dma_tready(dma_tready),
		.dma_tvalid(dma_tvalid),
		.dma_tdata(dma_tdata),
		.dma_tkeep(dma_tkeep),
		.dma_tlast(dma_tlast),
		
		.dram_is_empty(dram_is_empty),
		.dram_is_ready(dram_is_ready),

		.dma_block_size(dma_block_size),
		.transfered_len(transfered_len),
		.cyclic_length(capture_len),
		.cyclic_update(capture_req),
		.cyclic_mode_en(1'b1),

		.M_AXI_ACLK(m00_axi_aclk),
		.M_AXI_ARESETN(m00_axi_aresetn),
		.M_AXI_AWID(m00_axi_awid),
		.M_AXI_AWADDR(m00_axi_awaddr),
		.M_AXI_AWLEN(m00_axi_awlen),
		.M_AXI_AWSIZE(m00_axi_awsize),
		.M_AXI_AWBURST(m00_axi_awburst),
		.M_AXI_AWLOCK(m00_axi_awlock),
		.M_AXI_AWCACHE(m00_axi_awcache),
		.M_AXI_AWPROT(m00_axi_awprot),
		.M_AXI_AWQOS(m00_axi_awqos),
		.M_AXI_AWUSER(m00_axi_awuser),
		.M_AXI_AWVALID(m00_axi_awvalid),
		.M_AXI_AWREADY(m00_axi_awready),
		.M_AXI_WDATA(m00_axi_wdata),
		.M_AXI_WSTRB(m00_axi_wstrb),
		.M_AXI_WLAST(m00_axi_wlast),
		.M_AXI_WUSER(m00_axi_wuser),
		.M_AXI_WVALID(m00_axi_wvalid),
		.M_AXI_WREADY(m00_axi_wready),
		.M_AXI_BID(m00_axi_bid),
		.M_AXI_BRESP(m00_axi_bresp),
		.M_AXI_BUSER(m00_axi_buser),
		.M_AXI_BVALID(m00_axi_bvalid),
		.M_AXI_BREADY(m00_axi_bready),
		.M_AXI_ARID(m00_axi_arid),
		.M_AXI_ARADDR(m00_axi_araddr),
		.M_AXI_ARLEN(m00_axi_arlen),
		.M_AXI_ARSIZE(m00_axi_arsize),
		.M_AXI_ARBURST(m00_axi_arburst),
		.M_AXI_ARLOCK(m00_axi_arlock),
		.M_AXI_ARCACHE(m00_axi_arcache),
		.M_AXI_ARPROT(m00_axi_arprot),
		.M_AXI_ARQOS(m00_axi_arqos),
		.M_AXI_ARUSER(m00_axi_aruser),
		.M_AXI_ARVALID(m00_axi_arvalid),
		.M_AXI_ARREADY(m00_axi_arready),
		.M_AXI_RID(m00_axi_rid),
		.M_AXI_RDATA(m00_axi_rdata),
		.M_AXI_RRESP(m00_axi_rresp),
		.M_AXI_RLAST(m00_axi_rlast),
		.M_AXI_RUSER(m00_axi_ruser),
		.M_AXI_RVALID(m00_axi_rvalid),
		.M_AXI_RREADY(m00_axi_rready)
	);

	// Add user logic here

	// User logic ends

	endmodule
