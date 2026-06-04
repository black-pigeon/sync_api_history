`timescale 1ns / 1ps
`default_nettype none

module t510_fnic_aurora_bringup_top (
  input  wire       user_clk,

  input  wire       adc_clk_clk_n,
  input  wire       adc_clk_clk_p,
  input  wire       dac_clk_clk_n,
  input  wire       dac_clk_clk_p,
  input  wire       sysref_in_diff_n,
  input  wire       sysref_in_diff_p,
  input  wire       rfdc_user_clk_n,
  input  wire       rfdc_user_clk_p,
  input  wire       pl_sysref_in_n,
  input  wire       pl_sysref_in_p,
  output wire       sysref_req,
  input  wire       rx_ch0_v_n,
  input  wire       rx_ch0_v_p,
  input  wire       rx_ch1_v_n,
  input  wire       rx_ch1_v_p,
  output wire       tx_ch0_v_n,
  output wire       tx_ch0_v_p,
  output wire       tx_ch1_v_n,
  output wire       tx_ch1_v_p,

  input  wire       refclk_p,
  input  wire       refclk_n,
  input  wire [0:3] rx_p,
  input  wire [0:3] rx_n,
  output wire [0:3] tx_p,
  output wire [0:3] tx_n,

  input  wire       qsfp0_modprs_n,
  output wire       qsfp0_reset_n,
  output wire       qsfp0_lpmode_n,

  output wire       qsfp_link_up,
  output wire       qsfp_activity
);

  wire        aurora_pma_init;
  wire        aurora_reset_pb;
  wire        aurora_reset_done;
  wire        aurora_channel_up;
  wire        aurora_gt_pll_lock;
  wire        aurora_hard_err;
  wire [0:3]  aurora_lane_up;
  wire        aurora_pll_not_locked;
  wire        aurora_soft_err;
  wire        aurora_sys_reset;
  wire        aurora_user_clk;
  wire        ps_pl_clk100;
  wire        ps_pl_clk40;
  wire        ps_pl_clk200;
  wire        ps_pl_resetn0;
  wire [94:0] ps_gpio_o;
  wire [94:0] ps_gpio_t;
  wire        pl_sysref;
  wire        rfdc_user_clk_ibuf;
  wire        rfdc_user_clk;
  reg         pl_sysref_r = 1'b0;
  reg         pl_sysref_r1 = 1'b0;
  wire [15:0] rfdc_m_adc_i0_tdata;
  wire        rfdc_m_adc_i0_tvalid;
  wire [15:0] rfdc_m_adc_q0_tdata;
  wire        rfdc_m_adc_q0_tvalid;
  wire [15:0] rfdc_m_adc_i1_tdata;
  wire        rfdc_m_adc_i1_tvalid;
  wire [15:0] rfdc_m_adc_q1_tdata;
  wire        rfdc_m_adc_q1_tvalid;
  wire        rfdc_s_dac_ch0_tready;
  wire        rfdc_s_dac_ch1_tready;

  wire [255:0] aurora_rx_tdata;
  wire         aurora_rx_tvalid;
  wire [255:0] aurora_tx_tdata;
  wire         aurora_tx_tready;
  wire         aurora_tx_tvalid;

  wire [255:0] tx_iq_tdata;
  wire         tx_iq_tvalid;
  wire         tx_iq_tready;
  wire [255:0] tx_test_tdata;
  wire         tx_test_tvalid;
  wire         tx_test_tready;
  wire         tx_select_iq;
  wire         rfdc_m_adc_i0_tready;
  wire         rfdc_m_adc_q0_tready;
  wire [15:0]  tx_iq_packet_seq;
  wire [31:0]  tx_iq_packet_count;
  wire [31:0]  tx_iq_beat_count;
  wire [63:0]  tx_iq_sample_count;
  wire [15:0]  tx_iq_fifo_wr_occupancy;
  wire [15:0]  tx_iq_fifo_rd_occupancy;
  wire [15:0]  tx_test_packet_seq;
  wire [31:0]  tx_test_packet_count;
  wire [31:0]  tx_test_beat_count;
  wire         rx_flow_pause;
  wire [15:0]  rx_flow_fifo_level;
  wire [15:0]  rx_flow_pause_high;
  wire [15:0]  rx_flow_resume_low;
  wire [31:0]  rx_flow_frame_count;
  wire [31:0]  rx_flow_bad_count;
  wire         rx_flow_seen;
  wire [31:0]  tx_sink_frame_count;
  wire [31:0]  tx_sink_beat_count;
  wire [31:0]  tx_sink_bad_magic_count;
  wire [31:0]  tx_sink_bad_length_count;
  wire [31:0]  tx_sink_seq_jump_count;
  wire [31:0]  tx_sink_payload_error_count;
  wire [63:0]  tx_sink_last_header;
  wire [63:0]  tx_sink_last_timestamp;
  wire [15:0]  tx_sink_last_seq;
  wire [7:0]   tx_sink_last_sid;
  wire [23:0]  tx_sink_last_length;
  wire         tx_sink_frame_active;
  reg  [31:0]  rx_valid_counter = 32'd0;
  wire         init_clk;

  assign init_clk = user_clk;

  IBUFDS pl_sysref_i (
    .I (pl_sysref_in_p),
    .IB(pl_sysref_in_n),
    .O (pl_sysref)
  );

  IBUFDS rfdc_user_clk_i (
    .I (rfdc_user_clk_p),
    .IB(rfdc_user_clk_n),
    .O (rfdc_user_clk_ibuf)
  );

  BUFG rfdc_user_clk_bufg_i (
    .I(rfdc_user_clk_ibuf),
    .O(rfdc_user_clk)
  );

  assign qsfp0_reset_n  = aurora_reset_done;
  assign qsfp0_lpmode_n = 1'b0;

  assign qsfp_link_up  = aurora_channel_up;
  assign qsfp_activity = rx_valid_counter[23];
  assign tx_select_iq = 1'b1;
  assign sysref_req = ps_gpio_o[0];

  always @(posedge aurora_user_clk) begin
    if (aurora_sys_reset || !aurora_channel_up) begin
      rx_valid_counter <= 32'd0;
    end else if (aurora_rx_tvalid) begin
      rx_valid_counter <= rx_valid_counter + 1'b1;
    end
  end

  always @(posedge rfdc_user_clk) begin
    pl_sysref_r <= pl_sysref;
    pl_sysref_r1 <= pl_sysref_r;
  end

  t510_fnic_aurora_reset_ctrl #(
    .STARTUP_RESET_CYCLES(1000000)
  ) aurora_reset_ctrl_i (
    .clk            (init_clk),
    .rst            (1'b0),
    .soft_reset_req (1'b0),
    .pma_init       (aurora_pma_init),
    .reset_pb       (aurora_reset_pb),
    .reset_done     (aurora_reset_done)
  );

  t510_fnic_rfdc_iq_packetizer_256 #(
    .PACKET_BYTES(24'd8192),
    .SID(8'd0),
    .PACK_Q_HIGH(1)
  ) rfdc_iq_packetizer_i (
    .s_clk            (rfdc_user_clk),
    .s_rst            (!ps_pl_resetn0),
    .s_i_tdata        (rfdc_m_adc_i0_tdata),
    .s_i_tvalid       (rfdc_m_adc_i0_tvalid),
    .s_i_tready       (rfdc_m_adc_i0_tready),
    .s_q_tdata        (rfdc_m_adc_q0_tdata),
    .s_q_tvalid       (rfdc_m_adc_q0_tvalid),
    .s_q_tready       (rfdc_m_adc_q0_tready),
    .m_clk            (aurora_user_clk),
    .m_rst            (aurora_sys_reset),
    .enable           (aurora_channel_up),
    .pause            (rx_flow_pause),
    .m_axis_tdata     (tx_iq_tdata),
    .m_axis_tvalid    (tx_iq_tvalid),
    .m_axis_tready    (tx_iq_tready),
    .packet_seq       (tx_iq_packet_seq),
    .packet_count     (tx_iq_packet_count),
    .beat_count       (tx_iq_beat_count),
    .sample_count     (tx_iq_sample_count),
    .fifo_wr_occupancy(tx_iq_fifo_wr_occupancy),
    .fifo_rd_occupancy(tx_iq_fifo_rd_occupancy)
  );

  t510_fnic_aurora_rx_test_source_256 #(
    .PACKET_BYTES(24'd16384),
    .SID(8'd0),
    .PACKET_GAP_CYCLES(32'd4096)
  ) aurora_rx_test_source_i (
    .clk         (aurora_user_clk),
    .rst         (aurora_sys_reset),
    .enable      (aurora_channel_up),
    .pause       (rx_flow_pause),
    .m_axis_tdata(tx_test_tdata),
    .m_axis_tvalid(tx_test_tvalid),
    .m_axis_tready(tx_test_tready),
    .packet_seq  (tx_test_packet_seq),
    .packet_count(tx_test_packet_count),
    .beat_count  (tx_test_beat_count)
  );

  t510_fnic_aurora_tx_mux_256 aurora_tx_mux_i (
    .clk            (aurora_user_clk),
    .rst            (aurora_sys_reset),
    .enable         (aurora_channel_up),
    .select_loopback(tx_select_iq),
    .test_tdata     (tx_test_tdata),
    .test_tvalid    (tx_test_tvalid),
    .test_tready    (tx_test_tready),
    .loop_tdata     (tx_iq_tdata),
    .loop_tvalid    (tx_iq_tvalid),
    .loop_tready    (tx_iq_tready),
    .m_axis_tdata   (aurora_tx_tdata),
    .m_axis_tvalid  (aurora_tx_tvalid),
    .m_axis_tready  (aurora_tx_tready)
  );

  t510_fnic_aurora_flow_ctrl_rx_256 #(
    .TIMEOUT_CYCLES(32'd1000000)
  ) aurora_flow_ctrl_rx_i (
    .clk              (aurora_user_clk),
    .rst              (aurora_sys_reset || !aurora_channel_up),
    .enable           (aurora_channel_up),
    .s_axis_tdata     (aurora_rx_tdata),
    .s_axis_tvalid    (aurora_rx_tvalid),
    .remote_pause     (rx_flow_pause),
    .remote_fifo_level(rx_flow_fifo_level),
    .remote_pause_high(rx_flow_pause_high),
    .remote_resume_low(rx_flow_resume_low),
    .flow_frame_count (rx_flow_frame_count),
    .bad_flow_count   (rx_flow_bad_count),
    .flow_seen        (rx_flow_seen)
  );

  t510_fnic_aurora_tx_sink_checker_256 aurora_tx_sink_checker_i (
    .clk                 (aurora_user_clk),
    .rst                 (aurora_sys_reset || !aurora_channel_up),
    .enable              (aurora_channel_up),
    .s_axis_tdata        (aurora_rx_tdata),
    .s_axis_tvalid       (aurora_rx_tvalid),
    .frame_count         (tx_sink_frame_count),
    .beat_count          (tx_sink_beat_count),
    .bad_magic_count     (tx_sink_bad_magic_count),
    .bad_length_count    (tx_sink_bad_length_count),
    .seq_jump_count      (tx_sink_seq_jump_count),
    .payload_error_count (tx_sink_payload_error_count),
    .last_header         (tx_sink_last_header),
    .last_timestamp      (tx_sink_last_timestamp),
    .last_seq            (tx_sink_last_seq),
    .last_sid            (tx_sink_last_sid),
    .last_length         (tx_sink_last_length),
    .frame_active        (tx_sink_frame_active)
  );

  t510_fnic_aurora_bd_wrapper aurora_bd_i (
    .core_status_channel_up        (aurora_channel_up),
    .core_status_gt_pll_lock       (aurora_gt_pll_lock),
    .core_status_hard_err          (aurora_hard_err),
    .core_status_lane_up           (aurora_lane_up),
    .core_status_pll_not_locked_out(aurora_pll_not_locked),
    .core_status_soft_err          (aurora_soft_err),
    .adc_clk_clk_n                 (adc_clk_clk_n),
    .adc_clk_clk_p                 (adc_clk_clk_p),
    .dac_clk_clk_n                 (dac_clk_clk_n),
    .dac_clk_clk_p                 (dac_clk_clk_p),
    .gpio_i                        (95'd0),
    .gpio_o                        (ps_gpio_o),
    .gpio_t                        (ps_gpio_t),
    .gty_rx_rxn                    (rx_n),
    .gty_rx_rxp                    (rx_p),
    .gty_tx_txn                    (tx_n),
    .gty_tx_txp                    (tx_p),
    .init_clk                      (init_clk),
    .pma_init                      (aurora_pma_init),
    .pl_clk100                     (ps_pl_clk100),
    .pl_clk200                     (ps_pl_clk200),
    .pl_clk40                      (ps_pl_clk40),
    .pl_resetn0                    (ps_pl_resetn0),
    .m_adc_i0_tdata                (rfdc_m_adc_i0_tdata),
    .m_adc_i0_tready               (rfdc_m_adc_i0_tready),
    .m_adc_i0_tvalid               (rfdc_m_adc_i0_tvalid),
    .m_adc_i1_tdata                (rfdc_m_adc_i1_tdata),
    .m_adc_i1_tready               (1'b1),
    .m_adc_i1_tvalid               (rfdc_m_adc_i1_tvalid),
    .m_adc_q0_tdata                (rfdc_m_adc_q0_tdata),
    .m_adc_q0_tready               (rfdc_m_adc_q0_tready),
    .m_adc_q0_tvalid               (rfdc_m_adc_q0_tvalid),
    .m_adc_q1_tdata                (rfdc_m_adc_q1_tdata),
    .m_adc_q1_tready               (1'b1),
    .m_adc_q1_tvalid               (rfdc_m_adc_q1_tvalid),
    .radio_rx_clk                  (rfdc_user_clk),
    .radio_tx_clk                  (rfdc_user_clk),
    .ref_gty_clk_clk_n             (refclk_n),
    .ref_gty_clk_clk_p             (refclk_p),
    .reset_pb                      (aurora_reset_pb),
    .rx_ch0_v_n                    (rx_ch0_v_n),
    .rx_ch0_v_p                    (rx_ch0_v_p),
    .rx_ch1_v_n                    (rx_ch1_v_n),
    .rx_ch1_v_p                    (rx_ch1_v_p),
    .rx_tdata                      (aurora_rx_tdata),
    .rx_tvalid                     (aurora_rx_tvalid),
    .s_dac_ch0_tdata               (32'd0),
    .s_dac_ch0_tready              (rfdc_s_dac_ch0_tready),
    .s_dac_ch0_tvalid              (1'b0),
    .s_dac_ch1_tdata               (32'd0),
    .s_dac_ch1_tready              (rfdc_s_dac_ch1_tready),
    .s_dac_ch1_tvalid              (1'b0),
    .sysref_in_diff_n              (sysref_in_diff_n),
    .sysref_in_diff_p              (sysref_in_diff_p),
    .sys_rst                       (aurora_sys_reset),
    .tx_ch0_v_n                    (tx_ch0_v_n),
    .tx_ch0_v_p                    (tx_ch0_v_p),
    .tx_ch1_v_n                    (tx_ch1_v_n),
    .tx_ch1_v_p                    (tx_ch1_v_p),
    .tx_tdata                      (aurora_tx_tdata),
    .tx_tready                     (aurora_tx_tready),
    .tx_tvalid                     (aurora_tx_tvalid),
    .user_sysref_adc               (pl_sysref_r1),
    .user_sysref_dac               (pl_sysref_r1),
    .user_clk                      (aurora_user_clk)
  );

  ila_0 ila_0_i (
    .clk(aurora_user_clk),
    .probe0({
      8'd0,
      qsfp0_modprs_n,
      aurora_reset_done,
      aurora_pma_init,
      aurora_reset_pb,
      aurora_channel_up,
      aurora_gt_pll_lock,
      aurora_hard_err,
      aurora_lane_up,
      aurora_pll_not_locked,
      aurora_soft_err,
      aurora_sys_reset,
      rx_flow_seen,
      rx_flow_pause,
      tx_select_iq,
      aurora_tx_tvalid,
      aurora_tx_tready,
      aurora_rx_tvalid,
      tx_sink_frame_active,
      rfdc_m_adc_i0_tvalid,
      rfdc_m_adc_q0_tvalid,
      rfdc_m_adc_i0_tready,
      rx_flow_fifo_level,
      tx_iq_fifo_wr_occupancy,
      tx_iq_fifo_rd_occupancy,
      rx_flow_frame_count,
      tx_sink_frame_count,
      tx_sink_beat_count,
      tx_sink_bad_magic_count,
      tx_sink_bad_length_count,
      tx_sink_seq_jump_count,
      tx_sink_payload_error_count,
      tx_test_packet_count,
      32'd0,
      tx_iq_packet_count,
      tx_iq_beat_count,
      tx_iq_sample_count[31:0],
      tx_iq_sample_count[63:32],
      tx_iq_packet_seq
    })
  );

endmodule

`default_nettype wire
