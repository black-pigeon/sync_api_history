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
    input   wire            hb_filter_des_valid     ,/*synthesis keep*/

    input   wire    [63:0]  vita_time               ,

    input   wire    [7:0]   channel_enable          , // how many channels were enabled
    input   wire    [31:0]  tx_samples_per_packet   , // how many samples one packet have, for all the modes
    input   wire    [2:0]   tx_source_sel           , // tx source select, dds, noise or iq/*synthesis keep*/
    input   wire            ignore_tx_timestamps    , // ignore tx timestamp(packet do not have timestamp)
    input   wire    [31:0]  tx_dds_freq_ctrl_word   , // tx dds frequency control word
    input   wire    [31:0]  fc_window               , // tx flow control window


    input   wire            tx_tvalid               ,
    input   wire    [63:0]  tx_tdata                ,
    input   wire            tx_tlast                ,
    output  wire            tx_tready               ,

    // One-cycle event pulses.  They are intentionally exposed here so the
    // existing TX return channel can later transport UHD async metadata.
    output  reg             late_event              ,
    output  reg             seq_error_event         ,
    output  reg             underrun_event          ,
    output  reg             eob_ack_event           ,
    output  reg     [63:0]  event_time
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
    wire    [63:0]  deframe_tdata   ;
    wire            deframe_tvalid  ;
    wire            deframe_tready  ;
    wire    [79:0]  deframe_tuser   ;
    wire            deframe_tlast   ;

    wire    [63:0]  upack_tdata     ;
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
    wire    [63:0]  tx_unpack_tdata                ;
    wire    [79:0]  tx_unpack_tuser                ;
    wire            tx_unpack_tlast                ;
    wire            tx_unpack_tready               ;

    wire source_dac_valid;

    localparam TX_IDLE        = 2'd0;
    localparam TX_ACTIVE      = 2'd1;
    localparam TX_DROP_BURST  = 2'd2;

    reg [1:0] tx_state;
    reg       at_packet_start;
    reg       burst_first_packet;
    reg       sequence_initialized;
    reg [11:0] expected_sequence;

    wire [15:0] packet_seq_flags = deframe_tuser[79:64];
    wire [11:0] packet_sequence  = packet_seq_flags[11:0];
    wire        packet_has_time  = packet_seq_flags[12];
    wire        packet_eob       = packet_seq_flags[13];
    wire        packet_sob       = packet_seq_flags[14];
    wire        protocol_v1      = packet_seq_flags[15];
    wire [63:0] packet_timestamp = deframe_tuser[63:0];

    // Legacy packets always carried a timestamp.  Protocol-v1 packets use the
    // explicit has_time flag and only the first packet of a burst is timed.
    wire first_packet_is_timed = (~ignore_tx_timestamps) &
                                 ((~protocol_v1) | packet_has_time);
    wire now;
    wire early;
    wire late;
    wire too_early;

    iq_time_compare u_tx_time_compare(
        .clk          (radio_clk),
        .reset        (radio_rst),
        .time_now     (vita_time),
        .enable       ((tx_state == TX_IDLE) & deframe_tvalid & first_packet_is_timed),
        .trigger_time (packet_timestamp),
        .now          (now),
        .early        (early),
        .late         (late),
        .too_early    (too_early)
    );

    wire packet_sequence_bad =
        (tx_state == TX_ACTIVE) & deframe_tvalid & at_packet_start &
        protocol_v1 & sequence_initialized &
        (packet_sequence != expected_sequence);
    wire unexpected_sob =
        (tx_state == TX_ACTIVE) & deframe_tvalid & at_packet_start &
        protocol_v1 & packet_sob & (~burst_first_packet);

    // Timing is applied before this gate.  Once TX_ACTIVE is entered, all
    // packets in the burst flow continuously and their per-packet timestamps
    // are deliberately ignored.
    assign upack_tdata  = deframe_tdata;
    assign upack_tvalid = deframe_tvalid & (tx_state == TX_ACTIVE) &
                          (~packet_sequence_bad) & (~unexpected_sob);
    assign deframe_tready =
        (tx_state == TX_DROP_BURST) ? 1'b1 :
        ((tx_state == TX_ACTIVE) & (~packet_sequence_bad) & (~unexpected_sob)) ? upack_tready :
        1'b0;

    always @(posedge radio_clk) begin
        if (radio_rst) begin
            tx_state <= TX_IDLE;
            at_packet_start <= 1'b1;
            burst_first_packet <= 1'b0;
            sequence_initialized <= 1'b0;
            expected_sequence <= 12'd0;
            late_event <= 1'b0;
            seq_error_event <= 1'b0;
            underrun_event <= 1'b0;
            eob_ack_event <= 1'b0;
            event_time <= 64'd0;
        end else begin
            late_event <= 1'b0;
            seq_error_event <= 1'b0;
            underrun_event <= 1'b0;
            eob_ack_event <= 1'b0;

            case (tx_state)
                TX_IDLE: begin
                    at_packet_start <= 1'b1;
                    if (deframe_tvalid) begin
                        if (first_packet_is_timed && late) begin
                            // Never convert a late timed burst into ASAP TX.
                            late_event <= 1'b1;
                            event_time <= vita_time;
                            tx_state <= TX_DROP_BURST;
                        end else if ((!first_packet_is_timed) || now) begin
                            tx_state <= TX_ACTIVE;
                            burst_first_packet <= 1'b1;
                            if (protocol_v1) begin
                                if (!packet_sob)
                                    seq_error_event <= 1'b1;
                                if (!packet_sob)
                                    event_time <= vita_time;
                                // Packet sequence numbers belong to a host TX
                                // streamer session.  A newly-created streamer
                                // may restart at zero without resetting the
                                // FPGA, so every valid SOB is the resync point.
                                // Continuity is checked only after this first
                                // packet, within the same burst.
                                sequence_initialized <= 1'b1;
                                expected_sequence <= packet_sequence;
                            end
                        end
                    end
                end

                TX_ACTIVE: begin
                    if (packet_sequence_bad || unexpected_sob) begin
                        seq_error_event <= 1'b1;
                        event_time <= vita_time;
                        tx_state <= TX_DROP_BURST;
                    end else if (hb_filter_des_valid && !deframe_tvalid) begin
                        // The RF sample clock requested another sample before
                        // EOB but no packet data was available.
                        underrun_event <= 1'b1;
                        event_time <= vita_time;
                        tx_state <= TX_DROP_BURST;
                    end else if (deframe_tvalid && deframe_tready) begin
                        burst_first_packet <= 1'b0;
                        if (deframe_tlast) begin
                            at_packet_start <= 1'b1;
                            if (protocol_v1)
                                expected_sequence <= packet_sequence + 12'd1;

                            if (!protocol_v1 || packet_eob) begin
                                tx_state <= TX_IDLE;
                                if (protocol_v1 && packet_eob) begin
                                    eob_ack_event <= 1'b1;
                                    event_time <= vita_time;
                                end
                            end
                        end else begin
                            at_packet_start <= 1'b0;
                        end
                    end
                end

                TX_DROP_BURST: begin
                    // Legacy recovery is at the next packet.  Protocol-v1
                    // recovery is at EOB, preserving the burst boundary.
                    if (deframe_tvalid && deframe_tready && deframe_tlast &&
                        ((!protocol_v1) || packet_eob)) begin
                        tx_state <= TX_IDLE;
                        at_packet_start <= 1'b1;
                        if (protocol_v1) begin
                            expected_sequence <= packet_sequence + 12'd1;
                            if (packet_eob) begin
                                // The samples were discarded, but the EOB was
                                // consumed.  Acknowledge that boundary so UHD
                                // can start a clean replacement burst.
                                eob_ack_event <= 1'b1;
                                event_time <= vita_time;
                            end
                        end
                    end
                end

                default: tx_state <= TX_IDLE;
            endcase
        end
    end

    assign source_dac_valid =
        (tx_source_sel == TX_SOURCE_IQ)  ? iq_tx_valid  :
        (tx_source_sel == TX_SOURCE_DDS) ? dds_tx_valid :
                                           1'b0;

    assign ch0_dac_valid = source_dac_valid;
    assign ch0_dac_data_valid = source_dac_valid;
    assign ch1_dac_valid = source_dac_valid;

    assign {ch1_dac_q, ch1_dac_i} =
        (tx_source_sel == TX_SOURCE_IQ)  ? (iq_tx_valid ? {iq_tx_q1, iq_tx_i1} : 32'd0) :
        (tx_source_sel == TX_SOURCE_DDS) ? {dds_tx_q, dds_tx_i} :
                                           32'd0;




    custom_tx_frame_unpacke u_custom_tx_frame_unpacke(
        .clk       ( radio_clk       ),
        .rst       ( radio_rst       ),
        .i_tvalid  ( tx_tvalid  ),
        .i_tdata   ( tx_tdata   ),
        .i_tlast   ( tx_tlast   ),
        .i_tready  ( tx_tready  ),
        .o_tvalid  ( tx_unpack_tvalid  ),
        .o_tdata   ( tx_unpack_tdata   ),
        .o_tuser   ( tx_unpack_tuser   ),
        .o_tlast   ( tx_unpack_tlast   ),
        .o_tready  ( tx_unpack_tready  )
    );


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

        .upack_tdata            ( deframe_tdata          ),
        .upack_tvalid           ( deframe_tvalid         ),
        .upack_tready           ( deframe_tready         ),
        .upack_tuser            ( deframe_tuser          ),
        .upack_tlast            ( deframe_tlast          )


    );



    custom_tx_upack#(
        .MAX_CHAN        ( 2 ),
        .SAMPLE_WIDTH                       (32                        ) 
    )u_custom_tx_upack(
        .radio_clk                          (radio_clk                 ),
        .radio_rst                          (radio_rst                 ),
        .channel_enable                     (channel_enable            ),
        .hb_filter_des_valid                (hb_filter_des_valid       ),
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
//     // [66:0] TX FIFO stream, [149:67] frame unpack output,
//     // [215:150] sample unpack input, [247:216] unpacked IQ,
//     // [255:248] DAC/flow-control status.
//     assign probe0 = {
//         iq_tx_valid,
//         ch0_dac_data_valid,
//         ch0_dac_ready,
//         ch0_dac_valid,
//         radio_rst,
//         iq_tx_q,
//         iq_tx_i,
//         upack_tready,
//         upack_tvalid,
//         upack_tdata,
//         tx_unpack_tready,
//         tx_unpack_tlast,
//         tx_unpack_tvalid,
//         tx_unpack_tuser[15:0],
//         tx_unpack_tdata,
//         tx_tlast,
//         tx_tready,
//         tx_tvalid,
//         tx_tdata
//     };

//     ila_0 u_ila_tx_radio (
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
