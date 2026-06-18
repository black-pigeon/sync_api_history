#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../../.." && pwd)"

APPLY=0
PROJECT_FILE="${HDL_DIR}/vivado/project/e200_iqtaxi/e200_iqtaxi.xpr"
OUT_DIR="${HDL_DIR}/scripts/vivado/generated"
IP_DIR="${HDL_DIR}/ip_repo"

while [ "$#" -gt 0 ]; do
	case "$1" in
		--apply)
			APPLY=1
			shift
			;;
		--project)
			PROJECT_FILE="$2"
			shift 2
			;;
		--out-dir)
			OUT_DIR="$2"
			shift 2
			;;
		--ip-dir)
			IP_DIR="$2"
			shift 2
			;;
		-h|--help)
			cat <<'EOF'
Usage: scripts/export_current_project_scripts.sh [options]

Options:
  --project <xpr>   Vivado project to export from
  --out-dir <dir>   Directory for generated Tcl output
  --ip-dir <dir>    Directory to copy non-BD project IP .xci/.xcix files into
  --apply           Replace create_e200_fmql_gc080x_bd.tcl and
                    create_e200_fmql_gc080x_sources.tcl with exported Tcl
EOF
			exit 0
			;;
		*)
			echo "unknown option: $1" >&2
			exit 2
			;;
	esac
done

if [ -f "${REPO_ROOT}/scripts/xilinx-settings.sh" ]; then
	source "${REPO_ROOT}/scripts/xilinx-settings.sh"
else
	VIVADO_VERSION="${XILINX_VERSION:-2022.2}"
	VIVADO_SETTINGS_FILE="${VIVADO_SETTINGS_FILE:-/opt/Xilinx/Vivado/${VIVADO_VERSION}/settings64.sh}"
	VITIS_SETTINGS_FILE="${VITIS_SETTINGS_FILE:-/opt/Xilinx/Vitis/${VIVADO_VERSION}/settings64.sh}"

	if [ ! -f "${VIVADO_SETTINGS_FILE}" ]; then
		echo "missing Vivado settings file: ${VIVADO_SETTINGS_FILE}" >&2
		exit 1
	fi
	if [ -f "${VITIS_SETTINGS_FILE}" ]; then
		source "${VITIS_SETTINGS_FILE}"
	fi
	source "${VIVADO_SETTINGS_FILE}"
fi

vivado -mode batch \
	-source "${HDL_DIR}/scripts/vivado/export_current_project_scripts.tcl" \
	-tclargs "${PROJECT_FILE}" "${OUT_DIR}" "${APPLY}" "${HDL_DIR}" "${IP_DIR}"
