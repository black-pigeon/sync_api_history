
`timescale 1 ns / 1 ps

	module axi_register_ctrl_v1_0 #
	(
		// Users to add parameters here

		// User parameters ends
		// Do not modify the parameters beyond this line


		// Parameters of Axi Slave Bus Interface S00_AXI
		parameter integer C_S00_AXI_DATA_WIDTH	= 32,
		parameter integer C_S00_AXI_ADDR_WIDTH	= 6
	)
	(
		// Users to add ports here
		output 	wire 			cat_reset_b		,
		output 	wire 			spi_ctrl		,
		output 	wire 			tx_data_sel		,
		output 	wire 	[4:0]	idleay_value	,
		output 	wire 			gc080x_init_done,

		input	wire 			radio_clk		,
		input 	wire 			adc_data_valid	,
		input 	wire 	[11:0]	adc_data_i0,
		input 	wire 	[11:0]	adc_data_q0,
		input 	wire 	[11:0]	adc_data_i1,
		input 	wire 	[11:0]	adc_data_q1,

		input 	wire 			dac_data_valid	,
		output 	wire 	[11:0]	dac_data_i0 	,
		output 	wire 	[11:0]	dac_data_q0 	,
		output 	wire 	[11:0]	dac_data_i1 	,
		output 	wire 	[11:0]	dac_data_q1 	,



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



	wire 			prbs_check_start;
	wire [1:0]    	ch1_check_status ;
	wire [16:0]   	ch1_matched_counter;
	wire [1:0]    	ch2_check_status ;
	wire [16:0]   	ch2_matched_counter;


// Instantiation of Axi Bus Interface S00_AXI
	axi_register_ctrl_v1_0_S00_AXI # ( 
		.C_S_AXI_DATA_WIDTH(C_S00_AXI_DATA_WIDTH),
		.C_S_AXI_ADDR_WIDTH(C_S00_AXI_ADDR_WIDTH)
	) axi_register_ctrl_v1_0_S00_AXI_inst (
		.cat_reset_b(cat_reset_b),
		.spi_ctrl(spi_ctrl),
		.tx_data_sel(tx_data_sel),
		.idleay_value(idleay_value),
		.prbs_check_start(prbs_check_start),
		.ch1_check_status(ch1_check_status),
		.ch1_matched_counter(ch1_matched_counter),
		.ch2_check_status(ch2_check_status),
		.ch2_matched_counter(ch2_matched_counter),
		.gc080x_init_done(gc080x_init_done),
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


	prbs_seq_checker_IQ U0_PRBS_SEQ_CHECKER_IQ(
        .clk                            (radio_clk              	),
        .reset_n                        (s00_axi_aresetn            ),
        .check_start                    (prbs_check_start       	),
        .data_valid                     (adc_data_valid         	),
        .prbs_data_i                    (adc_data_i0   				),
        .prbs_data_q                    (adc_data_q0  				),
        .check_status                   (ch1_check_status       	),
        .matched_counter                (ch1_matched_counter    	)
        );

    prbs_seq_checker_IQ U1_PRBS_SEQ_CHECKER_IQ(
        .clk                            (radio_clk                	),
        .reset_n                        (s00_axi_aresetn            ),
        .check_start                    (prbs_check_start         	),
        .data_valid                     (adc_data_valid         	),
        .prbs_data_i                    (adc_data_i1   				),
        .prbs_data_q                    (adc_data_q1 				),
        .check_status                   (ch2_check_status       	),
        .matched_counter                (ch2_matched_counter    	)
        );


	wire [11:0] prbs_data_i;
	wire [11:0] prbs_data_q;
	prbs_generator_IQ u_prbs_generator_IQ(
		.clk            ( radio_clk            	),
		.rst_n          ( s00_axi_aresetn       ),
		.prbs_gen_en    ( dac_data_valid    	),
		.prbs_seq_Q_key ( 16'h546c 				),
		.prbs_data_I    ( prbs_data_i    		),
		.prbs_data_Q    ( prbs_data_q    		)
	);

	assign dac_data_i0 = prbs_data_i;
	assign dac_data_q0 = prbs_data_q;
	assign dac_data_i1 = prbs_data_i;
	assign dac_data_q1 = prbs_data_q;

	// wire [127:0] probe0;
	// assign probe0= {
	// 	prbs_check_start,
	// 	ch1_check_status,
	// 	ch1_matched_counter,
	// 	ch2_check_status,
	// 	ch2_matched_counter,
	// 	adc_data_valid,
	// 	adc_data_i0,
	// 	adc_data_q0,
	// 	adc_data_i1,
	// 	adc_data_q1
	// };
	// ila_axi_register u_ila_axi_register (
	// 	.clk(radio_clk), // input wire clk


	// 	.probe0(probe0) // input wire [127:0] probe0
	// );

	// User logic ends

	endmodule
