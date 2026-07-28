
`timescale 1 ns / 1 ps

	module axi_sample_buffer_v1_0_M00_AXI #
	(
		// Users to add parameters here

		// User parameters ends
		// Do not modify the parameters beyond this line

		// Base address of targeted slave
		parameter  C_M_TARGET_SLAVE_BASE_ADDR	= 32'h40000000,
		// Burst Length. Supports 1, 2, 4, 8, 16, 32, 64, 128, 256 burst lengths
		parameter integer C_M_AXI_BURST_LEN	= 16,
		// Thread ID Width
		parameter integer C_M_AXI_ID_WIDTH	= 1,
		// Width of Address Bus
		parameter integer C_M_AXI_ADDR_WIDTH	= 32,
		// Width of Data Bus
		parameter integer C_M_AXI_DATA_WIDTH	= 32,
		// Width of User Write Address Bus
		parameter integer C_M_AXI_AWUSER_WIDTH	= 0,
		// Width of User Read Address Bus
		parameter integer C_M_AXI_ARUSER_WIDTH	= 0,
		// Width of User Write Data Bus
		parameter integer C_M_AXI_WUSER_WIDTH	= 0,
		// Width of User Read Data Bus
		parameter integer C_M_AXI_RUSER_WIDTH	= 0,
		// Width of User Response Bus
		parameter integer C_M_AXI_BUSER_WIDTH	= 0
	)
	(
		// Users to add ports here
		input	wire 				radio_clk 	,
		input 	wire 				radio_rst 	,
		input 	wire	[31:0]		tx_to_ram_tdata		,
		input 	wire 				tx_to_ram_tvalid	,
		output 	wire 				tx_to_ram_tready	,
		output 	reg 				dram_is_empty		,
		output 	wire 				dram_is_ready 		, 				
		
		input 	wire 				dma_clk 		,
		input 	wire 				dma_tready 		,
		output 	wire 				dma_tvalid		,
		output 	wire 				dma_tlast		,
		output 	wire 	[63:0]		dma_tdata		,
		output 	wire 	[7:0]		dma_tkeep		,

		input 	wire 	[31:0]		dma_block_size	,
		output 	reg 	[31:0]		transfered_len  ,
		input 	wire 	[31:0]		cyclic_length	,	// align to 2048 Bytes
		input 	wire 				cyclic_update	,	// cyclic buffer update flag
		input 	wire 				cyclic_mode_en 	,	// cyclic mode enable
		// User ports ends
		// Do not modify the ports beyond this line

		// Global Clock Signal.
		input wire  M_AXI_ACLK,
		// Global Reset Singal. This Signal is Active Low
		input wire  M_AXI_ARESETN,
		// Master Interface Write Address ID
		output wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_AWID,
		// Master Interface Write Address
		output wire [C_M_AXI_ADDR_WIDTH-1 : 0] M_AXI_AWADDR,
		// Burst length. The burst length gives the exact number of transfers in a burst
		output wire [7 : 0] M_AXI_AWLEN,
		// Burst size. This signal indicates the size of each transfer in the burst
		output wire [2 : 0] M_AXI_AWSIZE,
		// Burst type. The burst type and the size information, 
    // determine how the address for each transfer within the burst is calculated.
		output wire [1 : 0] M_AXI_AWBURST,
		// Lock type. Provides additional information about the
    // atomic characteristics of the transfer.
		output wire  M_AXI_AWLOCK,
		// Memory type. This signal indicates how transactions
    // are required to progress through a system.
		output wire [3 : 0] M_AXI_AWCACHE,
		// Protection type. This signal indicates the privilege
    // and security level of the transaction, and whether
    // the transaction is a data access or an instruction access.
		output wire [2 : 0] M_AXI_AWPROT,
		// Quality of Service, QoS identifier sent for each write transaction.
		output wire [3 : 0] M_AXI_AWQOS,
		// Optional User-defined signal in the write address channel.
		output wire [C_M_AXI_AWUSER_WIDTH-1 : 0] M_AXI_AWUSER,
		// Write address valid. This signal indicates that
    // the channel is signaling valid write address and control information.
		output wire  M_AXI_AWVALID,
		// Write address ready. This signal indicates that
    // the slave is ready to accept an address and associated control signals
		input wire  M_AXI_AWREADY,
		// Master Interface Write Data.
		output wire [C_M_AXI_DATA_WIDTH-1 : 0] M_AXI_WDATA,
		// Write strobes. This signal indicates which byte
    // lanes hold valid data. There is one write strobe
    // bit for each eight bits of the write data bus.
		output wire [C_M_AXI_DATA_WIDTH/8-1 : 0] M_AXI_WSTRB,
		// Write last. This signal indicates the last transfer in a write burst.
		output wire  M_AXI_WLAST,
		// Optional User-defined signal in the write data channel.
		output wire [C_M_AXI_WUSER_WIDTH-1 : 0] M_AXI_WUSER,
		// Write valid. This signal indicates that valid write
    // data and strobes are available
		output wire  M_AXI_WVALID,
		// Write ready. This signal indicates that the slave
    // can accept the write data.
		input wire  M_AXI_WREADY,
		// Master Interface Write Response.
		input wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_BID,
		// Write response. This signal indicates the status of the write transaction.
		input wire [1 : 0] M_AXI_BRESP,
		// Optional User-defined signal in the write response channel
		input wire [C_M_AXI_BUSER_WIDTH-1 : 0] M_AXI_BUSER,
		// Write response valid. This signal indicates that the
    // channel is signaling a valid write response.
		input wire  M_AXI_BVALID,
		// Response ready. This signal indicates that the master
    // can accept a write response.
		output wire  M_AXI_BREADY,
		// Master Interface Read Address.
		output wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_ARID,
		// Read address. This signal indicates the initial
    // address of a read burst transaction.
		output wire [C_M_AXI_ADDR_WIDTH-1 : 0] M_AXI_ARADDR,
		// Burst length. The burst length gives the exact number of transfers in a burst
		output wire [7 : 0] M_AXI_ARLEN,
		// Burst size. This signal indicates the size of each transfer in the burst
		output wire [2 : 0] M_AXI_ARSIZE,
		// Burst type. The burst type and the size information, 
    // determine how the address for each transfer within the burst is calculated.
		output wire [1 : 0] M_AXI_ARBURST,
		// Lock type. Provides additional information about the
    // atomic characteristics of the transfer.
		output wire  M_AXI_ARLOCK,
		// Memory type. This signal indicates how transactions
    // are required to progress through a system.
		output wire [3 : 0] M_AXI_ARCACHE,
		// Protection type. This signal indicates the privilege
    // and security level of the transaction, and whether
    // the transaction is a data access or an instruction access.
		output wire [2 : 0] M_AXI_ARPROT,
		// Quality of Service, QoS identifier sent for each read transaction
		output wire [3 : 0] M_AXI_ARQOS,
		// Optional User-defined signal in the read address channel.
		output wire [C_M_AXI_ARUSER_WIDTH-1 : 0] M_AXI_ARUSER,
		// Write address valid. This signal indicates that
    // the channel is signaling valid read address and control information
		output wire  M_AXI_ARVALID,
		// Read address ready. This signal indicates that
    // the slave is ready to accept an address and associated control signals
		input wire  M_AXI_ARREADY,
		// Read ID tag. This signal is the identification tag
    // for the read data group of signals generated by the slave.
		input wire [C_M_AXI_ID_WIDTH-1 : 0] M_AXI_RID,
		// Master Read Data
		input wire [C_M_AXI_DATA_WIDTH-1 : 0] M_AXI_RDATA,
		// Read response. This signal indicates the status of the read transfer
		input wire [1 : 0] M_AXI_RRESP,
		// Read last. This signal indicates the last transfer in a read burst
		input wire  M_AXI_RLAST,
		// Optional User-defined signal in the read address channel.
		input wire [C_M_AXI_RUSER_WIDTH-1 : 0] M_AXI_RUSER,
		// Read valid. This signal indicates that the channel
    // is signaling the required read data.
		input wire  M_AXI_RVALID,
		// Read ready. This signal indicates that the master can
    // accept the read data and response information.
		output wire  M_AXI_RREADY
	);


	// function called clogb2 that returns an integer which has the
	//value of the ceiling of the log base 2

	  // function called clogb2 that returns an integer which has the 
	  // value of the ceiling of the log base 2.                      
	  function integer clogb2 (input integer bit_depth);              
	  begin                                                           
	    for(clogb2=0; bit_depth>0; clogb2=clogb2+1)                   
	      bit_depth = bit_depth >> 1;                                 
	    end                                                           
	  endfunction                                                     

	// C_TRANSACTIONS_NUM is the width of the index counter for 
	// number of write or read transaction.
	 localparam integer C_TRANSACTIONS_NUM = clogb2(C_M_AXI_BURST_LEN-1);

	// Burst length for transactions, in C_M_AXI_DATA_WIDTHs.
	// Non-2^n lengths will eventually cause bursts across 4K address boundaries.
	 localparam integer C_MASTER_LENGTH	= 12;
	// total number of burst transfers is master length divided by burst length and burst size
	 localparam integer C_NO_BURSTS_REQ = C_MASTER_LENGTH-clogb2((C_M_AXI_BURST_LEN*C_M_AXI_DATA_WIDTH/8)-1);

	parameter log2_ram_size_addr = 26;
	parameter log2_fifo_words = 9;
	parameter fifo_pre_threshold = C_M_AXI_BURST_LEN-2;
	parameter fifo_post_threshold = C_M_AXI_BURST_LEN;
	parameter FIFO_DATA_WIDTH = C_M_AXI_DATA_WIDTH;
	localparam FIFO_PRE_WR_DEPTH = 1 << log2_fifo_words;
	localparam FIFO_PRE_RD_DEPTH = FIFO_PRE_WR_DEPTH*FIFO_DATA_WIDTH/C_M_AXI_DATA_WIDTH;
	localparam FIFO_PRE_RD_DATA_COUNT_WIDTH = clogb2(FIFO_PRE_WR_DEPTH*FIFO_DATA_WIDTH/C_M_AXI_DATA_WIDTH)+1;
	localparam FIFO_POST_WR_DATA_COUNT_WIDTH = FIFO_PRE_RD_DATA_COUNT_WIDTH;
	localparam FIFO_POST_WR_DEPTH = FIFO_PRE_RD_DEPTH;


	localparam 	IDLE 			= 3'b001 ;
	localparam	UPDATE_BUFFER 	= 3'b010 ;
	localparam	CYCLIC_TX 	  	= 3'b100 ;

	// AXI4LITE signals
	//AXI4 internal temp signals
	wire [C_M_AXI_ADDR_WIDTH-1 : 0] 	axi_awaddr;
	reg  	axi_awvalid;
	wire [C_M_AXI_DATA_WIDTH-1 : 0] 	axi_wdata;
	wire  	axi_wlast;
	reg  	axi_wvalid;
	reg  	axi_bready;
	wire [C_M_AXI_ADDR_WIDTH-1 : 0] 	axi_araddr;
	reg  	axi_arvalid;
	reg  	axi_rready;

	reg [C_M_AXI_ADDR_WIDTH-1: 0]		wr_ram_addr 		;
	reg [C_M_AXI_ADDR_WIDTH-1: 0]		rd_ram_addr 		;

	reg  						wr_burst_start 		;// axi write busrt start flag
	reg  						axi_wr_work_on 		;// axi write bus working flag
	reg [7: 0] 					cnt_wr_burst		;// axi write burst index
	wire  						add_cnt_wr_burst 	;
	wire  						end_cnt_wr_burst 	;

	reg  						rd_burst_start 		;// axi read burst start flag
	reg  						axi_rd_work_on 		;// axi read bus working flag
	reg [7: 0] 					cnt_rd_burst		;// axi read burst index  
	wire  						add_cnt_rd_burst 	;
	wire  						end_cnt_rd_burst 	;

	reg  						axi_rlast_dly 		;
	wire  						axi_rlast_pos_pls 	;
	wire  						axi_rlast_neg_pls 	;

	reg     [31:0]      cnt_bytes_out  ;
	reg 	[31:0]		cnt_dma_burst	;
	reg     [2:0]       cyclic_update_dma_sync;
	wire                cyclic_update_dma_rise;

	// I/O Connections assignments

	//I/O Connections. Write Address (AW)
	assign M_AXI_AWID	= 2'b1;
	//The AXI address is a concatenation of the target base address + active offset range
	assign M_AXI_AWADDR	= C_M_TARGET_SLAVE_BASE_ADDR + axi_awaddr;
	//Burst LENgth is number of transaction beats, minus 1
	assign M_AXI_AWLEN	= C_M_AXI_BURST_LEN - 1;
	//Size should be C_M_AXI_DATA_WIDTH, in 2^SIZE bytes, otherwise narrow bursts are used
	assign M_AXI_AWSIZE	= clogb2((C_M_AXI_DATA_WIDTH/8)-1);
	//INCR burst type is usually used, except for keyhole bursts
	assign M_AXI_AWBURST	= 2'b01;
	assign M_AXI_AWLOCK	= 1'b0;
	//Update value to 4'b0011 if coherent accesses to be used via the Zynq ACP port. Not Allocated, Modifiable, not Bufferable. Not Bufferable since this example is meant to test memory, not intermediate cache. 
	assign M_AXI_AWCACHE	= 4'b0010;
	assign M_AXI_AWPROT	= 3'h0;
	assign M_AXI_AWQOS	= 4'h0;
	assign M_AXI_AWUSER	= 2'b10;
	assign M_AXI_AWVALID	= axi_awvalid;
	//Write Data(W)
	assign M_AXI_WDATA	= axi_wdata;
	//All bursts are complete and aligned in this example
	assign M_AXI_WSTRB	= {(C_M_AXI_DATA_WIDTH/8){1'b1}};
	assign M_AXI_WLAST	= axi_wlast;
	assign M_AXI_WUSER	= 'b0;
	assign M_AXI_WVALID	= axi_wvalid;
	//Write Response (B)
	assign M_AXI_BREADY	= axi_bready;
	//Read Address (AR)
	assign M_AXI_ARID	= 2'b1;
	assign M_AXI_ARADDR	= C_M_TARGET_SLAVE_BASE_ADDR + axi_araddr;
	//Burst LENgth is number of transaction beats, minus 1
	assign M_AXI_ARLEN	= C_M_AXI_BURST_LEN - 1;
	//Size should be C_M_AXI_DATA_WIDTH, in 2^n bytes, otherwise narrow bursts are used
	assign M_AXI_ARSIZE	= clogb2((C_M_AXI_DATA_WIDTH/8)-1);
	//INCR burst type is usually used, except for keyhole bursts
	assign M_AXI_ARBURST	= 2'b01;
	assign M_AXI_ARLOCK	= 1'b0;
	//Update value to 4'b0011 if coherent accesses to be used via the Zynq ACP port. Not Allocated, Modifiable, not Bufferable. Not Bufferable since this example is meant to test memory, not intermediate cache. 
	assign M_AXI_ARCACHE	= 4'b0010;
	assign M_AXI_ARPROT	= 3'h0;
	assign M_AXI_ARQOS	= 4'h0;
	assign M_AXI_ARUSER	= 2'b10;
	assign M_AXI_ARVALID	= axi_arvalid;
	//Read and Read Response (R)
	assign M_AXI_RREADY	= axi_rready;

	//Burst size in bytes
	localparam burst_size_bytes	= C_M_AXI_BURST_LEN * C_M_AXI_DATA_WIDTH/8;


	wire 	    					fifo_pre_wr_en			;
	wire 	    					fifo_pre_full			;
	wire [FIFO_DATA_WIDTH -1:0] 	fifo_pre_din			;
	
	wire  			        		fifo_pre_rd_en			;
	wire 			            	fifo_pre_empty			;
	wire [C_M_AXI_DATA_WIDTH-1:0] 	fifo_pre_dout			;
	wire [9:0] 						fifo_pre_rd_count		;
	wire [9:0] 						fifo_pre_wr_count		;
	
	wire  			        		fifo_post_wr_en			;
	wire 			            	fifo_post_full			;
	wire  [C_M_AXI_DATA_WIDTH-1:0] 	fifo_post_din			;
	wire [9:0] 						fifo_post_wr_count		;
	wire [9:0] 						fifo_post_rd_count		;

	wire         					fifo_post_rd_en			;
	wire         					fifo_post_empty			;
	wire [FIFO_DATA_WIDTH -1:0] 	fifo_post_dout			;


	wire 			fifo_pre_wr_rst_busy;
	wire 			fifo_pre_rd_rst_busy;
	wire 			fifo_post_wr_rst_busy;
	wire 			fifo_post_rd_rst_busy;

	reg             tx_pack_half_valid;
	reg [31:0]      tx_pack_first_word;
	wire            tx_to_ram_fire;

	assign tx_to_ram_tready = ~fifo_pre_full;
	assign tx_to_ram_fire = cyclic_mode_en ? tx_to_ram_tvalid & tx_to_ram_tready : 1'b0;
	assign fifo_pre_wr_en = tx_to_ram_fire & tx_pack_half_valid;
	assign fifo_pre_din = {tx_to_ram_tdata, tx_pack_first_word};

	always @(posedge radio_clk) begin
		if (radio_rst || ~cyclic_mode_en) begin
			tx_pack_half_valid <= 1'b0;
			tx_pack_first_word <= 32'd0;
		end else if (tx_to_ram_fire) begin
			if (tx_pack_half_valid) begin
				tx_pack_half_valid <= 1'b0;
			end else begin
				tx_pack_half_valid <= 1'b1;
				tx_pack_first_word <= tx_to_ram_tdata;
			end
		end
	end


	sample_buffer_data_fifo fifo_pre (
		.rst(~M_AXI_ARESETN),                      // input wire rst
		.wr_clk(radio_clk),                // input wire wr_clk
		.rd_clk(M_AXI_ACLK),                // input wire rd_clk
		.din(fifo_pre_din),                      // input wire [63 : 0] din
		.wr_en(fifo_pre_wr_en),                  // input wire wr_en
		.rd_en(fifo_pre_rd_en),                  // input wire rd_en
		.dout(fifo_pre_dout),                    // output wire [63 : 0] dout
		.full(fifo_pre_full),                    // output wire full
		.empty(fifo_pre_empty),                  // output wire empty
		.rd_data_count(fifo_pre_rd_count),  // output wire [9 : 0] rd_data_count
		.wr_data_count(fifo_pre_wr_count),  // output wire [9 : 0] wr_data_count
		.wr_rst_busy(fifo_pre_wr_rst_busy),      // output wire wr_rst_busy
		.rd_rst_busy(fifo_pre_rd_rst_busy)      // output wire rd_rst_busy
	);

	//====================================================
	// M_AXI_CLK domain
	//====================================================
	reg 	[31:0]		cyclic_length_ff1	;
	reg 				cyclic_update_ff1	;
	reg 	[31:0]		cyclic_length_ff2	;
	reg 				cyclic_update_ff2	;

	reg 	[2:0]		state 				;
	reg 	[31:0]		cnt_wr_bytes		;
	reg 	[31:0]		cnt_rd_bytes		;

	wire 				cyclic_update_rpls;

	always @(posedge M_AXI_ACLK or negedge M_AXI_ARESETN) begin
		if (M_AXI_ARESETN==1'b0) begin
			{cyclic_length_ff2, cyclic_length_ff1} <= 'd0;
			{cyclic_update_ff2, cyclic_update_ff1} <= 2'b00;
		end else begin
			{cyclic_length_ff2, cyclic_length_ff1} <= {cyclic_length_ff1, cyclic_length};
			{cyclic_update_ff2, cyclic_update_ff1} <= {cyclic_update_ff1, cyclic_update};
	      end                                                                      
	  end     

	assign cyclic_update_rpls = (~cyclic_update_ff2) & cyclic_update_ff1;


	//----------------state  machine------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			state <= IDLE;
	      end                                                              
		else if(cyclic_mode_en == 1'b1)begin
			case (state)
				IDLE : begin
					if (cyclic_update_rpls == 1'b1) begin
						state <= UPDATE_BUFFER;
	      end                                                              
				end

				UPDATE_BUFFER: begin
					if ((wr_ram_addr == cyclic_length_ff2-burst_size_bytes) && end_cnt_wr_burst) begin
						state <= CYCLIC_TX;
					end
				end

				CYCLIC_TX : begin
					if ((rd_ram_addr == cyclic_length_ff2-burst_size_bytes) && end_cnt_rd_burst) begin
						state <= IDLE;
					end
				end

				default : begin
					state <= IDLE;
				end
				
			endcase
		end else begin
			state <= IDLE;
		end
	end

	//----------------wr_burst_start------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			wr_burst_start <= 1'b0;
	      end                                                                           
		else if ((fifo_pre_rd_count >= fifo_pre_threshold) && (axi_wr_work_on == 1'b0) && (state == UPDATE_BUFFER)) begin
			// the axi bus is not working and  the pre fifo has enough data for bust
			wr_burst_start <= 1'b1;
	      end                                                                           
		else begin
			wr_burst_start <= 1'b0;
		end
	end

	//----------------axi_wr_worn_on------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			axi_wr_work_on <= 1'b0;
		end if ((axi_wr_work_on == 1'b1) && (end_cnt_wr_burst == 1'b1)) begin
			// when one axi burst is finished
			axi_wr_work_on <= 1'b0;
		end
		else if(wr_burst_start == 1'b1)begin
			axi_wr_work_on <= 1'b1;
		end

	end

	//----------------axi_awvalid------------------
	always @(posedge M_AXI_ACLK)begin                                                                          
		if (M_AXI_ARESETN==1'b0) begin
			axi_awvalid <= 1'b0;
	      end                                                               
		else if ((axi_awvalid == 1'b1) && (M_AXI_AWREADY == 1'b1)) begin
			axi_awvalid <= 1'b0;
	      end                                                               
		else if ((wr_burst_start==1'b1) && (axi_awvalid == 1'b0) && (axi_wvalid == 1'b0)) begin
			axi_awvalid <= 1'b1;
	  end                                                                   
	end

	//----------------axi_wvalid------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			axi_wvalid <= 1'b0;
	      end                                                            
		else if(end_cnt_wr_burst == 1'b1)begin
			axi_wvalid <= 1'b0;
	      end                                                            
		else if ((axi_awvalid == 1'b1) && (M_AXI_AWREADY == 1'b1)) begin
			axi_wvalid <= 1'b1;
	      end                                                            
	end

	// read data from pre fifo in bypass mode
	assign fifo_pre_rd_en = axi_wvalid & M_AXI_WREADY;
	assign axi_wdata = fifo_pre_dout;
	assign axi_wlast = end_cnt_wr_burst;

	//----------------cnt_wr_burst------------------
	always @(posedge M_AXI_ACLK) begin
		if (M_AXI_ARESETN==1'b0) begin
			cnt_wr_burst <= 'd0;
	      end                                                               
		else if (add_cnt_wr_burst) begin
			if(end_cnt_wr_burst)
				cnt_wr_burst <= 'd0;
			else
				cnt_wr_burst <= cnt_wr_burst + 1'b1;
		end
	end
	
	assign add_cnt_wr_burst = axi_wvalid & M_AXI_WREADY;
	assign end_cnt_wr_burst = add_cnt_wr_burst && (cnt_wr_burst == (C_M_AXI_BURST_LEN - 1'b1));



	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			wr_ram_addr <= 'd0;
		end else if ((end_cnt_wr_burst == 1'b1) && (wr_ram_addr == cyclic_length_ff2 - burst_size_bytes)) begin
			wr_ram_addr <= 'd0;
		end else if (end_cnt_wr_burst == 1'b1) begin
			wr_ram_addr <= wr_ram_addr + burst_size_bytes;
		end
	end

	


	//----------------rd_burst_start------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			rd_burst_start <= 1'b0;
		end else if((fifo_post_wr_count <= fifo_post_threshold - 2) && (axi_rd_work_on == 1'b0) && (state == CYCLIC_TX))begin
			// in CYCLIC_TX state, the post fifo is under the threshold  and the axi read bus is not working
			rd_burst_start <= 1'b1;
		end
		else begin
			rd_burst_start <= 1'b0;
		end

	end

	//----------------axi_rd_work_on------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			axi_rd_work_on <= 1'b0;
	      end                                                                                                   
		else if ((axi_rd_work_on == 1'b1) && (end_cnt_rd_burst == 1'b1)) begin
			// when one axi read burst is finished
			axi_rd_work_on <= 1'b0;
	      end                                                                                                   
		else if(rd_burst_start == 1'b1)begin
			axi_rd_work_on <= 1'b1;
		end
	end

	//----------------axi_arvalid------------------
	always @(posedge M_AXI_ACLK)begin                                                                          
		if (M_AXI_ARESETN==1'b0) begin
			axi_arvalid <= 1'b0;
	      end                                                                                                   
		else if ((axi_arvalid == 1'b1) && (M_AXI_ARREADY == 1'b1)) begin
			axi_arvalid <= 1'b0;
		end
		else if ((rd_burst_start==1'b1) && (axi_arvalid == 1'b0) && (M_AXI_RVALID== 1'b0)) begin
			axi_arvalid <= 1'b1;
		end                                                                                               
	end                                                                                                   

	//----------------axi_rready------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			axi_rready <= 1'b0;
		end
		else if (end_cnt_rd_burst == 1'b1) begin
			axi_rready <= 1'b0;
	      end                                                                                                   
		else if ((axi_arvalid == 1'b1) && (M_AXI_ARREADY == 1'b1)) begin
			axi_rready <=  1'b1;
		end                                                                                           
	end

	//----------------cnt_rd_burst------------------
	always @(posedge M_AXI_ACLK) begin
		if (M_AXI_ARESETN==1'b0) begin
			cnt_rd_burst <= 'd0;
		end                                                                                           
		else if (add_cnt_rd_burst) begin
			if(end_cnt_rd_burst)
				cnt_rd_burst <= 'd0;
	                else                                                                                        
				cnt_rd_burst <= cnt_rd_burst + 1'b1;
			end                                                                                       
		end                                                                                           
																									
	assign add_cnt_rd_burst = M_AXI_RVALID & axi_rready;
	assign end_cnt_rd_burst = add_cnt_rd_burst && (cnt_rd_burst == (C_M_AXI_BURST_LEN -1));


	//----------------rd_ram_ptr------------------
	always @(posedge M_AXI_ACLK ) begin
		if (M_AXI_ARESETN==1'b0) begin
			rd_ram_addr <= 'd0;
		end else if ((end_cnt_rd_burst == 1'b1) && (rd_ram_addr == cyclic_length_ff2 - burst_size_bytes)) begin
			rd_ram_addr <= 'd0;
		end else if (end_cnt_rd_burst == 1'b1) begin
			rd_ram_addr <= rd_ram_addr + burst_size_bytes;
		end                                                                                        
	end                                                                                           
	                                                                                                            

	assign fifo_post_wr_en = M_AXI_RVALID & axi_rready;
	assign fifo_post_din = M_AXI_RDATA;


	always @(posedge M_AXI_ACLK)begin                                                                 
		if (M_AXI_ARESETN == 0 ) begin                                                             
			axi_bready <= 1'b0;                                             
		end                                                                                         
		else if (M_AXI_BVALID && ~axi_bready)begin                                                             
			axi_bready <= 1'b1;                                             
	            end                                                                                             
		else if (axi_bready) begin                                                             
			axi_bready <= 1'b0;                                             
	            end                                                                                             
		else                                                                
			axi_bready <= axi_bready;                                         
	end  


	assign axi_awaddr = wr_ram_addr;
	assign axi_araddr = rd_ram_addr;

	sample_buffer_data_fifo fifo_post (
		.rst(~M_AXI_ARESETN),    // input wire srst
		.wr_clk(M_AXI_ACLK),                // input wire wr_clk
		.rd_clk(dma_clk),                // input wire rd_clk
		.din(fifo_post_din),      // input wire [31 : 0] din
		.wr_en(fifo_post_wr_en),  // input wire wr_en
		.rd_en(fifo_post_rd_en),  // input wire rd_en
		.dout(fifo_post_dout),    // output wire [31 : 0] dout
		.full(fifo_post_full),    // output wire full
		.empty(fifo_post_empty),  // output wire empty
		.rd_data_count(fifo_post_rd_count),  // output wire [9 : 0] rd_data_count
		.wr_data_count(fifo_post_wr_count),  // output wire [9 : 0] wr_data_count
		.wr_rst_busy(fifo_post_wr_rst_busy),      // output wire wr_rst_busy
		.rd_rst_busy(fifo_post_rd_rst_busy)      // output wire rd_rst_busy
	);

	wire    dma_axis_fire;

	assign dma_tdata = fifo_post_dout;
	assign dma_tvalid = ~fifo_post_empty;
    assign dma_tkeep = dma_tvalid ? 8'hFF : 8'h00;
    assign dma_axis_fire = dma_tvalid & dma_tready;
	assign fifo_post_rd_en = dma_axis_fire;
	assign dma_tlast = dma_axis_fire && (cnt_dma_burst == dma_block_size -'d8);
	assign cyclic_update_dma_rise =
		cyclic_update_dma_sync[1] & ~cyclic_update_dma_sync[2];

	/* Synchronize the start of each capture into the DMA clock domain. */
	always @(posedge dma_clk) begin
		if (M_AXI_ARESETN == 1'b0)
			cyclic_update_dma_sync <= 3'b000;
		else
			cyclic_update_dma_sync <=
				{cyclic_update_dma_sync[1:0], cyclic_update};
	end

    always @(posedge dma_clk ) begin
        if (M_AXI_ARESETN==1'b0) begin
            cnt_bytes_out <= 'd0;
        end else if (dma_axis_fire && (cnt_bytes_out == cyclic_length_ff2 -'d8)) begin
            cnt_bytes_out <= 'd0;
        end else if (dma_axis_fire)  begin
            cnt_bytes_out <=  cnt_bytes_out + 'd8;
        end
    end

    always @(posedge dma_clk ) begin
        if (M_AXI_ARESETN==1'b0) begin
            cnt_dma_burst <= 'd0;
        end else if (dma_axis_fire && (cnt_dma_burst == dma_block_size -'d8)) begin
            cnt_dma_burst <= 'd0;
        end else if (dma_axis_fire)  begin
            cnt_dma_burst <=  cnt_dma_burst + 'd8;
        end
    end
	                                                                                                            
	always @(posedge dma_clk ) begin
        if (M_AXI_ARESETN==1'b0) begin
            dram_is_empty <= 1'b1;
        end else if (dma_axis_fire && (cnt_bytes_out == cyclic_length_ff2 -'d8)) begin
            dram_is_empty <= 1'b1;
        end else if (state != IDLE )  begin
            dram_is_empty <=  1'b0;
        end
    end

	assign dram_is_ready = (state==CYCLIC_TX);

	// assign transfered_len = cnt_bytes_out;

	always @(posedge dma_clk ) begin
        if (M_AXI_ARESETN==1'b0) begin
            transfered_len <= 'd0;
        end else if (cyclic_update_dma_rise) begin
			transfered_len <= 'd0;
        end else if (dma_axis_fire && (cnt_dma_burst == dma_block_size -'d8)) begin
            transfered_len <= cnt_bytes_out + 'd8;
        end
    end

// `ifndef SIMULATION
// 	wire [255:0] probe0;
// 	assign probe0 = {
// 		8'd0,
// 		transfered_len,
// 		dram_is_ready,
// 		dram_is_empty,
// 		tx_to_ram_tdata,
// 		tx_to_ram_tready,
// 		tx_to_ram_tvalid,
// 		fifo_pre_rd_count,
// 		fifo_pre_wr_count,
// 		fifo_pre_rd_en,
// 		fifo_pre_wr_en,
// 		fifo_pre_empty,
// 		fifo_pre_full,
// 		M_AXI_BRESP,
// 		axi_bready,
// 		M_AXI_BVALID,
// 		cnt_wr_burst,
// 		end_cnt_wr_burst,
// 		add_cnt_wr_burst,
// 		M_AXI_WDATA,
// 		axi_wlast,
// 		M_AXI_WREADY,
// 		axi_wvalid,
// 		M_AXI_AWADDR,
// 		M_AXI_AWREADY,
// 		axi_awvalid,
// 		axi_wr_work_on,
// 		wr_burst_start,
// 		wr_ram_addr,
// 		cyclic_length_ff2,
// 		cyclic_update_rpls,
// 		cyclic_update,
// 		state,
// 		M_AXI_ARESETN,
// 		radio_rst
// 	};

// 	ila_0 u_ila_record_m00_axi (
// 		.clk(M_AXI_ACLK),
// 		.probe0(probe0)
// 	);
// `endif

endmodule
