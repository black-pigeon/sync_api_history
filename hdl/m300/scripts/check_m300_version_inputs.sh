#!/bin/bash
set -euo pipefail

HDL_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPO_ROOT="$(git -C "${HDL_DIR}" rev-parse --show-toplevel)"
SOURCE_TCL="${HDL_DIR}/scripts/vivado/create_fnic_xdma_sources.tcl"

mapfile -t PROJECT_INPUTS < <(
	sed -n \
		'/set fnic_xdma_source_rel_files/,/^]/p;
		 /set fnic_xdma_ip_rel_files/,/^]/p;
		 /set fnic_xdma_constraint_rel_files/,/^]/p' \
		"${SOURCE_TCL}" |
		sed -n 's/^[[:space:]]*"\([^"]*\)".*/\1/p'
)

REQUIRED_FILES=(
	"scripts/check_m300_version_inputs.sh"
	"scripts/vivado/create_fnic_xdma_project.tcl"
	"scripts/vivado/create_fnic_xdma_bd.tcl"
	"scripts/vivado/create_fnic_xdma_sources.tcl"
	"scripts/vivado/check_m300_ad9361_baseline.tcl"
	"scripts/vivado/apply_m300_power_sequence.tcl"
	"scripts/vivado/restore_m300_working_baseline.tcl"
	"scripts/recreate_m300_single_image_project.sh"
	"scripts/build_m300_single_image.sh"
	"lib/library/axi_ad9361/component.xml"
)
REQUIRED_FILES+=("${PROJECT_INPUTS[@]}")

FAILED=0
for rel in "${REQUIRED_FILES[@]}"; do
	abs_path="${HDL_DIR}/${rel}"
	repo_path="${abs_path#${REPO_ROOT}/}"
	if [ ! -f "${abs_path}" ]; then
		echo "missing:   ${repo_path}" >&2
		FAILED=1
	elif ! git -C "${REPO_ROOT}" ls-files --error-unmatch -- "${repo_path}" >/dev/null 2>&1; then
		echo "untracked: ${repo_path}" >&2
		FAILED=1
	fi
done

if [ "${FAILED}" -ne 0 ]; then
	echo "M300 version-input check failed; add every required source before committing." >&2
	exit 1
fi

echo "PASS: all M300 Golden rebuild inputs exist and are tracked by Git."
