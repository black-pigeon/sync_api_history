# E200 Zynq-7000 Boot Image Build

This note records the first E200 bring-up path. Unlike DFONE/T510, E200 is
Zynq-7000 rather than ZynqMP, so the boot image should be kept simple:

```text
BOOT.BIN
  [bootloader] FSBL.elf
  antsdr_e200.bit
  u-boot.elf
```

The build helper is:

```bash
bash scripts/build_e200_bootbin.sh
```

The script uses the exported hardware here by default:

```text
hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.xsa
hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.runs/impl_1/antsdr_e200.bit
```

Important differences from the ZynqMP board flow:

- `bootgen` uses `-arch zynq`, not `-arch zynqmp`.
- There is no PMUFW image.
- There is no BL31/ATF image.
- FSBL is generated from `zynq_fsbl`, not `zynqmp_fsbl`.
- The CPU/toolchain is 32-bit ARM Cortex-A9.

Current defaults:

```text
FSBL_PROC=ps7_cortexa9_0
FSBL_STDIO=ps7_uart_1
UBOOT_DEFCONFIG=xilinx_zynq_virt_defconfig
UBOOT_DTS_NAME=zynq-zc706
```

The XSA enables both PS UARTs:

```text
UART1: MIO 12..13, base 0xE0001000
UART0: MIO 14..15, base 0xE0000000
```

`ps7_uart_1` is used first because it is a common choice for an external
console on these boards. If the serial console is on UART0 instead, rebuild
with:

```bash
FSBL_STDIO=ps7_uart_0 UBOOT_DTS_NAME=zynq-zc702 bash scripts/build_e200_bootbin.sh
```

Expected outputs:

```text
build/e200/BOOT.BIN
build/e200/sd/BOOT.BIN
build/e200/boot.bif
build/e200/sdk/fsbl/Release/fsbl.elf
build/e200/u-boot.elf
```

Next bring-up steps:

1. Boot from SD/QSPI with `build/e200/sd/BOOT.BIN`.
2. Confirm FSBL banner and U-Boot banner on serial.
3. Replace the temporary `zynq-zc706` U-Boot DTS with an E200-specific DTS.
4. Add a Zynq-7000 Linux/device-tree/rootfs path only after basic U-Boot boot
   is stable.
5. Fold the E200 flow into the top-level Makefile if it needs to produce full
   SD/QSPI/Linux packages like the ZynqMP boards.
