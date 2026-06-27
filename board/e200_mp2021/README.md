# ANTSDR E200 MP2021 Image Notes

This board profile is based on `board/e200` and keeps the Zynq-7000 boot flow:

- no PMUFW partition
- no BL31/ATF partition
- `bootgen -arch zynq`
- BOOT.BIN order: `FSBL.elf`, `u-boot.elf`
- FPGA bitstream is loaded from the SD card by U-Boot

Default hardware inputs:

- XSA: `hdl/e200_mp2021/artifacts/e200_mp2021/e200_mp2021.xsa`
- bitstream: `hdl/e200_mp2021/artifacts/e200_mp2021/e200_mp2021.bit`
- artifact manifest: `hdl/e200_mp2021/artifacts/e200_mp2021/MANIFEST.txt`
- FSBL processor: `ps7_cortexa9_0`
- FSBL console: `ps7_uart_0` on MIO 14/15
- U-Boot defconfig: `xilinx_zynq_virt_defconfig`
- U-Boot device tree: `zynq-e200-mp2021`

Build examples:

```sh
make BOARD=e200_mp2021 show-config
make BOARD=e200_mp2021 sd
make BOARD=e200_mp2021 all
```

Outputs:

- `build/e200_mp2021/BOOT.BIN`
- `build/e200_mp2021/sd/BOOT.BIN`
- `build/e200_mp2021/sd/e200_mp2021.bit`

Recommended daily flow after regenerating a Vivado bit/XSA:

```sh
hdl/e200_mp2021/scripts/export_e200_mp2021_artifacts.sh
make BOARD=e200_mp2021 sd
```

The image builder only consumes `hdl/e200_mp2021/artifacts/e200_mp2021/`.
Vivado project files under `hdl/e200_mp2021/vivado/project/` are build inputs
for the export script, not the board image interface.

Use the normal project cleanup command, same as E200:

```sh
make BOARD=e200_mp2021 clean
```

The Linux image configures `eth0` as static `192.168.1.10/24`. MP2021/GC080X
initialization is installed for manual launch:

```sh
/usr/sbin/e200_mp2021_v25_server
```
