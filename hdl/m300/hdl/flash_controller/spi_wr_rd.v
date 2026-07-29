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
module spi_wr_rd #(
	parameter integer FLASH_ADDR_BYTES = 4
) (
	input 	wire 				clk 			,
	input 	wire 				rst 			,
	input 	wire 				cmd_start 		,
	input 	wire 	[7:0]		cmd 			,
	input 	wire 	[31:0]		cmd_addr 		,
	input 	wire 	[7:0]		wr_data 		,
	input 	wire 	[31:0]		wr_len 			,
	output 	reg 				wr_data_pop 	,
	output 	wire 				wr_done 		,
	output 	reg 	[7:0]		rd_data 		,
	input 	wire 	[31:0]		rd_len 			,
	output 	reg 				rd_data_valid 	,
	output 	wire 				rd_done 		,
	output 	wire 				spi_clk 		,
	output 	wire 				spi_cs_n 		,
	output 	wire 				spi_mosi 		,
	input 	wire 				spi_miso 		
	);

	//====================================================
	//parameter define	
	//====================================================
	localparam 	IDLE 		= 4'd0 	;
	localparam 	ARBIT 		= 4'd1 	;
	localparam 	WR_START 	= 4'd2 	;
	localparam 	WR_COMMAND 	= 4'd3 	;
	localparam 	WR_ADDR 	= 4'd4 	;
	localparam 	WR_DATA 	= 4'd5 	;
	localparam 	WR_STOP 	= 4'd6 	;
	localparam 	RD_START 	= 4'd7 	;
	localparam 	RD_COMMAND 	= 4'd8 	;
	localparam 	RD_ADDR 	= 4'd9	;
	localparam 	RD_DATA 	= 4'd10	;
	localparam 	RD_STOP		= 4'd11	;

	localparam	CMD_WREN 			= 8'h06;
	localparam 	CMD_ERASE_BLOCK64 	= 8'hD8;
	localparam	CMD_PP 				= 8'h02;
	localparam 	CMD_RDSR 			= 8'h05;
	localparam 	CMD_NORD 			= 8'h03;
	localparam 	CMD_WRSR 			= 8'h01;
	localparam 	CMD_EN4B 			= 8'hB7;
	localparam 	CMD_EX4B 			= 8'hE9;

	

	//====================================================
	//internal signals and register
	//====================================================
	reg [3:0]	state;

	reg [1:0]	cnt_div;	// counter for clock divider
	reg [7:0]	cnt_bit; 	// counter for bits per byte
	reg [23:0]	cnt_byte;	// counter for bytes
	reg 		chip_select;

	reg [7:0]	data_shift 	;
	reg [7:0]	rx_dara_shift;

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			state <= IDLE;
		end else begin
			case (state)
				IDLE : begin
					state <= ARBIT;
				end

				ARBIT : begin
					if (cmd_start) begin
						// get a spi command
						if ((cmd == CMD_WREN) | (cmd == CMD_ERASE_BLOCK64) |
						    (cmd == CMD_PP) | (cmd == CMD_EN4B) |
						    (cmd == CMD_EX4B)) begin
							state <= WR_START;
						end else if ((cmd == CMD_RDSR) | (cmd == CMD_NORD) | (cmd == CMD_WRSR)) begin
							state <= RD_START;
						end
					end
				end

				WR_START : begin
					state <= WR_COMMAND;
				end

				WR_COMMAND : begin
					//send 8 bits
					if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
						if ((cmd == CMD_WREN) | (cmd == CMD_EN4B) |
						    (cmd == CMD_EX4B)) begin
							state <= WR_STOP;
						end else begin
							state <= WR_ADDR;
						end
					end
				end

				WR_ADDR : begin
					// send 24bit  addresee
					if ((cnt_bit == 'd7) && (cnt_div == 'd1) &&
					    cnt_byte == FLASH_ADDR_BYTES-1) begin
						if (cmd == CMD_ERASE_BLOCK64) begin
							state <= WR_STOP;
						end else if (cmd == CMD_PP) begin
							state <= WR_DATA;
						end
					end
				end

				WR_DATA : begin
					// write all data to flash
					if ((cnt_bit=='d7) && (cnt_div=='d1) && (cnt_byte == wr_len-1'b1)) begin
						state <= WR_STOP;
					end
				end

				WR_STOP : begin
					state <= ARBIT;
				end

				RD_START : begin
					state <= RD_COMMAND;
				end

				RD_COMMAND : begin
					// send 8 bit commad
					if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
						if ((cmd == CMD_RDSR) | (cmd == CMD_WRSR)) begin
							state <= RD_DATA;
						end else if(cmd == CMD_NORD)begin
							state <= RD_ADDR;
						end
					end
				end

				RD_ADDR : begin
					// send 24 bit addr
					if ((cnt_bit == 'd7) && (cnt_div == 'd1) &&
					    (cnt_byte == FLASH_ADDR_BYTES-1)) begin
						state <= RD_DATA;
					end
				end

				RD_DATA : begin
					// rx done
					if ((cnt_bit == 'd7) && (cnt_div == 'd1) && (cnt_byte == rd_len -1'b1)) begin
						state <= RD_STOP;
					end
				end

				RD_STOP : begin
					state <= ARBIT;
				end
				default : begin
					state <= IDLE;
				end
			endcase
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			chip_select <= 1'b0;
		end else if ((state == WR_START) | (state == RD_START)) begin
			chip_select <= 1'b1;
		end else if ((state == WR_STOP) | (state == RD_STOP))begin
			chip_select <=  1'b0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			cnt_div <= 'd0;
		end else if (chip_select & cnt_div =='d1) begin
			cnt_div <= 'd0;
		end else if (chip_select) begin
			cnt_div <=  cnt_div + 1'b1;
		end else begin
			cnt_div <= 'd0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			cnt_bit <= 'd0;
		end else if ((state == WR_COMMAND) | (state == RD_COMMAND)) begin
			if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
				cnt_bit <= 'd0;
			end else if (cnt_div == 'd1) begin
				cnt_bit <= cnt_bit + 1'b1;
			end
		end else if((state == WR_ADDR) | (state == RD_ADDR)) begin
			if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
				cnt_bit <= 'd0;
			end else if (cnt_div == 'd1) begin
				cnt_bit <= cnt_bit + 1'b1;
			end
		end else if ((state == WR_DATA) | (state == RD_DATA)) begin
			if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
				cnt_bit <= 'd0;
			end else if (cnt_div == 'd1) begin
				cnt_bit <= cnt_bit + 1'b1;
			end
		end else begin
			cnt_bit <= 'd0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			cnt_byte <= 'd0;
		end else if ((state == WR_ADDR) | (state == RD_ADDR)) begin
			if ((cnt_bit=='d7) && (cnt_div=='d1) &&
			    (cnt_byte == FLASH_ADDR_BYTES-1)) begin
				cnt_byte <= 'd0;
			end else if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
				cnt_byte <= cnt_byte + 1'b1;
			end
		end else if ((state == WR_DATA)) begin
			if ((cnt_bit=='d7) && (cnt_div=='d1) && (cnt_byte == wr_len - 1'b1)) begin
				cnt_byte <= 'd0;
			end else if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
				cnt_byte <= cnt_byte + 1'b1;
			end
		end else if ((state == RD_DATA)) begin
			if ((cnt_bit=='d7) && (cnt_div=='d1) && (cnt_byte == rd_len - 1'b1)) begin
				cnt_byte <= 'd0;
			end else if ((cnt_bit=='d7) && (cnt_div=='d1)) begin
				cnt_byte <= cnt_byte + 1'b1;
			end
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			data_shift <= 'd0;
		end else if (state == WR_START || state == RD_START) begin
			data_shift <= cmd;
		end else if ((state == WR_COMMAND) | (state == RD_COMMAND))begin
			if (cnt_div == 'd1 && cnt_bit == 'd7) begin
				if (FLASH_ADDR_BYTES == 4)
					data_shift <= cmd_addr[31:24];
				else
					data_shift <= cmd_addr[23:16];
			end else if (cnt_div == 'd1) begin
				data_shift <= {data_shift[6:0], 1'b0};
			end
		end else if ((state == WR_ADDR)| (state == RD_ADDR)) begin
			if (cnt_div == 'd1 && cnt_bit == 'd7 &&
			    cnt_byte == FLASH_ADDR_BYTES-1) begin
				data_shift <= wr_data;
			end else if (cnt_div == 'd1 && cnt_bit == 'd7) begin
				if (FLASH_ADDR_BYTES == 4) begin
					case (cnt_byte)
					0: data_shift <= cmd_addr[23:16];
					1: data_shift <= cmd_addr[15:8];
					default: data_shift <= cmd_addr[7:0];
					endcase
				end else begin
					case (cnt_byte)
					0: data_shift <= cmd_addr[15:8];
					default: data_shift <= cmd_addr[7:0];
					endcase
				end
			end else if (cnt_div == 'd1) begin
				data_shift <= {data_shift[6:0], 1'b0};
			end
		end else if (state == WR_DATA) begin
			if (cnt_div == 'd1 && cnt_bit == 'd7 ) begin
				data_shift <= wr_data;
			end else if (cnt_div == 'd1) begin
				data_shift <= {data_shift[6:0], 1'b0};
			end
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			wr_data_pop <= 1'b0;
		end else if (state == WR_ADDR && cmd == CMD_PP) begin
			if (cnt_div == 'd1 && cnt_bit == 'd7 &&
			    cnt_byte == FLASH_ADDR_BYTES-1) begin
				wr_data_pop <= 1'b1;
			end else begin
				wr_data_pop <= 1'b0;
			end
		end else if(state == WR_DATA)begin
			if (cnt_div == 'd1 && cnt_bit == 'd7 && (cnt_byte < (wr_len-1))) begin
				wr_data_pop <= 1'b1;
			end else begin
				wr_data_pop <= 1'b0;
			end
		end else  begin
			wr_data_pop <= 1'b0;
		end
	end

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			rx_dara_shift <= 1'b0;
			rd_data_valid <= 1'b0;
		end  else if(state == RD_DATA)begin
			if (cnt_div == 'd1 && cnt_bit == 'd7) begin
				rd_data_valid <= 1'b1;
				rx_dara_shift <= {rx_dara_shift[6:0], spi_miso};
			end else if (cnt_div == 'd1)begin
				rx_dara_shift <= {rx_dara_shift[6:0], spi_miso};
				rd_data_valid <= 1'b0;
			end else begin
				rd_data_valid <= 1'b0;
			end
		end else begin
			rd_data_valid <= 1'b0;
		end
	end


	assign spi_clk = (cnt_div == 'd1) & chip_select;
	assign spi_cs_n = ~chip_select;
	assign spi_mosi = data_shift[7];

	assign wr_done = (state == WR_STOP);
	assign rd_done = (state == RD_STOP);
	// assign rd_data =  rx_dara_shift;

	always @(posedge clk ) begin
		if (rst==1'b1) begin
			rd_data <= 'd0;
		end else if(state == RD_DATA)begin
			if (cnt_div == 'd1 && cnt_bit == 'd7) begin
				rd_data <= {rx_dara_shift[6:0], spi_miso};
			end
		end
	end


endmodule
`default_nettype wire
