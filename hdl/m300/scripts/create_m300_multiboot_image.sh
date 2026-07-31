#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(cd "${HDL_DIR}/../.." && pwd)"

DEFAULT_GOLDEN_BIT="${HDL_DIR}/vivado/project/m300_golden/m300_golden.runs/impl_1/system_top.bit"
DEFAULT_UPDATE_BIT="${HDL_DIR}/vivado/project/m300_update/m300_golden.runs/impl_1/system_top.bit"
DEFAULT_OUTPUT_BASE="${HDL_DIR}/artifacts/m300/m300_multiboot"

usage()
{
	echo "usage: $(basename "$0") [<golden.bit> <update.bit> [output-base]]" >&2
}

case "$#" in
0)
	GOLDEN_BIT="${DEFAULT_GOLDEN_BIT}"
	UPDATE_BIT="${DEFAULT_UPDATE_BIT}"
	OUTPUT_BASE="${DEFAULT_OUTPUT_BASE}"
	;;
2|3)
	GOLDEN_BIT="$1"
	UPDATE_BIT="$2"
	OUTPUT_BASE="${3:-${DEFAULT_OUTPUT_BASE}}"
	;;
*)
	usage
	exit 2
	;;
esac

OUTPUT_DIR="$(dirname "${OUTPUT_BASE}")"
UPDATE_BIN="${M300_UPDATE_BIN:-${OUTPUT_DIR}/m300_update.bin}"
CFGMEM_INTERFACE="${M300_CFGMEM_INTERFACE:-SPIx4}"
# Vivado 2019.1 write_cfgmem uses MiB for this argument.
CFGMEM_SIZE_MB="${M300_CFGMEM_SIZE_MB:-32}"
UPDATE_OFFSET="${M300_MULTIBOOT_UPDATE_OFFSET:-0x00a00000}"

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

vivado -mode batch -source "${HDL_DIR}/scripts/vivado/create_m300_multiboot_image.tcl" \
	-tclargs "${GOLDEN_BIT}" "${UPDATE_BIT}" "${OUTPUT_BASE}" \
	"${CFGMEM_INTERFACE}" "${CFGMEM_SIZE_MB}" "${UPDATE_OFFSET}" \
	"${UPDATE_BIN}"

sha256sum "${OUTPUT_BASE}.mcs" "${OUTPUT_BASE}.bin" "${UPDATE_BIN}"
