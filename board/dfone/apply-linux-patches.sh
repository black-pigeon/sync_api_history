#!/bin/bash
set -e

BOARD_DIR="$(cd "$(dirname "$0")" && pwd)"
PATCH_DIR="$BOARD_DIR/patches/linux"
KERNEL_DIR="$1"
AXI_DMA_SRC_DIR="$BOARD_DIR/linux/axi_dma"
AXI_DMA_DST_DIR="$KERNEL_DIR/drivers/misc/my_axi_dma"

if [ -z "$KERNEL_DIR" ]; then
    echo "Usage: $0 <kernel-source-dir>"
    exit 1
fi

if [ ! -d "$KERNEL_DIR" ]; then
    echo "Error: Kernel directory '$KERNEL_DIR' does not exist"
    exit 1
fi

if [ -d "$PATCH_DIR" ]; then
    for patch_file in $(find "$PATCH_DIR" -name "*.patch" -type f | sort); do
        echo "Applying patch: $(basename "$patch_file")"
        if patch -p1 -N --dry-run -d "$KERNEL_DIR" < "$patch_file" >/dev/null 2>&1; then
            patch -p1 -d "$KERNEL_DIR" < "$patch_file"
            echo "  -> Successfully applied"
        else
            echo "  -> Already applied or failed (skipping)"
        fi
    done
fi

if [ -d "$AXI_DMA_SRC_DIR" ]; then
    echo "Syncing DFONE AXI DMA driver into kernel tree"
    # The matching 0002 patch records the kernel integration. This sync keeps
    # board/dfone/linux/axi_dma as the editable source of truth during development.
    rm -rf "$AXI_DMA_DST_DIR"
    mkdir -p "$AXI_DMA_DST_DIR"
    rsync -a \
        --exclude='.git' \
        --exclude='*.o' \
        --exclude='*.cmd' \
        --exclude='.*.cmd' \
        --exclude='built-in.a' \
        --exclude='modules.*' \
        "$AXI_DMA_SRC_DIR"/ "$AXI_DMA_DST_DIR"/

    if ! grep -q 'drivers/misc/my_axi_dma/Kconfig' "$KERNEL_DIR/drivers/misc/Kconfig"; then
        sed -i '/^endmenu/i source "drivers/misc/my_axi_dma/Kconfig"' "$KERNEL_DIR/drivers/misc/Kconfig"
    fi

    if ! grep -q 'CONFIG_MY_AXI_DMA' "$KERNEL_DIR/drivers/misc/Makefile"; then
        printf '%s\n' 'obj-$(CONFIG_MY_AXI_DMA)	+= my_axi_dma/' >> "$KERNEL_DIR/drivers/misc/Makefile"
    fi

    if grep -q '^CONFIG_MY_AXI_DMA=' "$KERNEL_DIR/arch/arm64/configs/xilinx_zynqmp_defconfig"; then
        sed -i 's/^CONFIG_MY_AXI_DMA=.*/CONFIG_MY_AXI_DMA=y/' "$KERNEL_DIR/arch/arm64/configs/xilinx_zynqmp_defconfig"
    else
        printf '%s\n' 'CONFIG_MY_AXI_DMA=y' >> "$KERNEL_DIR/arch/arm64/configs/xilinx_zynqmp_defconfig"
    fi
fi

echo "Linux kernel patches applied successfully"
