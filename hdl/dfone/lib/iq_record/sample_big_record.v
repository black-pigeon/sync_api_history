`default_nettype none
`timescale 1ns / 1ps
//****************************************VSCODE PLUG-IN**********************************//
//----------------------------------------------------------------------------------------
// IDE :                   VSCODE     
// VSCODE plug-in version: Verilog-Hdl-Format-4.5.20260601
// VSCODE plug-in author : Jiang Percy
//----------------------------------------------------------------------------------------
//****************************************Copyright (c)***********************************//
// Copyright(C)            MicroPhase
// All rights reserved     
// File name:              
// Last modified Date:     2026/06/02 21:52:08
// Last Version:           V1.0
// Descriptions:           
//----------------------------------------------------------------------------------------
// Created by:             Lee
// Created date:           2026/06/02 21:52:08
// mail      :             gegege@microphase.cn
// Version:                V1.0
// TEXT NAME:              sample_big_record.v
// PATH:                   E:\Project\backup\xilinx_image_builder\hdl\dfone\lib\iq_record\sample_big_record.v
// Descriptions:           
//                         
//----------------------------------------------------------------------------------------
//****************************************************************************************//

module sample_big_record (
    input   wire                    radio_clk,
    input   wire                    rst,

    input   wire signed [15:0]      ch0_adc_i,
    input   wire signed [15:0]      ch0_adc_q,
    input   wire signed [15:0]      ch2_adc_i,
    input   wire signed [15:0]      ch2_adc_q,
    input   wire signed [15:0]      ch4_adc_i,
    input   wire signed [15:0]      ch4_adc_q,
    input   wire signed [15:0]      ch6_adc_i,
    input   wire signed [15:0]      ch6_adc_q,

    output   wire                   ssd_exist,
    input   wire [3:0]              record_enable_chan,
    input   wire [63:0]             record_byte_len,
    input   wire                    record_start,
    output  wire                    record_done,
    input   wire [31:0]             dma_block_size,

    output  wire                    led,
    output  wire                    perstn,
    output  wire                    ssd_en,
    input   wire                    pcie_sys_clk_p,
    input   wire                    pcie_sys_clk_n,
    input   wire                    pcie_sys_rst_n,
    output  wire [3:0]              pci_exp_txp,
    output  wire [3:0]              pci_exp_txn,
    input   wire [3:0]              pci_exp_rxp,
    input   wire [3:0]              pci_exp_rxn,

    output  wire [0 : 0]                       m_axi_awid,
    output  wire [31 : 0]                      m_axi_awaddr,
    output  wire [7 : 0]                       m_axi_awlen,
    output  wire [2 : 0]                       m_axi_awsize,
    output  wire [1 : 0]                       m_axi_awburst,
    output  wire                               m_axi_awlock,
    output  wire [3 : 0]                       m_axi_awcache,
    output  wire [2 : 0]                       m_axi_awprot,
    output  wire [3 : 0]                       m_axi_awqos,
    output  wire [0 : 0]                       m_axi_awuser,
    output  wire                               m_axi_awvalid,
    input   wire                               m_axi_awready,
    output  wire [127 : 0]                     m_axi_wdata,
    output  wire [15 : 0]                      m_axi_wstrb,
    output  wire                               m_axi_wlast,
    output  wire [0 : 0]                       m_axi_wuser,
    output  wire                               m_axi_wvalid,
    input   wire                               m_axi_wready,
    input   wire [0 : 0]                       m_axi_bid,
    input   wire [1 : 0]                       m_axi_bresp,
    input   wire [0 : 0]                       m_axi_buser,
    input   wire                               m_axi_bvalid,
    output  wire                               m_axi_bready,
    output  wire [0 : 0]                       m_axi_arid,
    output  wire [31 : 0]                      m_axi_araddr,
    output  wire [7 : 0]                       m_axi_arlen,
    output  wire [2 : 0]                       m_axi_arsize,
    output  wire [1 : 0]                       m_axi_arburst,
    output  wire                               m_axi_arlock,
    output  wire [3 : 0]                       m_axi_arcache,
    output  wire [2 : 0]                       m_axi_arprot,
    output  wire [3 : 0]                       m_axi_arqos,
    output  wire [0 : 0]                       m_axi_aruser,
    output  wire                               m_axi_arvalid,
    input   wire                               m_axi_arready,
    input   wire [0 : 0]                       m_axi_rid,
    input   wire [127 : 0]                     m_axi_rdata,
    input   wire [1 : 0]                       m_axi_rresp,
    input   wire                               m_axi_rlast,
    input   wire [0 : 0]                       m_axi_ruser,
    input   wire                               m_axi_rvalid,
    output  wire                               m_axi_rready,

    input   wire                    bus_clk,
    input   wire                    dma_tready,
    output  wire                    dma_tvalid,
    output  wire [127:0]            dma_tdata,
    output  wire [15:0]             dma_tkeep,
    output  wire                    dma_tlast
);
// `define TEST //when use TEST,remove util_cpack2_0 's out--.packed_fifo_wr_data (cpack_tdata)
    localparam [1:0] ST_IDLE       = 2'd0;
    localparam [1:0] ST_RECORD     = 2'd1;
    localparam [1:0] ST_POP_TO_DMA = 2'd2;
    localparam integer AXIS128_BYTES = 16;
    localparam integer NVME_CMD_BYTES = 65536;
    localparam integer DMA_PACKET_BYTES = 4194304;
    localparam integer NVME_CMD_PER_DMA_PACKET = DMA_PACKET_BYTES / NVME_CMD_BYTES;
    localparam [5:0] NVME_CMD_PER_DMA_PACKET_LAST = NVME_CMD_PER_DMA_PACKET - 1;
    localparam [63:0] TEST_RD_BUF_BASE = 64'h0000_0003_0000_0000;
    localparam [63:0] TEST_WR_BUF_BASE = 64'h0000_0002_0000_0000;

    reg  [1:0]      state;
    reg             use_ssd_latch;
    reg             record_done_r;
    reg  [63:0]     record_byte_len_latch;
    reg  [31:0]     dma_block_size_latch;
    reg  [63:0]     record_byte_len_shadow;
    reg  [31:0]     dma_block_size_shadow;
    reg  [63:0]     cnt_record_bytes;
    reg  [31:0]     cnt_packet_bytes;
    reg  [63:0]     cnt_dma_bytes;
    reg  [31:0]     cnt_dma_packet_bytes;

    reg  [3:0]      record_enable_chan_d0;
    reg  [3:0]      record_enable_chan_d1;
    reg  [3:0]      record_enable_chan_r;
    reg             record_start_d0;
    reg             record_start_d1;
    reg             record_start_d2;
    wire            record_start_pulse;
    wire            record_start_fire;
    wire            record_cfg_valid;

    wire            cpack_tvalid;
    wire            cpack_tready;
    wire            cpack_fifo_wr_en;
    wire [127:0]    cpack_tdata;
    wire            cpack_tlast;
    wire            sample_accept;
    wire            record_last_beat;
    wire            packet_last_beat;
    wire            dma_axis_fire;
    wire            dma_last_beat;
    wire            record_start_radio_pulse;
    wire            store_done_radio_pulse;
    wire            ssd_capture_start_user_pulse;

    wire            ssd_sample_ready;
    wire            ddr_sample_ready;
    wire            ssd_store_done;
    wire            ddr_store_done;
    wire            nvme_admin_done;
    wire            nvme_user_clk;
    wire            nvme_user_rst_n;
    wire            nvme_dma_is_ready;
    wire            nvme_radio_ready;
    wire            nvme_radio_valid;
    wire            nvme_dma_tvalid;
    wire            nvme_dma_tready;
    wire [127:0]    nvme_dma_tdata;
    wire [15:0]     nvme_dma_tkeep;
    wire            nvme_dma_tlast;
    wire            nvme_dma_bus_tvalid;
    wire            nvme_dma_bus_tready;
    wire [127:0]    nvme_dma_bus_tdata;
    wire [15:0]     nvme_dma_bus_tkeep;
    wire            nvme_dma_bus_tlast;
    wire            nvme_dma_bus_raw_tlast;
    wire            nvme_dma_fifo_full;
    wire            nvme_dma_fifo_empty;
    wire            nvme_dma_bus_fire;
    wire            nvme_dma_bus_raw_last_fire;
    wire            nvme_dma_bus_packet_last;
    reg  [5:0]      nvme_dma_last_cnt;
    reg             ssd_store_done_d0;
    reg             ssd_store_done_d1;
    reg             ddr_store_done_d0;
    reg             ddr_store_done_d1;
    reg             nvme_admin_done_d0;
    reg             nvme_admin_done_d1;
    reg             nvme_dma_is_ready_d0;
    reg             nvme_dma_is_ready_d1;
    reg             record_start_bus_d0;
    reg             record_start_bus_d1;
    reg             record_start_bus_d2;
    reg             ssd_exist_bus_d0;
    reg             ssd_exist_bus_d1;
    wire            record_start_bus_pulse;
    wire            ssd_capture_start_pulse;
    wire            ssd_path_ready;
    reg             record_start_toggle_bus;
    reg             store_done_toggle_bus;
    reg             ssd_capture_start_toggle_bus;
    reg  [2:0]      record_start_radio_sync;
    reg  [2:0]      store_done_radio_sync;
    reg             record_active_radio;
    reg             use_ssd_latch_radio;
    reg  [2:0]      ssd_capture_start_user_sync;
    reg             ssd_capture_start_user_r;

    always @(posedge bus_clk) begin
        if (rst) begin
            record_enable_chan_d0 <= 4'd0;
            record_enable_chan_d1 <= 4'd0;
            record_enable_chan_r  <= 4'd0;
            record_start_d0       <= 1'b0;
            record_start_d1       <= 1'b0;
            record_start_d2       <= 1'b0;
        end else begin
            record_enable_chan_d0 <= record_enable_chan;
            record_enable_chan_d1 <= record_enable_chan_d0;
            record_enable_chan_r  <= record_enable_chan_d1;
            record_start_d0       <= record_start;
            record_start_d1       <= record_start_d0;
            record_start_d2       <= record_start_d1;
        end
    end

    assign record_start_pulse = record_start_d1 & ~record_start_d2;
    assign record_cfg_valid = (record_byte_len_shadow != 64'd0) &&
                              (dma_block_size_shadow  != 32'd0);
    assign record_start_fire = record_start_pulse && record_cfg_valid;

    always @(posedge bus_clk) begin
        if (rst) begin
            record_byte_len_shadow <= 64'd0;
            dma_block_size_shadow  <= 32'd0;
        end else begin
            if (record_byte_len != 64'd0) begin
                record_byte_len_shadow <= record_byte_len;
            end

            if (dma_block_size != 32'd0) begin
                dma_block_size_shadow <= dma_block_size;
            end
        end
    end

    always @(posedge bus_clk) begin
        if (rst) begin
            record_start_bus_d0 <= 1'b0;
            record_start_bus_d1 <= 1'b0;
            record_start_bus_d2 <= 1'b0;
            ssd_exist_bus_d0    <= 1'b0;
            ssd_exist_bus_d1    <= 1'b0;
        end else begin
            record_start_bus_d0 <= record_start;
            record_start_bus_d1 <= record_start_bus_d0;
            record_start_bus_d2 <= record_start_bus_d1;
            ssd_exist_bus_d0    <= ssd_exist;
            ssd_exist_bus_d1    <= ssd_exist_bus_d0;
        end
    end

    assign record_start_bus_pulse = record_start_bus_d1 & ~record_start_bus_d2;

    always @(posedge bus_clk) begin
        if (rst) begin
            ssd_store_done_d0 <= 1'b0;
            ssd_store_done_d1 <= 1'b0;
            ddr_store_done_d0 <= 1'b0;
            ddr_store_done_d1 <= 1'b0;
            nvme_admin_done_d0 <= 1'b0;
            nvme_admin_done_d1 <= 1'b0;
            nvme_dma_is_ready_d0 <= 1'b0;
            nvme_dma_is_ready_d1 <= 1'b0;
        end else begin
            ssd_store_done_d0 <= ssd_store_done;
            ssd_store_done_d1 <= ssd_store_done_d0;
            ddr_store_done_d0 <= ddr_store_done;
            ddr_store_done_d1 <= ddr_store_done_d0;
            nvme_admin_done_d0 <= nvme_admin_done;
            nvme_admin_done_d1 <= nvme_admin_done_d0;
            nvme_dma_is_ready_d0 <= nvme_dma_is_ready;
            nvme_dma_is_ready_d1 <= nvme_dma_is_ready_d0;
        end
    end

    assign ssd_path_ready =  nvme_admin_done_d1;
    assign ssd_exist      = nvme_admin_done_d1;
    assign ssd_capture_start_pulse = ssd_capture_start_user_r;
    assign ssd_capture_start_user_pulse = ssd_capture_start_user_sync[2] ^ ssd_capture_start_user_sync[1];
    assign record_start_radio_pulse = record_start_radio_sync[2] ^ record_start_radio_sync[1];
    assign store_done_radio_pulse = store_done_radio_sync[2] ^ store_done_radio_sync[1];

    always @(posedge bus_clk) begin
        if (rst) begin
            record_start_toggle_bus <= 1'b0;
            store_done_toggle_bus <= 1'b0;
            ssd_capture_start_toggle_bus <= 1'b0;
        end else begin
            if (record_start_fire) begin
                record_start_toggle_bus <= ~record_start_toggle_bus;

                if (ssd_path_ready)
                    ssd_capture_start_toggle_bus <= ~ssd_capture_start_toggle_bus;
            end

            if (state == ST_RECORD && ((use_ssd_latch && ssd_store_done_d1) ||
                (!use_ssd_latch && ddr_store_done_d1))) begin
                store_done_toggle_bus <= ~store_done_toggle_bus;
            end
        end
    end

    always @(posedge radio_clk) begin
        if (rst) begin
            record_start_radio_sync <= 3'b000;
            store_done_radio_sync   <= 3'b000;
            record_active_radio     <= 1'b0;
            use_ssd_latch_radio     <= 1'b0;
        end else begin
            record_start_radio_sync <= {record_start_radio_sync[1:0], record_start_toggle_bus};
            store_done_radio_sync   <= {store_done_radio_sync[1:0], store_done_toggle_bus};

            if (record_start_radio_pulse) begin
                record_active_radio <= 1'b1;
                use_ssd_latch_radio <= use_ssd_latch;
            end else if (store_done_radio_pulse) begin
                record_active_radio <= 1'b0;
            end
        end
    end

    always @(posedge nvme_user_clk) begin
        if (nvme_user_rst_n == 1'b0) begin
            ssd_capture_start_user_sync <= 3'b000;
            ssd_capture_start_user_r    <= 1'b0;
        end else begin
            ssd_capture_start_user_sync <= {ssd_capture_start_user_sync[1:0], ssd_capture_start_toggle_bus};
            ssd_capture_start_user_r    <= ssd_capture_start_user_pulse;
        end
    end
    always @(posedge bus_clk) begin
        if (rst) begin
            state                 <= ST_IDLE;
            use_ssd_latch         <= 1'b0;
            record_done_r         <= 1'b0;
            record_byte_len_latch <= 64'd0;
            dma_block_size_latch  <= 32'd0;
        end else begin
            record_byte_len_latch <= record_byte_len_shadow;
            dma_block_size_latch  <= dma_block_size_shadow;

            case (state)
                ST_IDLE: begin
                    record_done_r <= 1'b0;
                    if (record_start_fire) begin
                        state                 <= ST_RECORD;
                        use_ssd_latch         <= ssd_path_ready;
                    end
                end

                ST_RECORD: begin
                    if ((use_ssd_latch && ssd_store_done_d1) ||
                        (!use_ssd_latch && ddr_store_done_d1)) begin
                        state         <= ST_POP_TO_DMA;
                        record_done_r <= 1'b1;
                    end
                end

                ST_POP_TO_DMA: begin
                    if (dma_axis_fire && dma_last_beat) begin
                        state         <= ST_IDLE;
                        record_done_r <= 1'b0;
                    end
                end

                default: begin
                    state <= ST_IDLE;
                end
            endcase
        end
    end

    assign record_done = record_done_r;

    assign record_last_beat = (cnt_record_bytes == record_byte_len_latch - AXIS128_BYTES);
    assign packet_last_beat = (cnt_packet_bytes == dma_block_size_latch - AXIS128_BYTES);
    assign sample_accept    = cpack_tvalid & cpack_tready;
    assign cpack_tlast      = packet_last_beat | record_last_beat;
    assign dma_axis_fire    = dma_tvalid & dma_tready;
    assign dma_last_beat    = ((cnt_dma_bytes + AXIS128_BYTES) >= record_byte_len_latch);

    always @(posedge radio_clk) begin
        if (rst || !record_active_radio) begin
            cnt_record_bytes <= 64'd0;
        end else if (sample_accept) begin
            if (record_last_beat) begin
                cnt_record_bytes <= 64'd0;
            end else begin
                cnt_record_bytes <= cnt_record_bytes + AXIS128_BYTES;
            end
        end
    end

    always @(posedge radio_clk) begin
        if (rst || !record_active_radio) begin
            cnt_packet_bytes <= 32'd0;
        end else if (sample_accept) begin
            if (packet_last_beat || record_last_beat) begin
                cnt_packet_bytes <= 32'd0;
            end else begin
                cnt_packet_bytes <= cnt_packet_bytes + AXIS128_BYTES;
            end
        end
    end

    always @(posedge bus_clk) begin
        if (rst || record_start_fire ||
            (state == ST_RECORD && ((use_ssd_latch && ssd_store_done_d1) ||
             (!use_ssd_latch && ddr_store_done_d1)))) begin
            cnt_dma_bytes <= 64'd0;
        end else if (state == ST_POP_TO_DMA && dma_axis_fire) begin
            cnt_dma_bytes <= cnt_dma_bytes + AXIS128_BYTES;
        end
    end

    assign cpack_tready     = record_active_radio &&
                              (use_ssd_latch_radio ? ssd_sample_ready : ddr_sample_ready);
    assign cpack_fifo_wr_en = cpack_tready;

    util_cpack2_0 u_util_cpack2_0 (
        .clk                    (radio_clk),
        .reset                  (rst),
        .enable_0               (record_enable_chan_r[0]),
        .enable_1               (record_enable_chan_r[1]),
        .enable_2               (record_enable_chan_r[2]),
        .enable_3               (record_enable_chan_r[3]),
        .fifo_wr_en             (1'b1),
        .fifo_wr_overflow       (),
        .fifo_wr_data_0         ({ch0_adc_q, ch0_adc_i}),
        .fifo_wr_data_1         ({ch2_adc_q, ch2_adc_i}),
        .fifo_wr_data_2         ({ch4_adc_q, ch4_adc_i}),
        .fifo_wr_data_3         ({ch6_adc_q, ch6_adc_i}),
        .packed_fifo_wr_en      (cpack_tvalid),
        .packed_fifo_wr_overflow(0),
        .packed_fifo_wr_sync    (),
        .packed_fifo_wr_data    (cpack_tdata)//cpack_tdata
    );

    //==========================================================================
    // SSD path: cpack 128-bit stream -> nvme_radio_record radio interface
    //==========================================================================
    assign ssd_sample_ready = nvme_radio_ready;
    assign nvme_radio_valid = record_active_radio && use_ssd_latch_radio && cpack_tvalid;
    assign ssd_store_done   = nvme_dma_is_ready_d1;

    nvme_radio_record u_nvme_radio_record (
        .clk_50          (bus_clk),
        .led             (led),
        .radio_clk       (radio_clk),
        .radio_rstn      (~rst),
        .radio_data      (cpack_tdata),
        .radio_ready     (nvme_radio_ready),
        .radio_valid     (nvme_radio_valid), 
        .perstn          (perstn),
        .ssd_en          (ssd_en),
        .pcie_sys_clk_p  (pcie_sys_clk_p),
        .pcie_sys_clk_n  (pcie_sys_clk_n),
        .pcie_sys_rst_n  (pcie_sys_rst_n),
        .pci_exp_txp     (pci_exp_txp),
        .pci_exp_txn     (pci_exp_txn),
        .pci_exp_rxp     (pci_exp_rxp),
        .pci_exp_rxn     (pci_exp_rxn),
        .admin_done_reg  (nvme_admin_done),
        .user_clk_out    (nvme_user_clk),
        .user_rst_n_out  (nvme_user_rst_n),
        .capture_len     (record_byte_len_latch),
        .capture_start   (ssd_capture_start_pulse),
        .dma_is_ready    (nvme_dma_is_ready),
        .dma_done        (),
        .dma_axis_tvalid (nvme_dma_tvalid),
        .dma_axis_tready (nvme_dma_tready),
        .dma_axis_tdata  (nvme_dma_tdata),
        .dma_axis_tkeep  (nvme_dma_tkeep),
        .dma_axis_tlast  (nvme_dma_tlast)
    );

    axis_fifo_async_small #(
        .DATA_WIDTH(128),
        .KEEP_WIDTH(16),
        .ADDR_WIDTH(4)
    ) u_nvme_dma_cdc_fifo (
        .s_axis_aclk    (nvme_user_clk),
        .s_axis_aresetn (nvme_user_rst_n),
        .s_axis_tvalid  (nvme_dma_tvalid),
        .s_axis_tready  (nvme_dma_tready),
        .s_axis_tdata   (nvme_dma_tdata),
        .s_axis_tkeep   (nvme_dma_tkeep),
        .s_axis_tlast   (nvme_dma_tlast),

        .m_axis_aclk    (bus_clk),
        .m_axis_aresetn (~rst),
        .m_axis_tvalid  (nvme_dma_bus_tvalid),
        .m_axis_tready  (nvme_dma_bus_tready),
        .m_axis_tdata   (nvme_dma_bus_tdata),
        .m_axis_tkeep   (nvme_dma_bus_tkeep),
        .m_axis_tlast   (nvme_dma_bus_raw_tlast),

        .s_fifo_full    (nvme_dma_fifo_full),
        .m_fifo_empty   (nvme_dma_fifo_empty)
    );

    assign nvme_dma_bus_fire = nvme_dma_bus_tvalid && nvme_dma_bus_tready;
    assign nvme_dma_bus_raw_last_fire = nvme_dma_bus_fire && nvme_dma_bus_raw_tlast;
    assign nvme_dma_bus_packet_last = ((cnt_dma_packet_bytes + AXIS128_BYTES) >= dma_block_size_latch);
    assign nvme_dma_bus_tlast = nvme_dma_bus_packet_last || dma_last_beat;

    always @(posedge bus_clk) begin
        if (rst || record_start_fire ||
            (state == ST_RECORD && ((use_ssd_latch && ssd_store_done_d1) ||
             (!use_ssd_latch && ddr_store_done_d1)))) begin
            nvme_dma_last_cnt <= 6'd0;
        end else if (state == ST_POP_TO_DMA && use_ssd_latch && nvme_dma_bus_raw_last_fire) begin
            if (nvme_dma_last_cnt == NVME_CMD_PER_DMA_PACKET_LAST) begin
                nvme_dma_last_cnt <= 6'd0;
            end else begin
                nvme_dma_last_cnt <= nvme_dma_last_cnt + 6'd1;
            end
        end
    end

    always @(posedge bus_clk) begin
        if (rst || record_start_fire ||
            (state == ST_RECORD && ((use_ssd_latch && ssd_store_done_d1) ||
             (!use_ssd_latch && ddr_store_done_d1)))) begin
            cnt_dma_packet_bytes <= 32'd0;
        end else if (state == ST_POP_TO_DMA && use_ssd_latch && nvme_dma_bus_fire) begin
            if (nvme_dma_bus_packet_last) begin
                cnt_dma_packet_bytes <= 32'd0;
            end else begin
                cnt_dma_packet_bytes <= cnt_dma_packet_bytes + AXIS128_BYTES;
            end
        end
    end

    //==========================================================================
    // DDR path: 128-bit AXI sample buffer
    //==========================================================================
    wire            ddr_tx_tvalid;
    wire            ddr_tx_tready;
    wire            ddr_dram_is_empty;
    wire            ddr_dram_is_ready;
    wire [31:0]     ddr_transfered_len;
    reg             ddr_cyclic_update_r;
    wire            ddr_axis_tvalid;
    wire            ddr_axis_tready;
    wire [127:0]    ddr_axis_tdata;
    wire [15:0]     ddr_axis_tkeep;
    wire            ddr_axis_tlast;

    assign ddr_sample_ready = ddr_tx_tready;
    assign ddr_tx_tvalid    = record_active_radio && !use_ssd_latch_radio && cpack_tvalid;

    always @(posedge bus_clk) begin
        if (rst) begin
            ddr_cyclic_update_r <= 1'b0;
        end else begin
            ddr_cyclic_update_r <= record_start_fire && !ssd_path_ready;
        end
    end

    axi_sample_buffer_v1_0_M00_AXI u_axi_sample_buffer (
        .radio_clk      (radio_clk),
        .radio_rst      (rst),
        .tx_to_ram_tdata(cpack_tdata),
        .tx_to_ram_tvalid(ddr_tx_tvalid), 
        .tx_to_ram_tready(ddr_tx_tready), 
        .dram_is_empty  (ddr_dram_is_empty),
        .dram_is_ready  (ddr_dram_is_ready),
        .dma_clk        (bus_clk),
        .dma_tready     (ddr_axis_tready),
        .dma_tvalid     (ddr_axis_tvalid),
        .dma_tlast      (ddr_axis_tlast),
        .dma_tdata      (ddr_axis_tdata),
        .dma_tkeep      (ddr_axis_tkeep),
        .dma_block_size (dma_block_size_latch),
        .transfered_len (ddr_transfered_len),
        .cyclic_length  (record_byte_len_latch[31:0]),
        .cyclic_update  (ddr_cyclic_update_r),
        .cyclic_mode_en (1'b1),
        .M_AXI_ACLK     (bus_clk),
        .M_AXI_ARESETN  (~rst),
        .M_AXI_AWID     (m_axi_awid),
        .M_AXI_AWADDR   (m_axi_awaddr),
        .M_AXI_AWLEN    (m_axi_awlen),
        .M_AXI_AWSIZE   (m_axi_awsize),
        .M_AXI_AWBURST  (m_axi_awburst),
        .M_AXI_AWLOCK   (m_axi_awlock),
        .M_AXI_AWCACHE  (m_axi_awcache),
        .M_AXI_AWPROT   (m_axi_awprot),
        .M_AXI_AWQOS    (m_axi_awqos),
        .M_AXI_AWUSER   (m_axi_awuser),
        .M_AXI_AWVALID  (m_axi_awvalid),
        .M_AXI_AWREADY  (m_axi_awready),
        .M_AXI_WDATA    (m_axi_wdata),
        .M_AXI_WSTRB    (m_axi_wstrb),
        .M_AXI_WLAST    (m_axi_wlast),
        .M_AXI_WUSER    (m_axi_wuser),
        .M_AXI_WVALID   (m_axi_wvalid),
        .M_AXI_WREADY   (m_axi_wready),
        .M_AXI_BID      (m_axi_bid),
        .M_AXI_BRESP    (m_axi_bresp),
        .M_AXI_BUSER    (m_axi_buser),
        .M_AXI_BVALID   (m_axi_bvalid),
        .M_AXI_BREADY   (m_axi_bready),
        .M_AXI_ARID     (m_axi_arid),
        .M_AXI_ARADDR   (m_axi_araddr),
        .M_AXI_ARLEN    (m_axi_arlen),
        .M_AXI_ARSIZE   (m_axi_arsize),
        .M_AXI_ARBURST  (m_axi_arburst),
        .M_AXI_ARLOCK   (m_axi_arlock),
        .M_AXI_ARCACHE  (m_axi_arcache),
        .M_AXI_ARPROT   (m_axi_arprot),
        .M_AXI_ARQOS    (m_axi_arqos),
        .M_AXI_ARUSER   (m_axi_aruser),
        .M_AXI_ARVALID  (m_axi_arvalid),
        .M_AXI_ARREADY  (m_axi_arready),
        .M_AXI_RID      (m_axi_rid),
        .M_AXI_RDATA    (m_axi_rdata),
        .M_AXI_RRESP    (m_axi_rresp),
        .M_AXI_RLAST    (m_axi_rlast),
        .M_AXI_RUSER    (m_axi_ruser),
        .M_AXI_RVALID   (m_axi_rvalid),
        .M_AXI_RREADY   (m_axi_rready)
    );

    assign ddr_store_done  = ddr_dram_is_ready;

    //==========================================================================
    // DMA output mux: SSD replay stream or DDR replay stream
    //==========================================================================
    assign dma_tvalid       = (state == ST_POP_TO_DMA) &&
                              (use_ssd_latch ? nvme_dma_bus_tvalid : ddr_axis_tvalid);
    assign dma_tdata        = use_ssd_latch ? nvme_dma_bus_tdata  : ddr_axis_tdata;
    assign dma_tkeep        = use_ssd_latch ? nvme_dma_bus_tkeep  : ddr_axis_tkeep;
    assign dma_tlast        = use_ssd_latch ? nvme_dma_bus_tlast  : ddr_axis_tlast;
    assign nvme_dma_bus_tready = (state == ST_POP_TO_DMA) && use_ssd_latch && dma_tready;
    assign ddr_axis_tready  = (state == ST_POP_TO_DMA) && !use_ssd_latch && dma_tready;



//=================test add data=================================================
`ifdef TEST
    reg  [127:0] test_cpack_word_cnt;
    reg  [127:0] test_cpack_tdata_r;
    reg  [127:0] test_dma_word_cnt;
    reg          test_dma_data_error_r;
    wire [127:0] test_dma_expect_tdata;
    wire [31:0]  cnt_dma_words_dbg;
    wire         cnt_expect_mismatch_dbg;

    assign cpack_tdata = test_cpack_tdata_r;
    assign test_dma_expect_tdata = test_dma_word_cnt;
    assign cnt_dma_words_dbg = cnt_dma_bytes[31:4];
    assign cnt_expect_mismatch_dbg = (test_dma_expect_tdata[31:0] != cnt_dma_words_dbg);

    always @(posedge radio_clk) begin
        if (rst || !record_active_radio) begin
            test_cpack_word_cnt <= 128'd0;
            test_cpack_tdata_r  <= 128'd0;
        end else if (sample_accept) begin
            test_cpack_word_cnt <= test_cpack_word_cnt + 128'd1;
            test_cpack_tdata_r  <= test_cpack_tdata_r + 128'd1;
        end
    end

    always @(posedge bus_clk) begin
        if (rst || record_start_fire ||
            (state == ST_RECORD && ((use_ssd_latch && ssd_store_done_d1) ||
             (!use_ssd_latch && ddr_store_done_d1)))) begin
            test_dma_word_cnt     <= 128'd0;
            test_dma_data_error_r <= 1'b0;
        end else if (state == ST_POP_TO_DMA && dma_axis_fire) begin
            if (dma_tdata != test_dma_expect_tdata) begin
                test_dma_data_error_r <= 1'b1;
            end

            test_dma_word_cnt <= test_dma_word_cnt + 128'd1;
        end
    end
// wire [1:0] probe0 ;
// ila_2 ila (
// 	.clk(bus_clk), // input wire clk


// 	.probe0(probe0) // input wire [156:0] probe0
// );
// assign probe0 = {test_dma_data_error_r, 
//                  nvme_dma_is_ready_d1,
                 
//                  cnt_expect_mismatch_dbg};
// wire [115:0] probe0 ;
// ila_0 ila (
// 	.clk(bus_clk), // input wire clk


// 	.probe0(probe0) // input wire [156:0] probe0
// );
// assign probe0 = {
//                 nvme_radio_valid,
//                 nvme_radio_ready,
//                 nvme_dma_is_ready,
//                 cpack_tvalid ,
//                 cpack_tready,           
//                 state,
//                 cpack_fifo_wr_en,
//                 nvme_dma_bus_tready ,
//                 ddr_axis_tready,
//                 ssd_exist,
//                 dma_tlast, 
//                 test_dma_data_error_r, 
//                 dma_tvalid,
//                 dma_tready,
//                 ssd_capture_start_pulse,
//                 ddr_cyclic_update_r,
//                 ddr_dram_is_ready,
//                 ddr_axis_tlast ,  
//                 ddr_axis_tdata[31:0],
//                 test_dma_expect_tdata[31:0],
//                 cnt_dma_bytes[31:0],
//                 dma_axis_fire

//                  };
`endif
endmodule
`default_nettype wire




