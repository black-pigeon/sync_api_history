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
// Last modified Date:     2026/05/19 02:21:04
// Last Version:           V1.0
// Descriptions:           
//----------------------------------------------------------------------------------------
// Created by:             Lee
// Created date:           2026/05/19 02:21:04
// mail      :             gegege@microphase.cn
// Version:                V1.0
// TEXT NAME:              nvme_top_rd.v
// PATH:                   D:\A4_Temp_Code_AI\rtl\self\top\nvme_top_rd.v
// Descriptions:           
//----------------------------------------------------------------------------------------
//****************************************************************************************//
module nvme_radio_record (
    input  wire                         clk_50,
    output wire                         led,
    input  wire                         radio_clk,
    input  wire                         radio_rstn,
    input  wire [127:0]                 radio_data,
    output wire                         radio_ready,
    input  wire                         radio_valid,

    output wire                         perstn,
    output wire                         ssd_en,
    input  wire                         pcie_sys_clk_p,
    input  wire                         pcie_sys_clk_n,
    input  wire                         pcie_sys_rst_n,
    output wire [3:0]                   pci_exp_txp,
    output wire [3:0]                   pci_exp_txn,
    input  wire [3:0]                   pci_exp_rxp,
    input  wire [3:0]                   pci_exp_rxn,

    output wire                         admin_done_reg,
    output wire                         user_clk_out,
    output wire                         user_rst_n_out,

    input  wire [63:0]                  capture_len,
    input  wire                         capture_start,
    output wire                         dma_is_ready,
    output wire                         dma_done,

    output wire                         dma_axis_tvalid,
    input  wire                         dma_axis_tready,
    output wire [127:0]                 dma_axis_tdata,
    output wire [15:0]                  dma_axis_tkeep,
    output wire                         dma_axis_tlast
);

localparam [63:0] TEST_START_LBA       = 64'd0;
localparam [63:0] TEST_RD_BUF_BASE     = 64'h0000_0003_0000_0000;
localparam [63:0] TEST_WR_BUF_BASE     = 64'h0000_0002_0000_0000;
localparam [31:0] RD_START_DELAY_CYCLES = 32'd1024;
localparam [31:0] DESIGN_MAX_CMD_BYTES = 32'd65536;//32'd131072;
localparam [12:0] WR_START_FIFO_RD_COUNT = 13'd2048-13'd60;//cmd=64kb;//cmd=128kb;13'd4096-13'd30;

localparam [2:0] ST_IDLE     = 3'd0;
localparam [2:0] ST_WR_PLS   = 3'd1;
localparam [2:0] ST_WR_WAIT  = 3'd2;
localparam [2:0] ST_RD_DELAY = 3'd3;
localparam [2:0] ST_RD_PLS   = 3'd4;
localparam [2:0] ST_RD_WAIT  = 3'd5;
localparam [2:0] ST_DONE     = 3'd6;
localparam [2:0] ST_WR_FILL  = 3'd7;

reg  [2:0]                          state;
reg                                 wr_start;
reg                                 rd_start;
reg  [31:0]                         rd_start_delay_cnt;
reg                                 wr_measure_active;
reg  [63:0]                         wr_measure_cycle_count;
reg                                 rd_measure_active;
reg  [63:0]                         rd_measure_cycle_count;
reg                                 test_done;
reg                                 test_error;
reg  [63:0]                         tx_byte_count;
reg  [63:0]                         capture_byte_len_reg;
reg  [1:0]                          capture_start_sync;
reg                                 capture_start_toggle_user;
reg                                 capture_busy_user;
reg  [2:0]                          capture_start_radio_sync;
reg  [2:0]                          wr_done_radio_sync;
reg                                 capture_active_radio;
reg  [63:0]                         radio_wr_byte_count;
reg                                 dma_hi_valid;
reg  [127:0]                        dma_hi_data;
reg  [15:0]                         dma_hi_keep;
reg                                 dma_hi_last;
reg  [1:0]                          fifo_rst_radio_sync;

wire                                led_inner;
wire                                user_clk;
wire                                user_rst_n;
wire                                admin_done_w;
wire                                nvme_user_lnk_up;
wire                                nvme_user_reset;
wire                                rd_busy;
wire                                rd_done;
wire                                rd_error;
wire                                wr_busy;
wire                                wr_done;
wire                                wr_error;

wire                                tx_axis_tvalid;
wire                                tx_axis_tready;
wire [255:0]                        tx_axis_tdata;
wire [31:0]                         tx_axis_tkeep;
wire                                tx_axis_tlast;
wire                                rx_axis_tvalid;
wire                                rx_axis_tready;
wire [255:0]                        rx_axis_tdata;
wire [31:0]                         rx_axis_tkeep;
wire                                rx_axis_tlast;
wire                                tx_axis_fire;
wire                                rx_axis_fire;
wire                                dma_hi_fire;

wire                                fifo_rst;
wire                                fifo_rst_req;
wire                                fifo_full;
wire                                fifo_empty;
wire [11:0]                         fifo_rd_data_count;
wire [12:0]                         fifo_wr_data_count;
wire                                fifo_wr_rst_busy;
wire                                fifo_rd_rst_busy;
wire                                fifo_wr_en;
wire                                fifo_rd_en;
wire [255:0]                        fifo_dout;

wire [63:0]                         capture_byte_len_in;
wire [63:0]                         capture_byte_len_active;
wire                                capture_len_valid;
wire                                capture_start_w;
wire                                capture_start_rise_w;
wire                                capture_start_radio_w;
wire                                wr_done_radio_w;
wire                                wr_start_fifo_ready_w;
wire                                tx_len_done_w;

assign capture_byte_len_in     = capture_len;
assign capture_byte_len_active = capture_byte_len_reg;
assign capture_len_valid       = (capture_byte_len_in != 64'd0) && (capture_byte_len_in[4:0] == 5'd0);
assign capture_start_rise_w    = capture_start_sync[0] && !capture_start_sync[1];
assign capture_start_w         = capture_start_rise_w && capture_len_valid && !capture_busy_user;
assign capture_start_radio_w   = (capture_start_radio_sync[2] ^ capture_start_radio_sync[1]) && capture_len_valid;
assign wr_done_radio_w         = wr_done_radio_sync[1] && !wr_done_radio_sync[2];
assign wr_start_fifo_ready_w   = (fifo_rd_data_count >= WR_START_FIFO_RD_COUNT);
assign fifo_rst_req      = (~radio_rstn) || (~user_rst_n) ||
                           (state == ST_RD_DELAY) ||
                           (state == ST_RD_PLS)   ||
                           (state == ST_RD_WAIT);
assign fifo_rst          = fifo_rst_radio_sync[1];
assign radio_ready       = capture_active_radio &&
                           ((state == ST_WR_FILL) || (state == ST_WR_WAIT)) &&
                           (~fifo_rst) &&
                           (~fifo_full) &&
                           (~fifo_wr_rst_busy);
assign fifo_wr_en        = radio_valid && radio_ready;

assign tx_axis_tvalid    = (state == ST_WR_WAIT) && (~fifo_empty) && (~fifo_rd_rst_busy) && (tx_byte_count < capture_byte_len_active);
assign tx_axis_tdata     = fifo_dout;
assign tx_axis_tkeep     = 32'hffff_ffff;
assign tx_len_done_w     = (tx_byte_count + 64'd32) >= capture_byte_len_active;
assign tx_axis_tlast     = tx_axis_tvalid && tx_len_done_w;
assign tx_axis_fire      = tx_axis_tvalid && tx_axis_tready;
assign fifo_rd_en        = tx_axis_fire;

assign rx_axis_tready    = (state == ST_RD_WAIT) && (~dma_hi_valid) && dma_axis_tready;
assign rx_axis_fire      = rx_axis_tvalid && rx_axis_tready;
assign dma_hi_fire       = dma_hi_valid && dma_axis_tready;
assign dma_axis_tvalid   = dma_hi_valid || ((state == ST_RD_WAIT) && rx_axis_tvalid);
assign dma_axis_tdata    = dma_hi_valid ? dma_hi_data : rx_axis_tdata[255:128];
assign dma_axis_tkeep    = dma_hi_valid ? dma_hi_keep : rx_axis_tkeep[31:16];
assign dma_axis_tlast    = dma_hi_valid ? dma_hi_last : 1'b0;

assign led               = led_inner;
assign admin_done_reg    = admin_done_w;
assign user_clk_out      = user_clk;
assign user_rst_n_out    = user_rst_n;
assign dma_is_ready      = wr_done;
assign dma_done          = 1'b0;

always @(posedge radio_clk or negedge radio_rstn) begin
    if (radio_rstn == 1'b0) begin
        fifo_rst_radio_sync <= 2'b11;
    end else begin
        fifo_rst_radio_sync <= {fifo_rst_radio_sync[0], fifo_rst_req};
    end
end

cross_clk_fifo u_cross_clk_fifo_r2b (
    .rst           (fifo_rst),
    .wr_clk        (radio_clk),
    .rd_clk        (user_clk),
    .din           (radio_data),
    .wr_en         (fifo_wr_en),
    .rd_en         (fifo_rd_en),
    .dout          (fifo_dout),
    .full          (fifo_full),
    .empty         (fifo_empty),
    .rd_data_count (fifo_rd_data_count),
    .wr_data_count (fifo_wr_data_count),
    .wr_rst_busy   (fifo_wr_rst_busy),
    .rd_rst_busy   (fifo_rd_rst_busy)
);

always @(posedge radio_clk or negedge radio_rstn) begin
    if (radio_rstn == 1'b0) begin
        capture_start_radio_sync <= 3'b000;
        wr_done_radio_sync       <= 3'b000;
        capture_active_radio     <= 1'b0;
        radio_wr_byte_count      <= 64'd0;
    end
    else begin
        capture_start_radio_sync <= {capture_start_radio_sync[1:0], capture_start_toggle_user};
        wr_done_radio_sync       <= {wr_done_radio_sync[1:0], wr_done};

        if (wr_done_radio_w == 1'b1) begin
            capture_active_radio <= 1'b0;
            radio_wr_byte_count  <= 64'd0;
        end
        else if (capture_start_radio_w == 1'b1) begin
            capture_active_radio <= 1'b1;
            radio_wr_byte_count  <= 64'd0;
        end
        else if (fifo_wr_en == 1'b1) begin
            radio_wr_byte_count <= radio_wr_byte_count + 64'd16;
        end
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        capture_start_sync        <= 2'b00;
        capture_start_toggle_user <= 1'b0;
        capture_busy_user        <= 1'b0;
        capture_byte_len_reg      <= 64'd0;
    end
    else begin
        capture_start_sync <= {capture_start_sync[0], capture_start};

        if (state == ST_IDLE && capture_start_w == 1'b1) begin
            capture_byte_len_reg      <= capture_byte_len_in;
            capture_start_toggle_user <= ~capture_start_toggle_user;
            capture_busy_user         <= 1'b1;
        end
        else if (wr_done == 1'b1 || wr_error == 1'b1) begin
            capture_busy_user <= 1'b0;
        end
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        dma_hi_valid <= 1'b0;
        dma_hi_data  <= 128'd0;
        dma_hi_keep  <= 16'd0;
        dma_hi_last  <= 1'b0;
    end
    else begin
        if (dma_hi_fire == 1'b1) begin
            dma_hi_valid <= 1'b0;
        end

        if (rx_axis_fire == 1'b1) begin
            dma_hi_valid <= 1'b1;
            dma_hi_data  <= rx_axis_tdata[127:0];
            dma_hi_keep  <= rx_axis_tkeep[15:0];
            dma_hi_last  <= rx_axis_tlast;
        end
    end
end

    reg                                 axi_pcie_ip_rst_n = 1'b0  ;
    reg  [9:0]                          axi_rstn_cnt      = 10'd0  ;
    always @(posedge clk_50) begin
        if (axi_rstn_cnt == 10'h3ff) begin
           axi_pcie_ip_rst_n <= 1'b1;
        end else begin
            axi_rstn_cnt      <= axi_rstn_cnt + 1'b1;
            axi_pcie_ip_rst_n <= 1'b0;
        end
    end
nvme_top u_nvme_top (
    .clk_50                             (clk_50                    ),
    .led                                (led_inner                 ),
    .perstn                             (perstn                    ),
    .ssd_en                             (ssd_en                    ),
    .pcie_sys_clk_p                     (pcie_sys_clk_p            ),
    .pcie_sys_clk_n                     (pcie_sys_clk_n            ),
    .pcie_sys_rst_n                     (axi_pcie_ip_rst_n            ),
    .pci_exp_txp                        (pci_exp_txp               ),
    .pci_exp_txn                        (pci_exp_txn               ),
    .pci_exp_rxp                        (pci_exp_rxp               ),
    .pci_exp_rxn                        (pci_exp_rxn               ),
    .rd_start                           (rd_start                  ),
    .rd_start_lba                       (TEST_START_LBA            ),
    .rd_byte_len                        (capture_byte_len_active   ),
    .rd_buf_base                        (TEST_RD_BUF_BASE          ),
    .rd_busy                            (rd_busy                   ),
    .rd_done                            (rd_done                   ),
    .rd_error                           (rd_error                  ),
    .wr_start                           (wr_start                  ),
    .wr_start_lba                       (TEST_START_LBA            ),
    .wr_byte_len                        (capture_byte_len_active   ),
    .wr_buf_base                        (TEST_WR_BUF_BASE          ),
    .wr_cmd_data_ready                  (wr_start_fifo_ready_w     ),
    .wr_busy                            (wr_busy                   ),
    .wr_done                            (wr_done                   ),
    .wr_error                           (wr_error                  ),
    .admin_done_reg                     (admin_done_w              ),
    .user_clk_out                       (user_clk                  ),
    .user_rst_n_out                     (user_rst_n                ),
    .user_lnk_up_out                    (nvme_user_lnk_up          ),
    .user_reset_out                     (nvme_user_reset           ),
    .tx_axis_tvalid                     (tx_axis_tvalid            ),
    .tx_axis_tready                     (tx_axis_tready            ),
    .tx_axis_tdata                      (tx_axis_tdata             ),
    .tx_axis_tkeep                      (tx_axis_tkeep             ),
    .tx_axis_tlast                      (tx_axis_tlast             ),
    .rx_axis_tvalid                     (rx_axis_tvalid            ),
    .rx_axis_tready                     (rx_axis_tready            ),
    .rx_axis_tdata                      (rx_axis_tdata             ),
    .rx_axis_tkeep                      (rx_axis_tkeep             ),
    .rx_axis_tlast                      (rx_axis_tlast             )
);




always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        state <= ST_IDLE;
    end
    else begin
        case (state)
            ST_IDLE: begin
                if (admin_done_w == 1'b1 && capture_start_w == 1'b1)
                    state <= ST_WR_FILL;
                else
                    state <= ST_IDLE;
            end

            ST_WR_FILL: begin
                if (wr_start_fifo_ready_w == 1'b1)
                    state <= ST_WR_PLS;
                else
                    state <= ST_WR_FILL;
            end

            ST_WR_PLS: begin
                state <= ST_WR_WAIT;
            end

            ST_WR_WAIT: begin
                if (wr_done == 1'b1)
                    state <= ST_RD_DELAY;
                else if (wr_error == 1'b1)
                    state <= ST_DONE;
                else
                    state <= ST_WR_WAIT;
            end

            ST_RD_DELAY: begin
                if (rd_start_delay_cnt >= RD_START_DELAY_CYCLES)
                    state <= ST_RD_PLS;
                else
                    state <= ST_RD_DELAY;
            end

            ST_RD_PLS: begin
                state <= ST_RD_WAIT;
            end

            ST_RD_WAIT: begin
                if (rd_done == 1'b1 || rd_error == 1'b1)
                    state <= ST_DONE;
                else
                    state <= ST_RD_WAIT;
            end

            ST_DONE: begin
                if (capture_start_sync[1] == 1'b0)
                    state <= ST_IDLE;
                else
                    state <= ST_DONE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        rd_start_delay_cnt <= 32'd0;
    end
    else if (state == ST_WR_WAIT && wr_done == 1'b1) begin
        rd_start_delay_cnt <= 32'd0;
    end
    else if (state == ST_RD_DELAY) begin
        rd_start_delay_cnt <= rd_start_delay_cnt + 1'b1;
    end
    else begin
        rd_start_delay_cnt <= 32'd0;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        wr_start <= 1'b0;
        rd_start <= 1'b0;
    end
    else begin
        wr_start <= (state == ST_WR_PLS);
        rd_start <= (state == ST_RD_PLS);
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        wr_measure_active      <= 1'b0;
        wr_measure_cycle_count <= 64'd0;
    end
    else if (wr_start == 1'b1) begin
        wr_measure_active      <= 1'b1;
        wr_measure_cycle_count <= 64'd0;
    end
    else if (wr_measure_active == 1'b1 && (wr_done == 1'b1 || wr_error == 1'b1)) begin
        wr_measure_active <= 1'b0;
    end
    else if (wr_measure_active == 1'b1) begin
        wr_measure_cycle_count <= wr_measure_cycle_count + 1'b1;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        rd_measure_active      <= 1'b0;
        rd_measure_cycle_count <= 64'd0;
    end
    else if (rd_start == 1'b1) begin
        rd_measure_active      <= 1'b1;
        rd_measure_cycle_count <= 64'd0;
    end
    else if (rd_measure_active == 1'b1 && (rd_done == 1'b1 || rd_error == 1'b1)) begin
        rd_measure_active <= 1'b0;
    end
    else if (rd_measure_active == 1'b1) begin
        rd_measure_cycle_count <= rd_measure_cycle_count + 1'b1;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        tx_byte_count <= 64'd0;
    end
    else if (wr_start == 1'b1) begin
        tx_byte_count <= 64'd0;
    end
    else if (tx_axis_fire == 1'b1) begin
        tx_byte_count <= tx_byte_count + 64'd32;
    end
end

always @(posedge user_clk) begin
    if (user_rst_n == 1'b0) begin
        test_done  <= 1'b0;
        test_error <= 1'b0;
    end
    else if (wr_start == 1'b1) begin
        test_done  <= 1'b0;
        test_error <= 1'b0;
    end
    else begin
        if (wr_error == 1'b1 || rd_error == 1'b1)
            test_error <= 1'b1;

        if (state == ST_DONE) begin
            test_done <= 1'b1;

            if (wr_error == 1'b0 && tx_byte_count != capture_byte_len_active)
                test_error <= 1'b1;
        end
    end
end

// wire [113:0] probe0;
// ila_1 ila_tx (
//     .clk   (user_clk),
//     .probe0(probe0)
// );

// assign probe0 = {
//     nvme_user_lnk_up,
//     fifo_rd_data_count,
//     fifo_wr_data_count,
//     fifo_full,
//     fifo_empty,
//     tx_axis_tvalid,
//     tx_axis_tready,
//     tx_axis_tlast,
//     tx_byte_count[31:0],
//     dma_axis_tvalid,
//     dma_axis_tready,
//     dma_axis_tlast,
//     wr_start,
//     rd_start,
//     admin_done_w,
//     rd_done,
//     wr_done,
//     capture_start_radio_w,
//     fifo_wr_rst_busy,
//     radio_ready,
//     radio_valid,
//     fifo_wr_en,
//     fifo_rd_en,
//     state,
//     fifo_rd_rst_busy,
//     dma_axis_tdata[31:0] ,
//     dma_is_ready
// };

endmodule

