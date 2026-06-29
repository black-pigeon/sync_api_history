#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../../.." && pwd)"
DEFAULT_PROJECT_FILE="${HDL_DIR}/vivado/project/e200_mp2021/e200_mp2021.xpr"
PROJECT_FILE="${PROJECT_FILE:-${DEFAULT_PROJECT_FILE}}"
PROJECT_FILE_SET=0
if [ "${PROJECT_FILE}" != "${DEFAULT_PROJECT_FILE}" ]; then
	PROJECT_FILE_SET=1
fi
REBUILD="${REBUILD:-0}"

usage() {
	cat <<EOF
usage: $(basename "$0") [--rebuild]

Exports the existing E200 MP2021 bitstream/XSA by default.

Options:
  --rebuild    Reset impl_1 and rebuild the bitstream before exporting.

Environment:
  PROJECT_FILE  Vivado project to export.
  REBUILD=1     Same as --rebuild.
EOF
}

while [ "$#" -gt 0 ]; do
	case "$1" in
		--rebuild|--force-rebuild)
			REBUILD=1
			;;
		-h|--help)
			usage
			exit 0
			;;
		*)
			echo "unknown option: $1" >&2
			usage >&2
			exit 2
			;;
	esac
	shift
done

if [ ! -f "${PROJECT_FILE}" ]; then
	if [ "${PROJECT_FILE_SET}" -eq 0 ]; then
		mapfile -t PROJECT_CANDIDATES < <(find "${HDL_DIR}/vivado/project/e200_mp2021" -maxdepth 1 -type f -name '*.xpr' | sort)
		if [ "${#PROJECT_CANDIDATES[@]}" -eq 1 ]; then
			PROJECT_FILE="${PROJECT_CANDIDATES[0]}"
			echo "Using detected Vivado project: ${PROJECT_FILE}"
		fi
	fi
	if [ ! -f "${PROJECT_FILE}" ]; then
		echo "missing recreated project: ${PROJECT_FILE}" >&2
		echo "run: ${HDL_DIR}/scripts/recreate_vivado_project.sh" >&2
		exit 1
	fi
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
	-source "${HDL_DIR}/scripts/vivado/export_e200_mp2021_artifacts.tcl" \
	-tclargs "${PROJECT_FILE}" "${REBUILD}"
