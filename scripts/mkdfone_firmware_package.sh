#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 3 ]; then
    echo "usage: $0 <out.frm> <mode> <payload-dir> [version]" >&2
    echo "  mode: emmc | qspi | sd" >&2
    exit 1
fi

out_frm="$1"
mode="$2"
payload_dir="$3"
version="${4:-unknown}"
board="${FIRMWARE_BOARD:-dfone}"
format="${FIRMWARE_FORMAT:-dfone-firmware-v1}"

case "${mode}" in
    emmc|qspi|sd)
        ;;
    *)
        echo "unsupported firmware package mode: ${mode}" >&2
        exit 1
        ;;
esac

require_file() {
    local path="$1"
    if [ ! -s "${path}" ]; then
        echo "missing required package input: ${path}" >&2
        exit 1
    fi
}

sha256_file() {
    sha256sum "$1" | awk '{print $1}'
}

size_file() {
    stat -c '%s' "$1"
}

tmpdir="$(mktemp -d)"
cleanup() {
    rm -rf "${tmpdir}"
}
trap cleanup EXIT

payload_root="${tmpdir}/payload"
mkdir -p "${payload_root}/files"

if [ "${mode}" = "emmc" ]; then
    for f in BOOT.BIN Image devicetree.dtb dfone_system_top.bit uEnv-emmc.txt rootfs.ext4; do
        require_file "${payload_dir}/${f}"
        cp "${payload_dir}/${f}" "${payload_root}/files/${f}"
    done
elif [ "${mode}" = "qspi" ]; then
    for f in BOOT.BIN image.ub; do
        require_file "${payload_dir}/${f}"
        cp "${payload_dir}/${f}" "${payload_root}/files/${f}"
    done
else
    shopt -s nullglob
    files=("${payload_dir}"/*)
    if [ "${#files[@]}" -eq 0 ]; then
        echo "missing SD package input files in: ${payload_dir}" >&2
        exit 1
    fi
    for file in "${files[@]}"; do
        [ -f "${file}" ] || continue
        require_file "${file}"
        cp "${file}" "${payload_root}/files/$(basename "${file}")"
    done
fi

{
    echo "format=${format}"
    echo "board=${board}"
    echo "mode=${mode}"
    echo "version=${version}"
    echo "created_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    if [ "${mode}" = "qspi" ]; then
        echo "qspi_boot_offset=${QSPI_BOOT_OFFSET:-0x00000000}"
        echo "qspi_image_offset=${QSPI_IMAGE_OFFSET:-0x01000000}"
        echo "qspi_total_size=${QSPI_TOTAL_SIZE:-0x04000000}"
    fi
    for file in "${payload_root}"/files/*; do
        name="$(basename "${file}")"
        echo "file.${name}.size=$(size_file "${file}")"
        echo "file.${name}.sha256=$(sha256_file "${file}")"
    done
} > "${payload_root}/manifest"

tar -C "${payload_root}" -czf "${tmpdir}/payload.tar.gz" manifest files
md5sum "${tmpdir}/payload.tar.gz" | awk '{print $1}' > "${tmpdir}/payload.md5"

mkdir -p "$(dirname "${out_frm}")"
cat "${tmpdir}/payload.tar.gz" "${tmpdir}/payload.md5" > "${out_frm}"

echo "DFONE firmware package:"
echo "  ${out_frm}"
echo "  mode=${mode}"
