#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

M300_PROJECT_TAG=golden "${SCRIPT_DIR}/recreate_vivado_project.sh"

echo "M300 single-image project created:"
echo "  ${SCRIPT_DIR}/../vivado/project/m300_golden/m300_golden.xpr"
