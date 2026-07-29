// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : spi_wr_rd
// Create 	 : 2025-09-12
// Revise 	 : 2025-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module flash_controller #(
	parameter integer FLASH_ADDR_BYTES = 4
) (
	input   wire            clk,
	input   wire            rst,

    input   wire    [31:0]  erase_block_base_addr       ,
    input   wire            erase_start                 ,
    output  wire            erase_done                  ,

    input   wire    [31:0]  update_base_addr            ,
	input   wire            update_start                ,
	output  wire            update_pp256_done           ,
	output  wire            controller_ready            ,
	input 	wire 	[7:0]	flash_pp_data 				,
	output 	wire 			flash_pp_ready 				,

	input   wire    [31:0]  rd_base_addr            	,
    input   wire            rd_start                	,
    output  wire            rd_done                 	,
	output 	wire 	[7:0]	rd_data 					,
	output 	wire 			rd_data_valid 				,

	output 	wire 			spi_clk 					,
	output 	wire 			spi_cs_n 					,
	output 	wire 			spi_mosi 					,
	input 	wire 			spi_miso		
	);

	//====================================================
	//parameter define
	//====================================================
	localparam 	IDLE 			= 4'd0;
	localparam 	ARBIT 			= 4'd1;
	localparam	RD_STATUS_REG	= 4'd2;
	localparam	WR_ENABLE 		= 4'd3;
	localparam	WR_CHECK		= 4'd4;
	localparam	PAGE_PROGRAOM 	= 4'd5;
	localparam	ERASE 			= 4'd6;
	localparam 	DELAY_GAP 		= 4'd7;
	localparam 	WR_POST_CHECK 	= 4'd8;
	localparam	NORD 			= 4'd9;
	localparam	WR_DONE			= 4'd10;
	localparam	ENTER_4BYTE		= 4'd11;
	localparam	EXIT_4BYTE		= 4'd12;


	localparam	CMD_WREN 			= 8'h06;
	localparam 	CMD_ERASE_BLOCK64 	= 8'hD8;
	localparam	CMD_PP 				= 8'h02;
	localparam 	CMD_RDSR 			= 8'h05;
	localparam 	CMD_NORD 			= 8'h03;
	localparam 	CMD_WRSR 			= 8'h01;
	localparam 	CMD_EN4B 			= 8'hB7;
	localparam 	CMD_EX4B 			= 8'hE9;

	localparam 	PP_PAGE_SIZE = 256;
	localparam 	GAP_TIME = 100000;
	//====================================================
	//internal signals and register
	//====================================================
	reg [3:0]	state ;
	reg 		erase_flag;
	reg 		update_flag;
	reg 		rd_flag;

	reg [7:0]	cmd;
	reg 		cmd_start;
	reg [31:0]	cmd_addr;
	wire [31:0]	rd_len;
	reg [31:0]	cnt_gap;

	wire 		wr_flash_done;

	wire [7:0]	rd_flash_data		;
	wire 		rd_flash_data_valid	;
	wire 		rd_flash_done 		;

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			state <= IDLE;
		end else begin
			case (state)
				IDLE : begin
					state <= ARBIT;
				end

				ENTER_4BYTE : begin
					if (wr_flash_done)
						state <= RD_STATUS_REG;
				end

				// INIT : begin
				// 	state <= WAIT_INIT_DONE;
				// end

				// WAIT_INIT_DONE : begin
				// 	if (rd_flash_done) begin
				// 		state <= ARBIT;
				// 	end
				// end

				ARBIT : begin
					if (erase_start | update_start | rd_start) begin
						if (FLASH_ADDR_BYTES == 4)
							state <= ENTER_4BYTE;
						else
							state <= RD_STATUS_REG;
					end
				end

				RD_STATUS_REG : begin
					if (rd_flash_data_valid & rd_flash_data[0]==1'b0 ) begin
						if (rd_flag) begin
							state <= NORD;
						end else begin
							state <= WR_ENABLE;
						end
					end
				end

				WR_ENABLE : begin
					if (wr_flash_done) begin
						state <= WR_CHECK;
					end
				end

				WR_CHECK: begin
					if (rd_flash_data_valid & rd_flash_data[1:0]==2'b10 ) begin
						if (update_flag) begin
							state <= PAGE_PROGRAOM;
						end else if (erase_flag) begin
							state <= ERASE;
						end
					end
				end


				PAGE_PROGRAOM : begin
					if (wr_flash_done) begin
						state <= DELAY_GAP;
					end
				end

				ERASE : begin
					if (wr_flash_done) begin
						state <= DELAY_GAP;
					end
				end

				DELAY_GAP : begin
					if (cnt_gap == GAP_TIME - 1'b1) begin
						state <= WR_POST_CHECK;
					end
				end

				WR_POST_CHECK: begin
					if (rd_flash_data_valid & rd_flash_data[0]==1'b0 ) begin
						if (FLASH_ADDR_BYTES == 4)
							state <= EXIT_4BYTE;
						else
							state <= WR_DONE;
					end
				end

				EXIT_4BYTE : begin
					if (wr_flash_done)
						state <= WR_DONE;
				end

				WR_DONE : begin
					state <= ARBIT;
				end
			
				NORD : begin
					if (rd_flash_done) begin
						if (FLASH_ADDR_BYTES == 4)
							state <= EXIT_4BYTE;
						else
							state <= ARBIT;
					end
				end

				default : state <= IDLE;
			endcase
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			cnt_gap <= 'd0;
		end else if (state == DELAY_GAP && cnt_gap == GAP_TIME -1'b1) begin
			cnt_gap <= 'd0;
		end else if (state == DELAY_GAP) begin
			cnt_gap <= cnt_gap + 1'b1;
		end 
	end


	always @(posedge clk ) begin
		if (rst==1'b1) begin
			cmd <= 'd0;
			cmd_start <= 1'b0;
		end else if (state == ARBIT) begin
			if (erase_start | update_start | rd_start) begin
				if (FLASH_ADDR_BYTES == 4)
					cmd <= CMD_EN4B;
				else
					cmd <= CMD_RDSR;
				cmd_start<= 1'b1;
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == ENTER_4BYTE) begin
			if (wr_flash_done) begin
				cmd <= CMD_RDSR;
				cmd_start <= 1'b1;
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == RD_STATUS_REG) begin
			if (rd_flash_data_valid & (rd_flash_data[0]!=1'b0) ) begin
				cmd <= CMD_RDSR;
				cmd_start<= 1'b1;
			end else if (rd_flash_data_valid & (rd_flash_data[0]==1'b0)) begin
				if (update_flag | erase_flag) begin
					cmd <= CMD_WREN;
					cmd_start <= 1'b1;
				end else if (rd_flag) begin
					cmd <= CMD_NORD;
					cmd_start <= 1'b1;
				end else begin
					cmd_start <= 1'b0;
				end
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == WR_ENABLE) begin
			if (wr_flash_done) begin
				cmd <= CMD_RDSR;
				cmd_start <= 1'b1;
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == WR_CHECK) begin
			if (rd_flash_data_valid & (rd_flash_data[1:0]!=2'b10)) begin
				cmd <= CMD_RDSR;
				cmd_start <= 1'b1;
			end else if (rd_flash_data_valid & rd_flash_data[1:0]==2'b10 ) begin
				if (update_flag) begin
					cmd <= CMD_PP;
					cmd_start <= 1'b1;
				end else if (erase_flag) begin
					cmd <= CMD_ERASE_BLOCK64;
					cmd_start <= 1'b1;
				end else begin
					cmd_start <= 1'b0;
				end
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == DELAY_GAP) begin
			if (cnt_gap == GAP_TIME - 1'b1) begin
				cmd <= CMD_RDSR;
				cmd_start<= 1'b1;
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == WR_POST_CHECK) begin
			if (rd_flash_data_valid & (rd_flash_data[0]!=1'b0) ) begin
				cmd <= CMD_RDSR;
				cmd_start<= 1'b1;
			end else if (rd_flash_data_valid && FLASH_ADDR_BYTES == 4) begin
				cmd <= CMD_EX4B;
				cmd_start <= 1'b1;
			end else begin
				cmd_start <= 1'b0;
			end
		end else if (state == NORD) begin
			if (rd_flash_done && FLASH_ADDR_BYTES == 4) begin
				cmd <= CMD_EX4B;
				cmd_start <= 1'b1;
			end else begin
				cmd_start <= 1'b0;
			end
		end else begin
			cmd_start <= 1'b0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			cmd_addr <= 'd0;
		end else if (update_start) begin
			cmd_addr <= update_base_addr;
		end else if (erase_start) begin
			cmd_addr <=  erase_block_base_addr;
		end else if (rd_start) begin
			cmd_addr <= rd_base_addr;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			erase_flag <= 1'b0;
		end else if (state == ARBIT & erase_start) begin
			erase_flag <= 1'b1;
		end else if(erase_flag && state==WR_DONE)begin
			erase_flag <=  1'b0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			update_flag <= 1'b0;
		end else if (state == ARBIT & update_start) begin
			update_flag <= 1'b1;
		end else if(update_flag & state==WR_DONE)begin
			update_flag <=  1'b0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			rd_flag <= 1'b0;
		end else if (state == ARBIT & rd_start) begin
			rd_flag <= 1'b1;
		end else if(state == NORD && rd_flash_done)begin
			rd_flag <=  1'b0;
		end
	end


	spi_wr_rd #(
		.FLASH_ADDR_BYTES (FLASH_ADDR_BYTES)
	) u_spi_wr_rd(
		.clk            ( clk            ),
		.rst            ( rst            ),
		.cmd_start      ( cmd_start      ),
		.cmd            ( cmd            ),
		.cmd_addr       ( cmd_addr       ),
		.wr_data        ( flash_pp_data  ),
		.wr_len         ( PP_PAGE_SIZE   ),
		.wr_data_pop    ( flash_pp_ready ),
		.wr_done        ( wr_flash_done  ),
		.rd_data        ( rd_flash_data        ),
		.rd_len         ( rd_len   ),
		.rd_data_valid  ( rd_flash_data_valid  ),
		.rd_done        ( rd_flash_done  ),
		.spi_clk        ( spi_clk        ),
		.spi_cs_n       ( spi_cs_n       ),
		.spi_mosi       ( spi_mosi       ),
		.spi_miso       ( spi_miso       )
	);

	// assign update_pp256_done = (state == PAGE_PROGRAOM) & wr_flash_done;
	assign rd_data_valid =( state== NORD) & rd_flash_data_valid;
	assign rd_data = rd_flash_data;
	assign rd_done = (state== NORD) & rd_flash_done;

	assign rd_len = (state == NORD) ? 4233216 : 1;

	assign erase_done = (state==WR_DONE) & erase_flag;
	assign update_pp256_done = (state==WR_DONE) & update_flag;
	// Requests are accepted only in ARBIT.  Exposing this state prevents the
	// sequencing layer from losing a pulse while another operation is leaving
	// four-byte address mode.
	assign controller_ready = (state == ARBIT);


endmodule
`default_nettype wire
