`default_nettype none
`timescale 1ns / 1ps

module custom_tx_deframer(
    input   wire            clk                         ,
    input   wire            rst                         ,
    input   wire    [63:0]  vita_time                   ,/*synthesis keep*/
    output  wire    [63:0]  upack_tdata                 ,/*synthesis keep*/
    output  wire            upack_tvalid                ,/*synthesis keep*/
    input   wire            upack_tready                ,/*synthesis keep*/
    output  wire    [79:0]  upack_tuser                 ,/*synthesis keep*/
    output  wire            upack_tlast                 ,/*synthesis keep*/

    input   wire    [7:0]   channel_enable              , // how many channels were enabled
    input   wire    [31:0]  tx_samples_per_packet       , // how many samples one packet have, for all the modes
    input   wire            ignore_tx_timestamps        , // don't care tx timestamps, send all the data from upper stream
                                                          // tx do not have timestamps, only iq needs to be sent
    input   wire    [31:0]  fc_window                   , // flow control window        


    /*synthesis keep*/ input   wire            tx_tvalid                   ,
    /*synthesis keep*/ input   wire    [63:0]  tx_tdata                    ,
    /*synthesis keep*/ input   wire    [79:0]  tx_tuser                    ,
    /*synthesis keep*/ input   wire            tx_tlast                    ,
    /*synthesis keep*/ output  wire            tx_tready
    );

    // Match the USRP split: The deframer does not make timing decisions.  It
    // only buffers payload plus all packet sideband.  custom_tx_control makes
    // the timestamp decision at the FIFO output, where the first RF sample is
    // actually scheduled.
    wire [144:0] tx_buf_tdata;
    wire [144:0] upack_buf_tdata;

    assign tx_buf_tdata = {tx_tuser, tx_tlast, tx_tdata};
    assign {upack_tuser, upack_tlast, upack_tdata} = upack_buf_tdata;

    axi_fifo #(
        .WIDTH(145),.SIZE(4)
    )tx_iq_deframer (
        .clk(clk), .reset(rst), .clear(1'b0),
        .i_tdata(tx_buf_tdata),
        .i_tvalid(tx_tvalid), .i_tready(tx_tready),
        .o_tdata(upack_buf_tdata),
        .o_tvalid(upack_tvalid), .o_tready(upack_tready),
        .space(), .occupied()
    );


endmodule

`default_nettype wire
