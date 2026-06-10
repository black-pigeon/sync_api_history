
`timescale 1 ns / 1 ps

	module axi_replay_sample_v1_0 #
	(
		// Users to add parameters here

		// User parameters ends
		// Do not modify the parameters beyond this line


		// Parameters of Axi Slave Bus Interface S00_AXI
		// parameter integer C_S00_AXI_DATA_WIDTH	= 32,
		// parameter integer C_S00_AXI_ADDR_WIDTH	= 6,

		// Parameters of Axi Master Bus Interface M00_AXI
		parameter  C_M00_AXI_TARGET_SLAVE_BASE_ADDR	= 32'h40000000,
		parameter  C_M00_AXI_BURST_LEN	= 16,
		parameter  C_M00_AXI_ID_WIDTH	= 1,
		parameter  C_M00_AXI_ADDR_WIDTH	= 32,
		parameter  C_M00_AXI_DATA_WIDTH	= 32,
		parameter  C_M00_AXI_AWUSER_WIDTH	= 0,
		parameter  C_M00_AXI_ARUSER_WIDTH	= 0,
		parameter  C_M00_AXI_WUSER_WIDTH	= 0,
		parameter  C_M00_AXI_RUSER_WIDTH	= 0,
		parameter  C_M00_AXI_BUSER_WIDTH	= 0
	)
	(
		// Users to add ports here
		input 	wire 	[31:0]	replay_len 		,
		input 	wire 			replay_start	,
		input 	wire 			replay_stop 	,
		output 	wire 	[31:0]	transfered_len 	,

		input 	wire 				dma_clk 		,
		output 	wire 				dma_tready 		,
		input 	wire 				dma_tvalid		,
		input 	wire 				dma_tlast		,
		input 	wire 	[31:0]		dma_tdata		,
		input 	wire 	[3:0]		dma_tkeep		,


		input	wire 				radio_clk 			,
		input 	wire 				radio_rst 			,
		output 	wire	[15:0]		tx_i0				,
		output 	wire 	[15:0]		tx_q0				,
		output 	wire 				tx_valid 			,

		input 	wire 				tx_iio_valid		,
		input 	wire 	[31:0]		tx_iio_i0			,
		input 	wire 	[31:0]		tx_iio_q0			,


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

	reg 				tx_path			;
	reg 	[1:0]		replay_start_del;
	reg 	[1:0]		replay_stop_del ;
	wire	[31:0]		tx_cyclic_i			;
	wire 	[31:0]		tx_cyclic_q			;
	wire 				tx_cyclic_valid		;
	wire 	[31:0]		dma_block_size	;
	wire 	[31:0]		cyclic_length	;	// align to 2048 Bytes
	wire 				cyclic_mode_en 	;	// cyclic mode enable


	always @(posedge radio_clk ) begin
		if (radio_rst==1'b1) begin
			replay_start_del <= 2'b00;
			replay_stop_del <= 2'b00;
		end else begin
			replay_start_del <=  {replay_start_del[0], replay_start};
			replay_stop_del <=  {replay_stop_del[0], replay_stop};
		end
	end

	always @(posedge radio_clk ) begin
		if (radio_rst==1'b1) begin
			tx_path <= 1'b0;
		end else if (replay_start_del==2'b01) begin
			tx_path <= 1'b1;
		end else if(replay_stop_del==2'b01)begin
			tx_path <=  1'b0;
		end
	end

	assign tx_i0 = tx_path ? tx_cyclic_i : tx_iio_i0;
	assign tx_q0 = tx_path ? tx_cyclic_q : tx_iio_q0;
	// assign tx_i0 = tx_cyclic_i;
	// assign tx_q0 = tx_cyclic_q;
	// assign tx_valid = tx_path ? tx_iio_valid : tx_cyclic_valid;
	assign tx_valid = tx_path ? tx_cyclic_valid:tx_iio_valid ;
// Instantiation of Axi Bus Interface M00_AXI
	axi_replay_sample_v1_0_M00_AXI # ( 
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
	) axi_sample_replay_v1_0_M00_AXI_inst (
		.radio_clk(radio_clk),
		.radio_rst(radio_rst),
		.tx_cyclic_i(tx_cyclic_i),
		.tx_cyclic_q(tx_cyclic_q),
		.tx_cyclic_valid(tx_cyclic_valid),
		.dma_clk(dma_clk),	
		.dma_tready(dma_tready),
		.dma_tvalid(dma_tvalid),
		.dma_tdata(dma_tdata),
		.dma_tkeep(dma_tkeep),
		.dma_tlast(dma_tlast),
		.transfered_len(transfered_len),
		.cyclic_length(replay_len),
		.cyclic_update(replay_start),
		.cyclic_stop(replay_stop),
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
