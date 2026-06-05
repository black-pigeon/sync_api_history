#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
VIVADO_VERSION="${VIVADO_VERSION:-2022.2}"
source "/opt/Xilinx/Vivado/${VIVADO_VERSION}/settings64.sh"

WORK_DIR="${TMPDIR:-/tmp}/tb_fnic_xdma_tx_to_aurora_bridge_256_xsim"
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"
cd "$WORK_DIR"

xvlog --sv -d FNIC_USE_BEHAV_ASYNC_FIFO \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_xdma_tx_deframer_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_axis_async_fifo_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_tx_framer_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_xdma_tx_to_aurora_bridge_256.v" \
  "$ROOT_DIR/hdl/t510_fnic/top/t510_fnic/rtl/t510_fnic_aurora_tx_sink_checker_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/sim/tb_fnic_xdma_tx_to_aurora_bridge_256.v"

xelab tb_fnic_xdma_tx_to_aurora_bridge_256 -s tb_fnic_xdma_tx_to_aurora_bridge_256
xsim tb_fnic_xdma_tx_to_aurora_bridge_256 -R
