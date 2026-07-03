# E200 Embedded IQTAXI

This directory is the embedded, DMA-backed IQTAXI workspace for E200.

The host IQTAXI implementation in `../MICROPHASE_IQ_TAXI` uses UDP as its
transport. The embedded version will keep the same IQTAXI packet semantics, but
replace the low-level transport with the internal AXI DMA device exported by the
E200 FPGA design.

## Current Preparation

- Default embedded IQTAXI DMA node: `/dev/my-axi-dma-driver_10`
- The embedded IQTAXI transport opens one AXI DMA character device. That single
  node provides both S2MM and MM2S channels through the driver ioctls.
- Default DMA block size is 1 MiB in the low-level DMA wrapper. The RX capture
  tool defaults to 4 MiB per transfer, selectable with `--block-mb`.
- E200 device tree reserves `cma=128M` for coherent DMA allocation

Record/replay DMA remains an `e200_v25_server` feature and is not part of this
embedded IQTAXI workspace.

## Build

```sh
cmake -S host_app/e200/embedded_iqtaxi -B host_app/e200/embedded_iqtaxi/build
cmake --build host_app/e200/embedded_iqtaxi/build
```

By default, this project uses the E200 Buildroot cross compiler from
`buildroot-xilinx/output/e200/host`.

If a build directory was already configured with `/usr/bin/c++`, clear its CMake
cache before reconfiguring:

```sh
rm -f host_app/e200/embedded_iqtaxi/build/CMakeCache.txt
rm -rf host_app/e200/embedded_iqtaxi/build/CMakeFiles
cmake -S host_app/e200/embedded_iqtaxi -B host_app/e200/embedded_iqtaxi/build
```

For host-only development checks, configure with
`-DEMBEDDED_IQTAXI_USE_HOST_COMPILER=ON`.

## Smoke Tool

On E200, after the new image boots and the FPGA bitstream is loaded:

```sh
embedded_iqtaxi_dma_smoke --device /dev/my-axi-dma-driver_10 --reset
```

Optional transfer checks:

```sh
embedded_iqtaxi_dma_smoke --device /dev/my-axi-dma-driver_10 --rx 1048576 --out rx.bin
embedded_iqtaxi_dma_smoke --device /dev/my-axi-dma-driver_10 --tx tx.bin
embedded_iqtaxi_dma_smoke --device /dev/my-axi-dma-driver_10 --block 4194304 --reset
```

If 4 MiB allocation fails, confirm the board has booted with `cma=128M` and stop
other applications that already hold AXI DMA coherent buffers.

These commands only exercise the DMA character device. The next step is to wire
this DMA transport into the IQTAXI stream/control classes.

## Embedded Device API

The reusable PS-side wrapper lives in `embedded_iqtaxi/device.hpp`.
`EmbeddedIqtaxiDevice` opens the local UDP control path and AXI DMA node,
configures the PL RX path, starts/stops RX, and returns DMA-backed IQTAXI
blocks through `recv_rx_block()`. Tools can now follow the same shape as the
host IQTAXI examples: create a device, configure RX, start streaming, then read
blocks in a loop.

## Rootfs Library / SDK

The E200 Buildroot defconfig enables `BR2_PACKAGE_E200_EMBEDDED_IQTAXI=y`.
That package installs the runtime library and tools into the target rootfs:

- `/usr/lib/libembedded_iqtaxi.so.*`
- `/usr/bin/embedded_iqtaxi_dma_smoke`
- `/usr/bin/embedded_iqtaxi_rx_capture`
- `/usr/bin/embedded_iqtaxi_rx_stream_check`

It also installs the SDK files into the Buildroot staging sysroot so other
board-side programs, such as a waterfall server, can link against the same
library while the image is being built:

- `usr/include/embedded_iqtaxi/{device,axi_dma_channel,control_client}.hpp`
- `usr/lib/pkgconfig/embedded_iqtaxi.pc`

Example application:

```cpp
#include <cstdint>
#include <cstdio>

#include <embedded_iqtaxi/device.hpp>

int main()
{
    embedded_iqtaxi::DeviceConfig dev_cfg;
    dev_cfg.dma.block_bytes = 4u * 1024u * 1024u;
    dev_cfg.dma.timeout_sec = 10.0;

    embedded_iqtaxi::EmbeddedIqtaxiDevice dev(dev_cfg);
    dev.open();

    embedded_iqtaxi::RxConfig rx;
    rx.sample_rate_hz = 61440000u;
    dev.configure_rx(rx);
    dev.start_rx();

    const std::uint8_t* block = dev.recv_rx_block(dev.block_bytes());
    const std::uint8_t* cs16 = block + embedded_iqtaxi::kIqtaxiDmaHeaderBytes;
    const std::size_t cs16_bytes =
        embedded_iqtaxi::iqtaxi_payload_bytes(dev.block_bytes());

    std::printf("received %zu CS16 payload bytes at %p\n",
                cs16_bytes, static_cast<const void*>(cs16));
    return 0;
}
```

For a Buildroot package, add `e200-embedded-iqtaxi` to the package
dependencies and compile with `pkg-config --cflags --libs embedded_iqtaxi`.
The final rootfs keeps the runtime shared library and tools. This Buildroot tree
removes `/usr/include` and `/usr/lib/pkgconfig` during final image generation,
so headers and `.pc` files are intended for staging/sysroot builds by default.

## RX Capture Tool

`embedded_iqtaxi_rx_capture` is the first embedded RX data-plane tool. It keeps
the existing E200 UDP control plane and receives IQ data from the PL through the
internal AXI DMA node. The command-line interface is unchanged, but the tool now
uses `EmbeddedIqtaxiDevice` instead of programming the PL path directly.

On E200:

```sh
embedded_iqtaxi_rx_capture --out /tmp/e200_rx_iq.bin
```

Useful explicit form:

```sh
embedded_iqtaxi_rx_capture \
  --ctrl-host 127.0.0.1 \
  --ctrl-port 49208 \
  --device /dev/my-axi-dma-driver_10 \
  --sample-rate 15360000 \
  --freq 2400000000 \
  --gain 20 \
  --mb 16 \
  --block-mb 4 \
  --out /tmp/e200_rx_iqtaxi.bin \
  --cs16-out /tmp/e200_rx_iq.cs16
```

The tool does this sequence:

1. Opens the UDP control socket to `e200_v25_server`.
2. Opens the AXI DMA node and maps one S2MM/MM2S coherent buffer pair.
3. Stops/reset the RX path, enables FPGA DMA mode, configures RF settings, and
   starts RX stream mode.
4. Repeatedly runs S2MM transfers and appends each DMA block to the output file.
5. Stops RX and restores FPGA DMA mode to `0` on exit.

For the internal DMA RX framer, each S2MM block is one IQTAXI packet:
`8-byte header + 8-byte timestamp + payload`. `--out` writes those full DMA
blocks. `--cs16-out` strips the 16-byte header/time prefix from each block and
writes payload-only interleaved CS16 IQ samples. The tool programs
`rx_sample_bytes` to `block_bytes - 16`. Use `--mb` for total capture size and
`--block-mb` for each DMA transfer; `--mb` must be a multiple of 4, and the
total capture size must be a multiple of the block size. The legacy
`--bytes`/`--block` forms remain available for scripts.

Use `--keep-dma-mode` when debugging the FPGA path with ILA and you want the
design to remain in DMA mode after the tool exits. Use `--no-config-rf` when the
lower server has already configured AD9361 and you only want to switch the
transport path and capture DMA data.

For ILA debug of a DMA timeout, trigger on `dma_mode` or `stream_start` instead
of `internal_rx_tvalid`, then keep the live state long enough to inspect:

```sh
embedded_iqtaxi_rx_capture \
  --out /tmp/e200_rx_iq.bin \
  --mb 4 \
  --block-mb 4 \
  --dma-timeout 10 \
  --hold-on-error 60 \
  --keep-dma-mode
```

## RX Stream Check Tool

Use `embedded_iqtaxi_rx_stream_check` when debugging RX continuity before
storage performance. It starts the same E200 RX DMA stream as the capture tool,
but never writes data to a file. Each DMA block is parsed as one IQTAXI packet,
then the tool checks packet header fields, sequence numbers, timestamps, IQ
power, and throughput.

Run a quick 10 second check on E200:

```sh
embedded_iqtaxi_rx_stream_check \
  --ctrl-host 127.0.0.1 \
  --ctrl-port 49208 \
  --device /dev/my-axi-dma-driver_10 \
  --sample-rate 15360000 \
  --freq 2400000000 \
  --gain 20 \
  --sec 10 \
  --block-mb 4
```

Or receive an exact number of DMA blocks:

```sh
embedded_iqtaxi_rx_stream_check --blocks 100 --block-mb 4
```

Expected result for a continuous stream is `result: PASS`, with `header errors`,
`seq errors`, and `timestamp errors` all zero. If this no-storage tool still
times out after the first 4 MiB block, inspect the PL/DMA stream handshake with
ILA. Useful signals include `internal_rx_tvalid`, `internal_rx_tready`,
`internal_rx_tlast`, `rx_deepfifo_tvalid`, `rx_deepfifo_tready`,
`iq_frame_dma_rx_tvalid`, `iq_frame_dma_rx_tready`, `iq_frame_dma_rx_tlast`,
`dma_mode`, and `stream_start`.
