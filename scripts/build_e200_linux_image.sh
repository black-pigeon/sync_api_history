#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

BOARD="${BOARD:-e200}"
BUILD_ROOT="${BUILD_ROOT:-${ROOT_DIR}/build}"
BUILD_DIR="${BUILD_DIR:-${BUILD_ROOT}/${BOARD}}"
SD_DIR="${SD_DIR:-${BUILD_DIR}/sd}"
DT_DIR="${DT_DIR:-${BUILD_DIR}/devicetree-linux}"
BUILDROOT_DIR="${BUILDROOT_DIR:-${ROOT_DIR}/buildroot-xilinx}"
BUILDROOT_O="${BUILDROOT_O:-${BUILDROOT_DIR}/output/${BOARD}}"
LINUX_DIR="${LINUX_DIR:-${ROOT_DIR}/linux-xlnx}"
LINUX_BUILD_DIR="${LINUX_BUILD_DIR:-${BUILD_DIR}/linux-build}"
LINUX_BUILD_IN_TREE="${LINUX_BUILD_IN_TREE:-auto}"
XSA="${XSA:-${ROOT_DIR}/hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.xsa}"
DEVICE_TREE_REPO="${DEVICE_TREE_REPO:-${ROOT_DIR}/device-tree-xlnx}"
VIVADO_SETTINGS="${VIVADO_SETTINGS:-${ROOT_DIR}/scripts/xilinx-settings.sh}"

BUILDROOT_DEFCONFIG="${BUILDROOT_DEFCONFIG:-${ROOT_DIR}/board/e200/buildroot/defconfig}"
SYSTEM_USER_DTSI="${SYSTEM_USER_DTSI:-${ROOT_DIR}/board/e200/linux/system-user.dtsi}"
UENV_FILE="${UENV_FILE:-${ROOT_DIR}/board/e200/boot/uEnv.txt}"

LINUX_DEFCONFIG="${LINUX_DEFCONFIG:-xilinx_zynq_defconfig}"
LINUX_JOBS="${LINUX_JOBS:-$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 8)}"
BUILDROOT_JOBS="${BUILDROOT_JOBS:-${LINUX_JOBS}}"
ARM_LINUX_GNUEABI_DIR="${ARM_LINUX_GNUEABI_DIR:-/opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-linux-gnueabi/bin}"
ARM_LINUX_GNUEABI_ROOT="${ARM_LINUX_GNUEABI_ROOT:-/opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-linux-gnueabi}"
CROSS_COMPILE="${CROSS_COMPILE:-arm-linux-gnueabihf-}"

ROOTFS_CPIO="${BUILDROOT_O}/images/rootfs.cpio.gz"
DT_SOURCE="${DT_DIR}/system-top.dts"
DTB_FILE="${BUILD_DIR}/devicetree.dtb"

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

if [ ! -d "${BUILDROOT_DIR}" ]; then
	echo "missing Buildroot repository: ${BUILDROOT_DIR}" >&2
	exit 1
fi

if [ ! -d "${LINUX_DIR}" ]; then
	echo "missing Linux repository: ${LINUX_DIR}" >&2
	exit 1
fi

check_shared_sources

source "${VIVADO_SETTINGS}"
export PATH="${ARM_LINUX_GNUEABI_DIR}:${PATH}"

command -v xsct >/dev/null
command -v dtc >/dev/null
command -v "${CROSS_COMPILE}gcc" >/dev/null

mkdir -p "${BUILD_DIR}" "${SD_DIR}"

if [ "${LINUX_BUILD_IN_TREE}" = "auto" ]; then
	if [ -e "${LINUX_DIR}/.config" ] || [ -e "${LINUX_DIR}/include/config/auto.conf" ]; then
		LINUX_BUILD_IN_TREE=1
	else
		LINUX_BUILD_IN_TREE=0
	fi
fi

case "${LINUX_BUILD_IN_TREE}" in
	0)
		mkdir -p "${LINUX_BUILD_DIR}"
		LINUX_MAKE_ARGS=(O="${LINUX_BUILD_DIR}")
		KERNEL_IMAGE="${LINUX_BUILD_DIR}/arch/arm/boot/zImage"
		LINUX_CONFIG_FILE="${LINUX_BUILD_DIR}/.config"
		echo "Using out-of-tree Linux build directory: ${LINUX_BUILD_DIR}"
		;;
	1)
		LINUX_MAKE_ARGS=()
		KERNEL_IMAGE="${LINUX_DIR}/arch/arm/boot/zImage"
		LINUX_CONFIG_FILE="${LINUX_DIR}/.config"
		echo "Using in-tree Linux build because ${LINUX_DIR} already has generated build state"
		;;
	*)
		echo "LINUX_BUILD_IN_TREE must be 0, 1, or auto" >&2
		exit 1
		;;
esac

if [ ! -f "${BUILD_DIR}/BOOT.BIN" ]; then
	bash "${ROOT_DIR}/scripts/build_e200_bootbin.sh"
fi

echo "Configuring Buildroot for E200"
env -u LD_LIBRARY_PATH make MAKEOVERRIDES= -C "${BUILDROOT_DIR}" \
	O="${BUILDROOT_O}" \
	BR2_EXTERNAL="${ROOT_DIR}/buildroot-external" \
	BR2_DEFCONFIG="${BUILDROOT_DEFCONFIG}" \
	defconfig

echo "Preparing Buildroot toolchain"
env -u LD_LIBRARY_PATH make MAKEOVERRIDES= -C "${BUILDROOT_DIR}" \
	O="${BUILDROOT_O}" \
	toolchain
bash "${ROOT_DIR}/scripts/fix_vitis_toolchain_wrappers.sh" \
	"${BUILDROOT_O}/host/bin" \
	"${ARM_LINUX_GNUEABI_ROOT}"

echo "Building Buildroot rootfs"
env -u LD_LIBRARY_PATH make MAKEOVERRIDES= -C "${BUILDROOT_DIR}" \
	O="${BUILDROOT_O}" \
	-j"${BUILDROOT_JOBS}"

echo "Configuring Linux (${LINUX_DEFCONFIG})"
make -C "${LINUX_DIR}" "${LINUX_MAKE_ARGS[@]}" ARCH=arm CROSS_COMPILE="${CROSS_COMPILE}" "${LINUX_DEFCONFIG}"
"${LINUX_DIR}/scripts/config" --file "${LINUX_CONFIG_FILE}" \
	--enable NET_VENDOR_NI \
	--enable NI_XGE_MANAGEMENT_ENET \
	--enable REALTEK_PHY
make -C "${LINUX_DIR}" "${LINUX_MAKE_ARGS[@]}" ARCH=arm CROSS_COMPILE="${CROSS_COMPILE}" olddefconfig

echo "Building Linux zImage"
make -C "${LINUX_DIR}" "${LINUX_MAKE_ARGS[@]}" ARCH=arm CROSS_COMPILE="${CROSS_COMPILE}" -j"${LINUX_JOBS}" zImage

echo "Generating Linux device tree"
xsct "${ROOT_DIR}/scripts/gen_dt.tcl" \
	"${XSA}" \
	"${DEVICE_TREE_REPO}" \
	"${DT_DIR}" \
	ps7_cortexa9_0 \
	"${SYSTEM_USER_DTSI}"

cpp -nostdinc -undef -D__DTS__ -x assembler-with-cpp -P \
	-I "${DT_DIR}" \
	-I "${LINUX_DIR}" \
	-I "${LINUX_DIR}/include" \
	-I "${LINUX_DIR}/arch/arm/boot/dts" \
	"${DT_SOURCE}" > "${BUILD_DIR}/system-top.pp.dts"
dtc -@ -I dts -O dtb -o "${DTB_FILE}" "${BUILD_DIR}/system-top.pp.dts"

cp -f "${BUILD_DIR}/BOOT.BIN" "${SD_DIR}/BOOT.BIN"
cp -f "${KERNEL_IMAGE}" "${SD_DIR}/zImage"
cp -f "${DTB_FILE}" "${SD_DIR}/devicetree.dtb"
cp -f "${ROOTFS_CPIO}" "${SD_DIR}/rootfs.cpio.gz"
cp -f "${UENV_FILE}" "${SD_DIR}/uEnv.txt"

echo "E200 Linux SD boot files are ready in ${SD_DIR}:"
echo "  BOOT.BIN"
echo "  zImage"
echo "  devicetree.dtb"
echo "  rootfs.cpio.gz"
echo "  uEnv.txt"
