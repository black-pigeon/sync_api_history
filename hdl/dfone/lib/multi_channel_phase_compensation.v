// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : multi_channel_phase_compensation
// Create 	 : 2026-02-09
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module multi_channel_phase_compensation(
    input   wire                  clk                     ,
    input   wire                  rst                     ,
    input   wire                  adc_valid      ,
    input   wire signed   [15:0]  ch0_adc_i      ,
    input   wire signed   [15:0]  ch0_adc_q      ,
    input   wire signed   [15:0]  ch1_adc_i      ,
    input   wire signed   [15:0]  ch1_adc_q      ,
    input   wire signed   [15:0]  ch2_adc_i      ,
    input   wire signed   [15:0]  ch2_adc_q      ,
    input   wire signed   [15:0]  ch3_adc_i      ,
    input   wire signed   [15:0]  ch3_adc_q      ,
    input   wire signed   [15:0]  ch4_adc_i      ,
    input   wire signed   [15:0]  ch4_adc_q      ,
    input   wire signed   [15:0]  ch5_adc_i      ,
    input   wire signed   [15:0]  ch5_adc_q      ,
    input   wire signed   [15:0]  ch6_adc_i      ,
    input   wire signed   [15:0]  ch6_adc_q      ,
    input   wire signed   [15:0]  ch7_adc_i      ,
    input   wire signed   [15:0]  ch7_adc_q      ,

    input   wire signed   [15:0]  ch1_switch_phase,
    input   wire signed   [15:0]  ch2_switch_phase,
    input   wire signed   [15:0]  ch3_switch_phase,
    input   wire signed   [15:0]  ch4_switch_phase,
    input   wire signed   [15:0]  ch5_switch_phase,
    input   wire signed   [15:0]  ch6_switch_phase,
    input   wire signed   [15:0]  ch7_switch_phase,

    input   wire signed   [15:0]  ch01_cal_phase,
    input   wire signed   [15:0]  ch02_cal_phase,
    input   wire signed   [15:0]  ch03_cal_phase,
    input   wire signed   [15:0]  ch04_cal_phase,
    input   wire signed   [15:0]  ch05_cal_phase,
    input   wire signed   [15:0]  ch06_cal_phase,
    input   wire signed   [15:0]  ch07_cal_phase,

    output  wire                  adc_comp_valid  ,
    output  wire signed   [15:0]  ch0_adc_comp_i  ,
    output  wire signed   [15:0]  ch0_adc_comp_q  ,
    output  wire signed   [15:0]  ch1_adc_comp_i  ,
    output  wire signed   [15:0]  ch1_adc_comp_q  ,
    output  wire signed   [15:0]  ch2_adc_comp_i  ,
    output  wire signed   [15:0]  ch2_adc_comp_q  ,
    output  wire signed   [15:0]  ch3_adc_comp_i  ,
    output  wire signed   [15:0]  ch3_adc_comp_q  ,
    output  wire signed   [15:0]  ch4_adc_comp_i  ,
    output  wire signed   [15:0]  ch4_adc_comp_q  ,
    output  wire signed   [15:0]  ch5_adc_comp_i  ,
    output  wire signed   [15:0]  ch5_adc_comp_q  ,
    output  wire signed   [15:0]  ch6_adc_comp_i  ,
    output  wire signed   [15:0]  ch6_adc_comp_q  ,
    output  wire signed   [15:0]  ch7_adc_comp_i  ,
    output  wire signed   [15:0]  ch7_adc_comp_q  
    );

    

    phase_compensation  phase_compensation_ch0 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch0_adc_i),
        .adc_q(ch0_adc_q),
        .phase(16'd0),
        .phase_switch(16'd0),
        .phase_user(16'd0),
        .adc_comp_i(ch0_adc_comp_i),
        .adc_comp_q(ch0_adc_comp_q),
        .adc_comp_valid(adc_comp_valid)
    );

    phase_compensation  phase_compensation_ch1 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch1_adc_i),
        .adc_q(ch1_adc_q),
        .phase(ch01_cal_phase),
        .phase_switch(ch1_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch1_adc_comp_i),
        .adc_comp_q(ch1_adc_comp_q),
        .adc_comp_valid()
    );

    phase_compensation  phase_compensation_ch2 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch2_adc_i),
        .adc_q(ch2_adc_q),
        .phase(ch02_cal_phase),
        .phase_switch(ch2_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch2_adc_comp_i),
        .adc_comp_q(ch2_adc_comp_q),
        .adc_comp_valid()
    );

    phase_compensation  phase_compensation_ch3 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch3_adc_i),
        .adc_q(ch3_adc_q),
        .phase(ch03_cal_phase),
        .phase_switch(ch3_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch3_adc_comp_i),
        .adc_comp_q(ch3_adc_comp_q),
        .adc_comp_valid()
    );

    

    phase_compensation  phase_compensation_ch4 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch4_adc_i),
        .adc_q(ch4_adc_q),
        .phase(ch04_cal_phase),
        .phase_switch(ch4_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch4_adc_comp_i),
        .adc_comp_q(ch4_adc_comp_q),
        .adc_comp_valid()
    );

    phase_compensation  phase_compensation_ch5 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch5_adc_i),
        .adc_q(ch5_adc_q),
        .phase(ch05_cal_phase),
        .phase_switch(ch5_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch5_adc_comp_i),
        .adc_comp_q(ch5_adc_comp_q),
        .adc_comp_valid()
    );

    phase_compensation  phase_compensation_ch6 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch6_adc_i),
        .adc_q(ch6_adc_q),
        .phase(ch06_cal_phase),
        .phase_switch(ch6_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch6_adc_comp_i),
        .adc_comp_q(ch6_adc_comp_q),
        .adc_comp_valid()
    );

    phase_compensation  phase_compensation_ch7 (
        .clk(clk),
        .rst(rst),
        .adc_valid(adc_valid),
        .adc_i(ch7_adc_i),
        .adc_q(ch7_adc_q),
        .phase(ch07_cal_phase),
        .phase_switch(ch7_switch_phase),
        .phase_user(16'd0),
        .adc_comp_i(ch7_adc_comp_i),
        .adc_comp_q(ch7_adc_comp_q),
        .adc_comp_valid()
    );
endmodule
