`default_nettype none
`timescale 1ns / 1ps
module ad9361_clock_convert(
    input   wire            ch0_ad9361_clk  ,
    input   wire            ch1_ad9361_clk  ,
    input   wire            ch2_ad9361_clk  ,
    input   wire            ch3_ad9361_clk  ,
    input   wire            ch0_ad9361_rst  ,
    input   wire            ch1_ad9361_rst  ,
    input   wire            ch2_ad9361_rst  ,
    input   wire            ch3_ad9361_rst  ,
    input   wire    [15:0]  ch0_adc_data_i0 ,
    input   wire    [15:0]  ch0_adc_data_q0 ,
    input   wire    [15:0]  ch0_adc_data_i1 ,
    input   wire    [15:0]  ch0_adc_data_q1 ,
    input   wire            ch0_adc_valid,

    output  wire    [15:0]  ch0_dac_data_i0 ,
    output  wire    [15:0]  ch0_dac_data_q0 ,
    output  wire    [15:0]  ch0_dac_data_i1 ,
    output  wire    [15:0]  ch0_dac_data_q1 ,
    input   wire            ch0_dac_valid,

    input   wire    [15:0]  ch1_adc_data_i0 ,
    input   wire    [15:0]  ch1_adc_data_q0 ,
    input   wire    [15:0]  ch1_adc_data_i1 ,
    input   wire    [15:0]  ch1_adc_data_q1 ,
    input   wire            ch1_adc_valid,

    input   wire    [15:0]  ch2_adc_data_i0 ,
    input   wire    [15:0]  ch2_adc_data_q0 ,
    input   wire    [15:0]  ch2_adc_data_i1 ,
    input   wire    [15:0]  ch2_adc_data_q1 ,
    input   wire            ch2_adc_valid,

    input   wire    [15:0]  ch3_adc_data_i0 ,
    input   wire    [15:0]  ch3_adc_data_q0 ,
    input   wire    [15:0]  ch3_adc_data_i1 ,
    input   wire    [15:0]  ch3_adc_data_q1 ,
    input   wire            ch3_adc_valid,
    
    output  wire            radio_clk           ,
    output  wire            radio_rst           ,
    output  wire    [15:0]  ch0_sample_rx_ext_i0    ,
    output  wire    [15:0]  ch0_sample_rx_ext_q0    ,
    output  wire    [15:0]  ch0_sample_rx_ext_i1    ,
    output  wire    [15:0]  ch0_sample_rx_ext_q1    ,

    input   wire    [15:0]  ch0_sample_tx_ext_i0    ,
    input   wire    [15:0]  ch0_sample_tx_ext_q0    ,
    input   wire    [15:0]  ch0_sample_tx_ext_i1    ,
    input   wire    [15:0]  ch0_sample_tx_ext_q1    ,

    output  wire    [15:0]  ch1_sample_rx_ext_i0    ,
    output  wire    [15:0]  ch1_sample_rx_ext_q0    ,
    output  wire    [15:0]  ch1_sample_rx_ext_i1    ,
    output  wire    [15:0]  ch1_sample_rx_ext_q1    ,

    output  wire    [15:0]  ch2_sample_rx_ext_i0    ,
    output  wire    [15:0]  ch2_sample_rx_ext_q0    ,
    output  wire    [15:0]  ch2_sample_rx_ext_i1    ,
    output  wire    [15:0]  ch2_sample_rx_ext_q1    ,

    output  wire    [15:0]  ch3_sample_rx_ext_i0    ,
    output  wire    [15:0]  ch3_sample_rx_ext_q0    ,
    output  wire    [15:0]  ch3_sample_rx_ext_i1    ,
    output  wire    [15:0]  ch3_sample_rx_ext_q1    
    );

    wire    rx_clk_bufg_2;
    wire    sdr_clk;
    BUFG BUFG_inst (
        .O(rx_clk_bufg_2), // 1-bit output: Clock output
        .I(ch0_ad9361_clk)  // 1-bit input: Clock input
     );

    BUFR #(
        .BUFR_DIVIDE ("4"),
        .SIM_DEVICE  ("7SERIES")
    ) sdr_clk_bufr (
        .O   (sdr_clk),
        .CE  (1'b1),
        .CLR (1'b0),
        .I   (ch0_ad9361_clk)
    );

    BUFG BUFG_radio_clk_inst (
        .O(radio_clk), // 1-bit output: Clock output
        .I(sdr_clk)  // 1-bit input: Clock input
     );


    wire ch0_rx_wr_fifo_en;
    wire ch0_rx_rd_fifo_en;
    wire ch0_rx_full;
    wire ch0_rx_empty;
    wire ch0_wr_rst_busy;
    wire ch0_rd_rst_busy;

    assign ch0_rx_wr_fifo_en = ch0_adc_valid & (~ch0_rx_full) & (~ch0_wr_rst_busy) & (~ch0_rd_rst_busy);
    assign ch0_rx_rd_fifo_en = ~ch0_rx_empty & (~ch0_rd_rst_busy);


    ad9361_clock_convert_fifo u_ad9361_clock_covert_fifo_rx_ch0 (
        .rst(ch0_ad9361_rst),                  // input wire rst
        .wr_clk(ch0_ad9361_clk),            // input wire wr_clk
        .rd_clk(radio_clk),            // input wire rd_clk
        .din({ch0_adc_data_q1, ch0_adc_data_i1, ch0_adc_data_q0, ch0_adc_data_i0}),                  // input wire [63 : 0] din
        .wr_en(ch0_rx_wr_fifo_en),              // input wire wr_en
        .rd_en(ch0_rx_rd_fifo_en),              // input wire rd_en
        .dout({ch0_sample_rx_ext_q1, ch0_sample_rx_ext_i1, ch0_sample_rx_ext_q0, ch0_sample_rx_ext_i0}),                // output wire [63 : 0] dout
        .full(ch0_rx_full),                // output wire full
        .empty(ch0_rx_empty),              // output wire empty
        .wr_rst_busy(ch0_wr_rst_busy),  // output wire wr_rst_busy
        .rd_rst_busy(ch0_rd_rst_busy)  // output wire rd_rst_busy
    );


    wire ch1_rx_wr_fifo_en;
    wire ch1_rx_rd_fifo_en;
    wire ch1_rx_full;
    wire ch1_rx_empty;
    wire ch1_wr_rst_busy;
    wire ch1_rd_rst_busy;

    assign ch1_rx_wr_fifo_en = ch1_adc_valid & (~ch1_rx_full) & (~ch1_wr_rst_busy) & (~ch1_rd_rst_busy);
    assign ch1_rx_rd_fifo_en = ~ch1_rx_empty & (~ch1_rd_rst_busy);


    ad9361_clock_convert_fifo u_ad9361_clock_covert_fifo_rx_ch1 (
        .rst(ch1_ad9361_rst),                  // input wire rst
        .wr_clk(ch1_ad9361_clk),            // input wire wr_clk
        .rd_clk(radio_clk),            // input wire rd_clk
        .din({ch1_adc_data_q1, ch1_adc_data_i1, ch1_adc_data_q0, ch1_adc_data_i0}),                  // input wire [63 : 0] din
        .wr_en(ch1_rx_wr_fifo_en),              // input wire wr_en
        .rd_en(ch1_rx_rd_fifo_en),              // input wire rd_en
        .dout({ch1_sample_rx_ext_q1, ch1_sample_rx_ext_i1, ch1_sample_rx_ext_q0, ch1_sample_rx_ext_i0}),                // output wire [63 : 0] dout
        .full(ch1_rx_full),                // output wire full
        .empty(ch1_rx_empty),              // output wire empty
        .wr_rst_busy(ch1_wr_rst_busy),  // output wire wr_rst_busy
        .rd_rst_busy(ch1_rd_rst_busy)  // output wire rd_rst_busy
    );


    wire ch2_rx_wr_fifo_en;
    wire ch2_rx_rd_fifo_en;
    wire ch2_rx_full;
    wire ch2_rx_empty;
    wire ch2_wr_rst_busy;
    wire ch2_rd_rst_busy;

    assign ch2_rx_wr_fifo_en = ch2_adc_valid & (~ch2_rx_full) & (~ch2_wr_rst_busy) & (~ch2_rd_rst_busy);
    assign ch2_rx_rd_fifo_en = ~ch2_rx_empty & (~ch2_rd_rst_busy);



    ad9361_clock_convert_fifo u_ad9361_clock_covert_fifo_rx_ch2 (
        .rst(ch2_ad9361_rst),                  // input wire rst
        .wr_clk(ch2_ad9361_clk),            // input wire wr_clk
        .rd_clk(radio_clk),            // input wire rd_clk
        .din({ch2_adc_data_q1, ch2_adc_data_i1, ch2_adc_data_q0, ch2_adc_data_i0}),                  // input wire [63 : 0] din
        .wr_en(ch2_rx_wr_fifo_en),              // input wire wr_en
        .rd_en(ch2_rx_rd_fifo_en),              // input wire rd_en
        .dout({ch2_sample_rx_ext_q1, ch2_sample_rx_ext_i1, ch2_sample_rx_ext_q0, ch2_sample_rx_ext_i0}),                // output wire [63 : 0] dout
        .full(ch2_rx_full),                // output wire full
        .empty(ch2_rx_empty),              // output wire empty
        .wr_rst_busy(ch2_wr_rst_busy),  // output wire wr_rst_busy
        .rd_rst_busy(ch2_rd_rst_busy)  // output wire rd_rst_busy
    );


    wire ch3_rx_wr_fifo_en;
    wire ch3_rx_rd_fifo_en;
    wire ch3_rx_full;
    wire ch3_rx_empty;
    wire ch3_wr_rst_busy;
    wire ch3_rd_rst_busy;

    assign ch3_rx_wr_fifo_en = ch3_adc_valid & (~ch3_rx_full) & (~ch3_wr_rst_busy) & (~ch3_rd_rst_busy);
    assign ch3_rx_rd_fifo_en = ~ch3_rx_empty & (~ch3_rd_rst_busy);


    ad9361_clock_convert_fifo u_ad9361_clock_covert_fifo_rx_ch3 (
        .rst(ch3_ad9361_rst),                  // input wire rst
        .wr_clk(ch3_ad9361_clk),            // input wire wr_clk
        .rd_clk(radio_clk),            // input wire rd_clk
        .din({ch3_adc_data_q1, ch3_adc_data_i1, ch3_adc_data_q0, ch3_adc_data_i0}),                  // input wire [63 : 0] din
        .wr_en(ch3_rx_wr_fifo_en),              // input wire wr_en
        .rd_en(ch3_rx_rd_fifo_en),              // input wire rd_en
        .dout({ch3_sample_rx_ext_q1, ch3_sample_rx_ext_i1, ch3_sample_rx_ext_q0, ch3_sample_rx_ext_i0}),                // output wire [63 : 0] dout
        .full(ch3_rx_full),                // output wire full
        .empty(ch3_rx_empty),              // output wire empty
        .wr_rst_busy(ch3_wr_rst_busy),  // output wire wr_rst_busy
        .rd_rst_busy(ch3_rd_rst_busy)  // output wire rd_rst_busy
    );

    assign radio_rst = ch3_wr_rst_busy | ch2_wr_rst_busy | ch1_wr_rst_busy | ch0_wr_rst_busy;


    wire ch0_tx_wr_fifo_en;
    wire ch0_tx_rd_fifo_en;
    wire ch0_tx_full;
    wire ch0_tx_empty;
    wire ch0_tx_wr_rst_busy;
    wire ch0_tx_rd_rst_busy;


    assign ch0_tx_wr_fifo_en = (~ch0_tx_full) & (~ch0_tx_wr_rst_busy & ~ch0_tx_rd_rst_busy);
    assign ch0_tx_rd_fifo_en = (~ch0_tx_empty) & ch0_dac_valid & (~ch0_tx_rd_rst_busy);

    


    ad9361_clock_convert_fifo u_ad9361_clock_covert_fifo_tx (
        .rst(ch0_ad9361_rst),                  // input wire rst
        .wr_clk(radio_clk),            // input wire wr_clk
        .rd_clk(ch2_ad9361_clk),            // input wire rd_clk
        .din({ch0_sample_tx_ext_q1, ch0_sample_tx_ext_i1, ch0_sample_tx_ext_q0, ch0_sample_tx_ext_i0}),                  // input wire [63 : 0] din
        .wr_en(ch0_tx_wr_fifo_en),              // input wire wr_en
        .rd_en(ch0_tx_rd_fifo_en),              // input wire rd_en
        .dout({ch0_dac_data_q1, ch0_dac_data_i1, ch0_dac_data_q0, ch0_dac_data_i0}),                // output wire [63 : 0] dout
        .full(ch0_tx_full),                // output wire full
        .empty(ch0_tx_empty),              // output wire empty
        .wr_rst_busy(ch0_tx_wr_rst_busy),  // output wire wr_rst_busy
        .rd_rst_busy(ch0_tx_rd_rst_busy)  // output wire rd_rst_busy
    );





endmodule
`default_nettype wire