#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 3 ]; then
    echo "usage: $0 <dfone-board-key.txt> <factory-private-key.pem> <out-hardware-auth.txt>" >&2
    exit 1
fi

board_key="$1"
private_key="$2"
out_auth="$3"

manifest_get() {
    local file="$1"
    local key="$2"

    awk -F= -v key="$key" '$1 == key { print substr($0, length(key) + 2); found = 1 } END { exit found ? 0 : 1 }' "$file"
}

hex_is_valid() {
    local value="$1"
    local expected_len="${2:-}"

    case "$value" in
        ""|*[!0123456789abcdefABCDEF]*)
            return 1
            ;;
    esac

    if [ -n "$expected_len" ]; then
        [ "${#value}" -eq "$expected_len" ]
        return
    fi

    [ $(( ${#value} % 2 )) -eq 0 ]
}

if [ ! -s "$board_key" ]; then
    echo "missing board key file: $board_key" >&2
    exit 1
fi
if [ ! -s "$private_key" ]; then
    echo "missing private key: $private_key" >&2
    exit 1
fi

qspi_uid="$(manifest_get "$board_key" qspi_unique_id | tr 'A-F' 'a-f')"
dna="$(manifest_get "$board_key" zynqmp_dna | tr 'A-F' 'a-f')"

if ! hex_is_valid "$qspi_uid"; then
    echo "invalid qspi_unique_id in $board_key" >&2
    exit 1
fi
if ! hex_is_valid "$dna" 24; then
    echo "invalid zynqmp_dna in $board_key" >&2
    exit 1
fi

tmpdir="$(mktemp -d)"
cleanup() {
    rm -rf "$tmpdir"
}
trap cleanup EXIT

signed_text="$tmpdir/signed.txt"
signature_bin="$tmpdir/signature.bin"

{
    echo "format=dfone-hardware-auth-v1"
    echo "vendor=microphase"
    echo "product=dfone"
    echo "qspi_unique_id=$qspi_uid"
    echo "zynqmp_dna=$dna"
} > "$signed_text"

openssl dgst -sha256 -sign "$private_key" -out "$signature_bin" "$signed_text"
signature_hex="$(od -An -tx1 -v "$signature_bin" | tr -d ' \n')"

mkdir -p "$(dirname "$out_auth")"
{
    cat "$signed_text"
    echo "signature=$signature_hex"
} > "$out_auth"

echo "DFONE hardware authorization:"
echo "  $out_auth"
echo "  qspi_unique_id=$qspi_uid"
echo "  zynqmp_dna=$dna"
