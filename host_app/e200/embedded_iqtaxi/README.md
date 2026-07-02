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
- Default DMA block size is 1 MiB. The kernel driver supports up to 4 MiB per
  transfer, selectable with `--block`.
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

## RX Capture Tool

`embedded_iqtaxi_rx_capture` is the first embedded RX data-plane tool. It keeps
the existing E200 UDP control plane and receives IQ data from the PL through the
internal AXI DMA node.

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
  --bytes 16777216 \
  --block 4194304 \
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
`rx_sample_bytes` to `block_bytes - 16`, so `--bytes` must currently be a
multiple of `--block`.

Use `--keep-dma-mode` when debugging the FPGA path with ILA and you want the
design to remain in DMA mode after the tool exits. Use `--no-config-rf` when the
lower server has already configured AD9361 and you only want to switch the
transport path and capture DMA data.

For ILA debug of a DMA timeout, trigger on `dma_mode` or `stream_start` instead
of `internal_rx_tvalid`, then keep the live state long enough to inspect:

```sh
embedded_iqtaxi_rx_capture \
  --out /tmp/e200_rx_iq.bin \
  --bytes 4194304 \
  --block 4194304 \
  --dma-timeout 10 \
  --hold-on-error 60 \
  --keep-dma-mode
```
