#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
SIM_DIR="${TMPDIR:-/tmp}/fnic_rx_bridge_xsim"
SNAPSHOT="tb_fnic_aurora_rx_to_xdma_bridge_256_xsim"

rm -rf "$SIM_DIR"
mkdir -p "$SIM_DIR"

source /opt/Xilinx/Vivado/2019.1/settings64.sh >/dev/null 2>&1

cd "$SIM_DIR"

xvlog -sv \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/lib/ip/fnic_axis_async_fifo_256_ip/hdl/fifo_generator_v13_2_rfs.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/lib/ip/fnic_axis_async_fifo_256_ip/simulation/fifo_generator_vlog_beh.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/lib/ip/fnic_axis_async_fifo_256_ip/sim/fnic_axis_async_fifo_256_ip.v"

xvlog -sv \
  "$ROOT_DIR/hdl/t510_fnic/top/t510_fnic/rtl/t510_fnic_aurora_rx_test_source_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_rx_deframer_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_axis_async_fifo_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_xdma_rx_framer_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_rx_to_xdma_bridge_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/sim/tb_fnic_aurora_rx_to_xdma_bridge_256.v"

xelab -debug typical tb_fnic_aurora_rx_to_xdma_bridge_256 -s "$SNAPSHOT"
xsim "$SNAPSHOT" -runall
