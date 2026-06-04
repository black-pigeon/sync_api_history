#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../../.." && pwd)"

PROJECT_NAME="${FNIC_XDMA_PROJECT_NAME:-fnic_xdma_2019_1}"
PROJECT_TAG="${FNIC_XDMA_PROJECT_TAG:-}"
PROJECT_DIR="${FNIC_XDMA_PROJECT_DIR:-}"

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
		-h|--help)
			cat <<'EOF'
Usage: build_fnic_xdma_2019_1_bit.sh [options]

Options:
  --project-name <name>  Vivado project name
  --project-dir <dir>    Vivado project directory
  --tag <tag>            Optional version tag; defaults project name/dir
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
		PROJECT_NAME="fnic_xdma_${PROJECT_TAG}"
		PROJECT_DIR="${HDL_DIR}/${PROJECT_NAME}"
	else
		PROJECT_DIR="${HDL_DIR}/fnic_xdma_2019_1"
	fi
fi

VIVADO_SETTINGS_FILE="/opt/Xilinx/Vivado/2019.1/settings64.sh"
if [ ! -f "${VIVADO_SETTINGS_FILE}" ]; then
	echo "missing Vivado settings file: ${VIVADO_SETTINGS_FILE}" >&2
	exit 1
fi

# shellcheck disable=SC1090
source "${VIVADO_SETTINGS_FILE}"

vivado -mode batch \
	-source "${HDL_DIR}/scripts/build_fnic_xdma_2019_1_bit.tcl" \
	-tclargs "${PROJECT_NAME}" "${PROJECT_DIR}"
