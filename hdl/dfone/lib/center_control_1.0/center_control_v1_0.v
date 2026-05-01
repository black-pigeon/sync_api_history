
`timescale 1 ns / 1 ps

	module center_control_v1_0 #
	(
		// Users to add parameters here

		// User parameters ends
		// Do not modify the parameters beyond this line


		// Parameters of Axi Slave Bus Interface S00_AXI
		parameter integer C_S00_AXI_DATA_WIDTH	= 32,
		parameter integer C_S00_AXI_ADDR_WIDTH	= 7
	)
	(
		// Users to add ports here
		output 	wire 			baseband_adc_sync_rst	,
		output 	wire 			multi_channle_sync_en	,
		input 	wire 			phase_cal_done			,
		output 	wire 			tx_cal_send_en 			,
		output 	wire 			cal_src_sel 			,
		output 	wire 			sample_capture_en 		,
		input 	wire 			sample_dram_ready 		,
		output 	wire 	[31:0]	capture_sample_len 		,
		output 	wire 	[15:0]	ch1_switch_phase 		,
		output 	wire 	[15:0]	ch2_switch_phase 		,
		output 	wire 	[15:0]	ch3_switch_phase 		,
		output 	wire 	[15:0]	ch4_switch_phase 		,
		output 	wire 	[15:0]	ch5_switch_phase 		,
		output 	wire 	[15:0]	ch6_switch_phase 		,
		output 	wire 	[15:0]	ch7_switch_phase 		,

		output 	wire 	[15:0]	ch01_cal_phase 		,
		output 	wire 	[15:0]	ch02_cal_phase 		,
		output 	wire 	[15:0]	ch03_cal_phase 		,
		output 	wire 	[15:0]	ch04_cal_phase 		,
		output 	wire 	[15:0]	ch05_cal_phase 		,
		output 	wire 	[15:0]	ch06_cal_phase 		,
		output 	wire 	[15:0]	ch07_cal_phase 		,

		output 	wire 	[15:0]	ch1_user_phase 		,
		output 	wire 	[15:0]	ch2_user_phase 		,
		output 	wire 	[15:0]	ch3_user_phase 		,
		output 	wire 	[15:0]	ch4_user_phase 		,
		output 	wire 	[15:0]	ch5_user_phase 		,
		output 	wire 	[15:0]	ch6_user_phase 		,
		output 	wire 	[15:0]	ch7_user_phase 		,
		output 	wire 	[3:0]	rf_switch_sel 		,
		output 	wire 			dma_src_sel 		,
		output 	wire  			tx_pa_en 			,
		// User ports ends
		// Do not modify the ports beyond this line


		// Ports of Axi Slave Bus Interface S00_AXI
		input wire  s00_axi_aclk,
		input wire  s00_axi_aresetn,
		input wire [C_S00_AXI_ADDR_WIDTH-1 : 0] s00_axi_awaddr,
		input wire [2 : 0] s00_axi_awprot,
		input wire  s00_axi_awvalid,
		output wire  s00_axi_awready,
		input wire [C_S00_AXI_DATA_WIDTH-1 : 0] s00_axi_wdata,
		input wire [(C_S00_AXI_DATA_WIDTH/8)-1 : 0] s00_axi_wstrb,
		input wire  s00_axi_wvalid,
		output wire  s00_axi_wready,
		output wire [1 : 0] s00_axi_bresp,
		output wire  s00_axi_bvalid,
		input wire  s00_axi_bready,
		input wire [C_S00_AXI_ADDR_WIDTH-1 : 0] s00_axi_araddr,
		input wire [2 : 0] s00_axi_arprot,
		input wire  s00_axi_arvalid,
		output wire  s00_axi_arready,
		output wire [C_S00_AXI_DATA_WIDTH-1 : 0] s00_axi_rdata,
		output wire [1 : 0] s00_axi_rresp,
		output wire  s00_axi_rvalid,
		input wire  s00_axi_rready
	);
// Instantiation of Axi Bus Interface S00_AXI
	center_control_v1_0_S00_AXI # ( 
		.C_S_AXI_DATA_WIDTH(C_S00_AXI_DATA_WIDTH),
		.C_S_AXI_ADDR_WIDTH(C_S00_AXI_ADDR_WIDTH)
	) center_control_v1_0_S00_AXI_inst (
		.baseband_adc_sync_rst(baseband_adc_sync_rst),
		.multi_channle_sync_en(multi_channle_sync_en),
		.phase_cal_done(phase_cal_done),
		.tx_cal_send_en(tx_cal_send_en),
		.cal_src_sel(cal_src_sel),
		.sample_capture_en(sample_capture_en),
		.sample_dram_ready(sample_dram_ready),
		.capture_sample_len(capture_sample_len),
		.ch1_switch_phase(ch1_switch_phase),
		.ch2_switch_phase(ch2_switch_phase),
		.ch3_switch_phase(ch3_switch_phase),
		.ch4_switch_phase(ch4_switch_phase),
		.ch5_switch_phase(ch5_switch_phase),
		.ch6_switch_phase(ch6_switch_phase),
		.ch7_switch_phase(ch7_switch_phase),
		.ch01_cal_phase(ch01_cal_phase),
		.ch02_cal_phase(ch02_cal_phase),
		.ch03_cal_phase(ch03_cal_phase),
		.ch04_cal_phase(ch04_cal_phase),
		.ch05_cal_phase(ch05_cal_phase),
		.ch06_cal_phase(ch06_cal_phase),
		.ch07_cal_phase(ch07_cal_phase),
		.ch1_user_phase(ch1_user_phase),
		.ch2_user_phase(ch2_user_phase),
		.ch3_user_phase(ch3_user_phase),
		.ch4_user_phase(ch4_user_phase),
		.ch5_user_phase(ch5_user_phase),
		.ch6_user_phase(ch6_user_phase),
		.ch7_user_phase(ch7_user_phase),
		.rf_switch_sel(rf_switch_sel),
		.dma_src_sel(dma_src_sel),
		.tx_pa_en(tx_pa_en),
		.S_AXI_ACLK(s00_axi_aclk),
		.S_AXI_ARESETN(s00_axi_aresetn),
		.S_AXI_AWADDR(s00_axi_awaddr),
		.S_AXI_AWPROT(s00_axi_awprot),
		.S_AXI_AWVALID(s00_axi_awvalid),
		.S_AXI_AWREADY(s00_axi_awready),
		.S_AXI_WDATA(s00_axi_wdata),
		.S_AXI_WSTRB(s00_axi_wstrb),
		.S_AXI_WVALID(s00_axi_wvalid),
		.S_AXI_WREADY(s00_axi_wready),
		.S_AXI_BRESP(s00_axi_bresp),
		.S_AXI_BVALID(s00_axi_bvalid),
		.S_AXI_BREADY(s00_axi_bready),
		.S_AXI_ARADDR(s00_axi_araddr),
		.S_AXI_ARPROT(s00_axi_arprot),
		.S_AXI_ARVALID(s00_axi_arvalid),
		.S_AXI_ARREADY(s00_axi_arready),
		.S_AXI_RDATA(s00_axi_rdata),
		.S_AXI_RRESP(s00_axi_rresp),
		.S_AXI_RVALID(s00_axi_rvalid),
		.S_AXI_RREADY(s00_axi_rready)
	);

	// Add user logic here

	// User logic ends

	endmodule
