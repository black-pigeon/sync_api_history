BOARD_NAME := dfone
BOARD_DESC := DFONE Zynq UltraScale+ RFSoC firmware builder

HW_PROJECT_DIR := $(CURDIR)/hdl/dfone
HW_FILE := $(HW_PROJECT_DIR)/artifacts/dfone/dfone_system_top.xsa
HW_BIT := $(HW_PROJECT_DIR)/artifacts/dfone/dfone_system_top.bit
BOOT_BIN_INCLUDE_BITSTREAM := n
SD_BOOT_IMAGE_NAME := BOOT.BIN
SD_BITSTREAM_NAME := dfone_system_top.bit
FSBL_BOOT_PROFILE := sd
PMUFW_ENABLE_EFUSE_ACCESS := 1

LINUX_DEFCONFIG := xilinx_zynqmp_defconfig
UBOOT_DEFCONFIG := xilinx_zynqmp_virt_defconfig
UBOOT_DTS_NAME := zynqmp-dfone

BOOTGEN_ARCH := zynqmp
CONSOLE_UART := 1

# Keep enough room for a QSPI BOOT.BIN that includes the PL bitstream when
# building QSPI images with BOOT_BIN_INCLUDE_BITSTREAM=y.
QSPI_IMAGE_OFFSET := 0x01000000
