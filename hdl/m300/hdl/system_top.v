`timescale 1ns / 1ps
`default_nettype none

module system_top (
    input  wire [3:0] pcie_7x_mgt_rxn,
    input  wire [3:0] pcie_7x_mgt_rxp,
    output wire [3:0] pcie_7x_mgt_txn,
    output wire [3:0] pcie_7x_mgt_txp,
    input  wire [0:0] pcie_ref_clk_n,
    input  wire [0:0] pcie_ref_clk_p,
    input  wire       pcie_rst_n,
    output wire       pcie_wake,
    output wire       pcie_clk_req,

    input  wire       clk_50m,
    input  wire       clk_40m_main,

    output wire [14:0] ddr3_addr,
    output wire [2:0]  ddr3_ba,
    output wire        ddr3_cas_n,
    output wire [0:0]  ddr3_ck_n,
    output wire [0:0]  ddr3_ck_p,
    output wire [0:0]  ddr3_cke,
    output wire [1:0]  ddr3_dm,
    inout  wire [15:0] ddr3_dq,
    inout  wire [1:0]  ddr3_dqs_n,
    inout  wire [1:0]  ddr3_dqs_p,
    output wire [0:0]  ddr3_odt,
    output wire        ddr3_ras_n,
    output wire        ddr3_reset_n,
    output wire        ddr3_we_n,

    input  wire       rx_clk_in_p,
    input  wire       rx_clk_in_n,
    input  wire       rx_frame_in_p,
    input  wire       rx_frame_in_n,
    input  wire [5:0] rx_data_in_p,
    input  wire [5:0] rx_data_in_n,
    output wire       tx_clk_out_p,
    output wire       tx_clk_out_n,
    output wire       tx_frame_out_p,
    output wire       tx_frame_out_n,
    output wire [5:0] tx_data_out_p,
    output wire [5:0] tx_data_out_n,

    inout  wire       iic_scl,
    inout  wire       iic_sda,
    output wire       lp_en1,
    output wire       lp_en2,
    output wire       lp_init,
    output wire       lp_nrst,
    output wire       lp8758_scl,
    inout  wire       lp8758_sda,

    output wire       txnrx,
    output wire       enable,
    output wire       gpio_resetb,
    output wire       gpio_sync,
    output wire       gpio_en_agc,
    output wire [3:0] gpio_ctl,
    input  wire [7:0] gpio_status,

    output wire       spi_csn_0,
    output wire       spi_clk,
    output wire       spi_mosi,
    input  wire       spi_miso,

    output wire       flash_cs_n,
    input  wire       flash_miso,
    output wire       flash_mosi
);

    wire         ad9361_clk;
    wire         ad9361_rst;
    wire [15:0] adc_data_i0;
    wire [15:0] adc_data_i1;
    wire [15:0] adc_data_q0;
    wire [15:0] adc_data_q1;
    wire        adc_valid_i0;
    wire [15:0] dac_data_i0;
    wire [15:0] dac_data_i1;
    wire [15:0] dac_data_q0;
    wire [15:0] dac_data_q1;
    wire        dac_valid;

    wire         bus_clk;
    wire         bus_rst_n;
    wire         bus_rst;
    wire         user_lnk_up;
    wire         ddr_ui_clk;
    wire         ddr_init_calib_complete;
    reg  [1:0]   ddr_calib_bus_sync;
    reg  [3:0]   ddr_axi_reset_sync;
    wire         power_cfg_reset;
    wire         tx_deepfifo_fifo_rst;
    wire         tx_deepfifo_axi_aresetn;

    wire [127:0] ctrl_tdata;
    wire [15:0]  ctrl_tkeep;
    wire         ctrl_tlast;
    wire         ctrl_tready;
    wire         ctrl_tvalid;

    wire [127:0] resp_tdata;
    wire [15:0]  resp_tkeep;
    wire         resp_tlast;
    wire         resp_tready;
    wire         resp_tvalid;

    wire [127:0] rx_tdata;
    wire [15:0]  rx_tkeep;
    wire         rx_tlast;
    wire         rx_tready;
    wire         rx_tvalid;

    wire [127:0] tx_tdata;
    wire [15:0]  tx_tkeep;
    wire         tx_tlast;
    wire         tx_tready;
    wire         tx_tvalid;

    wire         radio_clk;
    wire         radio_rst;
    wire [15:0] sample_rx_i0;
    wire [15:0] sample_rx_q0;
    wire [15:0] sample_rx_i1;
    wire [15:0] sample_rx_q1;
    wire        sample_rx_valid;
    wire [15:0] sample_tx_i0;
    wire [15:0] sample_tx_q0;
    wire [15:0] sample_tx_i1;
    wire [15:0] sample_tx_q1;
    wire        sample_tx_valid;
    wire        sample_tx_ready;
    wire        sample_tx_data_valid;

    wire [127:0] iq_rx128_tdata;
    wire [15:0]  iq_rx128_tkeep;
    wire         iq_rx128_tlast;
    wire         iq_rx128_tready;
    wire         iq_rx128_tvalid;
    wire [127:0] c2h_test_tdata;
    wire [15:0]  c2h_test_tkeep;
    wire         c2h_test_tlast;
    wire         c2h_test_tready;
    wire         c2h_test_tvalid;
    wire [127:0] iq_tx128_tdata;
    wire [15:0]  iq_tx128_tkeep;
    wire         iq_tx128_tlast;
    wire         iq_tx128_tready;
    wire         iq_tx128_tvalid;
    wire [127:0] tx_split_tdata;
    wire [15:0]  tx_split_tkeep;
    wire         tx_split_tlast;
    wire         tx_split_s_tready;
    wire         tx_split_tvalid;
    wire [127:0] tx_deepfifo_tdata;
    wire         tx_deepfifo_tready;
    wire         tx_deepfifo_tvalid;
    wire [31:0]  tx_deepfifo_buffer_used;
    wire [15:0]  tx_deepfifo_debug_status;

    wire [31:0]  tx_ddr_axi_awaddr;
    wire [7:0]   tx_ddr_axi_awlen;
    wire [2:0]   tx_ddr_axi_awsize;
    wire [1:0]   tx_ddr_axi_awburst;
    wire         tx_ddr_axi_awlock;
    wire [3:0]   tx_ddr_axi_awcache;
    wire [2:0]   tx_ddr_axi_awprot;
    wire [3:0]   tx_ddr_axi_awqos;
    wire         tx_ddr_axi_awvalid;
    wire         tx_ddr_axi_awready;
    wire [127:0] tx_ddr_axi_wdata;
    wire [15:0]  tx_ddr_axi_wstrb;
    wire         tx_ddr_axi_wlast;
    wire         tx_ddr_axi_wvalid;
    wire         tx_ddr_axi_wready;
    wire [1:0]   tx_ddr_axi_bresp;
    wire         tx_ddr_axi_bvalid;
    wire         tx_ddr_axi_bready;
    wire [31:0]  tx_ddr_axi_araddr;
    wire [7:0]   tx_ddr_axi_arlen;
    wire [2:0]   tx_ddr_axi_arsize;
    wire [1:0]   tx_ddr_axi_arburst;
    wire         tx_ddr_axi_arlock;
    wire [3:0]   tx_ddr_axi_arcache;
    wire [2:0]   tx_ddr_axi_arprot;
    wire [3:0]   tx_ddr_axi_arqos;
    wire         tx_ddr_axi_arvalid;
    wire         tx_ddr_axi_arready;
    wire [127:0] tx_ddr_axi_rdata;
    wire [1:0]   tx_ddr_axi_rresp;
    wire         tx_ddr_axi_rlast;
    wire         tx_ddr_axi_rvalid;
    wire         tx_ddr_axi_rready;

    wire        rx_enable;
    wire        rx_restart;
    wire [23:0] rx_packet_bytes;
    wire [7:0]  rx_sid;
    wire [1:0]  rx_source_sel;
    wire [63:0] timestamp_counter;
    wire [31:0] gpio_out;
    wire [31:0] gpio_oe;
    wire [31:0] gpio_in;
    wire        multiboot_start;
    wire [31:0] multiboot_addr;
    wire        multiboot_busy;
    wire        flash_update_mode;
    wire [31:0] flash_erase_addr;
    wire [31:0] flash_erase_count;
    wire        flash_erase_start;
    wire [31:0] flash_program_addr;
    wire        flash_program_start;
    wire        flash_program_stop;
    wire        flash_update_4k_ack;
    wire [31:0] flash_read_addr;
    wire [31:0] flash_read_bytes;
    wire        flash_read_start;
    wire        flash_read_active;
    wire        flash_busy;
    wire        flash_erase_done;
    wire        flash_update_4k_done;
    wire        flash_read_done;
    wire        flash_read_overflow;
    wire [13:0] flash_fifo_level;
    wire [15:0] flash_debug_status;
    wire        flash_axis_tready;
    wire        flash_spi_clk;
    wire [127:0] flash_read_tdata;
    wire [15:0]  flash_read_tkeep;
    wire         flash_read_tlast;
    wire         flash_read_tready;
    wire         flash_read_tvalid;
    wire [31:0] center_axi_awaddr;
    wire [2:0]  center_axi_awprot;
    wire        center_axi_awvalid;
    wire        center_axi_awready;
    wire [31:0] center_axi_wdata;
    wire [3:0]  center_axi_wstrb;
    wire        center_axi_wvalid;
    wire        center_axi_wready;
    wire [1:0]  center_axi_bresp;
    wire        center_axi_bvalid;
    wire        center_axi_bready;
    wire [31:0] center_axi_araddr;
    wire [2:0]  center_axi_arprot;
    wire        center_axi_arvalid;
    wire        center_axi_arready;
    wire [31:0] center_axi_rdata;
    wire [1:0]  center_axi_rresp;
    wire        center_axi_rvalid;
    wire        center_axi_rready;

    wire [31:0] sdr_ctrl_axi_awaddr;
    wire [2:0]  sdr_ctrl_axi_awprot;
    wire        sdr_ctrl_axi_awvalid;
    wire        sdr_ctrl_axi_awready;
    wire [31:0] sdr_ctrl_axi_wdata;
    wire [3:0]  sdr_ctrl_axi_wstrb;
    wire        sdr_ctrl_axi_wvalid;
    wire        sdr_ctrl_axi_wready;
    wire [1:0]  sdr_ctrl_axi_bresp;
    wire        sdr_ctrl_axi_bvalid;
    wire        sdr_ctrl_axi_bready;
    wire [31:0] sdr_ctrl_axi_araddr;
    wire [2:0]  sdr_ctrl_axi_arprot;
    wire        sdr_ctrl_axi_arvalid;
    wire        sdr_ctrl_axi_arready;
    wire [31:0] sdr_ctrl_axi_rdata;
    wire [1:0]  sdr_ctrl_axi_rresp;
    wire        sdr_ctrl_axi_rvalid;
    wire        sdr_ctrl_axi_rready;

    wire        get_current_vita_time;
    wire        get_lastpps_vita_time;
    wire [63:0] vita_time;
    wire [63:0] vita_time_last_pps;
    wire [63:0] set_vita_timestamp;
    wire [2:0]  set_time_mode;
    wire        time_mode_strobe;
    wire [63:0] tx_timestamp;
    wire [31:0] rx_sample_bytes;
    wire [31:0] max_sample_bytes_per_packet;
    wire        capture_one_block;
    wire [63:0] rx_sync_timestamp;
    wire        rx_sync_timestamp_strobe;
    wire [1:0]  rx_mode;
    wire        rx_mode_strobe;
    wire        mode_exit;
    wire        stream_start;
    wire [7:0]  channel_enable;
    wire [15:0] dma_s2mm_pkt_per_burst;
    wire [31:0] tx_samples_per_packet;
    wire [2:0]  tx_source_sel;
    wire        ignore_tx_timestamps;
    wire [31:0] tx_dds_freq_ctrl_word;
    wire [31:0] fc_window;
    wire        sync_in;
    wire [1:0]  pps_select;
    wire [1:0]  switch_iq;
    wire [47:0] my_eth_addr;
    wire [31:0] my_ipv4_addr;
    wire        axi_dma_rst_n;
    wire [31:0] dma_rx_bytes_len;
    wire        dma_rx_start;
    wire [1:0]  iq_frame_sor_sel;
    wire [31:0] replay_len;
    wire        replay_start;

    localparam [2:0] TX_SOURCE_H2C_SINK = 3'd7;
    wire h2c_sink_mode = (tx_source_sel == TX_SOURCE_H2C_SINK);
    wire        replay_stop;
    wire [31:0] capture_len;
    wire [31:0] dma_block_size;
    wire        capture_start;
    wire        ad9361_spi_csn;
    wire        ad9361_spi_clk;
    wire        ad9361_spi_mosi;
    wire        lp8758_power_cfg_done;
    wire        lp8758_i2c_rst_n;
    wire        host_gpio_resetb;
    wire        ad9361_power_reset_done;
    reg  [15:0] lp8758_i2c_reset_count = 16'd0;
    reg  [18:0] ad9361_power_reset_count = 19'd0;

    wire [31:0] xdma_status;

    localparam [15:0] LP8758_I2C_RESET_CYCLES = 16'd40000;
    localparam [18:0] AD9361_RESET_HOLD_CYCLES = 19'd400000;

    assign pcie_wake = 1'b1;
    assign pcie_clk_req = 1'b0;
    assign bus_rst = ~bus_rst_n;
    // Keep the AXI AD9361 core reset together with the external AD9361 power
    // sequence.  The RFIC RESETB output remains low for another 10 ms below,
    // so its source-synchronous interface cannot start before clk_wiz_0 has
    // locked after the LP8758 rails are configured.
    assign ad9361_rst = bus_rst | power_cfg_reset;
    assign xdma_status = {24'd0, tx_tvalid, tx_tready, rx_tvalid, rx_tready,
                          iq_rx128_tvalid, iq_rx128_tready, user_lnk_up, bus_rst};

    assign lp_en1 = 1'b1;
    assign lp_en2 = 1'b1;
    assign lp_init = 1'b1;
    assign lp_nrst = 1'b1;

    assign iic_scl = 1'bz;
    assign iic_sda = 1'bz;
    assign gpio_in = {7'd0, lp8758_power_cfg_done, gpio_status, 7'd0, txnrx, enable,
                      gpio_ctl, gpio_en_agc, gpio_sync, gpio_resetb};
    assign lp8758_i2c_rst_n = (lp8758_i2c_reset_count >= LP8758_I2C_RESET_CYCLES);
    // Match the original M300 cold-start sequence: keep the Clock Wizard in
    // reset until the LP8758 programming transaction has completed.  The BD
    // then uses clk_wiz_0/locked to release MIG, so neither the DDR clock nor
    // the AD9361 IDELAY reference clock starts from an unsettled supply.
    assign power_cfg_reset = ~lp8758_power_cfg_done;
    assign host_gpio_resetb = gpio_oe[0] ? gpio_out[0] : 1'b0;
    assign ad9361_power_reset_done = (ad9361_power_reset_count >= AD9361_RESET_HOLD_CYCLES);
    assign gpio_resetb = ad9361_power_reset_done ? host_gpio_resetb : 1'b0;
    assign gpio_sync = gpio_oe[1] ? gpio_out[1] : 1'b0;
    assign gpio_en_agc = gpio_oe[2] ? gpio_out[2] : 1'b0;
    assign gpio_ctl[0] = gpio_oe[3] ? gpio_out[3] : 1'b0;
    assign gpio_ctl[1] = gpio_oe[4] ? gpio_out[4] : 1'b0;
    assign gpio_ctl[2] = gpio_oe[5] ? gpio_out[5] : 1'b0;
    assign gpio_ctl[3] = gpio_oe[6] ? gpio_out[6] : 1'b0;
    assign enable = gpio_oe[7] ? gpio_out[7] : 1'b0;
    assign txnrx = gpio_oe[8] ? gpio_out[8] : 1'b0;
    assign spi_csn_0 = ad9361_spi_csn;
    assign spi_clk = ad9361_spi_clk;
    assign spi_mosi = ad9361_spi_mosi;

    // ICAP is independent of the external flash-update SPI data path.  A
    // normal reload targets Golden at address 0; Golden's bitstream header
    // redirects to the User slot and supplies configuration fallback.
    multiboot_cdc_ctrl #(
        .DEVICE_ID(32'h0363_6093)
    ) u_multiboot_ctrl (
        .src_clk(bus_clk),
        .src_rst_n(bus_rst_n),
        .icap_clk(clk_40m_main),
        .multiboot_start(multiboot_start),
        .multiboot_addr(multiboot_addr),
        .busy(multiboot_busy)
    );

    flash_download u_flash_download (
        .clk                    (bus_clk),
        .rst                    (bus_rst),
        .flash_update_mode      (flash_update_mode),
        .s_axis_tdata           (tx_tdata),
        .s_axis_tkeep           (tx_tkeep),
        .s_axis_tlast           (tx_tlast),
        .s_axis_tvalid          (tx_tvalid && flash_update_mode),
        .s_axis_tready          (flash_axis_tready),
        .erase_block_base_addr  (flash_erase_addr),
        .erase_block_num        (flash_erase_count),
        .erase_start            (flash_erase_start),
        .erase_done             (flash_erase_done),
        .update_base_addr       (flash_program_addr),
        .update_start           (flash_program_start),
        .update_stop            (flash_program_stop),
        .update_4k_ack          (flash_update_4k_ack),
        .update_4k_done         (flash_update_4k_done),
        .read_base_addr         (flash_read_addr),
        .read_bytes             (flash_read_bytes),
        .read_start             (flash_read_start),
        .read_active            (flash_read_active),
        .read_done              (flash_read_done),
        .read_overflow          (flash_read_overflow),
        .m_axis_tdata           (flash_read_tdata),
        .m_axis_tkeep           (flash_read_tkeep),
        .m_axis_tlast           (flash_read_tlast),
        .m_axis_tready          (flash_read_tready),
        .m_axis_tvalid          (flash_read_tvalid),
        .busy                   (flash_busy),
        .fifo_level             (flash_fifo_level),
        .debug_status           (flash_debug_status),
        .o_spi_clk              (flash_spi_clk),
        .o_spi_cs_n             (flash_cs_n),
        .i_spi_miso             (flash_miso),
        .o_spi_mosi             (flash_mosi)
    );

    // Hold both sides of the CDC FIFOs in reset until MIG calibration is
    // complete. Reset release is synchronized independently in each domain.
    always @(posedge bus_clk) begin
        if (bus_rst)
            ddr_calib_bus_sync <= 2'b00;
        else
            ddr_calib_bus_sync <= {ddr_calib_bus_sync[0],
                                   ddr_init_calib_complete};
    end

    always @(posedge ddr_ui_clk or negedge bus_rst_n or
             negedge ddr_init_calib_complete) begin
        if (!bus_rst_n || !ddr_init_calib_complete)
            ddr_axi_reset_sync <= 4'b0000;
        else
            ddr_axi_reset_sync <= {ddr_axi_reset_sync[2:0], 1'b1};
    end

    assign tx_deepfifo_fifo_rst = bus_rst || !ddr_calib_bus_sync[1];
    assign tx_deepfifo_axi_aresetn = ddr_axi_reset_sync[3];

    i2c_cfg u_lp8758_i2c_cfg (
        .clk            (clk_40m_main),
        .rst_n          (lp8758_i2c_rst_n),
        .power_cfg_done (lp8758_power_cfg_done),
        .scl            (lp8758_scl),
        .sda            (lp8758_sda)
    );

    always @(posedge clk_40m_main) begin
        if (!lp8758_i2c_rst_n) begin
            lp8758_i2c_reset_count <= lp8758_i2c_reset_count + 1'b1;
        end

        if (!lp8758_power_cfg_done) begin
            ad9361_power_reset_count <= 19'd0;
        end else if (!ad9361_power_reset_done) begin
            ad9361_power_reset_count <= ad9361_power_reset_count + 1'b1;
        end
    end

    design_1_wrapper u_design_1 (
        .ad9361_clk             (ad9361_clk),
        .adc_data_i0            (adc_data_i0),
        .adc_data_i1            (adc_data_i1),
        .adc_data_q0            (adc_data_q0),
        .adc_data_q1            (adc_data_q1),
        .adc_valid              (adc_valid_i0),
        .axi_tx_h2c_araddr      (tx_ddr_axi_araddr),
        .axi_tx_h2c_arburst     (tx_ddr_axi_arburst),
        .axi_tx_h2c_arcache     (tx_ddr_axi_arcache),
        .axi_tx_h2c_arlen       (tx_ddr_axi_arlen),
        .axi_tx_h2c_arlock      (tx_ddr_axi_arlock),
        .axi_tx_h2c_arprot      (tx_ddr_axi_arprot),
        .axi_tx_h2c_arqos       (tx_ddr_axi_arqos),
        .axi_tx_h2c_arready     (tx_ddr_axi_arready),
        .axi_tx_h2c_arsize      (tx_ddr_axi_arsize),
        .axi_tx_h2c_arvalid     (tx_ddr_axi_arvalid),
        .axi_tx_h2c_awaddr      (tx_ddr_axi_awaddr),
        .axi_tx_h2c_awburst     (tx_ddr_axi_awburst),
        .axi_tx_h2c_awcache     (tx_ddr_axi_awcache),
        .axi_tx_h2c_awlen       (tx_ddr_axi_awlen),
        .axi_tx_h2c_awlock      (tx_ddr_axi_awlock),
        .axi_tx_h2c_awprot      (tx_ddr_axi_awprot),
        .axi_tx_h2c_awqos       (tx_ddr_axi_awqos),
        .axi_tx_h2c_awready     (tx_ddr_axi_awready),
        .axi_tx_h2c_awsize      (tx_ddr_axi_awsize),
        .axi_tx_h2c_awvalid     (tx_ddr_axi_awvalid),
        .axi_tx_h2c_bready      (tx_ddr_axi_bready),
        .axi_tx_h2c_bresp       (tx_ddr_axi_bresp),
        .axi_tx_h2c_bvalid      (tx_ddr_axi_bvalid),
        .axi_tx_h2c_rdata       (tx_ddr_axi_rdata),
        .axi_tx_h2c_rlast       (tx_ddr_axi_rlast),
        .axi_tx_h2c_rready      (tx_ddr_axi_rready),
        .axi_tx_h2c_rresp       (tx_ddr_axi_rresp),
        .axi_tx_h2c_rvalid      (tx_ddr_axi_rvalid),
        .axi_tx_h2c_wdata       (tx_ddr_axi_wdata),
        .axi_tx_h2c_wlast       (tx_ddr_axi_wlast),
        .axi_tx_h2c_wready      (tx_ddr_axi_wready),
        .axi_tx_h2c_wstrb       (tx_ddr_axi_wstrb),
        .axi_tx_h2c_wvalid      (tx_ddr_axi_wvalid),
        .clk_50m                (clk_50m),
        .ctrl_tdata             (ctrl_tdata),
        .ctrl_tkeep             (ctrl_tkeep),
        .ctrl_tlast             (ctrl_tlast),
        .ctrl_tready            (ctrl_tready),
        .ctrl_tvalid            (ctrl_tvalid),
        .dac_data_i0            (dac_data_i0),
        .dac_data_i1            (dac_data_i1),
        .dac_data_q0            (dac_data_q0),
        .dac_data_q1            (dac_data_q1),
        .dac_valid              (dac_valid),
        .ddr3_addr              (ddr3_addr),
        .ddr3_ba                (ddr3_ba),
        .ddr3_cas_n             (ddr3_cas_n),
        .ddr3_ck_n              (ddr3_ck_n),
        .ddr3_ck_p              (ddr3_ck_p),
        .ddr3_cke               (ddr3_cke),
        .ddr3_dm                (ddr3_dm),
        .ddr3_dq                (ddr3_dq),
        .ddr3_dqs_n             (ddr3_dqs_n),
        .ddr3_dqs_p             (ddr3_dqs_p),
        .ddr3_odt               (ddr3_odt),
        .ddr3_ras_n             (ddr3_ras_n),
        .ddr3_reset_n           (ddr3_reset_n),
        .ddr3_we_n              (ddr3_we_n),
        .init_calib_complete    (ddr_init_calib_complete),
        .power_cfg_reset        (power_cfg_reset),
        .m_axi_sdr_ctrl_araddr  (sdr_ctrl_axi_araddr),
        .m_axi_sdr_ctrl_arprot  (sdr_ctrl_axi_arprot),
        .m_axi_sdr_ctrl_arready (sdr_ctrl_axi_arready),
        .m_axi_sdr_ctrl_arvalid (sdr_ctrl_axi_arvalid),
        .m_axi_sdr_ctrl_awaddr  (sdr_ctrl_axi_awaddr),
        .m_axi_sdr_ctrl_awprot  (sdr_ctrl_axi_awprot),
        .m_axi_sdr_ctrl_awready (sdr_ctrl_axi_awready),
        .m_axi_sdr_ctrl_awvalid (sdr_ctrl_axi_awvalid),
        .m_axi_sdr_ctrl_bready  (sdr_ctrl_axi_bready),
        .m_axi_sdr_ctrl_bresp   (sdr_ctrl_axi_bresp),
        .m_axi_sdr_ctrl_bvalid  (sdr_ctrl_axi_bvalid),
        .m_axi_sdr_ctrl_rdata   (sdr_ctrl_axi_rdata),
        .m_axi_sdr_ctrl_rready  (sdr_ctrl_axi_rready),
        .m_axi_sdr_ctrl_rresp   (sdr_ctrl_axi_rresp),
        .m_axi_sdr_ctrl_rvalid  (sdr_ctrl_axi_rvalid),
        .m_axi_sdr_ctrl_wdata   (sdr_ctrl_axi_wdata),
        .m_axi_sdr_ctrl_wready  (sdr_ctrl_axi_wready),
        .m_axi_sdr_ctrl_wstrb   (sdr_ctrl_axi_wstrb),
        .m_axi_sdr_ctrl_wvalid  (sdr_ctrl_axi_wvalid),
        .pcie_7x_mgt_rtl_0_rxn  (pcie_7x_mgt_rxn),
        .pcie_7x_mgt_rtl_0_rxp  (pcie_7x_mgt_rxp),
        .pcie_7x_mgt_rtl_0_txn  (pcie_7x_mgt_txn),
        .pcie_7x_mgt_rtl_0_txp  (pcie_7x_mgt_txp),
        .pcie_ref_clk_clk_n     (pcie_ref_clk_n),
        .pcie_ref_clk_clk_p     (pcie_ref_clk_p),
        .pcie_rst_n             (pcie_rst_n),
        .resp_tdata             (resp_tdata),
        .resp_tkeep             (resp_tkeep),
        .resp_tlast             (resp_tlast),
        .resp_tready            (resp_tready),
        .resp_tvalid            (resp_tvalid),
        .rx_clk_in_n            (rx_clk_in_n),
        .rx_clk_in_p            (rx_clk_in_p),
        .rx_data_in_n           (rx_data_in_n),
        .rx_data_in_p           (rx_data_in_p),
        .rx_frame_in_n          (rx_frame_in_n),
        .rx_frame_in_p          (rx_frame_in_p),
        .rx_tdata               (rx_tdata),
        .rx_tkeep               (rx_tkeep),
        .rx_tlast               (rx_tlast),
        .rx_tready              (rx_tready),
        .rx_tvalid              (rx_tvalid),
        .s_axi_lite_araddr      (center_axi_araddr),
        .s_axi_lite_arprot      (center_axi_arprot),
        .s_axi_lite_arready     (center_axi_arready),
        .s_axi_lite_arvalid     (center_axi_arvalid),
        .s_axi_lite_awaddr      (center_axi_awaddr),
        .s_axi_lite_awprot      (center_axi_awprot),
        .s_axi_lite_awready     (center_axi_awready),
        .s_axi_lite_awvalid     (center_axi_awvalid),
        .s_axi_lite_bready      (center_axi_bready),
        .s_axi_lite_bresp       (center_axi_bresp),
        .s_axi_lite_bvalid      (center_axi_bvalid),
        .s_axi_lite_rdata       (center_axi_rdata),
        .s_axi_lite_rready      (center_axi_rready),
        .s_axi_lite_rresp       (center_axi_rresp),
        .s_axi_lite_rvalid      (center_axi_rvalid),
        .s_axi_lite_wdata       (center_axi_wdata),
        .s_axi_lite_wready      (center_axi_wready),
        .s_axi_lite_wstrb       (center_axi_wstrb),
        .s_axi_lite_wvalid      (center_axi_wvalid),
        .tx_clk_out_n           (tx_clk_out_n),
        .tx_clk_out_p           (tx_clk_out_p),
        .tx_data_out_n          (tx_data_out_n),
        .tx_data_out_p          (tx_data_out_p),
        .tx_frame_out_n         (tx_frame_out_n),
        .tx_frame_out_p         (tx_frame_out_p),
        .tx_tdata               (tx_tdata),
        .tx_tkeep               (tx_tkeep),
        .tx_tlast               (tx_tlast),
        .tx_tready              (tx_tready),
        .tx_tvalid              (tx_tvalid),
        .ui_clk                 (ddr_ui_clk),
        .user_lnk_up            (user_lnk_up),
        .xdma_bus_clk           (bus_clk),
        .xdma_bus_rst_n         (bus_rst_n)
    );

    fnic_protocol_core_256 u_fnic_protocol_core (
        .clk                    (bus_clk),
        .rst                    (bus_rst),
        .ctrl_tdata             (ctrl_tdata),
        .ctrl_tkeep             (ctrl_tkeep),
        .ctrl_tlast             (ctrl_tlast),
        .ctrl_tready            (ctrl_tready),
        .ctrl_tvalid            (ctrl_tvalid),
        .resp_tdata             (resp_tdata),
        .resp_tkeep             (resp_tkeep),
        .resp_tlast             (resp_tlast),
        .resp_tready            (resp_tready),
        .resp_tvalid            (resp_tvalid),
        .rx_enable              (rx_enable),
        .rx_restart             (rx_restart),
        .rx_packet_bytes        (rx_packet_bytes),
        .rx_sid                 (rx_sid),
        .rx_source_sel          (rx_source_sel),
        .timestamp_counter      (timestamp_counter),
        .gpio_out               (gpio_out),
        .gpio_oe                (gpio_oe),
        .gpio_in                (gpio_in),
        .multiboot_start        (multiboot_start),
        .multiboot_addr         (multiboot_addr),
        .multiboot_busy         (multiboot_busy),
        .flash_update_mode      (flash_update_mode),
        .flash_erase_addr       (flash_erase_addr),
        .flash_erase_count      (flash_erase_count),
        .flash_erase_start      (flash_erase_start),
        .flash_program_addr     (flash_program_addr),
        .flash_program_start    (flash_program_start),
        .flash_program_stop     (flash_program_stop),
        .flash_update_4k_ack    (flash_update_4k_ack),
        .flash_read_addr        (flash_read_addr),
        .flash_read_bytes       (flash_read_bytes),
        .flash_read_start       (flash_read_start),
        .flash_busy             (flash_busy),
        .flash_erase_done       (flash_erase_done),
        .flash_update_4k_done   (flash_update_4k_done),
        .flash_read_done        (flash_read_done),
        .flash_read_overflow    (flash_read_overflow),
        .flash_fifo_level       (flash_fifo_level),
        .flash_debug_status     (flash_debug_status),
        .xdma_status            (xdma_status),
        .rx_fifo_wr_level       (16'd0),
        .rx_fifo_rd_level       (16'd0),
        .xdma_rx_frames         (32'd0),
        .xdma_rx_backpressure   (32'd0),
        .center_axi_awaddr      (center_axi_awaddr),
        .center_axi_awprot      (center_axi_awprot),
        .center_axi_awvalid     (center_axi_awvalid),
        .center_axi_awready     (center_axi_awready),
        .center_axi_wdata       (center_axi_wdata),
        .center_axi_wstrb       (center_axi_wstrb),
        .center_axi_wvalid      (center_axi_wvalid),
        .center_axi_wready      (center_axi_wready),
        .center_axi_bresp       (center_axi_bresp),
        .center_axi_bvalid      (center_axi_bvalid),
        .center_axi_bready      (center_axi_bready),
        .center_axi_araddr      (center_axi_araddr),
        .center_axi_arprot      (center_axi_arprot),
        .center_axi_arvalid     (center_axi_arvalid),
        .center_axi_arready     (center_axi_arready),
        .center_axi_rdata       (center_axi_rdata),
        .center_axi_rresp       (center_axi_rresp),
        .center_axi_rvalid      (center_axi_rvalid),
        .center_axi_rready      (center_axi_rready),
        .ad9361_spi_csn         (ad9361_spi_csn),
        .ad9361_spi_clk         (ad9361_spi_clk),
        .ad9361_spi_mosi        (ad9361_spi_mosi),
        .ad9361_spi_miso        (spi_miso)
    );

    axi_center_control u_axi_center_control (
        .get_current_vita_time      (get_current_vita_time),
        .get_lastpps_vita_time      (get_lastpps_vita_time),
        .vita_time                  (vita_time),
        .vita_time_last_pps         (vita_time_last_pps),
        .set_vita_timestamp         (set_vita_timestamp),
        .set_time_mode              (set_time_mode),
        .time_mode_strobe           (time_mode_strobe),
        .tx_timestamp               (tx_timestamp),
        .rx_sample_bytes            (rx_sample_bytes),
        .max_sample_bytes_per_packet(max_sample_bytes_per_packet),
        .capture_one_block          (capture_one_block),
        .rx_sync_timestamp          (rx_sync_timestamp),
        .rx_sync_timestamp_strobe   (rx_sync_timestamp_strobe),
        .rx_mode                    (rx_mode),
        .rx_mode_strobe             (rx_mode_strobe),
        .mode_exit                  (mode_exit),
        .stream_start               (stream_start),
        .channel_enable             (channel_enable),
        .dma_s2mm_pkt_per_burst     (dma_s2mm_pkt_per_burst),
        .tx_samples_per_packet      (tx_samples_per_packet),
        .tx_source_sel              (tx_source_sel),
        .ignore_tx_timestamps       (ignore_tx_timestamps),
        .tx_dds_freq_ctrl_word      (tx_dds_freq_ctrl_word),
        .fc_window                  (fc_window),
        .sync_in                    (sync_in),
        .pps_select                 (pps_select),
        .switch_iq                  (switch_iq),
        .my_eth_addr                (my_eth_addr),
        .my_ipv4_addr               (my_ipv4_addr),
        .axi_dma_rst_n              (axi_dma_rst_n),
        .dma_rx_bytes_len           (dma_rx_bytes_len),
        .dma_rx_start               (dma_rx_start),
        .iq_frame_sor_sel           (iq_frame_sor_sel),
        .replay_len                 (replay_len),
        .replay_start               (replay_start),
        .replay_stop                (replay_stop),
        .transfered_len_rply        (32'd0),
        .capture_len                (capture_len),
        .dma_block_size             (dma_block_size),
        .capture_start              (capture_start),
        .dma_is_ready               (1'b1),
        .transfered_len_samp        (32'd0),
        .S_AXI_ACLK                 (bus_clk),
        .S_AXI_ARESETN              (bus_rst_n),
        .S_AXI_AWADDR               (sdr_ctrl_axi_awaddr[8:0]),
        .S_AXI_AWPROT               (sdr_ctrl_axi_awprot),
        .S_AXI_AWVALID              (sdr_ctrl_axi_awvalid),
        .S_AXI_AWREADY              (sdr_ctrl_axi_awready),
        .S_AXI_WDATA                (sdr_ctrl_axi_wdata),
        .S_AXI_WSTRB                (sdr_ctrl_axi_wstrb),
        .S_AXI_WVALID               (sdr_ctrl_axi_wvalid),
        .S_AXI_WREADY               (sdr_ctrl_axi_wready),
        .S_AXI_BRESP                (sdr_ctrl_axi_bresp),
        .S_AXI_BVALID               (sdr_ctrl_axi_bvalid),
        .S_AXI_BREADY               (sdr_ctrl_axi_bready),
        .S_AXI_ARADDR               (sdr_ctrl_axi_araddr[8:0]),
        .S_AXI_ARPROT               (sdr_ctrl_axi_arprot),
        .S_AXI_ARVALID              (sdr_ctrl_axi_arvalid),
        .S_AXI_ARREADY              (sdr_ctrl_axi_arready),
        .S_AXI_RDATA                (sdr_ctrl_axi_rdata),
        .S_AXI_RRESP                (sdr_ctrl_axi_rresp),
        .S_AXI_RVALID               (sdr_ctrl_axi_rvalid),
        .S_AXI_RREADY               (sdr_ctrl_axi_rready)
    );

    ad9361_iq_clock_convert #(
        .RADIO_CLK_DIV4(1)
    ) u_ad9361_iq_clock_convert (
        .ad9361_clk(ad9361_clk),
        .ad9361_rst(ad9361_rst),
        .adc_data_i0(adc_data_i0),
        .adc_data_q0(adc_data_q0),
        .adc_data_i1(adc_data_i1),
        .adc_data_q1(adc_data_q1),
        .adc_valid(adc_valid_i0),
        .dac_data_i0(dac_data_i0),
        .dac_data_q0(dac_data_q0),
        .dac_data_i1(dac_data_i1),
        .dac_data_q1(dac_data_q1),
        .dac_valid(dac_valid),
        .radio_clk(radio_clk),
        .radio_rst(radio_rst),
        .sample_rx_ext_i0(sample_rx_i0),
        .sample_rx_ext_q0(sample_rx_q0),
        .sample_rx_ext_i1(sample_rx_i1),
        .sample_rx_ext_q1(sample_rx_q1),
        .sample_rx_ext_valid(sample_rx_valid),
        .sample_tx_ext_i0(sample_tx_i0),
        .sample_tx_ext_q0(sample_tx_q0),
        .sample_tx_ext_i1(sample_tx_i1),
        .sample_tx_ext_q1(sample_tx_q1),
        .sample_tx_ext_valid(sample_tx_valid),
        .sample_tx_ext_ready(sample_tx_ready)
    );

    iq_framework_wrapper u_iq_framework_wrapper (
        .radio_clk                          (radio_clk),
        .bus_clk                            (bus_clk),
        .radio_rst                          (radio_rst),
        .clear                              (rx_restart),
        .pps                                (1'b0),
        .ch0_adc_i                          (sample_rx_i0),
        .ch0_adc_q                          (sample_rx_q0),
        .ch0_adc_valid                      (sample_rx_valid),
        .ch1_adc_i                          (sample_rx_i1),
        .ch1_adc_q                          (sample_rx_q1),
        .ch1_adc_valid                      (sample_rx_valid),
        .ch0_dac_i                          (sample_tx_i0),
        .ch0_dac_q                          (sample_tx_q0),
        .ch0_dac_valid                      (sample_tx_valid),
        .ch0_dac_ready                      (sample_tx_ready),
        .ch0_dac_data_valid                 (sample_tx_data_valid),
        .ch1_dac_i                          (sample_tx_i1),
        .ch1_dac_q                          (sample_tx_q1),
        .ch1_dac_valid                      (),
        .get_current_vita_time_b            (get_current_vita_time),
        .get_lastpps_vita_time_b            (get_lastpps_vita_time),
        .vita_time_b                        (vita_time),
        .vita_time_last_pps_b               (vita_time_last_pps),
        .set_vita_timestamp_b               (set_vita_timestamp),
        .set_time_mode_b                    (set_time_mode),
        .time_mode_strobe_b                 (time_mode_strobe),
        .tx_timestamp_b                     (tx_timestamp),
        .rx_sample_bytes_b                  (rx_sample_bytes),
        .max_sample_bytes_per_packet_b      (max_sample_bytes_per_packet),
        .capture_one_block_b                (capture_one_block),
        .rx_sync_timestamp_b                (rx_sync_timestamp),
        .rx_sync_timestamp_strobe_b         (rx_sync_timestamp_strobe),
        .rx_mode_b                          (rx_mode),
        .rx_mode_strobe_b                   (rx_mode_strobe),
        .mode_exit_b                        (mode_exit),
        .stream_start_b                     (stream_start),
        .rx_packet_pause_b                  (1'b0),
        .channel_enable_b                   (channel_enable),
        .dma_s2mm_pkt_per_burst_b           (dma_s2mm_pkt_per_burst),
        .tx_samples_per_packet_b            (tx_samples_per_packet),
        .tx_source_sel_b                    (tx_source_sel),
        .ignore_tx_timestamps_b             (ignore_tx_timestamps),
        .tx_dds_freq_ctrl_word_b            (tx_dds_freq_ctrl_word),
        .fc_window_b                        (fc_window),
        .sync_in_b                          (sync_in),
        .user_bus_clk                       (bus_clk),
        .user_bus_rst                       (bus_rst),
        .user_bus_rx_tdata                  (iq_rx128_tdata),
        .user_bus_rx_tkeep                  (iq_rx128_tkeep),
        .user_bus_rx_tlast                  (iq_rx128_tlast),
        .user_bus_rx_tready                 (iq_rx128_tready),
        .user_bus_rx_tvalid                 (iq_rx128_tvalid),
        .user_bus_tx_tdata                  (iq_tx128_tdata),
        .user_bus_tx_tkeep                  (iq_tx128_tkeep),
        .user_bus_tx_tlast                  (iq_tx128_tlast),
        .user_bus_tx_tready                 (iq_tx128_tready),
        .user_bus_tx_tvalid                 (iq_tx128_tvalid)
    );

    m300_c2h_test_source_128 u_m300_c2h_test_source_128 (
        .clk                    (bus_clk),
        .rst                    (bus_rst),
        .enable                 (rx_enable && (rx_source_sel == 2'd1)),
        .restart                (rx_restart),
        .user_lnk_up            (user_lnk_up),
        .packet_bytes           (rx_packet_bytes),
        .sid                    (rx_sid),
        .timestamp              (timestamp_counter),
        .m_axis_tdata           (c2h_test_tdata),
        .m_axis_tkeep           (c2h_test_tkeep),
        .m_axis_tlast           (c2h_test_tlast),
        .m_axis_tready          (c2h_test_tready),
        .m_axis_tvalid          (c2h_test_tvalid)
    );

    assign rx_tdata = flash_read_active ? flash_read_tdata :
                      ((rx_source_sel == 2'd1) ? c2h_test_tdata : iq_rx128_tdata);
    assign rx_tkeep = flash_read_active ? flash_read_tkeep :
                      ((rx_source_sel == 2'd1) ? c2h_test_tkeep : iq_rx128_tkeep);
    assign rx_tlast = flash_read_active ? flash_read_tlast :
                      ((rx_source_sel == 2'd1) ? c2h_test_tlast : iq_rx128_tlast);
    assign rx_tvalid = flash_read_active ? flash_read_tvalid :
                       ((rx_source_sel == 2'd1) ? c2h_test_tvalid : iq_rx128_tvalid);
    assign flash_read_tready = flash_read_active ? rx_tready : 1'b0;
    assign iq_rx128_tready = (!flash_read_active && rx_source_sel == 2'd0) ?
                             rx_tready : 1'b0;
    assign c2h_test_tready = (!flash_read_active && rx_source_sel == 2'd1) ?
                             rx_tready : 1'b0;

    m300_tx_deepfifo #(
        // 64 MiB absorbs about 136 ms of host jitter at 2T/61.44 MS/s.
        .RAM_SIZE_BYTES(32'h0400_0000),
        .FIFO_DEPTH(512),
        .FIFO_COUNT_WIDTH(9),
        .AXI_BURST_LEN(256)
    ) u_m300_tx_deepfifo (
        .fifo_clk        (bus_clk),
        .fifo_rst        (tx_deepfifo_fifo_rst),
        .s_axis_tdata    (tx_tdata),
        .s_axis_tvalid   (tx_tvalid && user_lnk_up && !h2c_sink_mode &&
                          !flash_update_mode &&
                          !tx_deepfifo_fifo_rst),
        .s_axis_tready   (tx_deepfifo_tready),
        .m_axis_tdata    (tx_deepfifo_tdata),
        .m_axis_tvalid   (tx_deepfifo_tvalid),
        .m_axis_tready   (tx_split_s_tready && !h2c_sink_mode),
        .buffer_used     (tx_deepfifo_buffer_used),
        .debug_status    (tx_deepfifo_debug_status),
        .m_axi_aclk      (ddr_ui_clk),
        .m_axi_aresetn   (tx_deepfifo_axi_aresetn),
        .m_axi_awaddr    (tx_ddr_axi_awaddr),
        .m_axi_awlen     (tx_ddr_axi_awlen),
        .m_axi_awsize    (tx_ddr_axi_awsize),
        .m_axi_awburst   (tx_ddr_axi_awburst),
        .m_axi_awlock    (tx_ddr_axi_awlock),
        .m_axi_awcache   (tx_ddr_axi_awcache),
        .m_axi_awprot    (tx_ddr_axi_awprot),
        .m_axi_awqos     (tx_ddr_axi_awqos),
        .m_axi_awvalid   (tx_ddr_axi_awvalid),
        .m_axi_awready   (tx_ddr_axi_awready),
        .m_axi_wdata     (tx_ddr_axi_wdata),
        .m_axi_wstrb     (tx_ddr_axi_wstrb),
        .m_axi_wlast     (tx_ddr_axi_wlast),
        .m_axi_wvalid    (tx_ddr_axi_wvalid),
        .m_axi_wready    (tx_ddr_axi_wready),
        .m_axi_bresp     (tx_ddr_axi_bresp),
        .m_axi_bvalid    (tx_ddr_axi_bvalid),
        .m_axi_bready    (tx_ddr_axi_bready),
        .m_axi_araddr    (tx_ddr_axi_araddr),
        .m_axi_arlen     (tx_ddr_axi_arlen),
        .m_axi_arsize    (tx_ddr_axi_arsize),
        .m_axi_arburst   (tx_ddr_axi_arburst),
        .m_axi_arlock    (tx_ddr_axi_arlock),
        .m_axi_arcache   (tx_ddr_axi_arcache),
        .m_axi_arprot    (tx_ddr_axi_arprot),
        .m_axi_arqos     (tx_ddr_axi_arqos),
        .m_axi_arvalid   (tx_ddr_axi_arvalid),
        .m_axi_arready   (tx_ddr_axi_arready),
        .m_axi_rdata     (tx_ddr_axi_rdata),
        .m_axi_rresp     (tx_ddr_axi_rresp),
        .m_axi_rlast     (tx_ddr_axi_rlast),
        .m_axi_rvalid    (tx_ddr_axi_rvalid),
        .m_axi_rready    (tx_ddr_axi_rready)
    );

    m300_h2c_packet_splitter_128 u_m300_h2c_packet_splitter_128 (
        .clk                (bus_clk),
        .rst                (bus_rst),
        .s_axis_tdata       (tx_deepfifo_tdata),
        .s_axis_tkeep       (16'hffff),
        .s_axis_tlast       (1'b0),
        .s_axis_tvalid      (tx_deepfifo_tvalid && !h2c_sink_mode),
        .s_axis_tready      (tx_split_s_tready),
        .m_axis_tdata       (tx_split_tdata),
        .m_axis_tkeep       (tx_split_tkeep),
        .m_axis_tlast       (tx_split_tlast),
        .m_axis_tvalid      (tx_split_tvalid),
        .m_axis_tready      (iq_tx128_tready && !h2c_sink_mode)
    );

    assign iq_tx128_tdata = h2c_sink_mode ? 128'd0 : tx_split_tdata;
    assign iq_tx128_tkeep = h2c_sink_mode ? 16'd0 : tx_split_tkeep;
    assign iq_tx128_tlast = h2c_sink_mode ? 1'b0 : tx_split_tlast;
    assign iq_tx128_tvalid = h2c_sink_mode ? 1'b0 : tx_split_tvalid;
    assign tx_tready = flash_update_mode ? flash_axis_tready :
                       (h2c_sink_mode ? 1'b1 :
                        (user_lnk_up && !tx_deepfifo_fifo_rst &&
                         tx_deepfifo_tready));

endmodule

`default_nettype wire
