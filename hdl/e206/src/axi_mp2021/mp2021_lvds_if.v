// --------------------------------------------------------------------------------
// Copyright (c) 2019 ~ 2023 by MicroPhase Technologies Inc. 
// --------------------------------------------------------------------------------
//
// Disclaimer:
//
//  This VHDL/Verilog or C/C++ source code is intended as a design reference
//  which illustrates how these types of functions can be implemented.
//  It is the user's responsibility to verify their design for
//  consistency and functionality through the use of formal
//  verification methods.  MicroPhase provides no warranty regarding the use 
//  or functionality of this code.
//
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//           
//                     MicroPhase Technologies Inc
//                     Shanghai, China
//
//                     web: http://www.microphase.cn/   
//                     email: support@microphase.cn
//
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//
// Major Functions:	Top level of mp2021 lvds interface
//
//
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//
// License: LGPL-3.0-or-later
// 
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
//
// Revision History:
// Date          By            Revision    Change Description
//---------------------------------------------------------------------
// 2023-07-03     Chaochen Wei  1.0         Original
// 
// 
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------

module mp2021_lvds_if(
	input 	wire 			ref_clk 	,
	input 	wire 			radio_rst 	,//system reset
	input 	wire 			tx_rst		 	 ,
	//====================================================
	//physical interface (receive-lvds)
	//====================================================
	input	wire          	rx_clk_in_p		,
	input	wire          	rx_clk_in_n		,
  	input	wire          	rx_frame_in_p	,
	input	wire          	rx_frame_in_n	,
  	input	wire  [5:0]  	rx_data_in_p	,
	input	wire  [5:0]  	rx_data_in_n	,  

  	//====================================================
  	//physical interface (transmit-lvds)
  	//====================================================
  	output 	wire 			tx_clk_out_p 	,
	output 	wire 			tx_clk_out_n 	,
  	output 	wire 			tx_frame_out_p	,
	output 	wire 			tx_frame_out_n	,
  	output 	wire  [5:0]		tx_data_out_p 	,
	output 	wire  [5:0]		tx_data_out_n 	,

  	//====================================================
  	//user rx port
  	//====================================================
	output	wire 	[11:0]	adc_data_i0	,
	output	wire 	[11:0]	adc_data_q0	,
	output	wire 	[11:0]	adc_data_i1	,
	output	wire 	[11:0]	adc_data_q1 ,
	output 	wire 			adc_data_valid,
	//====================================================
	//user tx port
	//====================================================
	input 	wire 	[11:0]	dac_data_i0	,
	input 	wire 	[11:0]	dac_data_q0	,
	input 	wire 	[11:0]	dac_data_i1	,
	input 	wire 	[11:0]	dac_data_q1	,
	input   wire            dac_data_valid,

	//====================================================
	//user control signal
	//====================================================
	input   wire   			mimo		,//1r1t mode or 2r2t mode select, 1:2r2t, 0:1r1t
	output 	wire 			radio_clk 		,
	input 	wire 	[4:0]	delay_value		,//delay_value of the IDELAY_CTRL2
	input 	wire 			delay_load_en	,//enable data delay load
	input 	wire 			data_clk_ce  	 //clock enable, only when this signal is valid,
										 	 //the user_clk can be valid
	);

    wire            data_clk    ;
	wire 			dac_valid	;
	wire 	[11:0]	tx_data_i0 ;
	wire 	[11:0]	tx_data_q0 ;
	wire 	[11:0]	tx_data_i1 ;
	wire 	[11:0]	tx_data_q1 ;
	wire 			full 		;
	wire 			empty 		;
	wire            tx_fifo_rd_en ;
	wire 	[11:0]	tx_data_i0_or_zero ;
	wire 	[11:0]	tx_data_q0_or_zero ;
	wire 	[11:0]	tx_data_i1_or_zero ;
	wire 	[11:0]	tx_data_q1_or_zero ;
	wire			rx_status	;
    //====================================================
    //interna signals and registers
    //====================================================
    mp2021_lvds_if_rx u_mp2021_lvds_if_rx(
        .ref_clk        ( ref_clk        ),
        .rst            ( radio_rst      ),
        .rx_clk_in_p    ( rx_clk_in_p    ),
        .rx_clk_in_n    ( rx_clk_in_n    ),
        .rx_frame_in_p  ( rx_frame_in_p  ),
        .rx_frame_in_n  ( rx_frame_in_n  ),
        .rx_data_in_p   ( rx_data_in_p   ),
        .rx_data_in_n   ( rx_data_in_n   ),
        .radio_clk      ( radio_clk      ),
        .mimo           ( mimo           ),
        .adc_data_i0    ( adc_data_i0    ),
        .adc_data_q0    ( adc_data_q0    ),
        .adc_data_i1    ( adc_data_i1    ),
        .adc_data_q1    ( adc_data_q1    ),
		.adc_data_valid ( adc_data_valid ),
        .rx_status      ( rx_status      ),
        .data_clk       ( data_clk       ),
        .delay_value    ( delay_value    ),
        .delay_load_en  ( delay_load_en  ),
        .data_clk_ce    ( data_clk_ce    )
    );

	tx_valid_gen u_tx_valid_gen(
		.clk        ( data_clk        ),
		.rst        ( tx_rst        ),
		.dds_en     ( 1'b1     ),
		.mode_1r1t  ( ~mimo  ),
		.dac_valid  ( dac_valid  )
	);


	async_fifo#(
        .DSIZE  ( 48 ),
        .ASIZE  ( 6 ),
        .FALLTHROUGH ( "TRUE" )
    )u_async_fifo_tx(
        .wclk   ( radio_clk   ),
        .wrst_n ( ~tx_rst ),
        .winc   ( dac_data_valid & (~full)   ),
        .wdata  ( {dac_data_i0, dac_data_q0, dac_data_i1, dac_data_q1}  ),
        .wfull  (   ),
        .awfull ( full ),
        .rclk   ( data_clk   ),
        .rrst_n ( ~tx_rst ),
        .rinc   ( tx_fifo_rd_en  ),
        .rdata  ( {tx_data_i0, tx_data_q0, tx_data_i1, tx_data_q1}  ),
        .rempty ( empty ),
        .arempty  (   )
    );

    assign tx_fifo_rd_en = (~empty) & dac_valid;
	/* Keep the normal LVDS sample cadence while the TX FIFO is empty.  Each
	 * sample spans multiple fb_clk cycles, so select zero only when loading a
	 * new sample; clearing the serializer on every !dac_valid cycle corrupts
	 * the second half of PRBS/IQ words and breaks TX delay calibration. */
	assign tx_data_i0_or_zero = empty ? 12'd0 : tx_data_i0;
	assign tx_data_q0_or_zero = empty ? 12'd0 : tx_data_q0;
	assign tx_data_i1_or_zero = empty ? 12'd0 : tx_data_i1;
	assign tx_data_q1_or_zero = empty ? 12'd0 : tx_data_q1;


	// wire [255:0] probe0;
    // assign probe0 = {
	// 	radio_rst,
	// 	dac_data_i0,
	// 	dac_data_q0,
	// 	dac_data_i1,
	// 	dac_data_q1,
	// 	tx_data_i0,
	// 	tx_data_q0,
	// 	tx_data_i1,
	// 	tx_data_q1,
	// 	full,
	// 	empty,
	// 	dac_valid,
	// 	mimo
    // };

    // ila_0 ila_lvds(
    //     .clk(data_clk), // input wire clk


    //     .probe0(probe0) // input wire [255:0] probe0
    // );

	mp2021_lvds_if_tx u_mp2021_lvds_if_tx(
		.fb_clk          ( data_clk          ),
		.rst             ( tx_rst             ),
		.tx_clk_out_p    ( tx_clk_out_p    ),
		.tx_clk_out_n    ( tx_clk_out_n    ),
		.tx_frame_out_p  ( tx_frame_out_p  ),
		.tx_frame_out_n  ( tx_frame_out_n  ),
		.tx_data_out_p   ( tx_data_out_p   ),
		.tx_data_out_n   ( tx_data_out_n   ),
		.mode_1r1t       ( ~mimo       ),
		.dac_valid       ( dac_valid               ),
		.dac_data_i0     ( tx_data_i0_or_zero      ),
		.dac_data_q0     ( tx_data_q0_or_zero      ),
		.dac_data_i1     ( tx_data_i1_or_zero      ),
		.dac_data_q1     ( tx_data_q1_or_zero      )
	);

endmodule
