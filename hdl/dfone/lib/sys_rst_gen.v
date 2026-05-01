// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : sys_rst_gen
// Create 	 : 2026-01-09
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module sys_rst_gen(
    input   wire            clk,
    input   wire            rst,
    input   wire            rst_n_i     ,
    input   wire            rst_sync_o  
    );

    localparam  RST_TIME = 200;
    reg [1:0]   rst_dd;
    reg         detect_rst_flag ;
    reg [31:0]  cnt_rst         ;

    always @(posedge clk ) begin
        rst_dd <= {rst_dd[0], rst_n_i};
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            detect_rst_flag <= 1'b0;
        end  else if(detect_rst_flag & (cnt_rst == RST_TIME-1'b1))begin
            detect_rst_flag <=  1'b0;
        end else if (rst_dd == 2'b10 && (detect_rst_flag == 1'b0)) begin
            detect_rst_flag <= 1'b1;
        end
    end

    always @(posedge clk ) begin
        if (rst==1'b1) begin
            cnt_rst <= 'd0;
        end else if (detect_rst_flag & (cnt_rst == RST_TIME-1'b1)) begin
            cnt_rst <= 'd0;
        end else if (detect_rst_flag)begin
            cnt_rst <= cnt_rst + 1'b1;
        end
    end

    assign rst_sync_o = ~detect_rst_flag;


endmodule
`default_nettype wire