#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
board_dir="$(cd "${script_dir}/.." && pwd)"
repo_dir="$(cd "${board_dir}/../.." && pwd)"

src_dir="${SRC_DIR:-${board_dir}/init_ad9361_dfone}"
build_dir="${BUILD_DIR:-${src_dir}/build-mpsoc}"
prebuilt_dir="${PREBUILT_DIR:-${board_dir}/prebuilt/init_ad9361}"
buildroot_host="${DFONE_BUILDROOT_HOST:-${repo_dir}/buildroot-xilinx/output/dfone/host}"
toolchain_file="${buildroot_host}/share/buildroot/toolchainfile.cmake"

if [[ ! -f "${toolchain_file}" ]]; then
  echo "missing Buildroot toolchain file: ${toolchain_file}" >&2
  echo "build the DFONE toolchain/rootfs first, or set DFONE_BUILDROOT_HOST" >&2
  exit 1
fi

cmake -S "${src_dir}" -B "${build_dir}" \
  -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}" \
  -DDFONE_BUILDROOT_HOST="${buildroot_host}" \
  -DCMAKE_TOOLCHAIN_FILE="${toolchain_file}"
cmake --build "${build_dir}" --target init_ad9361 -j"${JOBS:-$(nproc)}"

mkdir -p "${prebuilt_dir}"
install -m 0755 "${build_dir}/init_ad9361" "${prebuilt_dir}/init_ad9361"

{
  echo "format=dfone-prebuilt-init-ad9361-v1"
  echo "created_at=$(date --iso-8601=seconds)"
  echo "git=$(git -C "${repo_dir}" describe --abbrev=8 --dirty --always --tags 2>/dev/null || echo unknown)"
  sha256sum "${prebuilt_dir}/init_ad9361"
} > "${prebuilt_dir}/MANIFEST.txt"

echo "DFONE init_ad9361 prebuilt binary:"
echo "${prebuilt_dir}/init_ad9361"
