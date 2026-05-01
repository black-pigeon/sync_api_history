// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : pingpong_fifo_wrapper
// Create 	 : 2026-02-03
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module pingpong_fifo_wrapper(
    input   wire                    radio_clk,
    input   wire                    rst,
    input   wire                    sample_capture_en   ,
    input   wire          [31:0]    capture_sample_len  ,
    input   wire                    adc_valid       ,
    input   wire signed   [15:0]    ch0_adc_i      ,
    input   wire signed   [15:0]    ch0_adc_q      ,
    input   wire signed   [15:0]    ch1_adc_i      ,
    input   wire signed   [15:0]    ch1_adc_q      ,
    input   wire signed   [15:0]    ch2_adc_i      ,
    input   wire signed   [15:0]    ch2_adc_q      ,
    input   wire signed   [15:0]    ch3_adc_i      ,
    input   wire signed   [15:0]    ch3_adc_q      ,
    input   wire signed   [15:0]    ch4_adc_i      ,
    input   wire signed   [15:0]    ch4_adc_q      ,
    input   wire signed   [15:0]    ch5_adc_i      ,
    input   wire signed   [15:0]    ch5_adc_q      ,
    input   wire signed   [15:0]    ch6_adc_i      ,
    input   wire signed   [15:0]    ch6_adc_q      ,
    input   wire signed   [15:0]    ch7_adc_i      ,
    input   wire signed   [15:0]    ch7_adc_q      ,
    
    input   wire                    bus_clk         ,
    output  wire            [255:0] adc_tdata       ,
    output  wire            [31:0]  adc_tkeep       ,
    output  wire                    adc_tvalid      ,
    output  wire                    adc_tlast       ,
    input   wire                    adc_tready      
    );

    wire            [255:0] adc_tdata_r       ;
    wire            [31:0]  adc_tkeep_r       ;
    wire                    adc_tvalid_r      ;
    wire                    adc_tlast_r       ;
    wire                    adc_tready_r      ;




    pingpong_fifo  pingpong_fifo_inst (
        .clk(radio_clk),
        .rst(rst),
        .sample_capture_en(sample_capture_en),
        .capture_sample_len(capture_sample_len),
        .adc_valid(adc_valid),
        .ch0_adc_i(ch0_adc_i),
        .ch0_adc_q(ch0_adc_q),
        .ch1_adc_i(ch1_adc_i),
        .ch1_adc_q(ch1_adc_q),
        .ch2_adc_i(ch2_adc_i),
        .ch2_adc_q(ch2_adc_q),
        .ch3_adc_i(ch3_adc_i),
        .ch3_adc_q(ch3_adc_q),
        .ch4_adc_i(ch4_adc_i),
        .ch4_adc_q(ch4_adc_q),
        .ch5_adc_i(ch5_adc_i),
        .ch5_adc_q(ch5_adc_q),
        .ch6_adc_i(ch6_adc_i),
        .ch6_adc_q(ch6_adc_q),
        .ch7_adc_i(ch7_adc_i),
        .ch7_adc_q(ch7_adc_q),
        .adc_tdata(adc_tdata_r),
        .adc_tkeep(adc_tkeep_r),
        .adc_tvalid(adc_tvalid_r),
        .adc_tlast(adc_tlast_r),
        .adc_tready(adc_tready_r)
    );

    wire wr_fifo_en ;
    wire rd_fifo_en ;
    wire full;
    wire empty;
    wire wr_rst_busy;
    wire rd_rst_busy;

    assign adc_tready_r = (~full) & (~wr_rst_busy);
    assign wr_fifo_en = adc_tvalid_r & adc_tready_r;
    async_fifo_buffer_sample u_async_fifo_buffer_sample (
        .rst(rst),                  // input wire rst
        .wr_clk(radio_clk),            // input wire wr_clk
        .rd_clk(bus_clk),            // input wire rd_clk
        .din({adc_tlast_r, adc_tdata_r}),                  // input wire [256 : 0] din
        .wr_en(wr_fifo_en),              // input wire wr_en
        .rd_en(rd_fifo_en),              // input wire rd_en
        .dout({adc_tlast, adc_tdata}),                // output wire [256 : 0] dout
        .full(full),                // output wire full
        .empty(empty),              // output wire empty
        .wr_rst_busy(wr_rst_busy),  // output wire wr_rst_busy
        .rd_rst_busy(rd_rst_busy)  // output wire rd_rst_busy
    );

    assign adc_tvalid = (~empty) & (~rd_rst_busy);
    assign rd_fifo_en = adc_tvalid & adc_tready;
    assign adc_tkeep = adc_tvalid ? 32'hFFFF_FFFF : 'd0;

endmodule
`default_nettype wire
