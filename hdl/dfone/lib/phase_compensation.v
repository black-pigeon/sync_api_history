`timescale 1ns / 1ps
module phase_compensation(
    input   wire                        clk     ,
    input   wire                        rst     ,
    input   wire                        adc_valid   ,
    input   wire    signed    [15:0]    adc_i       ,
    input   wire    signed    [15:0]    adc_q       ,
    input   wire    signed    [15:0]    phase       ,
    input   wire    signed    [15:0]    phase_switch,
    input   wire    signed    [15:0]    phase_user  ,

    output  wire    signed    [15:0]    adc_comp_i       ,
    output  wire    signed    [15:0]    adc_comp_q       ,
    output  wire    signed       adc_comp_valid       
    );

    wire    signed [15:0]   phase_dds_i;
    wire    signed [15:0]   phase_dds_q;
    wire    signed [15:0]   phase_dds_conj_q;
    wire                    phase_dds_valid;
    wire    signed [15:0]   adc_buf_i;
    wire    signed [15:0]   adc_buf_q;
    wire                    cmpy_valid;
    wire    [63:0]          cmpy_dout;   
    wire   signed [15:0]          phase_conj;
    wire [9:0]  rd_rom_addr;
    reg signed [15:0]  phase_combine;
    reg signed [15:0]  phase_unwrap;
    
    always @(posedge clk ) begin
        if (rst==1'b1) begin
            phase_combine <= 'd0;
        end  else begin
            phase_combine <= phase + phase_switch + phase_user;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            phase_unwrap <= 'd0;
        end else if (phase_combine > 16'sd8191) begin
            phase_unwrap <= phase_combine - 16'sd16384;
        end else if(phase_combine < -16'sd8192)begin
            phase_unwrap <= phase_combine + 16'sd16384;
        end else if (phase_combine > 16'sd24575) begin
            phase_unwrap <= phase_combine - 16'sd32768;
        end else if(phase_combine < -16'sd24576)begin
            phase_unwrap <= phase_combine + 16'sd32768;
        end else begin
            phase_unwrap <= phase_combine;
        end
    end

    assign rd_rom_addr = {phase_unwrap[15], phase_unwrap[12:4]};
    
    rom_cos u_rom_cos (
        .clka(clk),    // input wire clka
        .addra(rd_rom_addr),  // input wire [9 : 0] addra
        .douta(phase_dds_i)  // output wire [15 : 0] douta
    );

    rom_sin u_rom_sin (
        .clka(clk),    // input wire clka
        .addra(rd_rom_addr),  // input wire [9 : 0] addra
        .douta(phase_dds_q)  // output wire [15 : 0] douta
    );


    // assign phase_conj = ~phase + 1'b1;   
    // cordic_phase_compensation u_cordic_phase_compensation (
    //     .aclk(clk),                                // input wire aclk
    //     .aresetn(~rst),                          // input wire aresetn
    //     .s_axis_phase_tvalid(adc_valid),  // input wire s_axis_phase_tvalid
    //     .s_axis_phase_tdata(phase_conj),    // input wire [15 : 0] s_axis_phase_tdata
    //     .m_axis_dout_tvalid(phase_dds_valid),    // output wire m_axis_dout_tvalid
    //     .m_axis_dout_tdata({phase_dds_q, phase_dds_i})      // output wire [31 : 0] m_axis_dout_tdata
    // );
    assign phase_dds_conj_q = ~phase_dds_q + 1'b1;

    // fifo_buffer u_fifo_buffer (
    //     .clk(clk),      // input wire clk
    //     .srst(rst),    // input wire srst
    //     .din({adc_q, adc_i}),      // input wire [31 : 0] din
    //     .wr_en(adc_valid),  // input wire wr_en
    //     .rd_en(phase_dds_valid),  // input wire rd_en
    //     .dout({adc_buf_q, adc_buf_i}),    // output wire [31 : 0] dout
    //     .full(),    // output wire full
    //     .empty()  // output wire empty
    // );
 
    cmpy_corr u_cmpy_comp (
        .aclk(clk),                              // input wire aclk
        .aresetn(~rst),   
        .s_axis_a_tvalid(adc_valid),        // input wire s_axis_a_tvalid
        .s_axis_a_tdata({adc_q, adc_i}),          // input wire [31 : 0] s_axis_a_tdata
        .s_axis_b_tvalid(adc_valid),        // input wire s_axis_b_tvalid
        .s_axis_b_tdata({phase_dds_conj_q, phase_dds_i}),          // input wire [31 : 0] s_axis_b_tdata
        .m_axis_dout_tvalid(cmpy_valid),  // output wire m_axis_dout_tvalid
        .m_axis_dout_tdata(cmpy_dout)    // output wire [63 : 0] m_axis_dout_tdata
    );

    round_sat_iq # (
        .DIN_WIDTH(32),
        .DOUT_WIDTH(16),
        .SHIFT(15)
    )
    round_sat_iq_inst (
        .din_i(cmpy_dout[31:0]),
        .din_q(cmpy_dout[63:32]),
        .dout_i(adc_comp_i),
        .dout_q(adc_comp_q)
    );

    // assign adc_comp_q = {cmpy_dout[63], cmpy_dout[59:45]};
    // assign adc_comp_i = {cmpy_dout[31], cmpy_dout[27:13]};
    // assign adc_comp_q = cmpy_dout[63 : 48];
    // assign adc_comp_i = cmpy_dout[31 : 16];
    // assign adc_comp_q = {cmpy_dout[63], cmpy_dout[59:45]};
    // assign adc_comp_i = {cmpy_dout[31], cmpy_dout[27:13]};
    assign adc_comp_valid = cmpy_valid;

endmodule
