#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
HDL_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
OUTPUT_DIR="${1:-${HDL_DIR}/artifacts/m300}"
GOLDEN_BIT="${OUTPUT_DIR}/m300_golden.bit"
UPDATE_BIT="${OUTPUT_DIR}/m300_update.bit"

mkdir -p "${OUTPUT_DIR}"

M300_PROJECT_TAG=golden "${SCRIPT_DIR}/build_m300_bit.sh" \
	--output-bit "${GOLDEN_BIT}"
M300_PROJECT_TAG=update "${SCRIPT_DIR}/build_m300_bit.sh" \
	--output-bit "${UPDATE_BIT}"

"${SCRIPT_DIR}/create_m300_multiboot_image.sh" \
	"${OUTPUT_DIR}/m300_golden.bit" \
	"${OUTPUT_DIR}/m300_update.bit" \
	"${OUTPUT_DIR}/m300_multiboot"
