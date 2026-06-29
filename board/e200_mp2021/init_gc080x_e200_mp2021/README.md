# GC080X V25 Port For E200 MP2021

This directory is copied from the E100 MP2021/GC080X V25 userspace port and
adapted for the Zynq-7000 E200 MP2021 hardware map.

Target hardware mapping:

- MP2021 SPI uses `/dev/spidev0.0`
- MP2021 AXI-Lite register window uses physical base `0x43C00000`
- AXI SDR control register window uses physical base `0x43C20000`
- record/replay DMA node defaults to `/dev/my-axi-dma-driver_00`

The Buildroot package installs:

- `/usr/sbin/e200_mp2021_v25_server`
- `/usr/sbin/e200_mp2021_get_dna`
- `/usr/sbin/e200_mp2021_auth`
- `/usr/sbin/e100_v25_server` as a compatibility symlink

Manual launch on the target:

```sh
/usr/sbin/e200_mp2021_v25_server
```

Legacy authorization on the target:

```sh
/usr/sbin/e200_mp2021_auth check
/usr/sbin/e200_mp2021_auth lock E200MP21
```

The `lock` command reads the FPGA DNA, writes the legacy 32-byte MD5 serial to
Linux EEPROM/nvmem offset 320, writes the 8-byte board version to offset 100,
then runs the same check used by `e200_mp2021_v25_server`.

Standalone cross-build check from the repository root:

```sh
cmake -S board/e200_mp2021/init_gc080x_e200_mp2021 \
  -B build/e200_mp2021_gc080x-test \
  -DGC080X_BUILD_DDS_TONE=OFF \
  -DGC080X_BUILD_GET_DNA=ON \
  -DGC080X_BUILD_AUTH_TOOL=ON
cmake --build build/e200_mp2021_gc080x-test -j
```

Do not reuse a build directory that was configured with `/usr/bin/cc`. CMake
caches the compiler, and that produces an x86-64 executable that the ARM board
cannot run.
