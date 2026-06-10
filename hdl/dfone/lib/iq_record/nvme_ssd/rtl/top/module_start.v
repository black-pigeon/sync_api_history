`timescale 1ns / 1ps
//****************************************VSCODE PLUG-IN**********************************//
//----------------------------------------------------------------------------------------
// IDE :                   VSCODE     
// VSCODE plug-in version: Verilog-Hdl-Format-4.3.20260413
// VSCODE plug-in author : Jiang Percy
//----------------------------------------------------------------------------------------
//****************************************Copyright (c)***********************************//
// Copyright(C)            MicroPhase
// All rights reserved     
// File name:              
// Last modified Date:     2026/05/19 02:21:57
// Last Version:           V1.0
// Descriptions:           
//----------------------------------------------------------------------------------------
// Created by:             Lee
// Created date:           2026/05/19 02:21:57
// mail      :             gegege@microphase.cn
// Version:                V1.0
// TEXT NAME:              module_start.v
// PATH:                   D:\A4_Temp_Code_AI\rtl\self\top\module_start.v
// Descriptions:           
//                         
//----------------------------------------------------------------------------------------
//****************************************************************************************//

module module_start #
(
    parameter integer DELAY_CNT_MAX        = 625000 - 1,
    parameter integer PCIE_INIT_WAIT_CYCLES = 5000
)
(
    input  wire clk,       // 125MHz
    input  wire rst_n,
    input  wire led_clk,
    input  wire led_rst_n,
    input  wire user_lnk_up,
    input  wire module_pcie_init_done,
    input  wire module_nvme_init_done,
    input  wire module_admin_init_done,

    output reg  module_pcie_init_start,
    output reg  module_pcie_init_done_reg,
    output reg  module_nvme_init_done_reg,
    output reg  module_admin_init_done_reg,
    output reg  module_nvme_init_start,
    output reg  module_admin_start,
    output reg  module_iorw_start,
    output reg  led
);

localparam [1:0] S_IDLE  = 2'd0;
localparam [1:0] S_DELAY = 2'd1;
localparam [1:0] S_DONE  = 2'd2;

reg module_pcie_init_done_d0;
reg module_nvme_init_done_d0;
reg module_admin_init_done_d0;

reg [1:0] nvme_start_state;
reg [1:0] admin_start_state;
reg [1:0] iorw_start_state;

reg [15:0] init_wait_cnt;
reg        pcie_init_started_reg;
reg [26:0] led_blink_cnt;
reg        user_lnk_up_led_d0;
reg        user_lnk_up_led_d1;
reg [31:0] nvme_delay_cnt;
reg [31:0] admin_delay_cnt;
reg [31:0] iorw_delay_cnt;

wire pcie_init_done_pos;
wire nvme_init_done_pos;
wire admin_init_done_pos;

assign pcie_init_done_pos  = module_pcie_init_done  & ~module_pcie_init_done_d0;
assign nvme_init_done_pos  = module_nvme_init_done  & ~module_nvme_init_done_d0;
assign admin_init_done_pos = module_admin_init_done & ~module_admin_init_done_d0;

always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        init_wait_cnt               <= 16'd0;
        pcie_init_started_reg       <= 1'b0;
        module_pcie_init_start      <= 1'b0;
        module_pcie_init_done_reg   <= 1'b0;
        module_nvme_init_done_reg   <= 1'b0;
        module_admin_init_done_reg  <= 1'b0;
    end
    else begin
        module_pcie_init_start <= 1'b0;
        if (!pcie_init_started_reg) begin
            if (user_lnk_up) begin
                if (init_wait_cnt == PCIE_INIT_WAIT_CYCLES[15:0]) begin
                    module_pcie_init_start <= 1'b1;
                    pcie_init_started_reg  <= 1'b1;
                end
                else begin
                    init_wait_cnt <= init_wait_cnt + 1'b1;
                end
            end
            else begin
                init_wait_cnt <= 16'd0;
            end
        end

        if (module_pcie_init_done) begin
            module_pcie_init_done_reg <= 1'b1;
        end

        if (module_nvme_init_done) begin
            module_nvme_init_done_reg <= 1'b1;
        end

        if (module_admin_init_done) begin
            module_admin_init_done_reg <= 1'b1;
        end
    end
end

always @(posedge led_clk or negedge led_rst_n) begin
    if (!led_rst_n) begin
        user_lnk_up_led_d0 <= 1'b0;
        user_lnk_up_led_d1 <= 1'b0;
        led_blink_cnt      <= 27'd0;
        led                <= 1'b0;
    end
    else begin
        user_lnk_up_led_d0 <= user_lnk_up;
        user_lnk_up_led_d1 <= user_lnk_up_led_d0;

        if (user_lnk_up_led_d1) begin
            led_blink_cnt <= led_blink_cnt + 27'd1;
            led           <= led_blink_cnt[26];
        end
        else begin
            led_blink_cnt <= 27'd0;
            led           <= 1'b0;
        end
    end
end
always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        module_pcie_init_done_d0  <= 1'b0;
        module_nvme_init_done_d0  <= 1'b0;
        module_admin_init_done_d0 <= 1'b0;
    end
    else begin
        module_pcie_init_done_d0  <= module_pcie_init_done;
        module_nvme_init_done_d0  <= module_nvme_init_done;
        module_admin_init_done_d0 <= module_admin_init_done;
    end
end

always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        nvme_start_state       <= S_IDLE;
        nvme_delay_cnt         <= 32'd0;
        module_nvme_init_start <= 1'b0;
    end
    else begin
        module_nvme_init_start <= 1'b0;

        case (nvme_start_state)
            S_IDLE: begin
                nvme_delay_cnt <= 32'd0;

                if (pcie_init_done_pos) begin
                    nvme_start_state <= S_DELAY;
                end
            end

            S_DELAY: begin
                if (nvme_delay_cnt >= DELAY_CNT_MAX[31:0]) begin
                    nvme_delay_cnt         <= 32'd0;
                    module_nvme_init_start <= 1'b1;
                    nvme_start_state       <= S_DONE;
                end
                else begin
                    nvme_delay_cnt <= nvme_delay_cnt + 32'd1;
                end
            end

            S_DONE: begin
                module_nvme_init_start <= 1'b0;
            end

            default: begin
                nvme_start_state <= S_IDLE;
            end
        endcase
    end
end

always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        admin_start_state  <= S_IDLE;
        admin_delay_cnt    <= 32'd0;
        module_admin_start <= 1'b0;
    end
    else begin
        module_admin_start <= 1'b0;

        case (admin_start_state)
            S_IDLE: begin
                admin_delay_cnt <= 32'd0;

                if (nvme_init_done_pos) begin
                    admin_start_state <= S_DELAY;
                end
            end

            S_DELAY: begin
                if (admin_delay_cnt >= DELAY_CNT_MAX[31:0]) begin
                    admin_delay_cnt    <= 32'd0;
                    module_admin_start <= 1'b1;
                    admin_start_state  <= S_DONE;
                end
                else begin
                    admin_delay_cnt <= admin_delay_cnt + 32'd1;
                end
            end

            S_DONE: begin
                module_admin_start <= 1'b0;
            end

            default: begin
                admin_start_state <= S_IDLE;
            end
        endcase
    end
end

always @(posedge clk or negedge rst_n) begin
    if (!rst_n) begin
        iorw_start_state  <= S_IDLE;
        iorw_delay_cnt    <= 32'd0;
        module_iorw_start <= 1'b0;
    end
    else begin
        module_iorw_start <= 1'b0;

        case (iorw_start_state)
            S_IDLE: begin
                iorw_delay_cnt <= 32'd0;

                if (admin_init_done_pos) begin
                    iorw_start_state <= S_DELAY;
                end
            end

            S_DELAY: begin
                if (iorw_delay_cnt >= DELAY_CNT_MAX[31:0]) begin
                    iorw_delay_cnt    <= 32'd0;
                    module_iorw_start <= 1'b1;
                    iorw_start_state  <= S_DONE;
                end
                else begin
                    iorw_delay_cnt <= iorw_delay_cnt + 32'd1;
                end
            end

            S_DONE: begin
                module_iorw_start <= 1'b0;
            end

            default: begin
                iorw_start_state <= S_IDLE;
            end
        endcase
    end
end

endmodule