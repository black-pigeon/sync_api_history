#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../../.." && pwd)"
PROJECT_FILE="${PROJECT_FILE:-${HDL_DIR}/vivado/project/e200_iqtaxi/e200_iqtaxi.xpr}"

if [ ! -f "${PROJECT_FILE}" ]; then
	echo "missing recreated project: ${PROJECT_FILE}" >&2
	echo "run: ${HDL_DIR}/scripts/recreate_vivado_project.sh" >&2
	exit 1
fi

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
	-source "${HDL_DIR}/scripts/vivado/export_e200_fmql_gc080x_artifacts.tcl" \
	-tclargs "${PROJECT_FILE}"
