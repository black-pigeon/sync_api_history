#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

M300_PROJECT_TAG=golden "${SCRIPT_DIR}/build_m300_bit.sh"

echo "M300 single-image outputs:"
echo "  ${SCRIPT_DIR}/../vivado/project/m300_golden/m300_golden.runs/impl_1/system_top.bit"
echo "  ${SCRIPT_DIR}/../vivado/project/m300_golden/m300_golden.runs/impl_1/system_top.bin"
