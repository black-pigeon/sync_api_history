`default_nettype none
`timescale 1ns / 1ps

module custom_tx_control(
    input   wire            radio_clk               ,
    input   wire            bus_clk                 ,
    input   wire            radio_rst               ,
    output  reg     [15:0]  ch0_dac_i               ,/*synthesis keep*/
    output  reg     [15:0]  ch0_dac_q               ,/*synthesis keep*/
    output  wire            ch0_dac_valid           ,/*synthesis keep*/
    input   wire            ch0_dac_ready           ,/*synthesis keep*/
    output  wire            ch0_dac_data_valid      ,/*synthesis keep*/
    output  wire    [15:0]  ch1_dac_i               ,
    output  wire    [15:0]  ch1_dac_q               ,
    output  wire            ch1_dac_valid           ,

    input   wire    [63:0]  vita_time               ,

    input   wire    [7:0]   channel_enable          , // how many channels were enabled
    input   wire    [31:0]  tx_samples_per_packet   , // how many samples one packet have, for all the modes
    input   wire    [2:0]   tx_source_sel           , // tx source select, dds, noise or iq/*synthesis keep*/
    input   wire            ignore_tx_timestamps    , // ignore tx timestamp(packet do not have timestamp)
    input   wire    [31:0]  tx_dds_freq_ctrl_word   , // tx dds frequency control word
    input   wire    [31:0]  fc_window               , // tx flow control window


    input   wire            tx_tvalid               ,
    input   wire    [127:0] tx_tdata                ,
    input   wire    [63:0]  tx_tuser                ,
    input   wire            tx_tlast                ,
    output  wire            tx_tready               
    );

    //====================================================
    //parameter define
    //====================================================
    localparam  TX_SOURCE_IQ    = 3'd1; // 发送源为主机发送而来的IQ
    localparam  TX_SOURCE_DDS   = 3'd2; // 发送源为FPGA内部DDS
    localparam  TX_SORCE_NOISE  = 3'd3; // 发送源为FPGA内部的噪声源
    
    //====================================================
    //internal signal and register
    //====================================================
    wire    [127:0] upack_tdata     ;
    wire            upack_tvalid    ;
    wire            upack_tready    ;

    wire            dds_tx_valid  ;/*synthesis keep*/
    wire    [15:0]  dds_tx_i ;/*synthesis keep*/
    wire    [15:0]  dds_tx_q ;/*synthesis keep*/

    wire            iq_tx_valid  ;/*synthesis keep*/
    wire    [15:0]  iq_tx_i ;/*synthesis keep*/
    wire    [15:0]  iq_tx_q ;/*synthesis keep*/
    wire    [15:0]  iq_tx_i1;
    wire    [15:0]  iq_tx_q1;

    wire            tx_unpack_tvalid               ;
    wire    [127:0] tx_unpack_tdata                ;
    wire    [63:0]  tx_unpack_tuser                ;
    wire            tx_unpack_tlast                ;
    wire            tx_unpack_tready               ;
    wire    [4:0]   tx_deframer_state              ;
    wire    [7:0]   tx_deframer_flags              ;

    wire source_dac_valid;
    wire iq_tx_underrun_event;
    reg  iq_tx_underrun_latched = 1'b0;

    assign source_dac_valid =
        (tx_source_sel == TX_SOURCE_IQ)  ? iq_tx_valid  :
        (tx_source_sel == TX_SOURCE_DDS) ? dds_tx_valid :
                                           1'b0;
    assign iq_tx_underrun_event = (tx_source_sel == TX_SOURCE_IQ) &&
                                  ch0_dac_ready && !iq_tx_valid;

    assign ch0_dac_valid = source_dac_valid;
    assign ch0_dac_data_valid = source_dac_valid;
    assign ch1_dac_valid =
        (tx_source_sel == TX_SOURCE_IQ) ? (iq_tx_valid & channel_enable[1]) :
                                          source_dac_valid;

    assign {ch1_dac_q, ch1_dac_i} =
        (tx_source_sel == TX_SOURCE_IQ)  ? (iq_tx_valid ? {iq_tx_q1, iq_tx_i1} : 32'd0) :
        (tx_source_sel == TX_SOURCE_DDS) ? {dds_tx_q, dds_tx_i} :
                                           32'd0;

    always @(posedge radio_clk) begin
        if (radio_rst) begin
            iq_tx_underrun_latched <= 1'b0;
        end else if (iq_tx_underrun_event) begin
            iq_tx_underrun_latched <= 1'b1;
        end
    end

    assign tx_unpack_tvalid = tx_tvalid;
    assign tx_unpack_tdata = tx_tdata;
    assign tx_unpack_tuser = tx_tuser;
    assign tx_unpack_tlast = tx_tlast;
    assign tx_tready = tx_unpack_tready;

    custom_tx_deframer u_custom_tx_deframer(
        .clk                    ( radio_clk              ),
        .rst                    ( radio_rst              ),
        .vita_time              ( vita_time              ),

        .channel_enable         ( channel_enable         ),
        .tx_samples_per_packet  ( tx_samples_per_packet  ),
        .ignore_tx_timestamps   ( ignore_tx_timestamps   ),
        .fc_window              ( fc_window              ),

        .tx_tvalid              ( tx_unpack_tvalid       ),
        .tx_tdata               ( tx_unpack_tdata        ),
        .tx_tuser               ( tx_unpack_tuser        ),
        .tx_tlast               ( tx_unpack_tlast        ),
        .tx_tready              ( tx_unpack_tready       ),
        .debug_state            ( tx_deframer_state      ),
        .debug_flags            ( tx_deframer_flags      ),

        .upack_tdata            ( upack_tdata            ),
        .upack_tvalid           ( upack_tvalid           ),
        .upack_tready           ( upack_tready           )
    );

    custom_tx_upack#(
        .MAX_CHAN        ( 4 ),
        .SAMPLE_WIDTH                       (32                        ) 
    )u_custom_tx_upack(
        .radio_clk                          (radio_clk                 ),
        .radio_rst                          (radio_rst                 ),
        .channel_enable                     (channel_enable            ),
        .sample_ready                       (ch0_dac_ready             ),
        .ch0_dac_valid                      (iq_tx_valid               ),
        .ch0_dac_data_valid                 (                          ),
        .ch0_dac_i                          (iq_tx_i                   ),
        .ch0_dac_q                          (iq_tx_q                   ),
        .ch1_dac_i                          (iq_tx_i1                  ),
        .ch1_dac_q                          (iq_tx_q1                  ),
        .upack_tdata                        (upack_tdata               ),
        .upack_tvalid                       (upack_tvalid              ),
        .upack_tready                       (upack_tready              ) 
    );
                                
    dds_source u_dds_source(
        .clk                                (radio_clk                 ),
        .rst                                (radio_rst                 ),
        .tx_dds_freq_ctrl_word              (tx_dds_freq_ctrl_word     ),
        .tx_dds_valid                       (dds_tx_valid              ),
        .tx_dds_real                        (dds_tx_i                  ),
        .tx_dds_imag                        (dds_tx_q                  ) 
    );

// `ifndef SIMULATION

//     wire [255:0] probe0;
//     assign probe0 = {
//         tx_deframer_flags,          // [63:56]
//         tx_unpack_tuser[7:0],       // [55:48] unpacked timestamp/user low bits
//         tx_samples_per_packet[15:0],// [47:32] configured samples per packet
//         source_dac_valid,           // [31]
//         dds_tx_valid,               // [30]
//         iq_tx_underrun_latched,     // [29]
//         ch1_dac_valid,              // [28]
//         ch0_dac_data_valid,         // [27]
//         ch0_dac_ready,              // [26]
//         ch0_dac_valid,              // [25]
//         iq_tx_valid,                // [24]
//         upack_tready,               // [23]
//         upack_tvalid,               // [22]
//         tx_unpack_tready,           // [21]
//         tx_unpack_tlast,            // [20]
//         tx_unpack_tvalid,           // [19]
//         tx_tlast,                   // [18]
//         tx_tready,                  // [17]
//         tx_tvalid,                  // [16]
//         ignore_tx_timestamps,       // [15]
//         channel_enable,             // [14:7]
//         tx_source_sel,              // [6:4]
//         radio_rst,                  // [3]
//         tx_deframer_state[2:0],      // [2:0]
//         iq_tx_q1,                   // [191:176]
//         iq_tx_i1,                   // [175:160]
//         iq_tx_q,                    // [159:144]
//         iq_tx_i,                    // [143:128]
//         tx_tdata                    // [127:0]
//     };

//     ila_0 u_ila_m300_tx_unpack (
//         .clk(radio_clk),
//         .probe0(probe0)
//     );
// `endif

    always @(*) begin
        case (tx_source_sel)
            TX_SOURCE_IQ: {ch0_dac_q, ch0_dac_i} = iq_tx_valid ? {iq_tx_q, iq_tx_i} : 32'd0;
            TX_SOURCE_DDS : {ch0_dac_q, ch0_dac_i} = {dds_tx_q, dds_tx_i};
            default: {ch0_dac_q, ch0_dac_i} = 32'd0;
        endcase
    end

endmodule

`default_nettype wire
