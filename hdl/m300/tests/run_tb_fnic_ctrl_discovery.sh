#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
root_dir=$(cd -- "${script_dir}/../../.." && pwd)
build_dir="${script_dir}/build/tb_fnic_ctrl_discovery"

mkdir -p "${build_dir}"
iverilog -g2012 -o "${build_dir}/tb_fnic_ctrl_discovery" \
    "${root_dir}/hdl/m300/hdl/fnic_ctrl_regs.v" \
    "${root_dir}/hdl/m300/tests/tb_fnic_ctrl_discovery.v"
vvp "${build_dir}/tb_fnic_ctrl_discovery"
