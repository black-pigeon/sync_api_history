#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
hdl_dir="$(cd "${script_dir}/.." && pwd)"
repo_dir="$(cd "${hdl_dir}/../.." && pwd)"

artifact_dir="${ARTIFACT_DIR:-${hdl_dir}/artifacts/dfone}"
archive_root="${ARCHIVE_ROOT:-${repo_dir}/build/dfone/fpga-archives}"
stamp="${STAMP:-$(date +%Y%m%d-%H%M%S)}"
archive_dir="${archive_root}/${stamp}"
archive_path="${archive_root}/dfone-fpga-${stamp}.tar.gz"

required=(
  "${artifact_dir}/dfone_system_top.bit"
  "${artifact_dir}/dfone_system_top.xsa"
)

for path in "${required[@]}"; do
  if [[ ! -s "${path}" ]]; then
    echo "missing required FPGA artifact: ${path}" >&2
    exit 1
  fi
done

rm -rf "${archive_dir}"
mkdir -p "${archive_dir}"

cp -f "${artifact_dir}/dfone_system_top.bit" "${archive_dir}/"
cp -f "${artifact_dir}/dfone_system_top.xsa" "${archive_dir}/"
for optional in "${artifact_dir}"/*.ltx "${artifact_dir}/MANIFEST.txt"; do
  [[ -e "${optional}" ]] || continue
  cp -f "${optional}" "${archive_dir}/"
done

{
  echo "format=dfone-fpga-archive-v1"
  echo "created_at=$(date --iso-8601=seconds)"
  echo "git=$(git -C "${repo_dir}" describe --abbrev=8 --dirty --always --tags 2>/dev/null || echo unknown)"
  sha256sum "${archive_dir}"/* | sed "s#${archive_dir}/##"
} > "${archive_dir}/SHA256SUMS"

(cd "${archive_root}" && tar -czf "$(basename "${archive_path}")" "${stamp}")

echo "DFONE FPGA archive:"
echo "${archive_path}"
