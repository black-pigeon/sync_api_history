# ANTSDR E200 Boot Image Notes

E200 uses Zynq-7000, so its first boot image is different from the existing
DFONE/T510 ZynqMP flow:

- no PMUFW partition
- no BL31/ATF partition
- `bootgen -arch zynq`
- BOOT.BIN order: `FSBL.elf`, FPGA bitstream, `u-boot.elf`

For the first bring-up image, run:

```bash
bash scripts/build_e200_bootbin.sh
```

Default inputs:

- XSA: `hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.xsa`
- bitstream: `hdl/e200/antsdr_e200/antsdr_e200/antsdr_e200.runs/impl_1/antsdr_e200.bit`
- FSBL processor: `ps7_cortexa9_0`
- FSBL console: `ps7_uart_0` on MIO 14/15
- U-Boot defconfig: `xilinx_zynq_virt_defconfig`
- U-Boot device tree: `zynq-e200`

Outputs:

- `build/e200/BOOT.BIN`
- `build/e200/sd/BOOT.BIN`

The E200 console path is kept consistent as PS UART0 / `ttyPS0` /
`0xe0000000`. The board's Linux device tree still exposes the second PS UART
as `serial1`, but it is not used as the boot console.

The Buildroot image configures `eth0` as a static IPv4 interface by default:

- address: `192.168.1.10`
- netmask: `255.255.255.0`
- gateway: `192.168.1.1`
