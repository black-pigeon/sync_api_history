`timescale 1ns / 1ps
`default_nettype none

module iq_framework_wrapper(
    input   wire            radio_clk               ,
    input   wire            bus_clk                 ,
    input   wire            radio_rst               ,
    input   wire            clear                   ,
    input   wire            pps                     ,     
    input   wire    [15:0]  ch0_adc_i               ,
    input   wire    [15:0]  ch0_adc_q               ,
    input   wire            ch0_adc_valid           ,
    input   wire    [15:0]  ch1_adc_i               ,
    input   wire    [15:0]  ch1_adc_q               ,
    input   wire            ch1_adc_valid           ,

    output  wire    [15:0]  ch0_dac_i               ,
    output  wire    [15:0]  ch0_dac_q               ,
    output  wire            ch0_dac_valid           ,
    input   wire            ch0_dac_ready           ,
    output  wire            ch0_dac_data_valid      ,
    output  wire    [15:0]  ch1_dac_i               ,
    output  wire    [15:0]  ch1_dac_q               ,
    output  wire            ch1_dac_valid           ,


    input   wire            get_current_vita_time_b         ,
    input   wire            get_lastpps_vita_time_b         ,
    output  reg  	[63:0]	vita_time_b			            ,
    output  reg 	[63:0]	vita_time_last_pps_b            ,
    input   wire 	[63:0]	set_vita_timestamp_b 	        ,
    input   wire    [2:0]   set_time_mode_b                 ,
    input   wire            time_mode_strobe_b              ,
    input   wire	[63:0]	tx_timestamp_b			        ,
    input   wire    [31:0]  rx_sample_bytes_b               ,
    input   wire    [31:0]  max_sample_bytes_per_packet_b   ,            
    input   wire 			capture_one_block_b		        ,
    input   wire    [63:0]  rx_sync_timestamp_b             ,
    input   wire            rx_sync_timestamp_strobe_b      ,
    input   wire    [1:0]   rx_mode_b                       ,
    input   wire            rx_mode_strobe_b                ,
    input   wire            mode_exit_b                     ,
    input   wire            stream_start_b                  ,
    input   wire            rx_packet_pause_b               ,
    input   wire    [7:0]   channel_enable_b                ,
    input   wire    [15:0]  dma_s2mm_pkt_per_burst_b        ,
    input   wire    [31:0]  tx_samples_per_packet_b         , // how many samples one packet have, for all the modes
    input   wire    [2:0]   tx_source_sel_b                 , // tx source select, dds, noise or iq
    input   wire            ignore_tx_timestamps_b          , // ignore tx timestamp(packet do not have timestamp)
    input   wire    [31:0]  tx_dds_freq_ctrl_word_b         , // tx dds frequency control word
    input   wire    [31:0]  fc_window_b                     ,
    input   wire            sync_in_b                       , // sync for vitatime


    input   wire            user_bus_clk            ,
    input   wire            user_bus_rst            ,

    // RX packed sample stream
    output  wire [127:0]    user_bus_rx_tdata       ,
    output  wire [15:0]     user_bus_rx_tkeep       ,
    output  wire            user_bus_rx_tlast       ,
    input   wire            user_bus_rx_tready      ,
    output  wire            user_bus_rx_tvalid      ,

    // TX for DMA port
    input   wire [127:0]    user_bus_tx_tdata       ,
    input   wire [15:0]     user_bus_tx_tkeep       ,
    input   wire            user_bus_tx_tlast       ,
    output  wire            user_bus_tx_tready      ,
    input   wire            user_bus_tx_tvalid      
    );

    // wire [63:0]     rx_tdata_r       ;
    // wire [7:0]      rx_tkeep_r       ;
    // wire            rx_tlast_r       ;
    // wire            rx_tready_r      ;
    // wire            rx_tvalid_r      ;
    wire            rx_sample_strobe                ; /*synthesis keep*/
    wire    [63:0]  vita_time                       ;
    wire    [63:0]  vita_time_last_pps              ;
    wire 	[63:0]	set_vita_timestamp 	            ;
    wire    [2:0]   set_time_mode                   ;
    wire            time_mode_strobe                ;
    wire	[63:0]	tx_timestamp			        ;
    wire    [31:0]  rx_sample_bytes                 ;
    wire    [31:0]  max_sample_bytes_per_packet     ;
    wire 			capture_one_block		        ;
    wire    [63:0]  rx_sync_timestamp               ;
    wire            rx_sync_timestamp_strobe        ;
    wire    [1:0]   rx_mode                         ;
    wire            rx_mode_strobe                  ;
    wire    [7:0]   channel_enable                  ;
    wire            mode_exit                       ;
    wire            stream_start                    ;
    wire    [15:0]  dma_s2mm_pkt_per_burst          ;
    wire    [31:0]  tx_samples_per_packet           ;
    wire    [2:0]   tx_source_sel                   ;
    wire            ignore_tx_timestamps            ;
    wire    [31:0]  tx_dds_freq_ctrl_word           ;
    wire    [31:0]  fc_window                       ;
    wire            sync_in                         ;

    reg     [1:0]   pps_del                         ;

    wire            rx_tvalid                       ;
    wire    [127:0] rx_tdata                        ;
    wire            rx_tlast                        ;
    wire            rx_tready                       ;
    wire    [127:0] rx_cpack_data                   ;
    wire            rx_cpack_valid                  ;
    wire            rx_cpack_ready                  ;
    wire    [63:0]  rx_cpack_time                   ;
    wire    [191:0] rx_cpack_bus_data               ;
    wire            rx_cpack_bus_valid              ;
    wire            rx_cpack_bus_ready              ;
    wire            rx_dma_framer_cpack_ready       ;
    wire            rx_dma_tvalid                   ;
    wire    [127:0] rx_dma_tdata                    ;
    wire            rx_dma_tlast                    ;
    wire            rx_dma_tready                   ;

    wire            tx_tvalid                       ;
    wire    [127:0] tx_tdata                        ;
    wire    [63:0]  tx_tuser                        ;
    wire            tx_tlast                        ;
    wire            tx_tready                       ;
    wire            iq_fifo_rst                     ;
    
    
    //====================================================
    // internal siganls for cross clock domain
    // bus clock and radio clock
    //====================================================
    reg     [63:0]  vita_time_dd0               ;
    reg     [63:0]  vita_time_last_pps_dd0      ;
    reg 	[63:0]	set_vita_timestamp_dd0 	    ;
    reg     [2:0]   set_time_mode_dd0           ;
    reg             time_mode_strobe_dd0        ;
    reg	    [63:0]	tx_timestamp_dd0			;
    reg     [31:0]  rx_sample_bytes_dd0         ;
    reg     [31:0]  max_sample_bytes_per_packet_dd0;
    reg 			capture_one_block_dd0		;
    reg     [63:0]  rx_sync_timestamp_dd0       ;
    reg             rx_sync_timestamp_strobe_dd0;
    reg     [1:0]   rx_mode_dd0                 ;
    reg             rx_mode_strobe_dd0          ;
    reg     [7:0]   channel_enable_dd0          ;
    reg             mode_exit_dd0               ;
    reg             stream_start_dd0            ;
    reg     [15:0]  dma_s2mm_pkt_per_burst_dd0  ;
    reg     [31:0]  tx_samples_per_packet_dd0   ;
    reg     [2:0]   tx_source_sel_dd0           ;
    reg             ignore_tx_timestamps_dd0    ;
    reg     [31:0]  tx_dds_freq_ctrl_word_dd0   ;
    reg     [31:0]  fc_window_dd0               ;
    reg             sync_in_dd0                 ;

    reg    [63:0]   vita_time_dd1               ;
    reg    [63:0]   vita_time_last_pps_dd1      ;
    reg    [63:0]	set_vita_timestamp_dd1 	    ;
    reg    [2:0]    set_time_mode_dd1           ;
    reg             time_mode_strobe_dd1        ;
    reg	   [63:0]	tx_timestamp_dd1			;
    reg     [31:0]  rx_sample_bytes_dd1         ;
    reg     [31:0]  max_sample_bytes_per_packet_dd1;
    reg 			capture_one_block_dd1		;
    reg    [63:0]   rx_sync_timestamp_dd1       ;
    reg             rx_sync_timestamp_strobe_dd1;
    reg    [1:0]    rx_mode_dd1                 ;
    reg             rx_mode_strobe_dd1          ;
    reg    [7:0]    channel_enable_dd1          ;
    reg             mode_exit_dd1               ;
    reg             stream_start_dd1            ;
    reg     [15:0]  dma_s2mm_pkt_per_burst_dd1  ;
    reg     [31:0]  tx_samples_per_packet_dd1   ;
    reg     [2:0]   tx_source_sel_dd1           ;
    reg             ignore_tx_timestamps_dd1    ;
    reg     [31:0]  tx_dds_freq_ctrl_word_dd1   ;
    reg     [31:0]  fc_window_dd1               ;
    reg             sync_in_dd1                 ;

    reg     [31:0]  rx_sample_bytes_ub_dd0      ;
    reg     [31:0]  max_sample_bytes_per_packet_ub_dd0;
    reg             capture_one_block_ub_dd0    ;
    reg     [63:0]  rx_sync_timestamp_ub_dd0    ;
    reg             rx_sync_timestamp_strobe_ub_dd0;
    reg     [1:0]   rx_mode_ub_dd0              ;
    reg             rx_mode_strobe_ub_dd0       ;
    reg     [7:0]   channel_enable_ub_dd0       ;
    reg             mode_exit_ub_dd0            ;
    reg             stream_start_ub_dd0         ;
    reg             rx_packet_pause_ub_dd0      ;
    reg     [15:0]  dma_s2mm_pkt_per_burst_ub_dd0;

    reg     [31:0]  rx_sample_bytes_ub_dd1      ;
    reg     [31:0]  max_sample_bytes_per_packet_ub_dd1;
    reg             capture_one_block_ub_dd1    ;
    reg     [63:0]  rx_sync_timestamp_ub_dd1    ;
    reg             rx_sync_timestamp_strobe_ub_dd1;
    reg     [1:0]   rx_mode_ub_dd1              ;
    reg             rx_mode_strobe_ub_dd1       ;
    reg     [7:0]   channel_enable_ub_dd1       ;
    reg             mode_exit_ub_dd1            ;
    reg             stream_start_ub_dd1         ;
    reg             rx_packet_pause_ub_dd1      ;
    reg     [15:0]  dma_s2mm_pkt_per_burst_ub_dd1;

    wire    [31:0]  rx_sample_bytes_ub          ;
    wire    [31:0]  max_sample_bytes_per_packet_ub;
    wire            capture_one_block_ub        ;
    wire    [63:0]  rx_sync_timestamp_ub        ;
    wire            rx_sync_timestamp_strobe_ub ;
    wire    [1:0]   rx_mode_ub                  ;
    wire            rx_mode_strobe_ub           ;
    wire    [7:0]   channel_enable_ub           ;
    wire            mode_exit_ub                ;
    wire            stream_start_ub             ;
    wire            rx_packet_pause_ub          ;
    wire    [15:0]  dma_s2mm_pkt_per_burst_ub   ;

    reg [1:0]       get_current_vita_time_b_dd;
    reg [1:0]       get_lastpps_vita_time_b_dd;
    assign rx_sample_strobe = ch0_adc_valid;
    // delay 2 beats, to cross the clock domain
    // user bus clock to radio clock
    always @(posedge radio_clk ) begin
        set_vita_timestamp_dd0 <= set_vita_timestamp_b;
        set_time_mode_dd0 <= set_time_mode_b;
        time_mode_strobe_dd0 <= time_mode_strobe_b;
        tx_timestamp_dd0 <= tx_timestamp_b;
        rx_sample_bytes_dd0 <= rx_sample_bytes_b;
        max_sample_bytes_per_packet_dd0 <= max_sample_bytes_per_packet_b;
        capture_one_block_dd0 <= capture_one_block_b;
        rx_sync_timestamp_dd0 <= rx_sync_timestamp_b;
        rx_sync_timestamp_strobe_dd0 <= rx_sync_timestamp_strobe_b;
        rx_mode_dd0 <= rx_mode_b;
        rx_mode_strobe_dd0 <= rx_mode_strobe_b;
        mode_exit_dd0 <= mode_exit_b;
        stream_start_dd0 <= stream_start_b;
        channel_enable_dd0 <= channel_enable_b;
        dma_s2mm_pkt_per_burst_dd0 <= dma_s2mm_pkt_per_burst_b;
        tx_samples_per_packet_dd0 <= tx_samples_per_packet_b;
        tx_source_sel_dd0 <= tx_source_sel_b;
        ignore_tx_timestamps_dd0 <= ignore_tx_timestamps_b;
        tx_dds_freq_ctrl_word_dd0 <= tx_dds_freq_ctrl_word_b; 
        fc_window_dd0 <= fc_window_b;
        sync_in_dd0 <= sync_in_b;
 
        set_vita_timestamp_dd1 <= set_vita_timestamp_dd0;
        set_time_mode_dd1 <= set_time_mode_dd0;
        time_mode_strobe_dd1 <= time_mode_strobe_dd0;
        tx_timestamp_dd1 <= tx_timestamp_dd0;
        rx_sample_bytes_dd1 <= rx_sample_bytes_dd0;
        max_sample_bytes_per_packet_dd1 <= max_sample_bytes_per_packet_dd0;
        capture_one_block_dd1 <= capture_one_block_dd0;
        rx_sync_timestamp_dd1 <= rx_sync_timestamp_dd0;
        rx_sync_timestamp_strobe_dd1 <= rx_sync_timestamp_strobe_dd0;
        rx_mode_dd1 <= rx_mode_dd0;
        rx_mode_strobe_dd1 <= rx_mode_strobe_dd0;
        mode_exit_dd1 <= mode_exit_dd0;
        stream_start_dd1 <= stream_start_dd0;
        channel_enable_dd1 <= channel_enable_dd0;
        dma_s2mm_pkt_per_burst_dd1 <= dma_s2mm_pkt_per_burst_dd0;
        tx_samples_per_packet_dd1 <= tx_samples_per_packet_dd0;
        tx_source_sel_dd1 <= tx_source_sel_dd0;
        ignore_tx_timestamps_dd1 <= ignore_tx_timestamps_dd0;
        tx_dds_freq_ctrl_word_dd1 <= tx_dds_freq_ctrl_word_dd0; 
        fc_window_dd1 <= fc_window_dd0;
        sync_in_dd1 <= sync_in_dd0;

        pps_del <= {pps_del[0], pps};
    end

    assign set_vita_timestamp = set_vita_timestamp_dd1;
    assign set_time_mode = set_time_mode_dd1;
    assign time_mode_strobe = (~time_mode_strobe_dd1 & time_mode_strobe_dd0);
    assign tx_timestamp = tx_timestamp_dd1;
    assign rx_sample_bytes = rx_sample_bytes_dd1;
    assign max_sample_bytes_per_packet = max_sample_bytes_per_packet_dd1;
    assign capture_one_block = (~capture_one_block_dd1 & capture_one_block_dd0);
    assign rx_sync_timestamp = rx_sync_timestamp_dd1;
    assign rx_sync_timestamp_strobe = rx_sync_timestamp_strobe_dd1;
    assign rx_mode = rx_mode_dd1;
    assign rx_mode_strobe = (~rx_mode_strobe_dd1 & rx_mode_strobe_dd0);
    assign mode_exit = (~mode_exit_dd1 & mode_exit_dd0);
    assign stream_start = (~stream_start_dd1 & stream_start_dd0);
    assign channel_enable = channel_enable_dd1;
    assign dma_s2mm_pkt_per_burst = dma_s2mm_pkt_per_burst_dd1;
    assign tx_samples_per_packet = tx_samples_per_packet_dd1;
    assign tx_source_sel = tx_source_sel_dd1;
    assign ignore_tx_timestamps = ignore_tx_timestamps_dd1;
    assign tx_dds_freq_ctrl_word = tx_dds_freq_ctrl_word_dd1;
    assign fc_window = fc_window_dd1;
    assign sync_in = sync_in_dd1;
    assign iq_fifo_rst = user_bus_rst | radio_rst | clear;


    // radio clock domain to user bus clock domain
    always @(posedge user_bus_clk ) begin
        vita_time_dd0 <= vita_time;
        vita_time_last_pps_dd0 <= vita_time_last_pps;
        vita_time_dd1 <= vita_time_dd0;
        vita_time_last_pps_dd1 <= vita_time_last_pps_dd0;
    end

    // Keep RX DMA framer controls in the user bus clock domain.
    // The source strobes from axi_center_control are level-stretched, so a
    // two-flop synchronizer plus edge detect is sufficient here.
    always @(posedge user_bus_clk ) begin
        rx_sample_bytes_ub_dd0 <= rx_sample_bytes_b;
        max_sample_bytes_per_packet_ub_dd0 <= max_sample_bytes_per_packet_b;
        capture_one_block_ub_dd0 <= capture_one_block_b;
        rx_sync_timestamp_ub_dd0 <= rx_sync_timestamp_b;
        rx_sync_timestamp_strobe_ub_dd0 <= rx_sync_timestamp_strobe_b;
        rx_mode_ub_dd0 <= rx_mode_b;
        rx_mode_strobe_ub_dd0 <= rx_mode_strobe_b;
        mode_exit_ub_dd0 <= mode_exit_b;
        stream_start_ub_dd0 <= stream_start_b;
        rx_packet_pause_ub_dd0 <= rx_packet_pause_b;
        channel_enable_ub_dd0 <= channel_enable_b;
        dma_s2mm_pkt_per_burst_ub_dd0 <= dma_s2mm_pkt_per_burst_b;

        rx_sample_bytes_ub_dd1 <= rx_sample_bytes_ub_dd0;
        max_sample_bytes_per_packet_ub_dd1 <= max_sample_bytes_per_packet_ub_dd0;
        capture_one_block_ub_dd1 <= capture_one_block_ub_dd0;
        rx_sync_timestamp_ub_dd1 <= rx_sync_timestamp_ub_dd0;
        rx_sync_timestamp_strobe_ub_dd1 <= rx_sync_timestamp_strobe_ub_dd0;
        rx_mode_ub_dd1 <= rx_mode_ub_dd0;
        rx_mode_strobe_ub_dd1 <= rx_mode_strobe_ub_dd0;
        mode_exit_ub_dd1 <= mode_exit_ub_dd0;
        stream_start_ub_dd1 <= stream_start_ub_dd0;
        rx_packet_pause_ub_dd1 <= rx_packet_pause_ub_dd0;
        channel_enable_ub_dd1 <= channel_enable_ub_dd0;
        dma_s2mm_pkt_per_burst_ub_dd1 <= dma_s2mm_pkt_per_burst_ub_dd0;
    end

    assign rx_sample_bytes_ub = rx_sample_bytes_ub_dd1;
    assign max_sample_bytes_per_packet_ub = max_sample_bytes_per_packet_ub_dd1;
    assign capture_one_block_ub = (~capture_one_block_ub_dd1 & capture_one_block_ub_dd0);
    assign rx_sync_timestamp_ub = rx_sync_timestamp_ub_dd1;
    assign rx_sync_timestamp_strobe_ub = rx_sync_timestamp_strobe_ub_dd1;
    assign rx_mode_ub = rx_mode_ub_dd1;
    assign rx_mode_strobe_ub = (~rx_mode_strobe_ub_dd1 & rx_mode_strobe_ub_dd0);
    assign mode_exit_ub = (~mode_exit_ub_dd1 & mode_exit_ub_dd0);
    assign stream_start_ub = stream_start_ub_dd1;
    assign rx_packet_pause_ub = rx_packet_pause_ub_dd1;
    assign channel_enable_ub = channel_enable_ub_dd1;
    assign dma_s2mm_pkt_per_burst_ub = dma_s2mm_pkt_per_burst_ub_dd1;

    // 检测上升沿
    always @(posedge user_bus_clk ) begin
        get_current_vita_time_b_dd <= {get_current_vita_time_b_dd[0], get_current_vita_time_b};
        get_lastpps_vita_time_b_dd <= {get_lastpps_vita_time_b_dd[0], get_lastpps_vita_time_b};
    end
    
    always @(posedge user_bus_clk ) begin
        if (user_bus_rst==1'b1) begin
            vita_time_b <= 'd0;
        end else if (get_current_vita_time_b_dd==2'b01) begin
            vita_time_b <= vita_time_dd1;
        end
    end

    always @(posedge user_bus_clk ) begin
        if (user_bus_rst==1'b1) begin
            vita_time_last_pps_b <= 'd0;
        end else if (get_lastpps_vita_time_b_dd==2'b01) begin
            vita_time_last_pps_b <= vita_time_last_pps_dd1;
        end
    end

    custom_timekeeper#(
        .INCREMENT         ( 64'h1 )
    )u_custom_timekeeper(
        .clk                ( radio_clk            ),
        .reset              ( radio_rst | clear    ),
        .pps                ( pps_del[1]           ),
        .sync_in            ( sync_in              ),
        .strobe             ( rx_sample_strobe     ),
        .time_mode          ( set_time_mode        ),
        .time_mode_strobe   ( time_mode_strobe     ),
        .set_vita_timestamp ( set_vita_timestamp   ),
        .vita_time          ( vita_time            ),
        .vita_time_lastpps  ( vita_time_last_pps   ),
        .sync_out           (                      )
    );

    custom_rx_cpack#(
        .MAX_CHAN        ( 4 ),
        .SAMPLE_WIDTH    ( 32 )
    )u_custom_rx_cpack(
        .radio_clk                      ( radio_clk                     ),
        .radio_rst                      ( radio_rst  |clear             ),
        .channel_enable                 ( channel_enable                ),
        .ch0_adc_i                      ( ch0_adc_i                     ),
        .ch0_adc_q                      ( ch0_adc_q                     ),
        .ch0_adc_valid                  ( ch0_adc_valid                 ),
        .ch1_adc_i                      ( ch1_adc_i                     ),
        .ch1_adc_q                      ( ch1_adc_q                     ),
        .vita_time                      ( vita_time                     ),
        .cpack_data                     ( rx_cpack_data                 ),
        .cpack_valid                    ( rx_cpack_valid                ),
        .vita_time_cpack                ( rx_cpack_time                 )
    );

    axi_fifo_2clk #(
        .WIDTH                          ( 192                           ),
        .SIZE                           ( 9                             ),
        .PIPELINE                       ( "INOUT"                       )
    ) u_rx_cpack_2clk (
        .reset                          ( iq_fifo_rst                   ),
        .i_aclk                         ( radio_clk                     ),
        .i_tdata                        ( {rx_cpack_time, rx_cpack_data}),
        .i_tvalid                       ( rx_cpack_valid                ),
        .i_tready                       ( rx_cpack_ready                ),
        .o_aclk                         ( user_bus_clk                  ),
        .o_tdata                        ( rx_cpack_bus_data             ),
        .o_tvalid                       ( rx_cpack_bus_valid            ),
        .o_tready                       ( rx_cpack_bus_ready            )
    );

    rx_dma_framer u_custom_rx_dma_framer(
        .clk                            ( user_bus_clk                  ),
        .rst                            ( user_bus_rst | clear          ),
        .vita_time_cpack                ( rx_cpack_bus_data[191:128]    ),
        .cpack_data                     ( rx_cpack_bus_data[127:0]      ),
        .cpack_valid                    ( rx_cpack_bus_valid            ),
        .cpack_ready                    ( rx_dma_framer_cpack_ready     ),
        .channel_enable                 ( channel_enable_ub             ),
        .rx_mode                        ( rx_mode_ub                    ),
        .rx_mode_strobe                 ( rx_mode_strobe_ub             ),
        .mode_exit                      ( mode_exit_ub                  ),
        .stream_start                   ( stream_start_ub               ),
        .rx_sync_timestamp              ( rx_sync_timestamp_ub          ),
        .rx_sync_timestamp_strobe       ( rx_sync_timestamp_strobe_ub   ),
        .capture_one_block              ( capture_one_block_ub          ),
        .rx_sample_bytes                ( rx_sample_bytes_ub            ),
        .max_sample_bytes_per_packet    ( max_sample_bytes_per_packet_ub),
        .dma_s2mm_pkt_per_burst         ( dma_s2mm_pkt_per_burst_ub     ),
        .packet_pause                   ( rx_packet_pause_ub            ),
        .rx_tvalid                      ( rx_dma_tvalid                 ),
        .rx_tdata                       ( rx_dma_tdata                  ),
        .rx_tlast                       ( rx_dma_tlast                  ),
        .rx_tready                      ( rx_dma_tready                 )
    );
    assign rx_cpack_bus_ready = rx_dma_framer_cpack_ready;


    //====================================================
    // rx data cross clock domain
    //====================================================
    assign rx_dma_tready = user_bus_rx_tready;
    assign user_bus_rx_tvalid = rx_dma_tvalid;
    assign user_bus_rx_tdata = rx_dma_tdata;
    assign user_bus_rx_tlast = rx_dma_tlast;
    assign user_bus_rx_tkeep = rx_dma_tvalid ? 16'hffff : 16'd0;


    //====================================================
    // TX part
    //====================================================

    wire    tx_fifo_2clk_tvalid;
    wire    tx_fifo_2clk_tready;
    wire [192:0] tx_fifo_2clk_dout;
    wire         tx_unpack_bus_tvalid;
    wire [127:0] tx_unpack_bus_tdata;
    wire [63:0]  tx_unpack_bus_tuser;
    wire         tx_unpack_bus_tlast;
    wire         tx_unpack_bus_tready;

    custom_tx_frame_unpacke u_custom_tx_frame_unpacke_bus(
        .clk       ( user_bus_clk          ),
        .rst       ( user_bus_rst | clear  ),
        .i_tvalid  ( user_bus_tx_tvalid    ),
        .i_tdata   ( user_bus_tx_tdata     ),
        .i_tlast   ( user_bus_tx_tlast     ),
        .i_tready  ( user_bus_tx_tready    ),
        .o_tvalid  ( tx_unpack_bus_tvalid  ),
        .o_tdata   ( tx_unpack_bus_tdata   ),
        .o_tuser   ( tx_unpack_bus_tuser   ),
        .o_tlast   ( tx_unpack_bus_tlast   ),
        .o_tready  ( tx_unpack_bus_tready  )
    );

    axi_fifo_2clk #(
        .WIDTH                          ( 193                           ),
        .SIZE                           ( 9                             ),
        .PIPELINE                       ( "INOUT"                       )
    ) tx_fifo_2clk (
        .reset                          ( iq_fifo_rst                   ),
        .i_aclk                         ( user_bus_clk                  ),
        .i_tdata                        ( {tx_unpack_bus_tuser,
                                           tx_unpack_bus_tlast,
                                           tx_unpack_bus_tdata}          ),
        .i_tvalid                       ( tx_unpack_bus_tvalid          ),
        .i_tready                       ( tx_unpack_bus_tready          ),
        .o_aclk                         ( radio_clk                     ),
        .o_tdata                        ( tx_fifo_2clk_dout             ),
        .o_tvalid                       ( tx_fifo_2clk_tvalid           ),
        .o_tready                       ( tx_fifo_2clk_tready           )
    );

    assign tx_tvalid = tx_fifo_2clk_tvalid;
    assign {tx_tuser, tx_tlast, tx_tdata} = tx_fifo_2clk_dout;
    assign tx_fifo_2clk_tready = tx_tready;


    custom_tx_control u_custom_tx_control(
        .radio_clk              ( radio_clk              ),
        .bus_clk                ( bus_clk                ),
        .radio_rst              ( radio_rst              ),
        .ch0_dac_i              ( ch0_dac_i              ),
        .ch0_dac_q              ( ch0_dac_q              ),
        .ch0_dac_valid          ( ch0_dac_valid          ),           
        .ch0_dac_ready          ( ch0_dac_ready          ),
        .ch1_dac_i              ( ch1_dac_i              ),
        .ch1_dac_q              ( ch1_dac_q              ),
        .ch1_dac_valid          ( ch1_dac_valid          ),
        .ch0_dac_data_valid     ( ch0_dac_data_valid     ),
        .vita_time              ( vita_time              ),
        .channel_enable         ( channel_enable         ),
        .tx_samples_per_packet  ( tx_samples_per_packet  ),
        .tx_source_sel          ( tx_source_sel          ),
        .ignore_tx_timestamps   ( ignore_tx_timestamps   ),     
        .tx_dds_freq_ctrl_word  ( tx_dds_freq_ctrl_word  ),
        .fc_window              ( fc_window              ),   
        .tx_tvalid              ( tx_tvalid              ),
        .tx_tdata               ( tx_tdata               ),
        .tx_tuser               ( tx_tuser               ),
        .tx_tlast               ( tx_tlast               ),
        .tx_tready              ( tx_tready              )
    );


//     `ifndef SIMULATION
//     wire [255:0] probe0;
//     assign probe0 = {
//         78'd0,
//         tx_fifo_2clk_afull,
//         tx_fifo_2clk_full,
//         tx_fifo_2clk_empty,
//         ignore_tx_timestamps,
//         tx_source_sel,
//         channel_enable,
//         tx_fifo_wr_data_count,
//         user_bus_tx_tlast,
//         user_bus_tx_tdata,
//         user_bus_tx_tready,
//         user_bus_tx_tvalid,
//         tx_tlast,
//         tx_tready,
//         tx_tvalid,
//         tx_fifo_2clk_wr_en,
//         tx_fifo_2clk_rd_en,
//         tx_fifo_2clk_full,
//         tx_fifo_2clk_empty,

//         ch0_dac_data_valid,
//         ch0_dac_valid,
//         ch0_dac_ready,
//         iq_fifo_rst,
//         user_bus_rst,
//         radio_rst,
//         clear,
//         rx_fifo_2clk_wr_rst_done,
//         rx_fifo_2clk_full,
//         rx_fifo_2clk_empty,
//         rx_fifo_wr_data_count,
//         rx_fifo_rd_data_count,
//         rx_fifo_2clk_wr_en,
//         rx_fifo_2clk_rd_en,
//         rx_tvalid,
//         rx_tready,
//         rx_tlast,
//         rx_tdata,
//         user_bus_rx_tvalid,
//         user_bus_rx_tready,
//         user_bus_rx_tlast,
//         user_bus_rx_tdata
//     };

//     ila_0 u_ila_rx_fifo (
//         .clk(bus_clk),
//         .probe0(probe0)
//     );
// `endif
    
endmodule

`default_nettype wire
