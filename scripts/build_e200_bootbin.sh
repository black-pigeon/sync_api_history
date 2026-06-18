#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

BOARD="${BOARD:-e200}"
BUILD_ROOT="${BUILD_ROOT:-${ROOT_DIR}/build}"
BUILD_DIR="${BUILD_DIR:-${BUILD_ROOT}/${BOARD}}"
SDK_DIR="${SDK_DIR:-${BUILD_DIR}/sdk}"
UBOOT_BUILD_DIR="${UBOOT_BUILD_DIR:-${BUILD_DIR}/u-boot-build}"
SD_DIR="${SD_DIR:-${BUILD_DIR}/sd}"

XSA="${XSA:-${ROOT_DIR}/hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.xsa}"
BIT="${BIT:-${ROOT_DIR}/hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.runs/impl_1/antsdr_e200.bit}"
EMBEDDEDSW="${EMBEDDEDSW:-${ROOT_DIR}/embeddedsw}"
UBOOT_DIR="${UBOOT_DIR:-${ROOT_DIR}/u-boot-xlnx}"
UBOOT_SRC_DIR="${UBOOT_SRC_DIR:-${BUILD_DIR}/u-boot-src}"
VIVADO_SETTINGS="${VIVADO_SETTINGS:-${ROOT_DIR}/scripts/xilinx-settings.sh}"

FSBL_PROC="${FSBL_PROC:-ps7_cortexa9_0}"
FSBL_STDIO="${FSBL_STDIO:-ps7_uart_1}"
FSBL_DEBUG_LEVEL="${FSBL_DEBUG_LEVEL:-off}"

UBOOT_DEFCONFIG="${UBOOT_DEFCONFIG:-xilinx_zynq_virt_defconfig}"
UBOOT_DTS_NAME="${UBOOT_DTS_NAME:-zynq-zc706}"
UBOOT_JOBS="${UBOOT_JOBS:-$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 8)}"

ARM_NONE_EABI_DIR="${ARM_NONE_EABI_DIR:-/opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-none-eabi/bin}"
ARM_LINUX_GNUEABI_DIR="${ARM_LINUX_GNUEABI_DIR:-/opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-linux-gnueabi/bin}"
UBOOT_CROSS_COMPILE="${UBOOT_CROSS_COMPILE:-arm-linux-gnueabihf-}"

HW_COPY="${BUILD_DIR}/$(basename "${XSA}")"
BIT_COPY="${BUILD_DIR}/$(basename "${BIT}")"
FSBL_ELF="${SDK_DIR}/fsbl/Release/fsbl.elf"
UBOOT_ELF="${BUILD_DIR}/u-boot.elf"
BOOT_BIF="${BUILD_DIR}/boot.bif"
BOOT_BIN="${BUILD_DIR}/BOOT.BIN"

check_shared_sources() {
	"${ROOT_DIR}/scripts/check_shared_source_board.sh" \
		"${ROOT_DIR}/.source-stamps/active-board" \
		"${BOARD}" \
		"${ROOT_DIR}/linux-xlnx" \
		"${ROOT_DIR}/u-boot-xlnx" \
		"${ROOT_DIR}/buildroot-xilinx"
}

if [ ! -f "${XSA}" ]; then
	echo "missing E200 XSA: ${XSA}" >&2
	exit 1
fi

if [ ! -d "${EMBEDDEDSW}" ]; then
	echo "missing embeddedsw repository: ${EMBEDDEDSW}" >&2
	exit 1
fi

if [ ! -d "${UBOOT_DIR}" ]; then
	echo "missing U-Boot repository: ${UBOOT_DIR}" >&2
	exit 1
fi

if [ ! -f "${VIVADO_SETTINGS}" ]; then
	echo "missing Xilinx settings wrapper: ${VIVADO_SETTINGS}" >&2
	exit 1
fi

check_shared_sources

source "${VIVADO_SETTINGS}"
export PATH="${ARM_NONE_EABI_DIR}:${ARM_LINUX_GNUEABI_DIR}:${PATH}"

command -v xsct >/dev/null
command -v bootgen >/dev/null
command -v arm-none-eabi-gcc >/dev/null
command -v "${UBOOT_CROSS_COMPILE}gcc" >/dev/null

mkdir -p "${BUILD_DIR}" "${SD_DIR}"
cp -f "${XSA}" "${HW_COPY}"

if [ -f "${BIT}" ]; then
	cp -f "${BIT}" "${BIT_COPY}"
else
	echo "bitstream file not found at ${BIT}; extracting antsdr_e200.bit from XSA"
	BIT_COPY="${BUILD_DIR}/antsdr_e200.bit"
	unzip -p "${HW_COPY}" antsdr_e200.bit > "${BIT_COPY}"
fi

echo "Generating Zynq-7000 FSBL from ${HW_COPY}"
xsct "${ROOT_DIR}/scripts/build_zynq_fsbl.tcl" \
	"${HW_COPY}" \
	"${SDK_DIR}" \
	"${EMBEDDEDSW}" \
	"${FSBL_PROC}" \
	"${FSBL_STDIO}" \
	"${FSBL_DEBUG_LEVEL}"

echo "Building FSBL"
make -C "${SDK_DIR}/hw_0/zynq_fsbl" clean all
mkdir -p "$(dirname "${FSBL_ELF}")"
if [ -f "${SDK_DIR}/hw_0/zynq_fsbl/fsbl.elf" ]; then
	cp -f "${SDK_DIR}/hw_0/zynq_fsbl/fsbl.elf" "${FSBL_ELF}"
else
	cp -f "${SDK_DIR}/hw_0/zynq_fsbl/executable.elf" "${FSBL_ELF}"
fi

echo "Building U-Boot (${UBOOT_DEFCONFIG}, DEVICE_TREE=${UBOOT_DTS_NAME})"
rm -rf "${UBOOT_SRC_DIR}" "${UBOOT_BUILD_DIR}"
mkdir -p "${UBOOT_SRC_DIR}"
if git -C "${UBOOT_DIR}" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
	git -C "${UBOOT_DIR}" archive --format=tar HEAD | tar -xf - -C "${UBOOT_SRC_DIR}"
else
	rsync -a --delete \
		--exclude='.git' \
		--exclude='*.o' \
		--exclude='*.cmd' \
		--exclude='.*.cmd' \
		--exclude='*.dtb' \
		--exclude='*.dtbo' \
		--exclude='*.su' \
		--exclude='.config' \
		"${UBOOT_DIR}/" "${UBOOT_SRC_DIR}/"
fi
make -C "${UBOOT_SRC_DIR}" O="${UBOOT_BUILD_DIR}" ARCH=arm CROSS_COMPILE="${UBOOT_CROSS_COMPILE}" "${UBOOT_DEFCONFIG}"
make -C "${UBOOT_SRC_DIR}" O="${UBOOT_BUILD_DIR}" ARCH=arm CROSS_COMPILE="${UBOOT_CROSS_COMPILE}" DEVICE_TREE="${UBOOT_DTS_NAME}" -j"${UBOOT_JOBS}" u-boot.elf
cp -f "${UBOOT_BUILD_DIR}/u-boot.elf" "${UBOOT_ELF}"

cat > "${BOOT_BIF}" <<EOF
the_ROM_image:
{
	[bootloader] ${FSBL_ELF}
	${BIT_COPY}
	${UBOOT_ELF}
}
EOF

echo "Generating Zynq-7000 BOOT.BIN"
bootgen -arch zynq -image "${BOOT_BIF}" -o "${BOOT_BIN}" -w on
cp -f "${BOOT_BIN}" "${SD_DIR}/BOOT.BIN"

echo "E200 boot image is ready:"
echo "  ${BOOT_BIN}"
echo "  ${SD_DIR}/BOOT.BIN"
