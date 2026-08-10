# GC080X Legacy Rate Port For E206

This directory contains the MP2021/GC080X V23R1 legacy userspace driver adapted
for the Zynq-7000 E206 hardware map. The service and installed executable keep
the existing `e206_v25_server` name for deployment compatibility, but RF
initialization, LO changes and bandwidth/sample-rate changes now use the legacy
API (`gc080x_init`, `sxrx_band_fsm`/`sxtx_band_fsm` and
`rf_bandwith_change`). The V25 driver sources remain in the tree only as an
inactive reference and are not linked by CMake.

Supported sample rates are the five field-validated legacy profiles:

- 7.68 MSPS (`BW_LTE5`)
- 15.36 MSPS (`BW_LTE10`)
- 30.72 MSPS (`BW_LTE20`)
- 61.44 MSPS (`BW_LTE40`)
- 122.88 MSPS (`BW_LTE100`)

Other sample-rate requests are rejected. E206 does not use the E100 FPGA
halfband rate-conversion path.

The active RF facade is E206-specific (`e206_rf_*`). The remaining
`e100_manager`/`e100_cmd_*`/`e100_udp_*` identifiers belong to the historical
IQTaxi wire-protocol layer shared by E100, E200 and E206; their command IDs,
packet layout and UDP ports are intentionally unchanged for host compatibility.

After a successful runtime RX LO or RX gain change, the server writes AXI SDR
control register 73 (`SET_RX_DEEPFIFO_CLEAR`). E206 HDL maps that write to a
one-shot `rx_deepfifo_clear_req`, blocks new RX traffic, waits for outstanding
DDR activity to become idle, and resets the RX deepfifo. This is the same
software register and cleanup sequence used by E200.

Target hardware mapping:

- MP2021 SPI uses `/dev/spidev0.0`
- MP2021 AXI-Lite register window uses physical base `0x43C00000`
- AXI SDR control register window uses physical base `0x43C20000`
- record/replay DMA node defaults to `/dev/my-axi-dma-driver_00`

The Buildroot package installs:

- `/usr/sbin/e206_v25_server`
- `/usr/sbin/e206_get_dna`
- `/usr/sbin/e206_auth`

Manual launch on the target:

```sh
/usr/sbin/e206_v25_server
```

Legacy authorization on the target:

```sh
/usr/sbin/e206_auth check
/usr/sbin/e206_auth lock E206
```

The `lock` command reads the FPGA DNA, writes the legacy 32-byte MD5 serial to
Linux EEPROM/nvmem offset 320, writes the 8-byte board version to offset 100,
then runs the same check used by `e206_v25_server`.

Standalone cross-build check from the repository root:

```sh
cmake -S board/e206/init_gc080x_e206 \
  -B build/e206_gc080x-test \
  -DGC080X_BUILD_DDS_TONE=OFF \
  -DGC080X_BUILD_GET_DNA=ON \
  -DGC080X_BUILD_AUTH_TOOL=ON
cmake --build build/e206_gc080x-test -j
```

Host-only compile and profile-table check:

```sh
cmake -S board/e206/init_gc080x_e206 \
  -B build/e206_gc080x-native \
  -DGC080X_NATIVE_BUILD=ON
cmake --build build/e206_gc080x-native -j
./build/e206_gc080x-native/legacy_rate_profile_check
```

Do not reuse a build directory that was configured with `/usr/bin/cc`. CMake
caches the compiler, and that produces an x86-64 executable that the ARM board
cannot run.
