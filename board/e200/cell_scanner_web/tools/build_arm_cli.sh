#!/usr/bin/env bash

set -Eeuo pipefail

script_dir=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
repo_root=$(cd "${script_dir}/../../../.." && pwd)

e200_buildroot_host=${E200_BUILDROOT_HOST:-${repo_root}/buildroot-xilinx/output/e200/host}
bsd_scanner_root=${BSD_SCANNER_ROOT:-/home/wcc/mp_demo/Decode/bsd_scanner}
build_dir=${E200_CLI_BUILD_DIR:-${repo_root}/build/e200/cell-scanner-cli}
jobs=${JOBS:-2}
toolchain_file=${e200_buildroot_host}/share/buildroot/toolchainfile.cmake

[[ -f "${toolchain_file}" ]] || {
  echo "error: E200 toolchain file not found: ${toolchain_file}" >&2
  exit 1
}
[[ -f "${bsd_scanner_root}/include/bsd_scanner/cellular_backend_api.h" ]] || {
  echo "error: decoder ABI header not found under ${bsd_scanner_root}" >&2
  exit 1
}

if [[ "${SKIP_DECODER_BUILD:-0}" != "1" ]]; then
  "${script_dir}/build_arm_decoder.sh"
fi

cmake -S "${script_dir}/.." -B "${build_dir}" \
  -G "${CMAKE_GENERATOR:-Unix Makefiles}" \
  -DCMAKE_TOOLCHAIN_FILE="${toolchain_file}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DEMBEDDED_IQTAXI_SOURCE_DIR="${repo_root}/host_app/e200/embedded_iqtaxi" \
  -DBSD_DECODER_INCLUDE_DIR="${bsd_scanner_root}/include"

cmake --build "${build_dir}" --target e200_cell_scanner_cli --parallel "${jobs}"

echo "E200 ARM CLI: ${build_dir}/e200_cell_scanner_cli"
file "${build_dir}/e200_cell_scanner_cli"
echo "Copy the CLI, bsd_cellular_backend.so and libembedded_iqtaxi.so to E200 before running."
