#!/usr/bin/env bash

# Build the receive-only cellular decoder for the E200 ARMv7 Buildroot SDK.
# This script intentionally does not build Buildroot itself and does not run
# the resulting ARM binaries on the host.

set -Eeuo pipefail

script_dir=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
repo_root=$(cd "${script_dir}/../../../.." && pwd)

bsd_scanner_root=${BSD_SCANNER_ROOT:-/home/wcc/mp_demo/Decode/bsd_scanner}
e200_buildroot_host=${E200_BUILDROOT_HOST:-${repo_root}/buildroot-xilinx/output/e200/host}
build_dir=${E200_DECODER_BUILD_DIR:-${repo_root}/build/e200/cell-scanner-backend}
jobs=${JOBS:-2}

decoder_source=${bsd_scanner_root}/Sni5Gect-5GNR-sniffing-and-exploitation
toolchain_file=${e200_buildroot_host}/share/buildroot/toolchainfile.cmake
sysroot=${e200_buildroot_host}/arm-buildroot-linux-gnueabihf/sysroot
fftw_include=${sysroot}/usr/include
fftw_library=${sysroot}/usr/lib/libfftw3f.so

die() {
  echo "error: $*" >&2
  exit 1
}

[[ -d "${decoder_source}" ]] || die "decoder source not found: ${decoder_source}"
[[ -f "${toolchain_file}" ]] || die "E200 toolchain file not found: ${toolchain_file}"
[[ -d "${fftw_include}/fftw3.h" || -f "${fftw_include}/fftw3.h" ]] || \
  die "FFTW headers not found: ${fftw_include}/fftw3.h"
[[ -f "${fftw_library}" || -L "${fftw_library}" ]] || \
  die "FFTW single library not found: ${fftw_library}"
command -v cmake >/dev/null 2>&1 || die "cmake is required"
command -v file >/dev/null 2>&1 || die "file is required"

echo "E200 ARM decoder configuration"
echo "  source:    ${decoder_source}"
echo "  build:     ${build_dir}"
echo "  toolchain: ${toolchain_file}"
echo "  sysroot:   ${sysroot}"

cmake -S "${decoder_source}" -B "${build_dir}" \
  -G "${CMAKE_GENERATOR:-Unix Makefiles}" \
  -DCMAKE_TOOLCHAIN_FILE="${toolchain_file}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DBSD_PORTABLE_DECODER_ONLY=ON \
  -DAUTO_DETECT_ISA=OFF \
  -DGCC_ARCH=armv7-a \
  -DENABLE_UHD=OFF \
  -DENABLE_BLADERF=OFF \
  -DENABLE_SOAPYSDR=OFF \
  -DENABLE_LIMESUITENG=OFF \
  -DENABLE_SKIQ=OFF \
  -DENABLE_ZEROMQ=OFF \
  -DENABLE_GUI=OFF \
  -DENABLE_RF_PLUGINS=OFF \
  -DUSE_CUDA=OFF \
  -DBUILD_TESTING=ON \
  -DENABLE_WERROR=OFF \
  -DPARALLEL_COMPILE_JOBS="${jobs}" \
  -DFFTW3F_INCLUDE_DIR="${fftw_include}" \
  -DFFTW3F_LIBRARY="${fftw_library}"

cmake --build "${build_dir}" --target \
  bsd_cellular_backend bsd_lte_mib_dll_test bsd_nr_mib_dll_test \
  --parallel "${jobs}"

artifact_dir=${build_dir}/portable_decoder
artifacts=(
  "${artifact_dir}/bsd_cellular_backend.so"
  "${artifact_dir}/bsd_lte_mib_dll_test"
  "${artifact_dir}/bsd_nr_mib_dll_test"
)

echo "E200 ARM decoder artifacts"
for artifact in "${artifacts[@]}"; do
  [[ -f "${artifact}" ]] || die "expected artifact missing: ${artifact}"
  file "${artifact}"
  echo "  ${artifact}"
done

echo "Build complete. Run the ARM test binaries on E200 (or qemu-arm); they are not host executables."
