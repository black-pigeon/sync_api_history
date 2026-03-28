#!/bin/bash
set -euo pipefail

src_dts="$1"
dst_dts="$2"
dts_makefile="$3"
dts_name="$4"

if [ ! -f "$src_dts" ]; then
	echo "missing U-Boot DTS source: $src_dts" >&2
	exit 1
fi

mkdir -p "$(dirname "$dst_dts")"
cp "$src_dts" "$dst_dts"

if ! grep -q -F "${dts_name}.dtb" "$dts_makefile"; then
	printf '\ndtb-$(CONFIG_ARCH_ZYNQMP) += %s.dtb\n' "$dts_name" >> "$dts_makefile"
fi
