// --------------------------------------------------------------------------------
// Copyright (c) 2019 ~ 2022 by MicroPhase Technologies Inc. 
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
// Major Functions:	
//	Map DDR3 SDRAM into a deep fifo, there are 2 small fifo for buffer small packet,
// 	if the small reaches to it's threshold, the huge fifo module will work.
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
// 2022-10-09     Chaochen Wei  1.0         Original
// 
// 
// --------------------------------------------------------------------------------
// --------------------------------------------------------------------------------
`timescale 1 ns / 1 ps

module deepfifo_module
#(
	parameter log2_ram_size_addr = 26,
	parameter [31:0] RAM_SIZE_BYTES = (32'd1 << log2_ram_size_addr),
	parameter log2_fifo_words = 9,
	parameter fifo_pre_threshold = 128,
	parameter fifo_post_threshold = 128,
	parameter FIFO_DATA_WIDTH = 64,
	parameter [15:0] VFIFO_PACKET_TYPE = 16'h5504,
	parameter [7:0]  VFIFO_PACKET_SID  = 8'h50,
	parameter integer INPUT_PAUSE_ENABLE = 0,
	parameter [31:0] INPUT_PAUSE_LEVEL = 32'hffff_ffff,
	parameter [31:0] INPUT_RESUME_LEVEL = 32'd0,

	parameter  C_M_AXI_TARGET_SLAVE_BASE_ADDR	= 32'h00000000,
	parameter integer C_M_AXI_BURST_LEN	= 128,
	parameter integer C_M_AXI_ID_WIDTH	= 1,
	parameter integer C_M_AXI_ADDR_WIDTH	= 32,
	parameter integer C_M_AXI_DATA_WIDTH	= 64,
	parameter integer C_M_AXI_AWUSER_WIDTH	= 1,
	parameter integer C_M_AXI_ARUSER_WIDTH	= 1,
	parameter integer C_M_AXI_WUSER_WIDTH	= 1,
	parameter integer C_M_AXI_RUSER_WIDTH	= 1,
	parameter integer C_M_AXI_BUSER_WIDTH	= 1 
)(

	
	//----------------user pre fifo interface------------------
	input  	wire							fifo_clk			,
	input 	wire 							fifo_rst 			,

	input 	wire							fifo_pre_tvalid		,
	output 	wire    						fifo_pre_tready		,
	input 	wire[FIFO_DATA_WIDTH -1:0]		fifo_pre_tdata		,
	output 	wire [log2_fifo_words-1:0] 		fifo_pre_wr_count	,

	output 	wire							fifo_post_tvalid 	,
	input 	wire							fifo_post_tready 	,
	output 	wire[FIFO_DATA_WIDTH -1:0]		fifo_post_tdata  	,
	output 	wire 							fifo_post_tlast 	,
	output 	wire [log2_fifo_words-1:0] 		fifo_post_rd_count	,
	output 	wire  [31:0]					buffer_used,
	input   wire                            flush_request,
	output  wire                            core_idle,
	output  wire [15:0]                     debug_status,


	//----------------user post fifo interface------------------

	//----------------axi mm interface------------------
	// Global Clock Signal.
	input wire  M_AXI_ACLK,
	input wire  M_AXI_ARESETN,
	output wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_AWID,
	output wire [C_M_AXI_ADDR_WIDTH-1 : 0] M_AXI_AWADDR,
	output wire [7 : 0] M_AXI_AWLEN,
	output wire [2 : 0] M_AXI_AWSIZE,
	output wire [1 : 0] M_AXI_AWBURST,
	output wire  M_AXI_AWLOCK,
	output wire [3 : 0] M_AXI_AWCACHE,
	output wire [2 : 0] M_AXI_AWPROT,
	output wire [3 : 0] M_AXI_AWQOS,
	output wire [C_M_AXI_AWUSER_WIDTH-1 : 0] M_AXI_AWUSER,
	output wire  M_AXI_AWVALID,
	input wire  M_AXI_AWREADY,
	output wire [C_M_AXI_DATA_WIDTH-1 : 0] M_AXI_WDATA,
	output wire [C_M_AXI_DATA_WIDTH/8-1 : 0] M_AXI_WSTRB,
	output wire  M_AXI_WLAST,
	output wire [C_M_AXI_WUSER_WIDTH-1 : 0] M_AXI_WUSER,
	output wire  M_AXI_WVALID,
	input wire  M_AXI_WREADY,
	input wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_BID,
	input wire [1 : 0] M_AXI_BRESP,
	input wire [C_M_AXI_BUSER_WIDTH-1 : 0] M_AXI_BUSER,
	input wire  M_AXI_BVALID,
	output wire  M_AXI_BREADY,
	output wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_ARID,
	output wire [C_M_AXI_ADDR_WIDTH-1 : 0] M_AXI_ARADDR,
	output wire [7 : 0] M_AXI_ARLEN,
	output wire [2 : 0] M_AXI_ARSIZE,
	output wire [1 : 0] M_AXI_ARBURST,
	output wire  M_AXI_ARLOCK,
	output wire [3 : 0] M_AXI_ARCACHE,
	output wire [2 : 0] M_AXI_ARPROT,
	output wire [3 : 0] M_AXI_ARQOS,
	output wire [C_M_AXI_ARUSER_WIDTH-1 : 0] M_AXI_ARUSER,
	output wire  M_AXI_ARVALID,
	input wire  M_AXI_ARREADY,
	input wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_RID,
	input wire [C_M_AXI_DATA_WIDTH-1 : 0] M_AXI_RDATA,
	input wire [1 : 0] M_AXI_RRESP,
	input wire  M_AXI_RLAST,
	input wire [C_M_AXI_RUSER_WIDTH-1 : 0] M_AXI_RUSER,
	input wire  M_AXI_RVALID,
	output wire  M_AXI_RREADY
);	

	localparam FIFO_PRE_WR_DEPTH = 1 << log2_fifo_words;
	localparam FIFO_PRE_RD_DEPTH = FIFO_PRE_WR_DEPTH*FIFO_DATA_WIDTH/C_M_AXI_DATA_WIDTH;
	localparam FIFO_PRE_RD_DATA_COUNT_WIDTH = $clog2(FIFO_PRE_WR_DEPTH*FIFO_DATA_WIDTH/C_M_AXI_DATA_WIDTH)+1;


	localparam FIFO_POST_WR_DEPTH = FIFO_PRE_RD_DEPTH;
	localparam FIFO_POST_WR_DATA_COUNT_WIDTH = FIFO_PRE_RD_DATA_COUNT_WIDTH;

	wire 	    					fifo_pre_wr_en			;
	wire 	    					fifo_pre_full			;
	wire [FIFO_DATA_WIDTH -1:0] 	fifo_pre_din			;
	
	wire  			        		fifo_pre_rd_en			;
	wire 			            	fifo_pre_empty			;
	wire [C_M_AXI_DATA_WIDTH-1:0] 	fifo_pre_dout			;
	wire [FIFO_PRE_RD_DATA_COUNT_WIDTH-1:0] 		fifo_pre_rd_count		;
	
	wire  			        		fifo_post_wr_en			;
	wire 			            	fifo_post_full			;
	wire  [C_M_AXI_DATA_WIDTH-1:0] 	fifo_post_din			;
	wire [FIFO_POST_WR_DATA_COUNT_WIDTH-1:0] 		fifo_post_wr_count		;

	wire         					fifo_post_rd_en			;
	wire         					fifo_post_empty			;
	wire [FIFO_DATA_WIDTH -1:0] 	fifo_post_dout			;
	



	wire 			fifo_pre_wr_rst_busy;
	wire 			fifo_pre_rd_rst_busy;
	wire 			fifo_post_wr_rst_busy;
	wire 			fifo_post_rd_rst_busy;

	reg             input_pause_axi;
	reg     [1:0]   input_pause_fifo_sync;
	wire            input_pause_fifo;


    assign input_pause_fifo = input_pause_fifo_sync[1];
    assign fifo_pre_tready = (~fifo_pre_full) & (~input_pause_fifo);
    assign fifo_pre_wr_en = fifo_pre_tready & fifo_pre_tvalid;
    assign fifo_pre_din = fifo_pre_tdata;

	always @(posedge M_AXI_ACLK) begin
		if (M_AXI_ARESETN == 1'b0) begin
			input_pause_axi <= 1'b0;
		end else if (INPUT_PAUSE_ENABLE != 0 && buffer_used >= INPUT_PAUSE_LEVEL) begin
			input_pause_axi <= 1'b1;
		end else if (INPUT_PAUSE_ENABLE == 0 || buffer_used <= INPUT_RESUME_LEVEL) begin
			input_pause_axi <= 1'b0;
		end
	end

	always @(posedge fifo_clk) begin
		if (fifo_rst == 1'b1) begin
			input_pause_fifo_sync <= 2'b00;
		end else begin
			input_pause_fifo_sync <= {input_pause_fifo_sync[0], input_pause_axi};
		end
	end

	// async_fifo_2clk_al # (
	// 	.DATA_WIDTH_W(FIFO_DATA_WIDTH),
	// 	.DATA_WIDTH_R(C_M_AXI_DATA_WIDTH),
	// 	.ADDR_WIDTH_W(log2_fifo_words),
	// 	.ADDR_WIDTH_R(log2_fifo_words)
	// )
	// async_fifo_2clk_al_inst_pre (
	// 	.rst(fifo_rst),
	// 	.clkw(fifo_clk),
	// 	.clkr(M_AXI_ACLK),
	// 	.we(fifo_pre_wr_en),
	// 	.di(fifo_pre_din),
	// 	.re(fifo_pre_rd_en),
	// 	.dout(fifo_pre_dout),
	// 	.valid(),
	// 	.full_flag(fifo_pre_full),
	// 	.empty_flag(fifo_pre_empty),
	// 	.afull(),
	// 	.aempty(),
	// 	.wrusedw(fifo_pre_wr_count),
	// 	.rdusedw(fifo_pre_rd_count),
	// 	.wr_rst_done()
	// );

	generate
		if (FIFO_DATA_WIDTH == C_M_AXI_DATA_WIDTH) begin : gen_pre_fifo_same_width
			fifo_2clk_for_vifo async_fifo_2clk_al_inst_pre (
				.rst(fifo_rst),
				.wr_clk(fifo_clk),
				.rd_clk(M_AXI_ACLK),
				.din(fifo_pre_din),
				.wr_en(fifo_pre_wr_en),
				.rd_en(fifo_pre_rd_en),
				.dout(fifo_pre_dout),
				.full(fifo_pre_full),
				.empty(fifo_pre_empty),
				.rd_data_count(fifo_pre_rd_count),
				.wr_data_count(fifo_pre_wr_count),
				.wr_rst_busy(),
				.rd_rst_busy()
			);
		end else begin : gen_pre_fifo_width_conv
			xpm_fifo_async #(
				.CDC_SYNC_STAGES     (2),
				.DOUT_RESET_VALUE    ("0"),
				.ECC_MODE            ("no_ecc"),
				.FIFO_MEMORY_TYPE    ("auto"),
				.FIFO_READ_LATENCY   (0),
				.FIFO_WRITE_DEPTH    (FIFO_PRE_WR_DEPTH),
				.FULL_RESET_VALUE    (0),
				.PROG_FULL_THRESH    (FIFO_PRE_WR_DEPTH - (FIFO_PRE_WR_DEPTH >> 2)),
				.RD_DATA_COUNT_WIDTH (FIFO_PRE_RD_DATA_COUNT_WIDTH),
				.READ_DATA_WIDTH     (C_M_AXI_DATA_WIDTH),
				.READ_MODE           ("fwft"),
				.RELATED_CLOCKS      (0),
				.USE_ADV_FEATURES    ("0707"),
				.WAKEUP_TIME         (0),
				.WRITE_DATA_WIDTH    (FIFO_DATA_WIDTH),
				.WR_DATA_COUNT_WIDTH (log2_fifo_words)
			) async_fifo_2clk_al_inst_pre (
				.almost_empty        (),
				.almost_full         (),
				.data_valid          (),
				.dbiterr             (),
				.dout                (fifo_pre_dout),
				.empty               (fifo_pre_empty),
				.full                (fifo_pre_full),
				.overflow            (),
				.rd_data_count       (fifo_pre_rd_count),
				.rd_rst_busy         (),
				.sbiterr             (),
				.underflow           (),
				.wr_ack              (),
				.wr_data_count       (fifo_pre_wr_count),
				.wr_rst_busy         (),
				.din                 (fifo_pre_din),
				.injectdbiterr       (1'b0),
				.injectsbiterr       (1'b0),
				.rd_clk              (M_AXI_ACLK),
				.rd_en               (fifo_pre_rd_en),
				.rst                 (fifo_rst),
				.sleep               (1'b0),
				.wr_clk              (fifo_clk),
				.wr_en               (fifo_pre_wr_en)
			);
		end
	endgenerate

	// xpm_fifo_async #(
	// 	.CDC_SYNC_STAGES	(2),       
	// 	.DOUT_RESET_VALUE	("0"),    
	// 	.ECC_MODE			("no_ecc"),       
	// 	.FIFO_MEMORY_TYPE	("auto"), 
	// 	.FIFO_READ_LATENCY	(0),     
	// 	.FIFO_WRITE_DEPTH	(FIFO_PRE_WR_DEPTH),   
	// 	.FULL_RESET_VALUE	(0),      
	// 	.PROG_FULL_THRESH	(FIFO_PRE_WR_DEPTH-(FIFO_PRE_WR_DEPTH>>2)),     
	// 	.RD_DATA_COUNT_WIDTH(FIFO_PRE_RD_DATA_COUNT_WIDTH),   
	// 	.READ_DATA_WIDTH	(C_M_AXI_DATA_WIDTH), // AXI_STREAM_MASTER_WIDTH*8),      
	// 	.READ_MODE			("fwft"),         
	// 	.RELATED_CLOCKS		(0),        
	// 	// .SIM_ASSERT_CHK		(0),        
	// 	.USE_ADV_FEATURES	("0707"), 
	// 	.WAKEUP_TIME		(0),           
	// 	.WRITE_DATA_WIDTH	(FIFO_DATA_WIDTH),     
	// 	.WR_DATA_COUNT_WIDTH	(log2_fifo_words)    
	// )
	// xpm_fifo_async_inst_pre (
	// 	.almost_empty		(),
	// 	.almost_full		(),
	// 	.data_valid			(),
	// 	.dbiterr			(),
	// 	.dout				(fifo_pre_dout),
	// 	.empty				(fifo_pre_empty),
	// 	.full				(fifo_pre_full),
	// 	.overflow			(),
	// 	.rd_data_count		(fifo_pre_rd_count),
	// 	.rd_rst_busy		(fifo_pre_rd_rst_busy),
	// 	.sbiterr			(),
	// 	.underflow			(),
	// 	.wr_ack				(),
	// 	.wr_data_count		(fifo_pre_wr_count),
	// 	.wr_rst_busy		(fifo_pre_wr_rst_busy),
	// 	.din				(fifo_pre_din),
	// 	.injectdbiterr		(0),
	// 	.injectsbiterr		(0),
	// 	.rd_clk				(M_AXI_ACLK),
	// 	.rd_en				(fifo_pre_rd_en),
	// 	.rst				(fifo_rst),
	// 	.sleep				(0),
	// 	.wr_clk				(fifo_clk),
	// 	.wr_en				(fifo_pre_wr_en)
	// );


	deep_fifo_core #(
		.log2_ram_size_addr(log2_ram_size_addr),
		.RAM_SIZE_BYTES(RAM_SIZE_BYTES),
		.FIFO_POST_WR_DATA_COUNT_WIDTH(FIFO_POST_WR_DATA_COUNT_WIDTH),
		.fifo_pre_threshold(fifo_pre_threshold),	
		.fifo_post_threshold(fifo_post_threshold),	

		.C_M_AXI_TARGET_SLAVE_BASE_ADDR(C_M_AXI_TARGET_SLAVE_BASE_ADDR),
		.C_M_AXI_BURST_LEN(C_M_AXI_BURST_LEN),
		.C_M_AXI_ID_WIDTH(C_M_AXI_ID_WIDTH),
		.C_M_AXI_ADDR_WIDTH(C_M_AXI_ADDR_WIDTH),
		.C_M_AXI_DATA_WIDTH(C_M_AXI_DATA_WIDTH),
		.C_M_AXI_AWUSER_WIDTH(C_M_AXI_AWUSER_WIDTH),
		.C_M_AXI_ARUSER_WIDTH(C_M_AXI_ARUSER_WIDTH),
		.C_M_AXI_WUSER_WIDTH(C_M_AXI_WUSER_WIDTH),
		.C_M_AXI_RUSER_WIDTH(C_M_AXI_RUSER_WIDTH),
		.C_M_AXI_BUSER_WIDTH(C_M_AXI_BUSER_WIDTH)	
		)u_deep_fifo_core(
		.fifo_pre_rd_en         ( fifo_pre_rd_en      ),
		.fifo_pre_empty         ( fifo_pre_empty      ),
		.fifo_pre_dout          ( fifo_pre_dout       ),
		.fifo_pre_rd_count      ( fifo_pre_rd_count   ),
		.fifo_post_wr_en        ( fifo_post_wr_en     ),
		.fifo_post_full         ( fifo_post_full      ),
		.fifo_post_din          ( fifo_post_din       ),
		.fifo_post_wr_count     ( fifo_post_wr_count  ),
		.buffer_used 			( buffer_used 		  ),
		.flush_request          ( flush_request       ),
		.core_idle              ( core_idle           ),
		.debug_status           ( debug_status        ),

		.M_AXI_ACLK             ( M_AXI_ACLK          ),
		.M_AXI_ARESETN          ( M_AXI_ARESETN       ),
		.M_AXI_AWID             ( M_AXI_AWID          ),
		.M_AXI_AWADDR           ( M_AXI_AWADDR        ),
		.M_AXI_AWLEN            ( M_AXI_AWLEN         ),
		.M_AXI_AWSIZE           ( M_AXI_AWSIZE        ),
		.M_AXI_AWBURST          ( M_AXI_AWBURST       ),
		.M_AXI_AWLOCK           ( M_AXI_AWLOCK        ),
		.M_AXI_AWCACHE          ( M_AXI_AWCACHE       ),
		.M_AXI_AWPROT           ( M_AXI_AWPROT        ),
		.M_AXI_AWQOS            ( M_AXI_AWQOS         ),
		.M_AXI_AWUSER           ( M_AXI_AWUSER        ),
		.M_AXI_AWVALID          ( M_AXI_AWVALID       ),
		.M_AXI_AWREADY          ( M_AXI_AWREADY       ),
		.M_AXI_WDATA            ( M_AXI_WDATA         ),
		.M_AXI_WSTRB            ( M_AXI_WSTRB         ),
		.M_AXI_WLAST            ( M_AXI_WLAST         ),
		.M_AXI_WUSER            ( M_AXI_WUSER         ),
		.M_AXI_WVALID           ( M_AXI_WVALID        ),
		.M_AXI_WREADY           ( M_AXI_WREADY        ),
		.M_AXI_BID              ( M_AXI_BID           ),
		.M_AXI_BRESP            ( M_AXI_BRESP         ),
		.M_AXI_BUSER            ( M_AXI_BUSER         ),
		.M_AXI_BVALID           ( M_AXI_BVALID        ),
		.M_AXI_BREADY           ( M_AXI_BREADY        ),
		.M_AXI_ARID             ( M_AXI_ARID          ),
		.M_AXI_ARADDR           ( M_AXI_ARADDR        ),
		.M_AXI_ARLEN            ( M_AXI_ARLEN         ),
		.M_AXI_ARSIZE           ( M_AXI_ARSIZE        ),
		.M_AXI_ARBURST          ( M_AXI_ARBURST       ),
		.M_AXI_ARLOCK           ( M_AXI_ARLOCK        ),
		.M_AXI_ARCACHE          ( M_AXI_ARCACHE       ),
		.M_AXI_ARPROT           ( M_AXI_ARPROT        ),
		.M_AXI_ARQOS            ( M_AXI_ARQOS         ),
		.M_AXI_ARUSER           ( M_AXI_ARUSER        ),
		.M_AXI_ARVALID          ( M_AXI_ARVALID       ),
		.M_AXI_ARREADY          ( M_AXI_ARREADY       ),
		.M_AXI_RID              ( M_AXI_RID           ),
		.M_AXI_RDATA            ( M_AXI_RDATA         ),
		.M_AXI_RRESP            ( M_AXI_RRESP         ),
		.M_AXI_RLAST            ( M_AXI_RLAST         ),
		.M_AXI_RUSER            ( M_AXI_RUSER         ),
		.M_AXI_RVALID           ( M_AXI_RVALID        ),
		.M_AXI_RREADY           ( M_AXI_RREADY        )
	);



	// async_fifo_2clk_al # (
	// 	.DATA_WIDTH_W(C_M_AXI_DATA_WIDTH),
	// 	.DATA_WIDTH_R(FIFO_DATA_WIDTH),
	// 	.ADDR_WIDTH_W(log2_fifo_words),
	// 	.ADDR_WIDTH_R(log2_fifo_words)
	// )
	// async_fifo_2clk_al_inst_post (
	// 	.rst(fifo_rst),
	// 	.clkw(M_AXI_ACLK),
	// 	.clkr(fifo_clk),
	// 	.we(fifo_post_wr_en),
	// 	.di(fifo_post_din),
	// 	.re(fifo_post_rd_en),
	// 	.dout(fifo_post_dout),
	// 	.valid(),
	// 	.full_flag(fifo_post_full),
	// 	.empty_flag(fifo_post_empty),
	// 	.afull(),
	// 	.aempty(),
	// 	.wrusedw(fifo_post_wr_count),
	// 	.rdusedw(fifo_post_rd_count),
	// 	.wr_rst_done()
	// );


	generate
		if (FIFO_DATA_WIDTH == C_M_AXI_DATA_WIDTH) begin : gen_post_fifo_same_width
			fifo_2clk_for_vifo async_fifo_2clk_al_inst_post (
				.rst(fifo_rst),
				.wr_clk(fifo_clk),
				.rd_clk(M_AXI_ACLK),
				.din(fifo_post_din),
				.wr_en(fifo_post_wr_en),
				.rd_en(fifo_post_rd_en),
				.dout(fifo_post_dout),
				.full(fifo_post_full),
				.empty(fifo_post_empty),
				.rd_data_count(fifo_post_rd_count),
				.wr_data_count(fifo_post_wr_count),
				.wr_rst_busy(),
				.rd_rst_busy()
			);
		end else begin : gen_post_fifo_width_conv
			xpm_fifo_async #(
				.CDC_SYNC_STAGES     (2),
				.DOUT_RESET_VALUE    ("0"),
				.ECC_MODE            ("no_ecc"),
				.FIFO_MEMORY_TYPE    ("auto"),
				.FIFO_READ_LATENCY   (0),
				.FIFO_WRITE_DEPTH    (FIFO_POST_WR_DEPTH),
				.FULL_RESET_VALUE    (0),
				.PROG_FULL_THRESH    (FIFO_POST_WR_DEPTH - (FIFO_POST_WR_DEPTH >> 2)),
				.RD_DATA_COUNT_WIDTH (log2_fifo_words),
				.READ_DATA_WIDTH     (FIFO_DATA_WIDTH),
				.READ_MODE           ("fwft"),
				.RELATED_CLOCKS      (0),
				.USE_ADV_FEATURES    ("0707"),
				.WAKEUP_TIME         (0),
				.WRITE_DATA_WIDTH    (C_M_AXI_DATA_WIDTH),
				.WR_DATA_COUNT_WIDTH (FIFO_POST_WR_DATA_COUNT_WIDTH)
			) async_fifo_2clk_al_inst_post (
				.almost_empty        (),
				.almost_full         (),
				.data_valid          (),
				.dbiterr             (),
				.dout                (fifo_post_dout),
				.empty               (fifo_post_empty),
				.full                (fifo_post_full),
				.overflow            (),
				.rd_data_count       (fifo_post_rd_count),
				.rd_rst_busy         (),
				.sbiterr             (),
				.underflow           (),
				.wr_ack              (),
				.wr_data_count       (fifo_post_wr_count),
				.wr_rst_busy         (),
				.din                 (fifo_post_din),
				.injectdbiterr       (1'b0),
				.injectsbiterr       (1'b0),
				.rd_clk              (fifo_clk),
				.rd_en               (fifo_post_rd_en),
				.rst                 (fifo_rst),
				.sleep               (1'b0),
				.wr_clk              (M_AXI_ACLK),
				.wr_en               (fifo_post_wr_en)
			);
		end
	endgenerate


	// xpm_fifo_async #(
	// 	.CDC_SYNC_STAGES	(2),       
	// 	.DOUT_RESET_VALUE	("0"),    
	// 	.ECC_MODE			("no_ecc"),       
	// 	.FIFO_MEMORY_TYPE	("auto"), 
	// 	.FIFO_READ_LATENCY	(0),     
	// 	.FIFO_WRITE_DEPTH	(FIFO_POST_WR_DEPTH),   
	// 	.FULL_RESET_VALUE	(0),      
	// 	.PROG_FULL_THRESH	(FIFO_POST_WR_DEPTH-(FIFO_POST_WR_DEPTH>>2)),     
	// 	.RD_DATA_COUNT_WIDTH(log2_fifo_words),   
	// 	.READ_DATA_WIDTH	(FIFO_DATA_WIDTH), // AXI_STREAM_MASTER_WIDTH*8),      
	// 	.READ_MODE			("fwft"),         
	// 	.RELATED_CLOCKS		(0),        
	// 	// .SIM_ASSERT_CHK		(0),        
	// 	.USE_ADV_FEATURES	("0707"), 
	// 	.WAKEUP_TIME		(0),           
	// 	.WRITE_DATA_WIDTH	(C_M_AXI_DATA_WIDTH),     
	// 	.WR_DATA_COUNT_WIDTH(FIFO_POST_WR_DATA_COUNT_WIDTH)    
	// )
	// xpm_fifo_async_inst_post (
	// 	.almost_empty		(),
	// 	.almost_full		(),
	// 	.data_valid			(),
	// 	.dbiterr			(),
	// 	.dout				(fifo_post_dout),
	// 	.empty				(fifo_post_empty),
	// 	.full				(fifo_post_full),
	// 	.overflow			(),
	// 	.rd_data_count		(fifo_post_rd_count),
	// 	.rd_rst_busy		(fifo_post_rd_rst_busy),
	// 	.sbiterr			(),
	// 	.underflow			(),
	// 	.wr_ack				(),
	// 	.wr_data_count		(fifo_post_wr_count),
	// 	.wr_rst_busy		(fifo_post_wr_rst_busy),
	// 	.din				(fifo_post_din),
	// 	.injectdbiterr		(0),
	// 	.injectsbiterr		(0),
	// 	.rd_clk				(fifo_clk),
	// 	.rd_en				(fifo_post_rd_en),
	// 	.rst				(fifo_rst),
	// 	.sleep				(0),
	// 	.wr_clk				(M_AXI_ACLK),
	// 	.wr_en				(fifo_post_wr_en)
	// );

	wire							i_tvalid 	;
	wire							i_tready 	;
	wire[FIFO_DATA_WIDTH -1:0]		i_tdata  	;

	assign fifo_post_rd_en = (i_tvalid & i_tready);
	assign i_tvalid = (~fifo_post_empty);
	assign i_tdata = fifo_post_dout;

	defrmaer_from_vfifo #(
		.PACKET_TYPE_DATA ( VFIFO_PACKET_TYPE ),
		.DATA_SID         ( VFIFO_PACKET_SID  )
	) u_defrmaer_from_vfifo(
		.clk        ( fifo_clk        ),
		.rst        ( fifo_rst        ),
		.i_tdata    ( i_tdata    ),
		.i_tvalid   ( i_tvalid   ),
		.i_tready   ( i_tready   ),
		.tx_tdata   ( fifo_post_tdata   ),
		.tx_tlast   ( fifo_post_tlast   ),
		.tx_tvalid  ( fifo_post_tvalid  ),
		.tx_tready  ( fifo_post_tready  )
	);

endmodule
