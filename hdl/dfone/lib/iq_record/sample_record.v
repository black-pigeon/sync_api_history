// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : sample_record
// Create 	 : 2026-05-15
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module sample_record(
    input   wire            radio_clk           ,
    input   wire            rst                 ,

    input   wire signed   [15:0]  ch0_adc_i     ,
    input   wire signed   [15:0]  ch0_adc_q     ,
    input   wire signed   [15:0]  ch2_adc_i     ,
    input   wire signed   [15:0]  ch2_adc_q     ,
    input   wire signed   [15:0]  ch4_adc_i     ,
    input   wire signed   [15:0]  ch4_adc_q     ,
    input   wire signed   [15:0]  ch6_adc_i     ,
    input   wire signed   [15:0]  ch6_adc_q     ,

    input   wire            ssd_exist           ,
    input   wire 	[3:0]	record_enable_chan 	,
    input   wire 	[63:0]	record_byte_len 	,
    input   wire 			record_start 		,
    output  wire 			record_done 		,
    input   wire 	[31:0]	dma_block_size		,

    // SSD and DDR interface
    // TODO add ssd controller interface and axi-full dram interface here

    input   wire            bus_clk             ,
    input 	wire 			dma_tready 	        ,
    output 	wire 			dma_tvalid	        ,
    output 	wire 	[127:0]	dma_tdata	        ,
    output 	wire 	[15:0]	dma_tkeep	        ,
    output 	wire 			dma_tlast	        
    );


    localparam  IDLE        = 3'b001;
    localparam  RECORD      = 3'b010;
    localparam  POP_TO_DMA  = 3'b100;

    localparam  BYTES_PER_BEAT = 128/8;

    wire                cpack_tvalid;
    wire                cpack_tready;
    wire                cpack_fifo_wr_en;
    wire    [127:0]     cpack_tdata ;
    wire                cpack_tlast ;

    reg     [2:0]       state       ;
    reg     [3:0]       record_enable_chan_r_dd0;
    reg     [3:0]       record_enable_chan_r_dd1;
    reg     [3:0]       record_enable_chan_r;

    reg 	[63:0]	    record_byte_len_r_dd0;
    reg 	[63:0]	    record_byte_len_r_dd1;
    reg 	[63:0]	    record_byte_len_r;
    reg     [63:0]      record_byte_len_latch;
    reg 			    record_start_r_dd0;
    reg 			    record_start_r_dd1; 
    reg 			    record_start_r_dd2; 
    reg 			    record_start_r; 
    reg     [31:0]      dma_block_size_r_dd0;
    reg     [31:0]      dma_block_size_r_dd1;
    reg     [31:0]      dma_block_size_r;



    reg     [63:0]      cnt_dma_bytes_r             ;
    reg     [31:0]      cnt_dma_bytes_per_burst_r   ;

    //====================================================
    //cross clock fifo
    //====================================================
    wire            fifo_full   ;
    wire            fifo_empty  ;
    wire            wr_fifo_en  ;
    wire            rd_fifo_en  ;
    wire [9 : 0]    wr_data_count;
    wire            wr_rst_busy;
    wire            rd_rst_busy;


    always @(posedge radio_clk ) begin
        record_enable_chan_r_dd0 <= record_enable_chan;
        record_enable_chan_r_dd1 <= record_enable_chan_r_dd0;
        record_enable_chan_r <= record_enable_chan_r_dd1;

        record_byte_len_r_dd0 <= record_byte_len;
        record_byte_len_r_dd1 <= record_byte_len_r_dd0;
        record_byte_len_r <= record_byte_len_r_dd1;

        record_start_r_dd0 <= record_start;
        record_start_r_dd1 <= record_start_r_dd0;
        record_start_r_dd2 <= record_start_r_dd1;
        record_start_r <= record_start_r_dd2;

        dma_block_size_r_dd0  <= dma_block_size ;
        dma_block_size_r_dd1  <= dma_block_size_r_dd0 ;
        dma_block_size_r  <= dma_block_size_r_dd1 ;
    end



    util_cpack2_0 u_util_cpack2_0 (
        .clk(radio_clk),                                          // input wire clk
        .reset(rst),                                      // input wire reset
        .enable_0(record_enable_chan_r[0]),                                // input wire enable_0
        .enable_1(record_enable_chan_r[1]),                                // input wire enable_1
        .enable_2(record_enable_chan_r[2]),                                // input wire enable_2
        .enable_3(record_enable_chan_r[3]),                                // input wire enable_3
        .fifo_wr_en(cpack_fifo_wr_en),                            // input wire fifo_wr_en
        .fifo_wr_overflow(),                // output wire fifo_wr_overflow
        .fifo_wr_data_0({ch0_adc_q, ch0_adc_i}),                    // input wire [31 : 0] fifo_wr_data_0
        .fifo_wr_data_1({ch2_adc_q, ch2_adc_i}),                    // input wire [31 : 0] fifo_wr_data_1
        .fifo_wr_data_2({ch4_adc_q, ch4_adc_i}),                    // input wire [31 : 0] fifo_wr_data_2
        .fifo_wr_data_3({ch6_adc_q, ch6_adc_i}),                    // input wire [31 : 0] fifo_wr_data_3
        .packed_fifo_wr_en(cpack_tvalid),              // output wire packed_fifo_wr_en
        .packed_fifo_wr_overflow(~cpack_tready),  // input wire packed_fifo_wr_overflow
        .packed_fifo_wr_sync(),          // output wire packed_fifo_wr_sync
        .packed_fifo_wr_data(cpack_tdata)          // output wire [63 : 0] packed_fifo_wr_data
    );

    always @(posedge radio_clk ) begin
        if (rst==1'b1) begin
            record_byte_len_latch <= 'd0;
        end else if ((state == IDLE) & ((~record_start_r) & record_start_r_dd2)) begin
            record_byte_len_latch <= record_byte_len_r;
        end
    end


    always @(posedge radio_clk ) begin
        if (rst==1'b1) begin
            state <= IDLE;
        end else begin
            case (state)
                IDLE : begin
                    if (((~record_start_r) & record_start_r_dd2)) begin
                        state <= RECORD;
                    end
                end

                RECORD : begin
                    if(record_done) begin
                        state <= POP_TO_DMA;
                    end 
                end

                POP_TO_DMA : begin
                    if (wr_fifo_en & (cnt_dma_bytes_r == record_byte_len_latch - BYTES_PER_BEAT)) begin
                        state <= IDLE;
                    end
                end
                default: state <= IDLE;
            endcase
        end
    end

    assign record_done = 1'b1;  // 当前record_done一直为高，若后续添加了SSD缓存或者DDR缓存
                                // 需要根据实际缓存完成的时间进行

    always @(posedge radio_clk ) begin
        if (rst==1'b1) begin
            cnt_dma_bytes_per_burst_r <= 'd0;
        end else if (state == POP_TO_DMA) begin
            // 达到了record的长度
            if (wr_fifo_en & (cnt_dma_bytes_r == record_byte_len_latch - BYTES_PER_BEAT)) begin
                cnt_dma_bytes_per_burst_r <= 'd0;
            end else if (wr_fifo_en & (cnt_dma_bytes_per_burst_r == dma_block_size_r - BYTES_PER_BEAT)) begin
                // 达到了一个DMA burst的最大长度
                cnt_dma_bytes_per_burst_r <= 'd0;
            end else if (wr_fifo_en) begin
                cnt_dma_bytes_per_burst_r <= cnt_dma_bytes_per_burst_r + BYTES_PER_BEAT;
            end
        end else begin
            cnt_dma_bytes_per_burst_r <= 'd0;
        end
    end

    always @(posedge radio_clk ) begin
        if (rst==1'b1) begin
            cnt_dma_bytes_r <= 'd0;
        end else if (state == POP_TO_DMA) begin
            if (wr_fifo_en & (cnt_dma_bytes_r == record_byte_len_latch - BYTES_PER_BEAT)) begin
                cnt_dma_bytes_r <= 'd0;
            end else if (wr_fifo_en) begin
                cnt_dma_bytes_r <= cnt_dma_bytes_r + BYTES_PER_BEAT;
            end
        end else begin
            cnt_dma_bytes_r <= 'd0;
        end
    end

    // 
    assign cpack_tlast = ((cnt_dma_bytes_per_burst_r == dma_block_size_r - BYTES_PER_BEAT) | 
                          (cnt_dma_bytes_r == record_byte_len_latch - BYTES_PER_BEAT));


    assign cpack_tready = (wr_data_count <= 1020) & (~wr_rst_busy) & (state == POP_TO_DMA);
    assign cpack_fifo_wr_en = cpack_tready;
    assign wr_fifo_en = cpack_tready & cpack_tvalid;
    cross_clk_fifo u_cross_clk_fifo_r2b (
        .rst(rst),                      // input wire rst
        .wr_clk(radio_clk),                // input wire wr_clk
        .rd_clk(bus_clk),                // input wire rd_clk
        .din({cpack_tlast, cpack_tdata}),                      // input wire [128 : 0] din
        .wr_en(wr_fifo_en),                  // input wire wr_en
        .rd_en(rd_fifo_en),                  // input wire rd_en
        .dout({dma_tlast, dma_tdata}),                    // output wire [128 : 0] dout
        .full(fifo_full),                    // output wire full
        .empty(fifo_empty),                  // output wire empty
        .wr_data_count(wr_data_count),  // output wire [9 : 0] wr_data_count
        .wr_rst_busy(wr_rst_busy),      // output wire wr_rst_busy
        .rd_rst_busy(rd_rst_busy)      // output wire rd_rst_busy
    );

    assign rd_fifo_en = dma_tvalid & dma_tready;
    assign dma_tvalid = (~fifo_empty) & (~rd_rst_busy);
    assign dma_tkeep = dma_tvalid ? 16'hFFFF : 16'd0;

endmodule
`default_nettype wire
