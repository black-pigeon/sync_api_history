#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../.." && pwd)"

PROJECT_NAME="${M300_PROJECT_NAME:-m300_golden}"
PROJECT_TAG="${M300_PROJECT_TAG:-golden}"
PROJECT_DIR="${M300_PROJECT_DIR:-}"
OUTPUT_BIT=""

while [ "$#" -gt 0 ]; do
	case "$1" in
		--project-name)
			PROJECT_NAME="$2"
			shift 2
			;;
		--project-dir)
			PROJECT_DIR="$2"
			shift 2
			;;
		--tag)
			PROJECT_TAG="$2"
			shift 2
			;;
		--output-bit)
			OUTPUT_BIT="$2"
			shift 2
			;;
		-h|--help)
			cat <<'EOF'
Usage: build_m300_bit.sh [options]

Options:
  --project-name <name>  Vivado project name
  --project-dir <dir>    Vivado project directory
  --tag <tag>            Optional version tag; defaults project name/dir
  --output-bit <path>    Copy the generated bitstream to this path
EOF
			exit 0
			;;
		*)
			echo "unknown option: $1" >&2
			exit 2
			;;
	esac
done

if [ -z "${PROJECT_DIR}" ]; then
	if [ -n "${PROJECT_TAG}" ]; then
		PROJECT_NAME="m300_${PROJECT_TAG}"
		PROJECT_DIR="${HDL_DIR}/vivado/project/${PROJECT_NAME}"
	else
		PROJECT_DIR="${HDL_DIR}/vivado/project/m300_golden"
	fi
fi

if [ "${M300_USE_REPO_XILINX_SETTINGS:-0}" = "1" ] && [ -f "${REPO_ROOT}/scripts/xilinx-settings.sh" ]; then
	source "${REPO_ROOT}/scripts/xilinx-settings.sh"
else
	VIVADO_VERSION="${XILINX_VERSION:-2019.1}"
	VIVADO_SETTINGS_FILE="${VIVADO_SETTINGS_FILE:-/opt/Xilinx/Vivado/${VIVADO_VERSION}/settings64.sh}"
	if [ ! -f "${VIVADO_SETTINGS_FILE}" ]; then
		echo "missing Vivado settings file: ${VIVADO_SETTINGS_FILE}" >&2
		exit 1
	fi
	# shellcheck disable=SC1090
	source "${VIVADO_SETTINGS_FILE}"
fi

PROJECT_PATH="${PROJECT_DIR}/${PROJECT_NAME}.xpr"

# Refuse to build a generated project whose block-design settings have drifted
# away from the known-working M300 baseline.  In particular, enabling XDMA
# Shared_Logic_Both_7xG2 changes the generated port set and has produced a PCIe
# function that enumerates while its H2C/C2H control path does not respond.
vivado -mode batch \
	-source "${HDL_DIR}/scripts/vivado/check_m300_ad9361_baseline.tcl" \
	-tclargs "${PROJECT_PATH}"

vivado -mode batch \
	-source "${HDL_DIR}/scripts/build_m300_bit.tcl" \
	-tclargs "${PROJECT_NAME}" "${PROJECT_DIR}" "${OUTPUT_BIT}"
