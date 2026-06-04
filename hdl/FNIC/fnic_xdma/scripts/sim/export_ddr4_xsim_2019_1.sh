#!/usr/bin/env bash
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
source /opt/Xilinx/Vivado/2019.1/settings64.sh
vivado -mode batch -source "$repo_dir/fnic_xdma/scripts/sim/export_ddr4_xsim_2019_1.tcl"

