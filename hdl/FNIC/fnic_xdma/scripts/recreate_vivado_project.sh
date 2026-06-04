#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../../.." && pwd)"

PROJECT_NAME="${FNIC_XDMA_PROJECT_NAME:-fnic_xdma_2019_1}"
PROJECT_TAG="${FNIC_XDMA_PROJECT_TAG:-}"
PROJECT_DIR="${FNIC_XDMA_PROJECT_DIR:-}"
PROJECT_CLEAN="${FNIC_XDMA_PROJECT_CLEAN:-1}"
VIVADO_SETTINGS_FILE="/opt/Xilinx/Vivado/2019.1/settings64.sh"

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
		--clean)
			PROJECT_CLEAN=1
			shift
			;;
		--no-clean)
			PROJECT_CLEAN=0
			shift
			;;
		-h|--help)
			cat <<'EOF'
Usage: recreate_vivado_project.sh [options]

Options:
  --project-name <name>  Vivado project name
  --project-dir <dir>    Vivado project directory
  --tag <tag>            Optional version tag; defaults project name/dir
  --clean                Remove the target project directory first (default)
  --no-clean             Reuse the target project directory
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

if [ "${PROJECT_CLEAN}" -eq 1 ] && [ -d "${PROJECT_DIR}" ]; then
	rm -rf "${PROJECT_DIR}"
fi

if [ ! -f "${VIVADO_SETTINGS_FILE}" ]; then
	echo "missing Vivado settings file: ${VIVADO_SETTINGS_FILE}" >&2
	exit 1
fi

# shellcheck disable=SC1090
source "${VIVADO_SETTINGS_FILE}"

BUILD_STAMP="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
GIT_SHA="$(git -C "${REPO_ROOT}" rev-parse --short HEAD 2>/dev/null || true)"
if [ -n "$(git -C "${REPO_ROOT}" status --porcelain 2>/dev/null)" ]; then
	GIT_STATUS="dirty"
else
	GIT_STATUS="clean"
fi
GIT_SHA="${GIT_SHA:-unknown}"

vivado -mode batch \
	-source "${HDL_DIR}/scripts/vivado/create_fnic_xdma_project.tcl" \
	-tclargs "${PROJECT_NAME}" "${PROJECT_DIR}" "${PROJECT_TAG}" "${BUILD_STAMP}" "${GIT_SHA}" "${GIT_STATUS}"
