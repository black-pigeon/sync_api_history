# E200 AD9361 Userspace Init

This is the E200-specific userspace AD9361 lower-machine project. It carries
the required ADI no-OS AD9361 sources locally and keeps the E200 hardware
mapping self-contained in this directory.

## Hardware Mapping

- SPI: `/dev/spidev0.0`, from Zynq-7000 PS SPI0 through EMIO.
- AXI_AD9361 base: `0x43c00000`.
- AXI_AD9361 TX sub-core base: `0x43c04000`.
- AXI SDR control center base: `0x43c20000`.
- Zynq-7000 EMIO GPIO base: `54`.
- GPIO mapping:
  - `status[7:0]`: GPIO `54..61`
  - `ctl[3:0]`: GPIO `62..65`
  - `en_agc`: GPIO `66`
  - `sync`: GPIO `67`
  - `resetb`: GPIO `68`

## Standalone Build

After the E200 Buildroot host toolchain exists:

```sh
cmake -S board/e200/init_ad9361_e200 -B build/e200/init_ad9361_e200
cmake --build build/e200/init_ad9361_e200
```

The image build installs `init_ad9361`, `e200_v25_server`, the init script, and
`e200-status-led` through the Buildroot package `e200-init-ad9361`.

## Runtime

The system image starts the E100-compatible command server automatically through
`/etc/init.d/S46init-ad9361`:

```sh
/etc/init.d/S46init-ad9361 status
/etc/init.d/S46init-ad9361 restart
```

For manual debugging, launch the server directly:

```sh
NO_OS_GPIOCHIP=/dev/gpiochip0 /usr/sbin/e200_v25_server
```

`e200_v25_server` initializes the E200 AD9361, binds the E100-compatible UDP
command port `49208`, and programs the FPGA IQ transport defaults for the
shared TX IQ / TX flow-control UDP path.

### Reference PLL Commands

The server initializes the E200 reference PLL to PPS mode with LTC2630 default
value `42580`. It provides the same command ABI as E206:

- `CUSTOM_SET_VCXO_REF_SOURCE` (`0x003d`): data `0=PPS`, `1=10 MHz`,
  `2=manual LTC2630`.
- `CUSTOM_SET_VCXO_DAC_VALUE` (`0x003e`): data range `0..65535`. Select source
  `2` to apply the manual value.
- Readback selector `CUSTOM_RB_GET_VCXO_STATUS` (`0x0020`): returns lock at
  bit 0, reference valid at bit 1, detected 10 MHz/PPS at bits 2/3, source at
  bits `[5:4]`, and the current LTC2630 code at bits `[31:16]`.

`e200-status-led` follows the same simple modes as E206:

```sh
/usr/sbin/e200-status-led heartbeat
/usr/sbin/e200-status-led fast
/usr/sbin/e200-status-led stop
```

Manual examples:

```sh
NO_OS_GPIOCHIP=/dev/gpiochip0 /usr/sbin/init_ad9361 --rx-lo 2400000000 --sample-rate 30720000 --bandwidth 18000000
NO_OS_GPIOCHIP=/dev/gpiochip0 /usr/sbin/init_ad9361 --rx-lo 915000000 --tx-lo 915000000 --rx-gain 25 --tx-atten 20000
```
