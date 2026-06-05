`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 2025/09/29 20:29:04
// Design Name: 
// Module Name: system_top
// Project Name: 
// Target Devices: 
// Tool Versions: 
// Description: 
// 
// Dependencies: 
// 
// Revision:
// Revision 0.01 - File Created
// Additional Comments:
// 
//////////////////////////////////////////////////////////////////////////////////


module system_top (
    input  wire [7:0]   pcie_7x_mgt_rxn,
    input  wire [7:0]   pcie_7x_mgt_rxp,
    output wire [7:0]   pcie_7x_mgt_txn,
    output wire [7:0]   pcie_7x_mgt_txp,
    input  wire [0:0]   pcie_ref_clk_n,
    input  wire [0:0]   pcie_ref_clk_p,
    input  wire         pcie_rst_n,
    // output  wire        pcie_clk_req,
    output wire         pcie_wake,

    output wire         qsfp0_modsell,
    output wire         qsfp0_resetl,
    output wire         qsfp0_lpmode,
    input  wire         qsfp0_modprsl,
    input  wire         qsfp0_intl,


   
    input   wire [0:3]  aurora_gty_rx_rxn,
    input   wire [0:3]  aurora_gty_rx_rxp,
    output  wire [0:3]  aurora_gty_tx_txn,
    output  wire [0:3]  aurora_gty_tx_txp,
    input   wire        aurora_ref_clk_n,
    input   wire        aurora_ref_clk_p,
    input   wire        sys_clk,

    input   wire        c0_sys_clk_n,
    input   wire        c0_sys_clk_p,
    output  wire [16:0] c0_ddr4_adr,
    output  wire [1:0]  c0_ddr4_ba,
    output  wire [0:0]  c0_ddr4_bg,
    output  wire [0:0]  c0_ddr4_ck_c,
    output  wire [0:0]  c0_ddr4_ck_t,
    output  wire [0:0]  c0_ddr4_cke,
    output  wire [0:0]  c0_ddr4_cs_n,
    output  wire        c0_ddr4_act_n,
    output  wire [0:0]  c0_ddr4_odt,
    output  wire        c0_ddr4_reset_n,
    inout   wire [71:0] c0_ddr4_dq,
    inout   wire [8:0]  c0_ddr4_dqs_c,
    inout   wire [8:0]  c0_ddr4_dqs_t,
    inout   wire [8:0]  c0_ddr4_dm_dbi_n

    );

    wire            aurora_init_clk;
    wire            aurora_pma_init;
    wire            aurora_reset_pb;
    wire            aurora_reset_done;
    wire [255:0]    aurora_rx_tdata;
    wire            aurora_rx_tvalid;
    wire            aurora_sys_reset;
    wire [255:0]    aurora_tx_tdata;
    wire            aurora_tx_tready;
    wire            aurora_tx_tvalid;
    wire            aurora_user_clk;
    wire            aurora_core_status_channel_up;
    wire            aurora_core_status_gt_pll_lock;
    wire            aurora_core_status_hard_err;
    wire [0:3]      aurora_core_status_lane_up;
    wire            aurora_core_status_pll_not_locked_out;
    wire            aurora_core_status_soft_err;
    wire [255:0]    aurora_rx_tdata_native;
    wire [31:0]     aurora_rx_frame_count;
    wire [31:0]     aurora_rx_beat_count;
    wire [31:0]     aurora_rx_bad_magic_count;
    wire [31:0]     aurora_rx_bad_length_count;
    wire [31:0]     aurora_rx_seq_jump_count;
    wire [31:0]     aurora_rx_short_frame_count;
    wire [63:0]     aurora_rx_last_header;
    wire [63:0]     aurora_rx_last_timestamp;
    wire [15:0]     aurora_rx_last_seq;
    wire [7:0]      aurora_rx_last_sid;
    wire [23:0]     aurora_rx_last_length;
    wire            aurora_rx_frame_active;
    wire            aurora_rx_frame_good;
    wire [15:0]     aurora_rx_bridge_fifo_wr_occupancy;
    wire [15:0]     aurora_rx_bridge_fifo_rd_occupancy;
    wire [31:0]     aurora_rx_bridge_frame_count;
    wire [31:0]     aurora_rx_bridge_beat_count;
    wire [31:0]     aurora_rx_bridge_bad_magic_count;
    wire [31:0]     aurora_rx_bridge_bad_length_count;
    wire [31:0]     aurora_rx_bridge_seq_jump_count;
    wire [31:0]     aurora_rx_bridge_overflow_count;
    wire [31:0]     aurora_rx_bridge_drop_frame_count;
    wire [31:0]     xdma_rx_bridge_frame_count;
    wire [31:0]     xdma_rx_bridge_beat_count;
    wire [31:0]     xdma_rx_bridge_bad_magic_count;
    wire [31:0]     xdma_rx_bridge_bad_length_count;
    wire [31:0]     xdma_rx_bridge_backpressure_count;
    wire [255:0]    bram_c2h_rx_tdata;
    wire [31:0]     bram_c2h_rx_tkeep;
    wire            bram_c2h_rx_tlast;
    wire            bram_c2h_rx_tready;
    wire            bram_c2h_rx_tvalid;
    wire [15:0]     bram_rx_fifo_wr_occupancy;
    wire [15:0]     bram_rx_fifo_rd_occupancy;
    wire [31:0]     bram_aurora_rx_frame_count;
    wire [31:0]     bram_aurora_rx_beat_count;
    wire [31:0]     bram_aurora_rx_bad_magic_count;
    wire [31:0]     bram_aurora_rx_bad_length_count;
    wire [31:0]     bram_aurora_rx_seq_jump_count;
    wire [31:0]     bram_aurora_rx_overflow_count;
    wire [31:0]     bram_aurora_rx_drop_frame_count;
    wire [31:0]     bram_xdma_rx_frame_count;
    wire [31:0]     bram_xdma_rx_beat_count;
    wire [31:0]     bram_xdma_rx_bad_magic_count;
    wire [31:0]     bram_xdma_rx_bad_length_count;
    wire [31:0]     bram_xdma_rx_backpressure_count;
    wire            rx_enable_aurora;
    

    wire            bus_clk;
    wire            bus_rst_n;
    wire [255:0]    c2h_rx_tdata;
    wire [31:0]     c2h_rx_tkeep;
    wire            c2h_rx_tlast;
    wire            c2h_rx_tready;
    wire            c2h_rx_tvalid;

    wire [255:0]    h2c_tx_tdata;
    wire [31:0]     h2c_tx_tkeep;
    wire            h2c_tx_tlast;
    wire            h2c_tx_tready;
    wire            h2c_tx_tvalid;

    wire [255:0]    ctrl_tdata;
    wire [31:0]     ctrl_tkeep;
    wire            ctrl_tlast;
    wire            ctrl_tready;
    wire            ctrl_tvalid;

    wire [255:0]    resp_tdata;
    wire [31:0]     resp_tkeep;
    wire            resp_tlast;
    wire            resp_tready;
    wire            resp_tvalid;

    wire            user_lnk_up;
    wire            rx_enable;
    wire            rx_restart;
    wire [23:0]     rx_packet_bytes;
    wire [7:0]      rx_sid;
    wire [63:0]     timestamp_counter;
    wire [511:0]    probe0;
    wire            aurora_rx_bridge_rst;
    wire            xdma_rx_bridge_rst;
    wire            ddr_ui_clk;
    wire            ddr_ui_clk_sync_rst;
    wire            ddr_init_calib_complete;
    wire            ddr_axi_aresetn;
    wire [3:0]      ddr_axi_awid;
    wire [31:0]     ddr_axi_awaddr;
    wire [7:0]      ddr_axi_awlen;
    wire [2:0]      ddr_axi_awsize;
    wire [1:0]      ddr_axi_awburst;
    wire [0:0]      ddr_axi_awlock;
    wire [3:0]      ddr_axi_awcache;
    wire [2:0]      ddr_axi_awprot;
    wire [3:0]      ddr_axi_awqos;
    wire            ddr_axi_awvalid;
    wire            ddr_axi_awready;
    wire [255:0]    ddr_axi_wdata;
    wire [31:0]     ddr_axi_wstrb;
    wire            ddr_axi_wlast;
    wire            ddr_axi_wvalid;
    wire            ddr_axi_wready;
    wire [3:0]      ddr_axi_bid;
    wire [1:0]      ddr_axi_bresp;
    wire            ddr_axi_bvalid;
    wire            ddr_axi_bready;
    wire [3:0]      ddr_axi_arid;
    wire [31:0]     ddr_axi_araddr;
    wire [7:0]      ddr_axi_arlen;
    wire [2:0]      ddr_axi_arsize;
    wire [1:0]      ddr_axi_arburst;
    wire [0:0]      ddr_axi_arlock;
    wire [3:0]      ddr_axi_arcache;
    wire [2:0]      ddr_axi_arprot;
    wire [3:0]      ddr_axi_arqos;
    wire            ddr_axi_arvalid;
    wire            ddr_axi_arready;
    wire [3:0]      ddr_axi_rid;
    wire [255:0]    ddr_axi_rdata;
    wire [1:0]      ddr_axi_rresp;
    wire            ddr_axi_rlast;
    wire            ddr_axi_rvalid;
    wire            ddr_axi_rready;

    reg  [31:0]     aurora_tx_counter = 32'd0;
    reg  [1:0]      rx_enable_aurora_sync = 2'b00;
    reg  [1:0]      rx_restart_aurora_sync = 2'b00;
    wire [255:0]    aurora_flow_tdata;
    wire            aurora_flow_tvalid;
    wire            aurora_flow_tready;
    wire            aurora_flow_pause;
    wire [31:0]     aurora_flow_frame_count;
    wire [255:0]    aurora_ctrl_tdata;
    wire            aurora_ctrl_tvalid;
    wire            aurora_ctrl_tready;
    wire [255:0]    aurora_data_tdata;
    wire            aurora_data_tvalid;
    wire            aurora_data_tready;
    wire [15:0]     h2c_tx_fifo_wr_occupancy;
    wire [15:0]     h2c_tx_fifo_rd_occupancy;
    wire [31:0]     h2c_xdma_tx_frame_count;
    wire [31:0]     h2c_xdma_tx_beat_count;
    wire [31:0]     h2c_xdma_tx_bad_magic_count;
    wire [31:0]     h2c_xdma_tx_bad_length_count;
    wire [31:0]     h2c_xdma_tx_bad_keep_count;
    wire [31:0]     h2c_xdma_tx_short_frame_count;
    wire [31:0]     h2c_xdma_tx_overflow_count;
    wire [31:0]     h2c_xdma_tx_drop_frame_count;
    wire [31:0]     h2c_aurora_tx_frame_count;
    wire [31:0]     h2c_aurora_tx_beat_count;
    wire [31:0]     h2c_aurora_tx_bad_magic_count;
    wire [31:0]     h2c_aurora_tx_bad_length_count;
    wire [31:0]     h2c_aurora_tx_backpressure_count;
    wire            h2c_tx_remote_pause;
    wire [15:0]     h2c_tx_remote_fifo_level;
    wire [15:0]     h2c_tx_remote_pause_high;
    wire [15:0]     h2c_tx_remote_resume_low;
    wire [31:0]     h2c_tx_flow_frame_count;
    wire [31:0]     h2c_tx_bad_flow_count;
    wire            h2c_tx_flow_seen;
    wire [31:0]     aurora_tx_arb_ctrl_grant_count;
    wire [31:0]     aurora_tx_arb_flow_grant_count;
    wire [31:0]     aurora_tx_arb_data_grant_count;

    // XDMA stream map used by the FNIC host software:
    //   H2C0 -> ctrl_* : host control commands into fnic_protocol_core_256
    //   C2H0 -> resp_* : local/T510 control responses back to host
    //   C2H1 -> rx_*   : RX IQ payload captured from T510 RFDC over Aurora
    //   H2C1 -> tx_*   : optional host TX payload forwarded to T510
    assign pcie_wake = 1'b1;
    assign aurora_init_clk = sys_clk;
    assign aurora_rx_tdata_native   = aurora_rx_tdata;
    assign rx_enable_aurora = rx_enable_aurora_sync[1];
    assign aurora_rx_bridge_rst = aurora_sys_reset || !rx_enable_aurora ||
                                  rx_restart_aurora_sync[1];
    assign xdma_rx_bridge_rst = ~bus_rst_n || !rx_enable || rx_restart;
    assign c2h_rx_tdata = bram_c2h_rx_tdata;
    assign c2h_rx_tkeep = bram_c2h_rx_tkeep;
    assign c2h_rx_tlast = bram_c2h_rx_tlast;
    assign c2h_rx_tvalid = bram_c2h_rx_tvalid;
    assign bram_c2h_rx_tready = c2h_rx_tready;
    assign aurora_rx_bridge_fifo_wr_occupancy = bram_rx_fifo_wr_occupancy;
    assign aurora_rx_bridge_fifo_rd_occupancy = bram_rx_fifo_rd_occupancy;
    assign aurora_rx_bridge_frame_count = bram_aurora_rx_frame_count;
    assign aurora_rx_bridge_beat_count = bram_aurora_rx_beat_count;
    assign aurora_rx_bridge_bad_magic_count = bram_aurora_rx_bad_magic_count;
    assign aurora_rx_bridge_bad_length_count = bram_aurora_rx_bad_length_count;
    assign aurora_rx_bridge_seq_jump_count = bram_aurora_rx_seq_jump_count;
    assign aurora_rx_bridge_overflow_count = bram_aurora_rx_overflow_count;
    assign aurora_rx_bridge_drop_frame_count = bram_aurora_rx_drop_frame_count;
    assign xdma_rx_bridge_frame_count = bram_xdma_rx_frame_count;
    assign xdma_rx_bridge_beat_count = bram_xdma_rx_beat_count;
    assign xdma_rx_bridge_bad_magic_count = bram_xdma_rx_bad_magic_count;
    assign xdma_rx_bridge_bad_length_count = bram_xdma_rx_bad_length_count;
    assign xdma_rx_bridge_backpressure_count = bram_xdma_rx_backpressure_count;
    assign ddr_axi_awid = 4'd0;
    assign ddr_axi_awaddr = 32'd0;
    assign ddr_axi_awlen = 8'd0;
    assign ddr_axi_awsize = 3'd5;
    assign ddr_axi_awburst = 2'b01;
    assign ddr_axi_awlock = 1'b0;
    assign ddr_axi_awcache = 4'b0011;
    assign ddr_axi_awprot = 3'b000;
    assign ddr_axi_awqos = 4'd0;
    assign ddr_axi_awvalid = 1'b0;
    assign ddr_axi_wdata = 256'd0;
    assign ddr_axi_wstrb = 32'd0;
    assign ddr_axi_wlast = 1'b0;
    assign ddr_axi_wvalid = 1'b0;
    assign ddr_axi_bready = 1'b1;
    assign ddr_axi_arid = 4'd0;
    assign ddr_axi_araddr = 32'd0;
    assign ddr_axi_arlen = 8'd0;
    assign ddr_axi_arsize = 3'd5;
    assign ddr_axi_arburst = 2'b01;
    assign ddr_axi_arlock = 1'b0;
    assign ddr_axi_arcache = 4'b0011;
    assign ddr_axi_arprot = 3'b000;
    assign ddr_axi_arqos = 4'd0;
    assign ddr_axi_arvalid = 1'b0;
    assign ddr_axi_rready = 1'b1;


    assign qsfp0_modsell = 1'b0;
    assign qsfp0_resetl  = ~aurora_reset_pb;
    assign qsfp0_lpmode  = 1'b0;

    // Probe order mirrors the bring-up checklist: link/reset state first,
    // then control/response, RX IQ to XDMA, flow-control, and H2C TX path.
    assign probe0 = {
        ddr_ui_clk_sync_rst,
        ddr_init_calib_complete,
        18'd0,
        aurora_reset_done,
        aurora_pma_init,
        aurora_reset_pb,
        aurora_tx_tvalid,
        aurora_tx_tready,
        aurora_rx_tvalid,
        aurora_sys_reset,
        aurora_core_status_channel_up,
        aurora_core_status_gt_pll_lock,
        aurora_core_status_hard_err,
        aurora_core_status_lane_up,
        aurora_core_status_pll_not_locked_out,
        aurora_core_status_soft_err,
        pcie_rst_n,
        bus_rst_n,
        user_lnk_up,
        rx_enable,
        rx_enable_aurora,
        rx_restart,
        aurora_flow_pause,
        aurora_ctrl_tvalid,
        aurora_ctrl_tready,
        aurora_flow_tvalid,
        ctrl_tvalid,
        ctrl_tready,
        ctrl_tlast,
        resp_tvalid,
        resp_tready,
        resp_tlast,
        c2h_rx_tvalid,
        c2h_rx_tready,
        c2h_rx_tlast,
        c2h_rx_tkeep,
        aurora_rx_last_header,
        aurora_rx_last_length,
        aurora_rx_last_seq,
        aurora_rx_last_sid,
        aurora_rx_bridge_fifo_wr_occupancy,
        aurora_flow_frame_count,
        aurora_rx_bridge_overflow_count,
        aurora_rx_bridge_drop_frame_count,
        xdma_rx_bridge_backpressure_count,
        bram_aurora_rx_frame_count,
        bram_xdma_rx_frame_count,
        bram_aurora_rx_beat_count,
        bram_xdma_rx_beat_count,
        bram_aurora_rx_bad_magic_count[14:0],
        bram_xdma_rx_bad_magic_count[15:0],
        aurora_flow_tready,
        aurora_data_tvalid,
        aurora_data_tready,
        h2c_tx_tvalid,
        h2c_tx_tready,
        h2c_tx_tlast,
        h2c_tx_remote_pause,
        h2c_tx_flow_seen,
        h2c_tx_bad_flow_count[0],
        h2c_tx_remote_fifo_level[0]
    };

    always @(posedge aurora_user_clk) begin
        if (aurora_sys_reset || !aurora_core_status_channel_up) begin
            rx_enable_aurora_sync <= 2'b00;
            rx_restart_aurora_sync <= 2'b00;
        end else begin
            rx_enable_aurora_sync <= {rx_enable_aurora_sync[0], rx_enable};
            rx_restart_aurora_sync <= {rx_restart_aurora_sync[0], rx_restart};
        end
    end

    always @(posedge aurora_user_clk) begin
        if (aurora_sys_reset || !aurora_core_status_channel_up) begin
            aurora_tx_counter  <= 32'd0;
        end else begin
            if (aurora_tx_tvalid && aurora_tx_tready) begin
                aurora_tx_counter <= aurora_tx_counter + 1'b1;
            end
        end
    end

    // FNIC measures the C2H1 RX FIFO level and sends 0x5605 frames back to
    // T510.  T510 pauses its RFDC packetizer when the remote side reports
    // insufficient headroom.
    fnic_aurora_flow_ctrl_tx_256 #(
        .PAUSE_HIGH_WATERMARK (16'd3072),
        .RESUME_LOW_WATERMARK (16'd1024),
        .PERIOD_CYCLES        (32'd1024),
        .FIFO_DEPTH_BEATS     (32'd8192),
        .FIFO_GUARD_BEATS     (32'd16),
        .PAUSE_MARGIN_BEATS   (32'd512)
    ) u_fnic_aurora_flow_ctrl_tx (
        .clk              ( aurora_user_clk                       ),
        .rst              ( aurora_sys_reset ||
                            !aurora_core_status_channel_up        ),
        .enable           ( rx_enable_aurora                      ),
        .fifo_wr_level    ( bram_rx_fifo_wr_occupancy             ),
        .packet_bytes     ( rx_packet_bytes                       ),
        .link_up          ( aurora_core_status_channel_up          ),
        .m_axis_tdata     ( aurora_flow_tdata                     ),
        .m_axis_tvalid    ( aurora_flow_tvalid                    ),
        .m_axis_tready    ( aurora_flow_tready                    ),
        .flow_pause       ( aurora_flow_pause                     ),
        .flow_frame_count ( aurora_flow_frame_count               )
    );

    // H2C1 path: host TX stream is deframed in the XDMA clock domain,
    // crosses to Aurora user clock, then is rebuilt as 0x5604 frames.
    fnic_xdma_tx_to_aurora_bridge_256 #(
        .FIFO_ADDR_WIDTH(13)
    ) u_fnic_xdma_tx_to_aurora_bridge (
        .xdma_clk                       ( bus_clk                              ),
        .xdma_rst                       ( ~bus_rst_n || !user_lnk_up          ),
        .xdma_enable                    ( user_lnk_up                         ),
        .s_axis_tdata                   ( h2c_tx_tdata                        ),
        .s_axis_tkeep                   ( h2c_tx_tkeep                        ),
        .s_axis_tlast                   ( h2c_tx_tlast                        ),
        .s_axis_tvalid                  ( h2c_tx_tvalid                       ),
        .s_axis_tready                  ( h2c_tx_tready                       ),
        .aurora_clk                     ( aurora_user_clk                     ),
        .aurora_rst                     ( aurora_sys_reset ||
                                          !aurora_core_status_channel_up       ),
        .aurora_enable                  ( aurora_core_status_channel_up        ),
        .aurora_channel_up              ( aurora_core_status_channel_up        ),
        .remote_pause                   ( h2c_tx_remote_pause                  ),
        .m_axis_tdata                   ( aurora_data_tdata                   ),
        .m_axis_tvalid                  ( aurora_data_tvalid                  ),
        .m_axis_tready                  ( aurora_data_tready                  ),
        .fifo_wr_occupancy              ( h2c_tx_fifo_wr_occupancy            ),
        .fifo_rd_occupancy              ( h2c_tx_fifo_rd_occupancy            ),
        .xdma_tx_frame_count            ( h2c_xdma_tx_frame_count             ),
        .xdma_tx_beat_count             ( h2c_xdma_tx_beat_count              ),
        .xdma_tx_bad_magic_count        ( h2c_xdma_tx_bad_magic_count         ),
        .xdma_tx_bad_length_count       ( h2c_xdma_tx_bad_length_count        ),
        .xdma_tx_bad_keep_count         ( h2c_xdma_tx_bad_keep_count          ),
        .xdma_tx_short_frame_count      ( h2c_xdma_tx_short_frame_count       ),
        .xdma_tx_overflow_count         ( h2c_xdma_tx_overflow_count          ),
        .xdma_tx_drop_frame_count       ( h2c_xdma_tx_drop_frame_count        ),
        .aurora_tx_frame_count          ( h2c_aurora_tx_frame_count           ),
        .aurora_tx_beat_count           ( h2c_aurora_tx_beat_count            ),
        .aurora_tx_bad_magic_count      ( h2c_aurora_tx_bad_magic_count       ),
        .aurora_tx_bad_length_count     ( h2c_aurora_tx_bad_length_count      ),
        .aurora_tx_backpressure_count   ( h2c_aurora_tx_backpressure_count    )
    );

    // T510 sends 0x5605 flow-control frames for the host-to-DAC TX path.
    // When asserted, FNIC stops draining H2C1 packets into Aurora until the
    // remote DAC playback FIFO has recovered below its resume watermark.
    fnic_aurora_flow_ctrl_rx_256 #(
        .TIMEOUT_CYCLES(32'd1000000)
    ) u_fnic_h2c_tx_flow_ctrl_rx (
        .clk              ( aurora_user_clk                     ),
        .rst              ( aurora_sys_reset ||
                            !aurora_core_status_channel_up      ),
        .enable           ( aurora_core_status_channel_up        ),
        .s_axis_tdata     ( aurora_rx_tdata_native              ),
        .s_axis_tvalid    ( aurora_rx_tvalid                    ),
        .remote_pause     ( h2c_tx_remote_pause                 ),
        .remote_fifo_level( h2c_tx_remote_fifo_level            ),
        .remote_pause_high( h2c_tx_remote_pause_high            ),
        .remote_resume_low( h2c_tx_remote_resume_low            ),
        .flow_frame_count ( h2c_tx_flow_frame_count             ),
        .bad_flow_count   ( h2c_tx_bad_flow_count               ),
        .flow_seen        ( h2c_tx_flow_seen                    )
    );

    // Aurora TX priority on FNIC:
    //   1. SDR control frames (0x5601) must not wait behind long data bursts
    //   2. flow-control frames (0x5605) protect the C2H1 RX FIFO
    //   3. H2C1 data frames (0x5604), held until each packet is complete
    fnic_aurora_tx_arbiter_256 u_fnic_aurora_tx_arbiter (
        .clk                ( aurora_user_clk                     ),
        .rst                ( aurora_sys_reset ||
                              !aurora_core_status_channel_up      ),
        .enable             ( aurora_core_status_channel_up        ),
        .ctrl_tdata         ( aurora_ctrl_tdata                   ),
        .ctrl_tvalid        ( aurora_ctrl_tvalid                  ),
        .ctrl_tready        ( aurora_ctrl_tready                  ),
        .flow_tdata         ( aurora_flow_tdata                   ),
        .flow_tvalid        ( aurora_flow_tvalid                  ),
        .flow_tready        ( aurora_flow_tready                  ),
        .data_tdata         ( aurora_data_tdata                   ),
        .data_tvalid        ( aurora_data_tvalid                  ),
        .data_tready        ( aurora_data_tready                  ),
        .m_axis_tdata       ( aurora_tx_tdata                     ),
        .m_axis_tvalid      ( aurora_tx_tvalid                    ),
        .m_axis_tready      ( aurora_tx_tready                    ),
        .ctrl_grant_count   ( aurora_tx_arb_ctrl_grant_count      ),
        .flow_grant_count   ( aurora_tx_arb_flow_grant_count      ),
        .data_grant_count   ( aurora_tx_arb_data_grant_count      )
    );

    fnic_aurora_reset_ctrl #(
        .STARTUP_RESET_CYCLES(1000000)
    ) u_fnic_aurora_reset_ctrl (
        .clk            ( aurora_init_clk    ),
        .rst            ( ~bus_rst_n         ),
        .soft_reset_req ( 1'b0               ),
        .pma_init       ( aurora_pma_init    ),
        .reset_pb       ( aurora_reset_pb    ),
        .reset_done     ( aurora_reset_done  )
    );

    // Passive checker for everything received from T510.  It keeps broad
    // link health counters; the dedicated bridges below consume only their
    // own magic types.
    fnic_aurora_rx_frame_check_256 u_fnic_aurora_rx_frame_check (
        .clk               ( aurora_user_clk                 ),
        .rst               ( aurora_sys_reset ||
                             !aurora_core_status_channel_up  ),
        .enable            ( aurora_core_status_channel_up    ),
        .s_axis_tdata      ( aurora_rx_tdata_native           ),
        .s_axis_tvalid     ( aurora_rx_tvalid                 ),
        .frame_count       ( aurora_rx_frame_count            ),
        .beat_count        ( aurora_rx_beat_count             ),
        .bad_magic_count   ( aurora_rx_bad_magic_count        ),
        .bad_length_count  ( aurora_rx_bad_length_count       ),
        .seq_jump_count    ( aurora_rx_seq_jump_count         ),
        .short_frame_count ( aurora_rx_short_frame_count      ),
        .last_header       ( aurora_rx_last_header            ),
        .last_timestamp    ( aurora_rx_last_timestamp         ),
        .last_seq          ( aurora_rx_last_seq               ),
        .last_sid          ( aurora_rx_last_sid               ),
        .last_length       ( aurora_rx_last_length            ),
        .frame_active      ( aurora_rx_frame_active           ),
        .frame_good        ( aurora_rx_frame_good             )
    );

    // H2C0/C2H0 control plane.  Local register commands are answered here;
    // SDR/T510 commands are wrapped into Aurora 0x5601 frames and wait for
    // matching 0x5602 responses from T510.
    fnic_protocol_core_256 u_fnic_protocol_core (
        .clk               ( bus_clk           ),
        .rst               ( ~bus_rst_n        ),
        .ctrl_tdata        ( ctrl_tdata        ),
        .ctrl_tkeep        ( ctrl_tkeep        ),
        .ctrl_tlast        ( ctrl_tlast        ),
        .ctrl_tready       ( ctrl_tready       ),
        .ctrl_tvalid       ( ctrl_tvalid       ),
        .resp_tdata        ( resp_tdata        ),
        .resp_tkeep        ( resp_tkeep        ),
        .resp_tlast        ( resp_tlast        ),
        .resp_tready       ( resp_tready       ),
        .resp_tvalid       ( resp_tvalid       ),
        .rx_enable         ( rx_enable         ),
        .rx_restart        ( rx_restart        ),
        .rx_packet_bytes   ( rx_packet_bytes   ),
        .rx_sid            ( rx_sid            ),
        .timestamp_counter ( timestamp_counter ),
        .aurora_status     ( {16'd0,
                              aurora_core_status_lane_up,
                              8'd0,
                              aurora_core_status_soft_err,
                              aurora_core_status_hard_err,
                              aurora_core_status_gt_pll_lock,
                              aurora_core_status_channel_up} ),
        .xdma_status       ( {30'd0,
                              c2h_rx_tready,
                              user_lnk_up} ),
        .rx_fifo_wr_level  ( aurora_rx_bridge_fifo_wr_occupancy ),
        .rx_fifo_rd_level  ( aurora_rx_bridge_fifo_rd_occupancy ),
        .aurora_rx_frames  ( aurora_rx_bridge_frame_count ),
        .aurora_rx_drops   ( aurora_rx_bridge_drop_frame_count ),
        .aurora_rx_overflows( aurora_rx_bridge_overflow_count ),
        .aurora_rx_seq_jumps( aurora_rx_bridge_seq_jump_count ),
        .xdma_rx_frames    ( xdma_rx_bridge_frame_count ),
        .xdma_rx_backpressure( xdma_rx_bridge_backpressure_count ),
        .aurora_clk        ( aurora_user_clk ),
        .aurora_rst        ( aurora_sys_reset ||
                             !aurora_core_status_channel_up ),
        .aurora_channel_up ( aurora_core_status_channel_up ),
        .aurora_ctrl_tdata ( aurora_ctrl_tdata ),
        .aurora_ctrl_tvalid( aurora_ctrl_tvalid ),
        .aurora_ctrl_tready( aurora_ctrl_tready ),
        .aurora_resp_tdata ( aurora_rx_tdata_native ),
        .aurora_resp_tvalid( aurora_rx_tvalid )
    );

    // C2H1 RX IQ path.  Only 0x5603 frames are accepted from Aurora; they
    // cross from Aurora user clock to XDMA bus clock and are then framed for
    // the host RX device.
    fnic_aurora_rx_to_xdma_bridge_256 #(
        .FIFO_ADDR_WIDTH(13)
    ) u_fnic_aurora_rx_to_xdma_bridge (
        .aurora_clk                 ( aurora_user_clk                         ),
        .aurora_rst                 ( aurora_rx_bridge_rst                    ),
        .aurora_enable              ( rx_enable_aurora                        ),
        .aurora_channel_up          ( aurora_core_status_channel_up           ),
        .aurora_rx_tdata            ( aurora_rx_tdata_native                  ),
        .aurora_rx_tvalid           ( aurora_rx_tvalid                        ),
        .xdma_clk                   ( bus_clk                                 ),
        .xdma_rst                   ( xdma_rx_bridge_rst                      ),
        .xdma_enable                ( rx_enable && user_lnk_up                ),
        .m_axis_tdata               ( bram_c2h_rx_tdata                       ),
        .m_axis_tkeep               ( bram_c2h_rx_tkeep                       ),
        .m_axis_tlast               ( bram_c2h_rx_tlast                       ),
        .m_axis_tvalid              ( bram_c2h_rx_tvalid                      ),
        .m_axis_tready              ( bram_c2h_rx_tready                      ),
        .fifo_wr_occupancy          ( bram_rx_fifo_wr_occupancy               ),
        .fifo_rd_occupancy          ( bram_rx_fifo_rd_occupancy               ),
        .aurora_rx_frame_count      ( bram_aurora_rx_frame_count              ),
        .aurora_rx_beat_count       ( bram_aurora_rx_beat_count               ),
        .aurora_rx_bad_magic_count  ( bram_aurora_rx_bad_magic_count          ),
        .aurora_rx_bad_length_count ( bram_aurora_rx_bad_length_count         ),
        .aurora_rx_seq_jump_count   ( bram_aurora_rx_seq_jump_count           ),
        .aurora_rx_overflow_count   ( bram_aurora_rx_overflow_count           ),
        .aurora_rx_drop_frame_count ( bram_aurora_rx_drop_frame_count         ),
        .xdma_rx_frame_count        ( bram_xdma_rx_frame_count                ),
        .xdma_rx_beat_count         ( bram_xdma_rx_beat_count                 ),
        .xdma_rx_bad_magic_count    ( bram_xdma_rx_bad_magic_count            ),
        .xdma_rx_bad_length_count   ( bram_xdma_rx_bad_length_count           ),
        .xdma_rx_backpressure_count ( bram_xdma_rx_backpressure_count         )
    );

    // The block design owns XDMA, Aurora, DDR4, and clock/reset generation.
    // This top-level file wires user AXIS interfaces to protocol modules and
    // currently leaves DDR AXI idle.
    design_1_wrapper  design_1_wrapper_inst (
        .aurora_core_status_channel_up(aurora_core_status_channel_up),
        .aurora_core_status_gt_pll_lock(aurora_core_status_gt_pll_lock),
        .aurora_core_status_hard_err(aurora_core_status_hard_err),
        .aurora_core_status_lane_up(aurora_core_status_lane_up),
        .aurora_core_status_pll_not_locked_out(aurora_core_status_pll_not_locked_out),
        .aurora_core_status_soft_err(aurora_core_status_soft_err),
        .aurora_gty_rx_rxn(aurora_gty_rx_rxn),
        .aurora_gty_rx_rxp(aurora_gty_rx_rxp),
        .aurora_gty_tx_txn(aurora_gty_tx_txn),
        .aurora_gty_tx_txp(aurora_gty_tx_txp),
        .aurora_init_clk(aurora_init_clk),
        .aurora_pma_init(aurora_pma_init),
        .aurora_ref_clk_n(aurora_ref_clk_n),
        .aurora_ref_clk_p(aurora_ref_clk_p),
        .aurora_reset_pb(aurora_reset_pb),
        .aurora_rx_tdata(aurora_rx_tdata),
        .aurora_rx_tvalid(aurora_rx_tvalid),
        .aurora_sys_reset(aurora_sys_reset),
        .aurora_tx_tdata(aurora_tx_tdata),
        .aurora_tx_tready(aurora_tx_tready),
        .aurora_tx_tvalid(aurora_tx_tvalid),
        .aurora_user_clk(aurora_user_clk),
        .ctrl_tdata(ctrl_tdata),
        .ctrl_tkeep(ctrl_tkeep),
        .ctrl_tlast(ctrl_tlast),
        .ctrl_tready(ctrl_tready),
        .ctrl_tvalid(ctrl_tvalid),
        .c0_ddr4_act_n(c0_ddr4_act_n),
        .c0_ddr4_adr(c0_ddr4_adr),
        .c0_ddr4_ba(c0_ddr4_ba),
        .c0_ddr4_bg(c0_ddr4_bg),
        .c0_ddr4_ck_c(c0_ddr4_ck_c),
        .c0_ddr4_ck_t(c0_ddr4_ck_t),
        .c0_ddr4_cke(c0_ddr4_cke),
        .c0_ddr4_cs_n(c0_ddr4_cs_n),
        .c0_ddr4_dm_n(c0_ddr4_dm_dbi_n),
        .c0_ddr4_dq(c0_ddr4_dq),
        .c0_ddr4_dqs_c(c0_ddr4_dqs_c),
        .c0_ddr4_dqs_t(c0_ddr4_dqs_t),
        .c0_ddr4_odt(c0_ddr4_odt),
        .c0_ddr4_reset_n(c0_ddr4_reset_n),
        .c0_sys_clk_clk_n(c0_sys_clk_n),
        .c0_sys_clk_clk_p(c0_sys_clk_p),
        .ddr_axi_araddr(ddr_axi_araddr),
        .ddr_axi_arburst(ddr_axi_arburst),
        .ddr_axi_arcache(ddr_axi_arcache),
        .ddr_axi_aresetn(ddr_axi_aresetn),
        .ddr_axi_arid(ddr_axi_arid),
        .ddr_axi_arlen(ddr_axi_arlen),
        .ddr_axi_arlock(ddr_axi_arlock),
        .ddr_axi_arprot(ddr_axi_arprot),
        .ddr_axi_arqos(ddr_axi_arqos),
        .ddr_axi_arready(ddr_axi_arready),
        .ddr_axi_arsize(ddr_axi_arsize),
        .ddr_axi_arvalid(ddr_axi_arvalid),
        .ddr_axi_awaddr(ddr_axi_awaddr),
        .ddr_axi_awburst(ddr_axi_awburst),
        .ddr_axi_awcache(ddr_axi_awcache),
        .ddr_axi_awid(ddr_axi_awid),
        .ddr_axi_awlen(ddr_axi_awlen),
        .ddr_axi_awlock(ddr_axi_awlock),
        .ddr_axi_awprot(ddr_axi_awprot),
        .ddr_axi_awqos(ddr_axi_awqos),
        .ddr_axi_awready(ddr_axi_awready),
        .ddr_axi_awsize(ddr_axi_awsize),
        .ddr_axi_awvalid(ddr_axi_awvalid),
        .ddr_axi_bid(ddr_axi_bid),
        .ddr_axi_bready(ddr_axi_bready),
        .ddr_axi_bresp(ddr_axi_bresp),
        .ddr_axi_bvalid(ddr_axi_bvalid),
        .ddr_axi_rdata(ddr_axi_rdata),
        .ddr_axi_rid(ddr_axi_rid),
        .ddr_axi_rlast(ddr_axi_rlast),
        .ddr_axi_rready(ddr_axi_rready),
        .ddr_axi_rresp(ddr_axi_rresp),
        .ddr_axi_rvalid(ddr_axi_rvalid),
        .ddr_axi_wdata(ddr_axi_wdata),
        .ddr_axi_wlast(ddr_axi_wlast),
        .ddr_axi_wready(ddr_axi_wready),
        .ddr_axi_wstrb(ddr_axi_wstrb),
        .ddr_axi_wvalid(ddr_axi_wvalid),
        .ddr_init_calib_complete(ddr_init_calib_complete),
        .ddr_ui_clk(ddr_ui_clk),
        .ddr_ui_clk_sync_rst(ddr_ui_clk_sync_rst),
        .pcie_7x_mgt_rtl_0_rxn(pcie_7x_mgt_rxn),
        .pcie_7x_mgt_rtl_0_rxp(pcie_7x_mgt_rxp),
        .pcie_7x_mgt_rtl_0_txn(pcie_7x_mgt_txn),
        .pcie_7x_mgt_rtl_0_txp(pcie_7x_mgt_txp),
        .pcie_ref_clk_clk_n(pcie_ref_clk_n),
        .pcie_ref_clk_clk_p(pcie_ref_clk_p),
        .pcie_rst_n(pcie_rst_n),
        .resp_tdata(resp_tdata),
        .resp_tkeep(resp_tkeep),
        .resp_tlast(resp_tlast),
        .resp_tready(resp_tready),
        .resp_tvalid(resp_tvalid),
        .rx_tdata(c2h_rx_tdata),
        .rx_tkeep(c2h_rx_tkeep),
        .rx_tlast(c2h_rx_tlast),
        .rx_tready(c2h_rx_tready),
        .rx_tvalid(c2h_rx_tvalid),
        .tx_tdata(h2c_tx_tdata),
        .tx_tkeep(h2c_tx_tkeep),
        .tx_tlast(h2c_tx_tlast),
        .tx_tready(h2c_tx_tready),
        .tx_tvalid(h2c_tx_tvalid),
        .user_lnk_up(user_lnk_up),
        .xdma_bus_clk(bus_clk),
        .xdma_bus_rst_n(bus_rst_n)
    );


    ila_0 u_ila_top (
        .clk(bus_clk), // input wire clk


        .probe0(probe0) // input wire [511:0] probe0
    );


endmodule
