SHELL := /bin/bash

BOARD ?= antsdr_t355
BOARD_MK_FILES := $(wildcard $(CURDIR)/board/*/board.mk)
AVAILABLE_BOARDS := $(sort $(patsubst $(CURDIR)/board/%/board.mk,%,$(BOARD_MK_FILES)))
BOARD_DIR := $(CURDIR)/board/$(BOARD)

ifeq ($(filter $(BOARD),$(AVAILABLE_BOARDS)),)
$(error Unknown BOARD '$(BOARD)'. Available boards: $(AVAILABLE_BOARDS))
endif

include versions.mk
include board/common.mk
include board/$(BOARD)/board.mk

NPROC ?= $(shell nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 8)
UBOOT_JOBS ?= 1

BUILD_ROOT ?= $(CURDIR)/build
BUILD_DIR ?= $(BUILD_ROOT)/$(BOARD)
SOURCE_STAMP_DIR ?= $(CURDIR)/.source-stamps
BUILDROOT_OUTPUT_ROOT ?= $(CURDIR)/buildroot/output
BUILDROOT_O ?= $(BUILDROOT_OUTPUT_ROOT)/$(BOARD)
BUILDROOT_HOST_DIR := $(BUILDROOT_O)/host
CROSS_COMPILE ?= $(BUILDROOT_CROSS)
ATF_CROSS_COMPILE ?= $(CROSS_COMPILE)
VIVADO_SETTINGS ?= $(CURDIR)/scripts/xilinx-settings.sh
BUILDROOT_TOOLCHAIN_GCC := $(BUILDROOT_HOST_DIR)/bin/$(CROSS_COMPILE)gcc
BUILDROOT_TOOLCHAIN_STAMP := $(BUILDROOT_O)/.toolchain.stamp
TOOLCHAIN_GCC ?= $(BUILDROOT_TOOLCHAIN_GCC)
HOST_PATH = PATH="$(BUILDROOT_HOST_DIR)/bin:$(PATH)"
SAFE_ENV = env -u LD_LIBRARY_PATH
SUBMAKE_ENV = env -u BOARD -u MAKEFLAGS -u MFLAGS
STAMP_DIR := $(BUILD_DIR)/.stamps

FETCH_SCRIPT := $(CURDIR)/scripts/fetch_repo.sh
DTC_PATCH_SCRIPT := $(CURDIR)/scripts/patch_legacy_dtc.sh
UBOOT_DTS_SYNC_SCRIPT := $(CURDIR)/scripts/sync_u_boot_dts.sh

HARDWARE_FILE := $(BUILD_DIR)/$(notdir $(HW_FILE))
BITSTREAM_FILE := $(BUILD_DIR)/$(notdir $(HW_BIT))

FSBL_ELF := $(BUILD_DIR)/sdk/fsbl/Release/fsbl.elf
PMUFW_ELF := $(BUILD_DIR)/sdk/pmufw/Release/pmufw.elf
BL31_ELF := $(BUILD_DIR)/bl31.elf
BL31_BIN := $(BUILD_DIR)/bl31.bin
UBOOT_ELF := $(BUILD_DIR)/u-boot.elf

ROOTFS_CPIO := $(BUILDROOT_O)/images/rootfs.cpio.gz
KERNEL_IMAGE := $(CURDIR)/linux-xlnx/arch/arm64/boot/Image
DT_DIR := $(BUILD_DIR)/devicetree
DT_SOURCE := $(DT_DIR)/system-top.dts
DTB_FILE := $(BUILD_DIR)/system-top.dtb
URAMDISK_FILE := $(BUILD_DIR)/$(SD_RAMDISK_NAME)

FIT_ITS := $(BUILD_DIR)/image.its
IMAGE_UB := $(BUILD_DIR)/image.ub
BOOT_BIF := $(BUILD_DIR)/boot.bif
BOOT_BIN := $(BUILD_DIR)/BOOT.BIN

SD_DIR := $(BUILD_DIR)/sd
QSPI_DIR := $(BUILD_DIR)/qspi
QSPI_IMAGE := $(QSPI_DIR)/flash_$(BOARD).bin
QSPI_LAYOUT := $(QSPI_DIR)/layout.txt
U_BOOT_STAMP := $(STAMP_DIR)/u-boot
U_BOOT_CONFIG_STAMP := $(STAMP_DIR)/u-boot-config
BSP_STAMP := $(STAMP_DIR)/sdk
DTC_COMPAT_STAMP := $(STAMP_DIR)/dtc-compat
UBOOT_DTS_STAMP := $(STAMP_DIR)/u-boot-dts
BUILDROOT_DEFCONFIG_STAMP := $(BUILDROOT_O)/.defconfig.stamp
LINUX_CONFIG_STAMP := $(STAMP_DIR)/linux-config
BUILDROOT_FETCH_STAMP := $(SOURCE_STAMP_DIR)/buildroot-$(BUILDROOT_REPO_REF).stamp
LINUX_FETCH_STAMP := $(SOURCE_STAMP_DIR)/linux-xlnx-$(LINUX_REPO_REF).stamp
UBOOT_FETCH_STAMP := $(SOURCE_STAMP_DIR)/u-boot-xlnx-$(UBOOT_REPO_REF).stamp
ATF_FETCH_STAMP := $(SOURCE_STAMP_DIR)/arm-trusted-firmware-$(ATF_REPO_REF).stamp
EMBEDDEDSW_FETCH_STAMP := $(SOURCE_STAMP_DIR)/embeddedsw-$(EMBEDDEDSW_REPO_REF).stamp
DEVICE_TREE_FETCH_STAMP := $(SOURCE_STAMP_DIR)/device-tree-xlnx-$(DEVICE_TREE_REPO_REF).stamp

.PHONY: help list-boards show-config scaffold-board purge-sources all fetch repos toolchain rootfs ramdisk kernel u-boot fsbl pmufw atf dt imageub bootbin sd qspi clean distclean

all: $(BOOT_BIN) $(IMAGE_UB) sd qspi

help:
	@echo "Targets:"
	@echo "  make list-boards - list available board names"
	@echo "  make show-config - print resolved board configuration"
	@echo "  make scaffold-board NAME=<board> [DESC=...] - create a new board skeleton"
	@echo "  make purge-sources - remove fetched upstream component repositories"
	@echo "  make fetch     - clone or update all external repositories"
	@echo "  make all       - build BOOT.BIN, image.ub, SD package and QSPI image"
	@echo "  make sd        - assemble SD card boot files under build/<board>/sd/"
	@echo "                  outputs: $(SD_BOOT_IMAGE_NAME), Image, uEnv.txt, $(SD_DTB_NAME), $(SD_RAMDISK_NAME)"
	@echo "  make qspi      - assemble raw QSPI image under build/<board>/qspi/"
	@echo "  make clean     - remove build outputs"
	@echo "  make distclean - remove build outputs and fetched repositories"
	@echo
	@echo "Important variables:"
	@echo "  BOARD=$(BOARD)"
	@echo "  BUILD_DIR=$(BUILD_DIR)"
	@echo "  BUILDROOT_O=$(BUILDROOT_O)"
	@echo "  VIVADO_SETTINGS=$(VIVADO_SETTINGS)"

list-boards:
	@printf '%s\n' $(AVAILABLE_BOARDS)

show-config:
	@echo "BOARD=$(BOARD)"
	@echo "BOARD_NAME=$(BOARD_NAME)"
	@echo "BOARD_DESC=$(BOARD_DESC)"
	@echo "SOC_FAMILY=$(SOC_FAMILY)"
	@echo "HW_FILE=$(HW_FILE)"
	@echo "HW_BIT=$(HW_BIT)"
	@echo "BUILD_DIR=$(BUILD_DIR)"
	@echo "BUILDROOT_O=$(BUILDROOT_O)"
	@echo "BUILDROOT_DEFCONFIG_FILE=$(BUILDROOT_DEFCONFIG_FILE)"
	@echo "LINUX_DEFCONFIG=$(LINUX_DEFCONFIG)"
	@echo "UBOOT_DEFCONFIG=$(UBOOT_DEFCONFIG)"
	@echo "ATF_PLAT=$(ATF_PLAT)"
	@echo "BOOTGEN_ARCH=$(BOOTGEN_ARCH)"

scaffold-board:
	test -n "$(NAME)"
	bash "$(CURDIR)/scripts/new_board.sh" "$(NAME)" "$(if $(DESC),$(DESC),$(NAME) firmware builder)"

purge-sources:
	rm -rf buildroot linux-xlnx u-boot-xlnx arm-trusted-firmware embeddedsw device-tree-xlnx $(SOURCE_STAMP_DIR)

fetch: repos $(DTC_COMPAT_STAMP)

repos: \
	$(BUILDROOT_FETCH_STAMP) \
	$(LINUX_FETCH_STAMP) \
	$(UBOOT_FETCH_STAMP) \
	$(ATF_FETCH_STAMP) \
	$(EMBEDDEDSW_FETCH_STAMP) \
	$(DEVICE_TREE_FETCH_STAMP)

$(BUILDROOT_FETCH_STAMP): | $(SOURCE_STAMP_DIR)
	$(FETCH_SCRIPT) "$(BUILDROOT_REPO_URL)" "$(BUILDROOT_REPO_REF)" "$(CURDIR)/buildroot"
	touch $@

$(LINUX_FETCH_STAMP): | $(SOURCE_STAMP_DIR)
	$(FETCH_SCRIPT) "$(LINUX_REPO_URL)" "$(LINUX_REPO_REF)" "$(CURDIR)/linux-xlnx"
	touch $@

$(UBOOT_FETCH_STAMP): | $(SOURCE_STAMP_DIR)
	$(FETCH_SCRIPT) "$(UBOOT_REPO_URL)" "$(UBOOT_REPO_REF)" "$(CURDIR)/u-boot-xlnx"
	touch $@

$(ATF_FETCH_STAMP): | $(SOURCE_STAMP_DIR)
	$(FETCH_SCRIPT) "$(ATF_REPO_URL)" "$(ATF_REPO_REF)" "$(CURDIR)/arm-trusted-firmware"
	touch $@

$(EMBEDDEDSW_FETCH_STAMP): | $(SOURCE_STAMP_DIR)
	$(FETCH_SCRIPT) "$(EMBEDDEDSW_REPO_URL)" "$(EMBEDDEDSW_REPO_REF)" "$(CURDIR)/embeddedsw"
	touch $@

$(DEVICE_TREE_FETCH_STAMP): | $(SOURCE_STAMP_DIR)
	$(FETCH_SCRIPT) "$(DEVICE_TREE_REPO_URL)" "$(DEVICE_TREE_REPO_REF)" "$(CURDIR)/device-tree-xlnx"
	touch $@

$(DTC_COMPAT_STAMP): $(UBOOT_FETCH_STAMP) $(LINUX_FETCH_STAMP) $(DTC_PATCH_SCRIPT) | $(STAMP_DIR)
	bash "$(DTC_PATCH_SCRIPT)" "$(CURDIR)/u-boot-xlnx/scripts/dtc/dtc-lexer.l"
	bash "$(DTC_PATCH_SCRIPT)" "$(CURDIR)/linux-xlnx/scripts/dtc/dtc-lexer.l"
	touch $@

$(UBOOT_DTS_STAMP): $(UBOOT_FETCH_STAMP) $(UBOOT_DTS_SOURCE) $(UBOOT_DTS_SYNC_SCRIPT) | $(STAMP_DIR)
	if [ -n "$(UBOOT_DTS_NAME)" ] && [ -n "$(UBOOT_DTS_SOURCE)" ]; then \
		bash "$(UBOOT_DTS_SYNC_SCRIPT)" \
			"$(UBOOT_DTS_SOURCE)" \
			"$(CURDIR)/u-boot-xlnx/arch/arm/dts/$(UBOOT_DTS_NAME).dts" \
			"$(CURDIR)/u-boot-xlnx/arch/arm/dts/Makefile" \
			"$(UBOOT_DTS_NAME)"; \
	fi
	touch $@

toolchain: $(BUILDROOT_TOOLCHAIN_STAMP)

$(BUILDROOT_DEFCONFIG_STAMP): $(BUILDROOT_FETCH_STAMP) $(BUILDROOT_DEFCONFIG_FILE)
	$(SAFE_ENV) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C buildroot O=$(BUILDROOT_O) BR2_EXTERNAL=$(CURDIR)/buildroot-external BR2_DEFCONFIG=$(BUILDROOT_DEFCONFIG_FILE) defconfig
	touch $@

$(BUILDROOT_TOOLCHAIN_STAMP): $(BUILDROOT_DEFCONFIG_STAMP)
	$(SAFE_ENV) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C buildroot O=$(BUILDROOT_O) toolchain
	touch $@

$(ROOTFS_CPIO): $(BUILDROOT_DEFCONFIG_STAMP) $(BUILDROOT_TOOLCHAIN_STAMP)
	$(SAFE_ENV) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C buildroot O=$(BUILDROOT_O)

$(HARDWARE_FILE): $(HW_FILE) | $(BUILD_DIR)
	cp $< $@

$(BITSTREAM_FILE): $(HW_BIT) | $(BUILD_DIR)
	cp $< $@

$(LINUX_CONFIG_STAMP): $(LINUX_FETCH_STAMP) $(DTC_COMPAT_STAMP) $(BUILDROOT_TOOLCHAIN_STAMP) | $(STAMP_DIR)
	$(HOST_PATH) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C linux-xlnx ARCH=arm64 CROSS_COMPILE=$(CROSS_COMPILE) $(LINUX_DEFCONFIG)

	touch $@

$(KERNEL_IMAGE): $(LINUX_CONFIG_STAMP)
	$(HOST_PATH) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C linux-xlnx -j $(NPROC) ARCH=arm64 CROSS_COMPILE=$(CROSS_COMPILE) Image
	touch $@

$(U_BOOT_CONFIG_STAMP): $(UBOOT_FETCH_STAMP) $(DTC_COMPAT_STAMP) $(UBOOT_DTS_STAMP) $(BUILDROOT_TOOLCHAIN_STAMP) $(UBOOT_CONFIG_FRAGMENT) | $(STAMP_DIR)
	$(HOST_PATH) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C u-boot-xlnx ARCH=arm CROSS_COMPILE=$(CROSS_COMPILE) $(UBOOT_DEFCONFIG)
	cd u-boot-xlnx && ./scripts/kconfig/merge_config.sh -m .config $(UBOOT_CONFIG_FRAGMENT)
	$(HOST_PATH) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C u-boot-xlnx ARCH=arm CROSS_COMPILE=$(CROSS_COMPILE) olddefconfig
	touch $@

$(U_BOOT_STAMP): $(U_BOOT_CONFIG_STAMP) | $(STAMP_DIR)
	$(HOST_PATH) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C u-boot-xlnx -j $(UBOOT_JOBS) ARCH=arm CROSS_COMPILE=$(CROSS_COMPILE) u-boot.elf tools
	touch $@

$(UBOOT_ELF): $(U_BOOT_STAMP) | $(BUILD_DIR)
	cp u-boot-xlnx/u-boot.elf $@

$(BL31_ELF): $(ATF_FETCH_STAMP) $(BUILDROOT_TOOLCHAIN_STAMP) | $(BUILD_DIR)
	$(HOST_PATH) $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C arm-trusted-firmware -j $(NPROC) \
		PLAT=$(ATF_PLAT) RESET_TO_BL31=1 CROSS_COMPILE=$(ATF_CROSS_COMPILE) \
		CFLAGS=-fno-stack-protector \
		$(ATF_MAKE_FLAGS) bl31
	cp arm-trusted-firmware/build/$(ATF_PLAT)/release/bl31/bl31.elf $@
	cp arm-trusted-firmware/build/$(ATF_PLAT)/release/bl31.bin $(BL31_BIN)

$(BSP_STAMP): $(HARDWARE_FILE) $(EMBEDDEDSW_FETCH_STAMP) scripts/build_zynqmp_bsp.tcl | $(STAMP_DIR)
	test -n "$(VIVADO_SETTINGS)"
	source "$(VIVADO_SETTINGS)" && command -v xsct >/dev/null && \
		xsct scripts/build_zynqmp_bsp.tcl "$(HARDWARE_FILE)" "$(BUILD_DIR)/sdk" "$(CURDIR)/embeddedsw" "$(FSBL_PROC)" "$(PMUFW_PROC)"
	touch $@

$(FSBL_ELF): $(BSP_STAMP)

$(PMUFW_ELF): $(BSP_STAMP)

$(DT_SOURCE): $(HARDWARE_FILE) $(DEVICE_TREE_FETCH_STAMP) scripts/gen_dt.tcl $(SYSTEM_USER_DTSI) | $(DT_DIR)
	test -n "$(VIVADO_SETTINGS)"
	source "$(VIVADO_SETTINGS)" && command -v xsct >/dev/null && \
		xsct scripts/gen_dt.tcl "$(HARDWARE_FILE)" "$(CURDIR)/device-tree-xlnx" "$(DT_DIR)" "$(DT_PROC)" "$(SYSTEM_USER_DTSI)"

$(DTB_FILE): $(DT_SOURCE) | $(BUILD_DIR)
	dtc -@ -I dts -O dtb -i $(DT_DIR) -o $@ $(DT_SOURCE)

$(FIT_ITS): scripts/gen_image_its.sh $(KERNEL_IMAGE) $(DTB_FILE) $(ROOTFS_CPIO) | $(BUILD_DIR)
	scripts/gen_image_its.sh "$@" "$(KERNEL_IMAGE)" "$(DTB_FILE)" "$(ROOTFS_CPIO)" "$(FIT_DESCRIPTION)" "$(FIT_KERNEL_LOAD_ADDR)" "$(FIT_KERNEL_ENTRY_ADDR)"

$(IMAGE_UB): $(FIT_ITS) $(U_BOOT_STAMP) $(KERNEL_IMAGE) $(DTB_FILE) $(ROOTFS_CPIO) | $(BUILD_DIR)
	$(HOST_PATH) u-boot-xlnx/tools/mkimage -f $(FIT_ITS) $@

$(URAMDISK_FILE): $(ROOTFS_CPIO) $(U_BOOT_STAMP) | $(BUILD_DIR)
	$(HOST_PATH) u-boot-xlnx/tools/mkimage -A arm64 -O linux -T ramdisk -C gzip -n "$(BOARD_DESC) initramfs" -d "$(ROOTFS_CPIO)" "$@"

$(BOOT_BIF): $(FSBL_ELF) $(PMUFW_ELF) $(BL31_ELF) $(UBOOT_ELF) $(BITSTREAM_FILE) | $(BUILD_DIR)
	printf '%s\n' \
		'the_ROM_image:' \
		'{' \
		'  [bootloader, destination_cpu=a53-0] $(FSBL_ELF)' \
		'  [pmufw_image] $(PMUFW_ELF)' \
		'  [destination_device=pl] $(BITSTREAM_FILE)' \
		'  [destination_cpu=a53-0, exception_level=el-3, trustzone] $(BL31_ELF)' \
		'  [destination_cpu=a53-0, exception_level=el-2] $(UBOOT_ELF)' \
		'}' > $@

$(BOOT_BIN): $(BOOT_BIF) $(FSBL_ELF) $(PMUFW_ELF) $(BL31_ELF) $(UBOOT_ELF) $(BITSTREAM_FILE) | $(BUILD_DIR)
	test -n "$(VIVADO_SETTINGS)"
	source "$(VIVADO_SETTINGS)" && command -v bootgen >/dev/null && \
		bootgen -arch $(BOOTGEN_ARCH) -image "$(BOOT_BIF)" -o "$@" -w on

$(SD_DIR)/$(SD_BOOT_IMAGE_NAME): $(BOOT_BIN) | $(SD_DIR)
	cp $< $@

$(SD_DIR)/$(SD_KERNEL_IMAGE_NAME): $(KERNEL_IMAGE) | $(SD_DIR)
	cp $< $@

$(SD_DIR)/$(SD_DTB_NAME): $(DTB_FILE) | $(SD_DIR)
	cp $< $@

$(SD_DIR)/$(SD_RAMDISK_NAME): $(URAMDISK_FILE) | $(SD_DIR)
	cp $< $@

$(SD_DIR)/uEnv.txt: $(UENV_FILE) | $(SD_DIR)
	cp $< $@

sd: $(SD_DIR)/$(SD_BOOT_IMAGE_NAME) $(SD_DIR)/$(SD_KERNEL_IMAGE_NAME) $(SD_DIR)/uEnv.txt $(SD_DIR)/$(SD_DTB_NAME) $(SD_DIR)/$(SD_RAMDISK_NAME)

$(QSPI_LAYOUT): | $(QSPI_DIR)
	printf '%s\n' \
		'Raw QSPI layout:' \
		'  0x00000000  BOOT.BIN' \
		'  0x00400000  image.ub' \
		'' \
		'Adjust offsets in board/$(BOARD)/board.mk if your flash map differs.' > $@

$(QSPI_IMAGE): scripts/mkqspi_image.sh $(BOOT_BIN) $(IMAGE_UB) | $(QSPI_DIR)
	scripts/mkqspi_image.sh "$@" "$(QSPI_TOTAL_SIZE)" "$(BOOT_BIN)" "$(IMAGE_UB)" "$(QSPI_BOOT_OFFSET)" "$(QSPI_IMAGE_OFFSET)" "$(QSPI_IMAGE_MAX_SIZE)"

qspi: $(QSPI_IMAGE) $(QSPI_LAYOUT)

kernel: $(KERNEL_IMAGE)
u-boot: $(UBOOT_ELF)
fsbl: $(FSBL_ELF)
pmufw: $(PMUFW_ELF)
atf: $(BL31_ELF)
dt: $(DTB_FILE)
imageub: $(IMAGE_UB)
bootbin: $(BOOT_BIN)
rootfs: $(ROOTFS_CPIO)
ramdisk: $(URAMDISK_FILE)

$(BUILD_DIR):
	mkdir -p $@

$(DT_DIR):
	mkdir -p $@

$(SD_DIR):
	mkdir -p $@

$(QSPI_DIR):
	mkdir -p $@

$(STAMP_DIR):
	mkdir -p $@

$(SOURCE_STAMP_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR) $(BUILDROOT_O)
	if [ -d linux-xlnx ]; then $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C linux-xlnx mrproper || true; fi
	if [ -d u-boot-xlnx ]; then $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C u-boot-xlnx distclean || true; fi
	if [ -d arm-trusted-firmware ]; then $(SUBMAKE_ENV) $(MAKE) MAKEOVERRIDES= -C arm-trusted-firmware clean || true; fi

distclean: clean
	rm -rf buildroot linux-xlnx u-boot-xlnx arm-trusted-firmware embeddedsw device-tree-xlnx $(SOURCE_STAMP_DIR)
