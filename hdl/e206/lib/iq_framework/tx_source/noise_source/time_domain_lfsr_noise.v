`timescale 1ns / 1ps
module time_domain_lfsr_noise(
    input   wire            clk                 ,
    input   wire            rst                 ,
    input   wire [15:0]     idx_start           ,
    input   wire [15:0]     idx_end             ,
    input   wire            noise_cfg_update    ,

    output  wire            tx_valid            ,
    output  wire [15:0]     tx_ifft_i           ,
    output  wire [15:0]     tx_ifft_q           

    );


    wire        noise_valid        ;
    wire        noise_last         ;
    wire [15:0] noise_real         ; 
    wire [15:0] noise_imag         ;


    wire        shift_tvalid        ;
    wire        shift_tlast         ;
    wire [31:0] shift_tdata         ; 

    wire        ifft_pre_tvalid        ;
    wire        ifft_pre_tlast         ;
    wire [31:0] ifft_pre_tdata         ; 

    lfsr_noise#(
        .N                 ( 1024 )
    )u_lfsr_noise(
        .clk               ( clk               ),
        .rst               ( rst               ),
        .idx_start         ( idx_start         ),
        .idx_end           ( idx_end           ),
        .noise_cfg_update  ( noise_cfg_update  ),
        .noise_valid       ( noise_valid       ),
        .noise_last        ( noise_last        ),
        .noise_real        ( noise_real        ),
        .noise_imag        ( noise_imag        )
    );


    noise_fft_shift#(
        .FFT_LEN     ( 1024 )
    )u_fft_shift(
        .clk         ( clk         ),
        .rst         ( rst         ),
        .in_tvalid   ( noise_valid ),
        .in_tdata    ( {noise_imag, noise_real}),
        .in_tlast    ( noise_last  ),
        .out_tvalid  ( shift_tvalid  ),
        .out_tdata   ( shift_tdata   ),
        .out_tlast   ( shift_tlast   )
    );

    wire            rd_fifo_en  ;
    wire            full, empty;
    wire [31 : 0]   s_axis_data_tdata;
    wire            s_axis_data_tvalid;
    wire            s_axis_data_tready;
    wire            s_axis_data_tlast;

    wire [31 : 0]   m_axis_data_tdata;
    wire [23 : 0]   m_axis_data_tuser;
    wire            m_axis_data_tvalid;
    wire            m_axis_data_tlast;

    assign ifft_pre_tvalid =  shift_tvalid;
    assign ifft_pre_tlast =   shift_tlast;
    assign ifft_pre_tdata =   shift_tdata;


    fft_buffer_fifo u_fft_buffer_fifo (
        .clk(clk),      // input wire clk
        .srst(rst),    // input wire srst
        .din({ifft_pre_tlast, ifft_pre_tdata}),      // input wire [32 : 0] din
        .wr_en(ifft_pre_tvalid),  // input wire wr_en
        .rd_en(rd_fifo_en),  // input wire rd_en
        .dout({s_axis_data_tlast, s_axis_data_tdata}),    // output wire [32 : 0] dout
        .full(full),    // output wire full
        .empty(empty)  // output wire empty
    );

    assign s_axis_data_tvalid = ~empty;
    assign rd_fifo_en = s_axis_data_tvalid & s_axis_data_tready;




    noise_ifft u_noise_ifft (
        .aclk(clk),                                               // input wire aclk
        .aresetn(~rst),                                           // input wire aresetn
        .s_axis_config_tdata(8'd1),                               // input wire [7 : 0] s_axis_config_tdata
        .s_axis_config_tvalid(1'b1),                              // input wire s_axis_config_tvalid
        .s_axis_config_tready(),                                  // output wire s_axis_config_tready
        .s_axis_data_tdata(s_axis_data_tdata),                    // input wire [31 : 0] s_axis_data_tdata
        .s_axis_data_tvalid(s_axis_data_tvalid),                  // input wire s_axis_data_tvalid
        .s_axis_data_tready(s_axis_data_tready),                  // output wire s_axis_data_tready
        .s_axis_data_tlast(s_axis_data_tlast),                    // input wire s_axis_data_tlast
        .m_axis_data_tdata(m_axis_data_tdata),                    // output wire [31 : 0] m_axis_data_tdata
        .m_axis_data_tuser(m_axis_data_tuser),                    // output wire [23 : 0] m_axis_data_tuser
        .m_axis_data_tvalid(m_axis_data_tvalid),                  // output wire m_axis_data_tvalid
        .m_axis_data_tlast(m_axis_data_tlast),                    // output wire m_axis_data_tlast
        .m_axis_status_tdata(),                                   // output wire [7 : 0] m_axis_status_tdata
        .m_axis_status_tvalid(),                                  // output wire m_axis_status_tvalid
        .event_frame_started(),                                   // output wire event_frame_started
        .event_tlast_unexpected(),                                // output wire event_tlast_unexpected
        .event_tlast_missing(),                                   // output wire event_tlast_missing
        .event_data_in_channel_halt()                             // output wire event_data_in_channel_halt
    );


    assign tx_valid =  m_axis_data_tvalid;
    assign {tx_ifft_q, tx_ifft_i} = m_axis_data_tdata;

    
endmodule
