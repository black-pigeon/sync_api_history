BOARD_NAME := e200
BOARD_DESC := ANTSDR E200 Zynq-7000 firmware builder

SOC_FAMILY := zynq
BOOTGEN_ARCH := zynq

HW_PROJECT_DIR := $(CURDIR)/hdl/antsdr_e200
HW_ARTIFACT_DIR := $(HW_PROJECT_DIR)/artifacts/e200_iqtaxi
HW_EXPORT_SCRIPT := $(HW_PROJECT_DIR)/scripts/export_e200_iqtaxi_artifacts.sh
HW_FILE := $(HW_ARTIFACT_DIR)/e200_iqtaxi.xsa
HW_BIT := $(HW_ARTIFACT_DIR)/e200_iqtaxi.bit

$(HW_FILE) $(HW_BIT): $(HW_EXPORT_SCRIPT)
	$(HW_EXPORT_SCRIPT)

FSBL_PROC := ps7_cortexa9_0
DT_PROC := ps7_cortexa9_0
FSBL_STDIO := ps7_uart_0

LINUX_ARCH := arm
LINUX_DEFCONFIG := xilinx_zynq_defconfig
LINUX_IMAGE_TARGET := zImage
LINUX_IMAGE_PATH := arch/arm/boot/zImage

UBOOT_DEFCONFIG := xilinx_zynq_virt_defconfig
UBOOT_DTS_NAME := zynq-e200

LINUX_CONFIG_ENABLES := XILINX_AXI_EMAC XILINX_DMA REALTEK_PHY SPI_SPIDEV GPIO_CDEV MY_AXI_DMA MTD MTD_SPI_NOR SPI_ZYNQ_QSPI

BUILDROOT_CROSS := arm-linux-gnueabihf-
VITIS_AARCH64_LINUX_DIR := /opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-linux-gnueabi
CONSOLE_UART := 0
CONSOLE_TTY := ttyPS0
CONSOLE_UART_BASE := 0xe0000000
CONSOLE_EARLYCON := cdns,mmio,$(CONSOLE_UART_BASE)

SD_BOOT_IMAGE_NAME := BOOT.BIN
SD_KERNEL_IMAGE_NAME := zImage
SD_RAMDISK_NAME := rootfs.cpio.gz
RAMDISK_IMAGE_ARCH := arm
RAMDISK_WRAP_MKIMAGE := n
BOOT_BIN_INCLUDE_BITSTREAM := n
SD_BITSTREAM_NAME := e200_iqtaxi.bit
FIRMWARE_FORMAT := e200-firmware-v1

BUILDROOT_LOCAL_PACKAGES += e200-init-ad9361 e200-firmware-updated e200-embedded-iqtaxi e200-waterfall-web
