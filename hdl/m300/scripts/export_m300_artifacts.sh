#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../.." && pwd)"
DEFAULT_PROJECT_FILE="${HDL_DIR}/vivado/project/m300_golden/m300_golden.xpr"
PROJECT_FILE="${PROJECT_FILE:-${DEFAULT_PROJECT_FILE}}"
PROJECT_FILE_SET=0
if [ "${PROJECT_FILE}" != "${DEFAULT_PROJECT_FILE}" ]; then
	PROJECT_FILE_SET=1
fi
REBUILD="${REBUILD:-0}"
ARTIFACT_DIR="${ARTIFACT_DIR:-${HDL_DIR}/artifacts/m300}"
CFGMEM_INTERFACE="${M300_CFGMEM_INTERFACE:-SPIx4}"
CFGMEM_SIZE_MB="${M300_CFGMEM_SIZE_MB:-32}"
CFGMEM_LOAD_OFFSET="${M300_CFGMEM_LOAD_OFFSET:-0x0}"

usage() {
	cat <<EOF
usage: $(basename "$0") [--rebuild] [--project <xpr>] [--out-dir <dir>]

Exports the M300 bitstream and raw configuration BIN.

Options:
  --rebuild          Reset the selected implementation run and rebuild first.
  --project <xpr>    Vivado project to export.
  --out-dir <dir>    Artifact output directory.

Environment:
  PROJECT_FILE             Vivado project to export.
  REBUILD=1                Same as --rebuild.
  ARTIFACT_DIR             Output directory. Default: hdl/m300/artifacts/m300
  M300_CFGMEM_INTERFACE    Vivado write_cfgmem interface. Default: SPIx4
  M300_CFGMEM_SIZE_MB      Flash image size passed to write_cfgmem. Default: 32
  M300_CFGMEM_LOAD_OFFSET  Bitstream load offset. Default: 0x0
EOF
}

while [ "$#" -gt 0 ]; do
	case "$1" in
		--rebuild|--force-rebuild)
			REBUILD=1
			shift
			;;
		--project)
			PROJECT_FILE="$2"
			PROJECT_FILE_SET=1
			shift 2
			;;
		--out-dir|--artifact-dir)
			ARTIFACT_DIR="$2"
			shift 2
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
done

if [ ! -f "${PROJECT_FILE}" ]; then
	if [ "${PROJECT_FILE_SET}" -eq 0 ]; then
		mapfile -t PROJECT_CANDIDATES < <(find "${HDL_DIR}/vivado/project/m300_golden" -maxdepth 1 -type f -name '*.xpr' | sort)
		if [ "${#PROJECT_CANDIDATES[@]}" -eq 1 ]; then
			PROJECT_FILE="${PROJECT_CANDIDATES[0]}"
			echo "Using detected Vivado project: ${PROJECT_FILE}"
		fi
	fi
	if [ ! -f "${PROJECT_FILE}" ]; then
		echo "missing recreated project: ${PROJECT_FILE}" >&2
		echo "run: ${HDL_DIR}/scripts/recreate_m300_single_image_project.sh" >&2
		exit 1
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

vivado -mode batch \
	-source "${HDL_DIR}/scripts/vivado/export_m300_artifacts.tcl" \
	-tclargs "${PROJECT_FILE}" "${REBUILD}" "${ARTIFACT_DIR}" \
		"${CFGMEM_INTERFACE}" "${CFGMEM_SIZE_MB}" "${CFGMEM_LOAD_OFFSET}"
