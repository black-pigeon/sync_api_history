// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// Author 	 : WCC 1530604142@qq.com
// File   	 : aurora_system_top
// Create 	 : 2026-05-19
// Revise 	 : 2026-
// Editor 	 : Vscode, tab size (4)
// Version	 : v1.0  
// Functions : 
// License	  : License: LGPL-3.0-or-later
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
`default_nettype none
`timescale 1ns / 1ps
module aurora_system_top(
   
    input   wire            sys_clk       ,
    input   wire    [0:3]   ch0_gty_rx_rxn,
    input   wire    [0:3]   ch0_gty_rx_rxp,
    output  wire    [0:3]   ch0_gty_tx_txn,
    output  wire    [0:3]   ch0_gty_tx_txp,
    input   wire            ch0_ref_gty_clk_clk_n,
    input   wire            ch0_ref_gty_clk_clk_p,

    output wire             qsfp0_modsell,
    output wire             qsfp0_resetl,
    output wire             qsfp0_lpmode,
    input  wire             qsfp0_modprsl,
    input  wire             qsfp0_intl,


    input   wire    [0:3]   ch1_gty_rx_rxn,
    input   wire    [0:3]   ch1_gty_rx_rxp,
    output  wire    [0:3]   ch1_gty_tx_txn,
    output  wire    [0:3]   ch1_gty_tx_txp,
    input   wire            ch1_ref_gty_clk_clk_n,
    input   wire            ch1_ref_gty_clk_clk_p,

    output wire             qsfp1_modsell,
    output wire             qsfp1_resetl,
    output wire             qsfp1_lpmode,
    input  wire             qsfp1_modprsl,
    input  wire             qsfp1_intl
    
    );


    wire        ch0_core_status_channel_up;
    wire        ch0_core_status_gt_pll_lock;
    wire        ch0_core_status_hard_err;
    wire [0:3]  ch0_core_status_lane_up;
    wire        ch0_core_status_pll_not_locked_out;
    wire        ch0_core_status_soft_err;

    wire [0:255]ch0_rx_tdata;
    wire        ch0_rx_tvalid;
    wire        ch0_sys_rst;
    wire [0:255]ch0_tx_tdata;
    wire        ch0_tx_tready;
    wire        ch0_tx_tvalid;
    wire        ch0_user_clk;

    wire        ch1_core_status_channel_up;
    wire        ch1_core_status_gt_pll_lock;
    wire        ch1_core_status_hard_err;
    wire [0:3]  ch1_core_status_lane_up;
    wire        ch1_core_status_pll_not_locked_out;
    wire        ch1_core_status_soft_err;

    wire [0:255]ch1_rx_tdata;
    wire        ch1_rx_tvalid;
    wire        ch1_sys_rst;
    wire [0:255]ch1_tx_tdata;
    wire        ch1_tx_tready;
    wire        ch1_tx_tvalid;
    wire        ch1_user_clk;

    wire        init_clk;
    wire        pma_init;
    wire        reset_pb;

    localparam [19:0] STARTUP_RESET_CYCLES = 20'd1_000_000;

    reg  [19:0] startup_reset_count = 20'd0;
    reg         startup_reset       = 1'b1;

    reg  [31:0] ch0_tx_counter = 32'd0;
    reg  [0:255]ch0_tx_tdata_r = 256'd0;
    reg         ch0_tx_tvalid_r = 1'b0;

    reg  [31:0] ch1_tx_counter = 32'd0;
    reg  [0:255]ch1_tx_tdata_r = 256'd0;
    reg         ch1_tx_tvalid_r = 1'b0;

    assign init_clk = sys_clk;
    assign reset_pb = startup_reset;
    assign pma_init = startup_reset;

    assign qsfp0_modsell = 1'b0;
    assign qsfp0_resetl  = ~startup_reset;
    assign qsfp0_lpmode  = 1'b0;

    assign qsfp1_modsell = 1'b0;
    assign qsfp1_resetl  = ~startup_reset;
    assign qsfp1_lpmode  = 1'b0;

    assign ch0_tx_tdata  = ch0_tx_tdata_r;
    assign ch0_tx_tvalid = ch0_tx_tvalid_r;
    assign ch1_tx_tdata  = ch1_tx_tdata_r;
    assign ch1_tx_tvalid = ch1_tx_tvalid_r;

    always @(posedge sys_clk) begin
        if (startup_reset) begin
            if (startup_reset_count == STARTUP_RESET_CYCLES) begin
                startup_reset <= 1'b0;
            end else begin
                startup_reset_count <= startup_reset_count + 1'b1;
            end
        end
    end

    always @(posedge ch0_user_clk) begin
        if (ch0_sys_rst || !ch0_core_status_channel_up) begin
            ch0_tx_counter  <= 32'd0;
            ch0_tx_tdata_r  <= 256'd0;
            ch0_tx_tvalid_r <= 1'b0;
        end else begin
            ch0_tx_tvalid_r <= 1'b1;
            if (ch0_tx_tready) begin
                ch0_tx_tdata_r <= {8{ch0_tx_counter}};
                ch0_tx_counter <= ch0_tx_counter + 1'b1;
            end
        end
    end

    always @(posedge ch1_user_clk) begin
        if (ch1_sys_rst || !ch1_core_status_channel_up) begin
            ch1_tx_counter  <= 32'd0;
            ch1_tx_tdata_r  <= 256'd0;
            ch1_tx_tvalid_r <= 1'b0;
        end else begin
            ch1_tx_tvalid_r <= 1'b1;
            if (ch1_tx_tready) begin
                ch1_tx_tdata_r <= {8{ch1_tx_counter}};
                ch1_tx_counter <= ch1_tx_counter + 1'b1;
            end
        end
    end

    design_1_wrapper  design_1_wrapper_inst (
        .ch0_core_status_channel_up(ch0_core_status_channel_up),
        .ch0_core_status_gt_pll_lock(ch0_core_status_gt_pll_lock),
        .ch0_core_status_hard_err(ch0_core_status_hard_err),
        .ch0_core_status_lane_up(ch0_core_status_lane_up),
        .ch0_core_status_pll_not_locked_out(ch0_core_status_pll_not_locked_out),
        .ch0_core_status_soft_err(ch0_core_status_soft_err),
        .ch0_gty_rx_rxn(ch0_gty_rx_rxn),
        .ch0_gty_rx_rxp(ch0_gty_rx_rxp),
        .ch0_gty_tx_txn(ch0_gty_tx_txn),
        .ch0_gty_tx_txp(ch0_gty_tx_txp),
        .ch0_ref_gty_clk_clk_n(ch0_ref_gty_clk_clk_n),
        .ch0_ref_gty_clk_clk_p(ch0_ref_gty_clk_clk_p),
        .ch0_rx_tdata(ch0_rx_tdata),
        .ch0_rx_tvalid(ch0_rx_tvalid),
        .ch0_sys_rst(ch0_sys_rst),
        .ch0_tx_tdata(ch0_tx_tdata),
        .ch0_tx_tready(ch0_tx_tready),
        .ch0_tx_tvalid(ch0_tx_tvalid),
        .ch0_user_clk(ch0_user_clk),
        .ch1_core_status_channel_up(ch1_core_status_channel_up),
        .ch1_core_status_gt_pll_lock(ch1_core_status_gt_pll_lock),
        .ch1_core_status_hard_err(ch1_core_status_hard_err),
        .ch1_core_status_lane_up(ch1_core_status_lane_up),
        .ch1_core_status_pll_not_locked_out(ch1_core_status_pll_not_locked_out),
        .ch1_core_status_soft_err(ch1_core_status_soft_err),
        .ch1_gty_rx_rxn(ch1_gty_rx_rxn),
        .ch1_gty_rx_rxp(ch1_gty_rx_rxp),
        .ch1_gty_tx_txn(ch1_gty_tx_txn),
        .ch1_gty_tx_txp(ch1_gty_tx_txp),
        .ch1_ref_gty_clk_clk_n(ch1_ref_gty_clk_clk_n),
        .ch1_ref_gty_clk_clk_p(ch1_ref_gty_clk_clk_p),
        .ch1_rx_tdata(ch1_rx_tdata),
        .ch1_rx_tvalid(ch1_rx_tvalid),
        .ch1_sys_rst(ch1_sys_rst),
        .ch1_tx_tdata(ch1_tx_tdata),
        .ch1_tx_tready(ch1_tx_tready),
        .ch1_tx_tvalid(ch1_tx_tvalid),
        .ch1_user_clk(ch1_user_clk),
        .init_clk(init_clk),
        .pma_init(pma_init),
        .reset_pb(reset_pb)
    );


    ila_0 u_ila_0 (
        .clk(ch0_user_clk), // input wire clk


        .probe0({
            ch0_core_status_channel_up,
            ch0_core_status_gt_pll_lock,
            ch0_core_status_hard_err,
            ch0_core_status_lane_up,
            ch0_core_status_pll_not_locked_out,
            ch0_core_status_soft_err,
            ch0_rx_tdata[0:31],
            ch0_rx_tvalid,
            ch0_sys_rst,
            ch1_core_status_channel_up,
            ch1_core_status_gt_pll_lock,
            ch1_core_status_hard_err,
            ch1_core_status_lane_up,
            ch1_core_status_pll_not_locked_out,
            ch1_core_status_soft_err,
            ch1_rx_tdata[0:31],
            ch1_rx_tvalid,
            ch1_sys_rst
        }) // input wire [255:0] probe0
    );
endmodule
`default_nettype wire
