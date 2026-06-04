`timescale 1ns / 1ps
`default_nettype none

module t510_fnic_aurora_tx_mux_256 (
  input  wire         clk,
  input  wire         rst,
  input  wire         enable,
  input  wire         select_loopback,

  input  wire [255:0] test_tdata,
  input  wire         test_tvalid,
  output wire         test_tready,

  input  wire [255:0] loop_tdata,
  input  wire         loop_tvalid,
  output wire         loop_tready,

  output wire [255:0] m_axis_tdata,
  output wire         m_axis_tvalid,
  input  wire         m_axis_tready
);

  assign m_axis_tdata = select_loopback ? loop_tdata : test_tdata;
  assign m_axis_tvalid = enable &&
                         (select_loopback ? loop_tvalid : test_tvalid);
  assign test_tready = enable && !select_loopback && m_axis_tready;
  assign loop_tready = enable && select_loopback && m_axis_tready;

endmodule

`default_nettype wire
