#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
OUT="${TMPDIR:-/tmp}/tb_fnic_aurora_rx_to_xdma_bridge_256_stress.vvp"

iverilog -g2012 -Wall -DFNIC_USE_BEHAV_ASYNC_FIFO -o "$OUT" \
  "$ROOT_DIR/hdl/t510_fnic/top/t510_fnic/rtl/t510_fnic_aurora_rx_test_source_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_rx_deframer_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_axis_async_fifo_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_xdma_rx_framer_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_rx_to_xdma_bridge_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/sim/tb_fnic_aurora_rx_to_xdma_bridge_256_stress.v"

vvp "$OUT"
