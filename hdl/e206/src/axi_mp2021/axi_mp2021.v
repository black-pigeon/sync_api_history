
`timescale 1 ns / 1 ps

	module axi_mp2021 #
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

    input  wire                         DATA_CLK_P                 ,
    input  wire                         DATA_CLK_N                 ,
    input  wire                         RX_FRAME_P                 ,
    input  wire                         RX_FRAME_N                 ,
    input  wire          [   5: 0]      RX_DATA_P                  ,
    input  wire          [   5: 0]      RX_DATA_N                  ,
    output wire                         FB_CLK_P                   ,
    output wire                         FB_CLK_N                   ,
    output wire                         TX_FRAME_P                 ,
    output wire                         TX_FRAME_N                 ,
    output wire          [   5: 0]      TX_DATA_P                  ,
    output wire          [   5: 0]      TX_DATA_N                  ,

    output wire                         cat_reset_b            	   ,
    output wire                         spi_ctrl                   ,
    output wire                         gc080x_init_done           ,

    output wire                         radio_clk                  ,/*synthesis keep*/
    input  wire                         ref_clk                    ,
    input  wire          [  15: 0]      tx_ext_i                   ,/*synthesis keep*/
    input  wire          [  15: 0]      tx_ext_q                   ,/*synthesis keep*/
    input  wire                         tx_ext_valid               ,/*synthesis keep*/
    output wire          [  15: 0]      rx_ext_i                   ,/*synthesis keep*/
    output wire          [  15: 0]      rx_ext_q                   ,/*synthesis keep*/
    output wire                         rx_ext_valid               ,/*synthesis keep*/
 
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

    wire                                prbs_check_start            ;/*synthesis keep*/
    wire               [   1: 0]        ch1_check_status            ;/*synthesis keep*/
    wire               [  16: 0]        ch1_matched_counter         ;/*synthesis keep*/
    wire               [   1: 0]        ch2_check_status            ;/*synthesis keep*/
    wire               [  16: 0]        ch2_matched_counter         ;/*synthesis keep*/
    wire                                tx_data_sel                 ;/*synthesis keep*/
    wire               [   4: 0]        idleay_value                ;/*synthesis keep*/
    wire                                tx_rst                      ;/*synthesis keep*/

// Instantiation of Axi Bus Interface S00_AXI
	axi_gc080x_v1_0_S00_AXI # ( 
		.C_S_AXI_DATA_WIDTH(C_S00_AXI_DATA_WIDTH),
		.C_S_AXI_ADDR_WIDTH(C_S00_AXI_ADDR_WIDTH)
	) axi_gc080x_v1_0_S00_AXI_inst (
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
		.lvds_if_rst(tx_rst),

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
    wire        [1:0]   cfg_acc_num                 ;     //
    wire        [7:0]   cfg_fast_settle_num         ;     // 
    wire        [3:0]   cfg_fast_settle_coeff       ;     // 0 ~ 10
    wire        [3:0]   cfg_slow_settle_coeff       ;     // 0 ~ 10 
    wire        [7:0]   cfg_slow_settle_num         ;
    wire        [15:0]  dc_i_th                     ;           
    wire        [15:0]  dc_q_th                     ;           
    wire        [7:0]   vio_cnt_th                  ;       
    wire                dc_remove_en                ;     
    wire                cfg_read_dc_result          ;

	wire [11:0] adc_data_i0;/*synthesis keep*/
    wire [11:0] adc_data_q0;/*synthesis keep*/
	wire [11:0] adc_data_i1;/*synthesis keep*/
    wire [11:0] adc_data_q1;/*synthesis keep*/
	wire 		adc_data_valid;/*synthesis keep*/
	wire [11:0] dac_data_i0;/*synthesis keep*/
    wire [11:0] dac_data_q0;/*synthesis keep*/
    wire [11:0] dac_data_i1;/*synthesis keep*/
    wire [11:0] dac_data_q1;/*synthesis keep*/
    wire        dac_data_valid;/*synthesis keep*/
    wire [11:0] prbs_data_q0;
    wire [11:0] prbs_data_i0;
    wire 	[11:0]	dc_remove_adc_data_i0	;
    wire 	[11:0]	dc_remove_adc_data_q0	;




	mp2021_lvds_if u_mp2021_lvds_if(
		.ref_clk         ( ref_clk              ),
		.radio_rst       ( ~s00_axi_aresetn     ),
		.tx_rst		 	 ( tx_rst               ),
		.rx_clk_in_p     ( DATA_CLK_P           ),
		.rx_clk_in_n     ( DATA_CLK_N           ),
		.rx_frame_in_p   ( RX_FRAME_P           ),
		.rx_frame_in_n   ( RX_FRAME_N           ),
		.rx_data_in_p    ( RX_DATA_P            ),
		.rx_data_in_n    ( RX_DATA_N            ),
		.tx_clk_out_p    ( FB_CLK_P             ),
		.tx_clk_out_n    ( FB_CLK_N             ),
		.tx_frame_out_p  ( TX_FRAME_P           ),
		.tx_frame_out_n  ( TX_FRAME_N           ),
		.tx_data_out_p   ( TX_DATA_P            ),
		.tx_data_out_n   ( TX_DATA_N            ),
		.adc_data_valid  ( adc_data_valid 		),
		.adc_data_i0     ( adc_data_i0          ),
		.adc_data_q0     ( adc_data_q0          ),
		.adc_data_i1     ( adc_data_i1          ),
		.adc_data_q1     ( adc_data_q1          ),
		.dac_data_i0     ( dac_data_i0          ),
		.dac_data_q0     ( dac_data_q0          ),
		.dac_data_i1     ( dac_data_i1          ),
		.dac_data_q1     ( dac_data_q1          ),
        .dac_data_valid  ( dac_data_valid       ),
		.mimo            ( 1'b0                 ),
		.radio_clk       ( radio_clk            ),
		.delay_value     ( idleay_value         ),
		.delay_load_en   ( 1'b1                 ),
		.data_clk_ce     ( 1'b1                 )
	);
    
    dc_tracking u_dc_tracking(
        .clk                     ( radio_clk        ),
        .fsm_clk                 ( radio_clk        ),
        .rst_n                   ( s00_axi_aresetn  ),
        .din_i                   ( adc_data_i0      ),
        .din_q                   ( adc_data_q0      ),
        .agc_ena_fsm             ( 1'b1             ),
        .cfg_dc_tracking_ena     ( 1'b1             ),
        .cfg_acc_num             ( 2'd2             ),
        .cfg_fast_settle_num     ( 8'd38            ),
        .cfg_fast_settle_coeff   ( 4'd2             ),
        .cfg_slow_settle_coeff   ( 4'd7             ),
        .cfg_read_dc_result      ( cfg_read_dc_result      ),
        .dout_i                  ( dc_remove_adc_data_i0   ),
        .dout_q                  ( dc_remove_adc_data_q0   ),
        .rpt_dc_result_i         (                  ),
        .rpt_dc_result_q         (                  ),
        .rpt_dc_tracking_state   (                  ),
        .cfg_slow_settle_num     ( 8'd10            ),
        .dc_fast_slow_restart_en ( 1'b1             ),
        .dc_i_th                 ( 16'd3            ),
        .dc_q_th                 ( 16'd3            ),
        .vio_cnt_th              ( 8'd10            ),
        .vio_cnt_rpt             (                  )
    );



    assign dac_data_i0 = tx_data_sel ? prbs_data_i0 : tx_ext_i[15:4];
    assign dac_data_q0 = tx_data_sel ? prbs_data_q0 : tx_ext_q[15:4];
    assign dac_data_i1 = 12'd0;
    assign dac_data_q1 = 12'd0;
    assign dac_data_valid = tx_data_sel ? 1'b1 : tx_ext_valid;
	assign rx_ext_i = {dc_remove_adc_data_i0, 4'd0};
    assign rx_ext_q = {dc_remove_adc_data_q0, 4'd0};
    assign rx_ext_valid = adc_data_valid;



	prbs_seq_checker_IQ U0_PRBS_SEQ_CHECKER_IQ(
		.clk                            (radio_clk              	),
		.reset_n                        (s00_axi_aresetn            ),
		.check_start                    (prbs_check_start       	),
		.data_valid                     (1'b1         	),
		.prbs_data_i                    (adc_data_i0   				),
		.prbs_data_q                    (adc_data_q0  				),
		.check_status                   (ch1_check_status       	),
		.matched_counter                (ch1_matched_counter    	)
	);

	// lvds_prbs_checker u_lvds_prbs_checker(
	// 	.clk            ( radio_clk            ),
	// 	.rst            ( ~s00_axi_aresetn            ),
	// 	.rx_data_i      ( adc_data_i0      ),
	// 	.rx_data_q      ( adc_data_q0      ),
	// 	.rx_data_valid  ( 1'b1  ),
	// 	.check_start    ( prbs_check_start    ),
	// 	.check_status   ( ch1_check_status   ),
	// 	.matched_counter  ( ch1_matched_counter  )
	// );


	prbs_generator_IQ u_prbs_generator_IQ(
		.clk            ( radio_clk            	),
		.rst_n          ( s00_axi_aresetn       ),
		.prbs_gen_en    ( 1'b1    	),
		.prbs_seq_Q_key ( 16'h546c 				),
		.prbs_data_I    ( prbs_data_i0    		),
		.prbs_data_Q    ( prbs_data_q0    		)
	);

	// lvds_prbs_gen u_lvds_prbs_gen(
	// 	.clk      ( radio_clk      ),
	// 	.rst      ( ~s00_axi_aresetn      ),
	// 	.prbs_en  ( tx_data_sel  ),
	// 	.prbs_i   ( prbs_data_i0   ),
	// 	.prbs_q   ( prbs_data_q0   )
	// );



	// User logic ends

	endmodule
