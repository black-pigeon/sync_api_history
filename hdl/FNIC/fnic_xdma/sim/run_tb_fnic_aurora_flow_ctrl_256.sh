#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
OUT="${TMPDIR:-/tmp}/tb_fnic_aurora_flow_ctrl_256.vvp"

iverilog -g2012 -Wall -o "$OUT" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_flow_ctrl_tx_256.v" \
  "$ROOT_DIR/hdl/t510_fnic/top/t510_fnic/rtl/t510_fnic_aurora_flow_ctrl_rx_256.v" \
  "$ROOT_DIR/hdl/t510_fnic/top/t510_fnic/rtl/t510_fnic_aurora_rx_test_source_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/sim/tb_fnic_aurora_flow_ctrl_256.v"

vvp "$OUT"
