#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../../../.." && pwd)"
VIVADO_BIN="${VIVADO_BIN:-/opt/Xilinx/Vivado/2022.2/bin}"
SIM_DIR="$ROOT_DIR/hdl/dfone/lib/iq_record/tb/xsim_work"

rm -rf "$SIM_DIR"
mkdir -p "$SIM_DIR"
cd "$SIM_DIR"

"$VIVADO_BIN/xvlog" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/common/ad_perfect_shuffle.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_pack_common/pack_ctrl.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_pack_common/pack_interconnect.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_pack_common/pack_network.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_pack_common/pack_shell.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_cpack2_0/util_cpack2_impl.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_cpack2_0/util_cpack2.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/util_cpack2_0/sim/util_cpack2_0.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/cross_clk_fifo/hdl/fifo_generator_v13_2_rfs.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/cross_clk_fifo/simulation/fifo_generator_vlog_beh.v" \
    "$ROOT_DIR/hdl/dfone/vivado/project/dfone/dfone.gen/sources_1/ip/cross_clk_fifo/sim/cross_clk_fifo.v" \
    "$ROOT_DIR/hdl/dfone/lib/iq_record/sample_record.v"

"$VIVADO_BIN/xvlog" -sv \
    "$ROOT_DIR/hdl/dfone/lib/iq_record/tb/tb_sample_record.v"

"$VIVADO_BIN/xelab" tb_sample_record -s tb_sample_record_sim
"$VIVADO_BIN/xsim" tb_sample_record_sim -runall
