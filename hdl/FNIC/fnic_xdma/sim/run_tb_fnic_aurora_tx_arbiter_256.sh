#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../.." && pwd)"
OUT="${TMPDIR:-/tmp}/tb_fnic_aurora_tx_arbiter_256.vvp"

iverilog -g2012 -Wall -o "$OUT" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/hdl/fnic_aurora_tx_arbiter_256.v" \
  "$ROOT_DIR/hdl/FNIC/fnic_xdma/sim/tb_fnic_aurora_tx_arbiter_256.v"

vvp "$OUT"
