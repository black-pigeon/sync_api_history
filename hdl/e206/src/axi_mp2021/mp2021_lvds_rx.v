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
// Major Functions:	lvds rx interface of mp2021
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
module mp2021_lvds_if_rx(
	input 	wire 			ref_clk 	,
	input 	wire 			rst 		,
	//====================================================
	//ad9363 receive  phy interface 
	//====================================================
	input	wire          	rx_clk_in_p		,
	input	wire          	rx_clk_in_n		,
  	input	wire          	rx_frame_in_p	,
	input	wire          	rx_frame_in_n	,
  	input	wire  [5:0]  	rx_data_in_p	,
	input	wire  [5:0]  	rx_data_in_n	,  
	//====================================================
	//ad9363 receive user logic interface 
	//====================================================
    output  wire            radio_clk   ,/*synthesis keep*/
	input  	wire   			mimo 	    ,
	output	wire 	[11:0]	adc_data_i0	,
	output	wire 	[11:0]	adc_data_q0	,
	output	wire 	[11:0]	adc_data_i1	,
	output	wire 	[11:0]	adc_data_q1	,
    output  wire            adc_data_valid   ,
	output 	wire 			rx_status 	,//Tell user the receive data is right or not	
	//====================================================
	//user control signal
	//====================================================
	output 	wire 			data_clk 	,/*synthesis keep*/ //rx_data_clk, from mp2021 to drive user logic
	input 	wire 	[4:0]	delay_value	,//delay_value of the IDELAY_CTRL2
	input 	wire 			delay_load_en,//enable data delay load
	input 	wire 			data_clk_ce  //clock enable, only when this signal is valid,
										 //the data_clk can be valid
	);

    //====================================================
    //internal signals and registers
    //====================================================

    //Differential to single end
    wire   			rx_clk_in  	;
    wire            sdr_clk     ;
    wire            sdr_clk_2x  ;
    wire  			rx_frame_in ;
    wire [5:0] 		rx_data_in	;
    wire  			rx_frame_delay ;
    wire [5:0] 		rx_data_delay	;
    wire            delay_rdy   ;


    //iddr output
    wire 	[1:0]	rx_frame 	 	;
    wire 	[5:0]	rx_data_i 		;
    wire 	[5:0]	rx_data_q 		;


    //user logic output
    reg  	[7:0] 	rx_frame_shift 	;
    reg  	[11:0]	rx_data_shift_i	;
    reg  	[11:0]	rx_data_shift_q	;

    reg 			adc_valid_r 	;
    reg 	[11:0]	adc_data_i0_r 	;
    reg 	[11:0]	adc_data_q0_r 	;
    reg 	[11:0]	adc_data_i1_r 	;
    reg 	[11:0]	adc_data_q1_r 	;

    reg  			rx_status_r  	;
    genvar i;
    wire rx_clk_bufg_2;


    //====================================================
    //assign output signal
    //====================================================
    assign data_clk = rx_clk_bufg_2;
    assign rx_status = rx_status_r;

    (* IODELAY_GROUP = "mp2021_lvds_rx" *)
    IDELAYCTRL u_IDELAYCTRL (
        .RDY(delay_rdy),
        .REFCLK(ref_clk),
        .RST(rst)
    );

    IBUFGDS u_IBUFGDS_clock (
        .O(rx_clk_in),
        .I(rx_clk_in_p),
        .IB(rx_clk_in_n)
    );
    
    IBUFDS u_IBUFDS_frame (
        .O(rx_frame_in),
        .I(rx_frame_in_p),
        .IB(rx_frame_in_n)
    );

    generate
        for(i=0;i<6;i=i+1'b1) begin:ibufds_rx_data
            IBUFDS u_IBUFDS_data (
                .O(rx_data_in[i]),
                .I(rx_data_in_p[i]),
                .IB(rx_data_in_n[i])
            );
        end
    endgenerate  

    (* IODELAY_GROUP = "mp2021_lvds_rx" *)
    IDELAYE2 #(
        .CINVCTRL_SEL("FALSE"),
        .DELAY_SRC("IDATAIN"),
        .HIGH_PERFORMANCE_MODE("FALSE"),
        .IDELAY_TYPE("VAR_LOAD"),
        .IDELAY_VALUE(0),
        .PIPE_SEL("FALSE"),
        .REFCLK_FREQUENCY(200.0),
        .SIGNAL_PATTERN("DATA")
    ) u_IDELAYE2_frame (
        .CNTVALUEOUT(),
        .DATAOUT(rx_frame_delay),
        .C(ref_clk),
        .CE(1'b0),
        .CINVCTRL(1'b0),
        .CNTVALUEIN(delay_value),
        .DATAIN(1'b0),
        .IDATAIN(rx_frame_in),
        .INC(1'b0),
        .LD(delay_load_en),
        .LDPIPEEN(1'b0),
        .REGRST(1'b0)
    );

    generate
        for(i=0;i<6;i=i+1'b1) begin:idelay_rx_data
            (* IODELAY_GROUP = "mp2021_lvds_rx" *)
            IDELAYE2 #(
                .CINVCTRL_SEL("FALSE"),
                .DELAY_SRC("IDATAIN"),
                .HIGH_PERFORMANCE_MODE("FALSE"),
                .IDELAY_TYPE("VAR_LOAD"),
                .IDELAY_VALUE(0),
                .PIPE_SEL("FALSE"),
                .REFCLK_FREQUENCY(200.0),
                .SIGNAL_PATTERN("DATA")
            ) u_IDELAYE2_data (
                .CNTVALUEOUT(),
                .DATAOUT(rx_data_delay[i]),
                .C(ref_clk),
                .CE(1'b0),
                .CINVCTRL(1'b0),
                .CNTVALUEIN(delay_value),
                .DATAIN(1'b0),
                .IDATAIN(rx_data_in[i]),
                .INC(1'b0),
                .LD(delay_load_en),
                .LDPIPEEN(1'b0),
                .REGRST(1'b0)
            );
        end
    endgenerate

    BUFG u_BUFG_rx_clk (
        .O(rx_clk_bufg_2),
        .I(rx_clk_in)
    );

    BUFR #(
        .BUFR_DIVIDE("2"),
        .SIM_DEVICE("7SERIES")
    ) u_BUFR_radio_clk (
        .O(radio_clk),
        .CE(1'b1),
        .CLR(rst),
        .I(rx_clk_in)
    );


    //====================================================
    //Get the IQ data and Frame data
    //====================================================
    IDDR #(
        .DDR_CLK_EDGE("SAME_EDGE_PIPELINED"),
        .INIT_Q1(1'b0),
        .INIT_Q2(1'b0),
        .SRTYPE("ASYNC")
    ) u_IDDR_frame (
        .Q1(rx_frame[1]),
        .Q2(rx_frame[0]),
        .C(rx_clk_bufg_2),
        .CE(1'b1),
        .D(rx_frame_delay),
        .R(rst),
        .S(1'b0)
    );


    generate
        for (i = 0; i < 6; i = i + 1)
        begin:data_iddr
            IDDR #(
                .DDR_CLK_EDGE("SAME_EDGE_PIPELINED"),
                .INIT_Q1(1'b0),
                .INIT_Q2(1'b0),
                .SRTYPE("ASYNC")
            ) u_IDDR_data (
                .Q1(rx_data_i[i]),
                .Q2(rx_data_q[i]),
                .C(rx_clk_bufg_2),
                .CE(1'b1),
                .D(rx_data_delay[i]),
                .R(rst),
                .S(1'b0)
            );
            
        end
    endgenerate	
    //====================================================
    //end of get the IQ data and Frame data
    //====================================================

    //====================================================
    //Get the user IQ data
    //====================================================
    always @(posedge rx_clk_bufg_2 ) begin
        if (rst==1'b1) begin
            rx_frame_shift <= 8'b0000;
            rx_data_shift_i <= 'd0;
            rx_data_shift_q <= 'd0;
        end
        else  begin
            rx_data_shift_i <= {rx_data_shift_i[5:0], rx_data_i};
            rx_data_shift_q <= {rx_data_shift_q[5:0], rx_data_q};
            rx_frame_shift <= {rx_frame_shift[5:0], rx_frame};
        end
    end


    always @(posedge rx_clk_bufg_2) begin
        if (rst==1'b1) begin
            adc_valid_r <= 1'b0;
            adc_data_i0_r <= 'd0;
            adc_data_q0_r <= 'd0;	
            adc_data_i1_r <= 'd0;
            adc_data_q1_r <= 'd0;
            
        end
        else if (mimo == 1'b0) begin
            //Receive frame signal stands for the IQ order 1-->I 0--->Q
            if (rx_frame_shift[3:0] == 4'b1100) begin
                adc_valid_r <= 1'b1;
                adc_data_i0_r <= rx_data_shift_i;
                adc_data_q0_r <= rx_data_shift_q;
                adc_data_i1_r <= rx_data_shift_i;
                adc_data_q1_r <= rx_data_shift_q;
            end
            else begin
                adc_valid_r <= 1'b0;
                // adc_data_i0_r <= 'd0;
                // adc_data_q0_r <= 'd0;	
            end
        end
        else if (mimo == 1'b1) begin
            //Receive frame signal stands for the IQ order 1-->I 0--->Q
            if (rx_frame_shift[3:0] == 4'b1111) begin
                adc_data_i0_r <= rx_data_shift_i;
                adc_data_q0_r <= rx_data_shift_q;
            end
            else if (rx_frame_shift[7:0] == 8'b1111_0000 ) begin
                adc_valid_r <= 1'b1;
                adc_data_i1_r <= rx_data_shift_i;
                adc_data_q1_r <= rx_data_shift_q;
            end
            else begin
                adc_valid_r <= 1'b0;
                // adc_data_i0_r <= 'd0;
                // adc_data_q0_r <= 'd0;	
            end
        end
        else begin
            adc_valid_r <= 1'b0;
        end
    end

    always @(posedge rx_clk_bufg_2 ) begin
        if (rst==1'b1) begin
            rx_status_r <= 1'b0;
        end
        else if (mimo == 1'b0) begin
            if ((rx_frame_shift == 4'b0011) || (rx_frame_shift == 4'b1100)) begin
                rx_status_r <= 1'b1;
            end
            else begin
                rx_status_r <= 1'b0;
            end
        end
        else if (mimo == 1'b1) begin
            if ((rx_frame_shift == 4'b0011) || (rx_frame_shift == 4'b1100) || (rx_frame_shift == 4'b1111) || (rx_frame_shift == 4'b0000)) begin
                rx_status_r <= 1'b1;
            end
            else begin
                rx_status_r <= 1'b0;
            end
        end
    end


    wire    wr_rst_busy ;
    wire    rd_rst_busy ;
    wire    full        ;
    wire    empty       ;
    wire    fifo_busy   ;

    assign fifo_busy = wr_rst_busy | rd_rst_busy;


    // lvds_if_fifo u_lvds_if_fifo_rx (
    //     .wr_clk(rx_clk_bufg_2),            // input wire wr_clk
    //     .rd_clk(radio_clk),            // input wire rd_clk
    //     .din({adc_data_i0_r, adc_data_q0_r, adc_data_i1_r, adc_data_q1_r}),                  // input wire [47 : 0] din
    //     .wr_en(adc_valid_r & (~full)),              // input wire wr_en
    //     .rd_en(~empty),              // input wire rd_en
    //     .dout({adc_data_i0, adc_data_q0, adc_data_i1, adc_data_q1}),                // output wire [47 : 0] dout
    //     .full(full),                // output wire full
    //     .empty(empty)              // output wire empty
    // );


    async_fifo#(
        .DSIZE  ( 48 ),
        .ASIZE  ( 6 ),
        .FALLTHROUGH ( "TRUE" )
    )u_async_fifo_rx(
        .wclk   ( rx_clk_bufg_2   ),
        .wrst_n ( ~rst ),
        .winc   ( adc_valid_r & (~full)   ),
        .wdata  ( {adc_data_i0_r, adc_data_q0_r, adc_data_i1_r, adc_data_q1_r}  ),
        .wfull  (   ),
        .awfull ( full ),
        .rclk   ( radio_clk   ),
        .rrst_n ( ~rst ),
        .rinc   ( ~empty   ),
        .rdata  ( {adc_data_i0, adc_data_q0, adc_data_i1, adc_data_q1}  ),
        .rempty ( empty ),
        .arempty  (   )
    );

    assign adc_data_valid =  ~empty;



    // wire [255:0] probe0;
    // assign probe0 = {
    //     mimo,
    //     delay_value,
    //     delay_load_en,
    //     data_clk_ce,
        
    //     wr_rst_busy     ,
    //     rd_rst_busy     ,
    //     full        ,
    //     empty       ,
    //     fifo_busy       ,
    //     rx_frame_shift  ,
    //     rx_data_shift_i ,
    //     rx_data_shift_q ,

    //     adc_valid_r ,
    //     adc_data_i0_r   ,
    //     adc_data_q0_r   ,
    //     adc_data_i1_r   ,
    //     adc_data_q1_r   
    // };
    // ila_0 u_ila_lvds_rx (
    //     .clk(ref_clk), // input wire clk


    //     .probe0(probe0) // input wire [255:0] probe0
    // );
endmodule
