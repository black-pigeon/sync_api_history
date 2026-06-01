#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
hdl_dir="$(cd "${script_dir}/.." && pwd)"
repo_dir="$(cd "${hdl_dir}/../.." && pwd)"

project="${PROJECT:-${hdl_dir}/vivado/project/dfone/dfone.xpr}"
artifact_dir="${ARTIFACT_DIR:-${hdl_dir}/artifacts/dfone}"
settings="${VIVADO_SETTINGS_FILE:-/opt/Xilinx/Vivado/2022.2/settings64.sh}"

if [[ ! -f "${project}" ]]; then
  echo "missing Vivado project: ${project}" >&2
  exit 1
fi

if [[ -f "${settings}" ]]; then
  # shellcheck disable=SC1090
  source "${settings}"
fi

command -v vivado >/dev/null 2>&1 || {
  echo "vivado not found; set VIVADO_SETTINGS_FILE or PATH" >&2
  exit 1
}

vivado -mode batch \
  -source "${hdl_dir}/scripts/vivado/export_dfone_artifacts.tcl" \
  -tclargs "${project}" "${artifact_dir}"

mkdir -p "${repo_dir}/build/dfone"
cp -f "${artifact_dir}/dfone_system_top.bit" "${repo_dir}/build/dfone/dfone_system_top.bit"
cp -f "${artifact_dir}/dfone_system_top.xsa" "${repo_dir}/build/dfone/dfone_system_top.xsa"

echo "Copied current FPGA artifacts to build/dfone/"
