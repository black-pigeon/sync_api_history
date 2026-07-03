# Embedded IQTAXI Migration Notes

## Goal

Port the host IQTAXI stack to E200 userspace while replacing the low-level UDP
stream transport with the internal AXI DMA device.

## First Usable Architecture

- Control plane: keep using UDP commands to the existing `e200_v25_server`
  control port. On the board, the embedded IQTAXI process can target
  `127.0.0.1:49208`. This avoids changing the lower firmware while we bring up
  embedded streaming.
- Data plane: use `/dev/my-axi-dma-driver_10` through `DmaZeroCopy`.
- Packet format: keep the existing IQTAXI/VRT-like 16-byte header and IQ payload
  layout so the existing RX/TX packet handlers can be reused.
- PL mode selection: the application must switch the FPGA into DMA mode before
  trying to receive data through AXI DMA.

## Bring-Up Order

1. Validate DMA node and CMA with `embedded_iqtaxi_dma_smoke`.
2. Add the DMA-backed `zero_copy_if` transport.
3. Port the stream packet handlers on top of `DmaZeroCopy`.
4. Add a small E200 embedded device wrapper that opens a UDP control socket to
   `127.0.0.1:49208` and sets DMA mode, sample rate, frequency, gain, and
   stream start/stop through the existing lower server.
5. Add RX capture and TX replay examples that run entirely on the board.

## Current State

- `AxiDmaChannel` wraps the E200 AXI DMA ioctl/mmap API.
- `DmaZeroCopy` adapts `AxiDmaChannel` to the host IQTAXI `zero_copy_if`
  interface.
- `EmbeddedIqtaxiDevice` provides the first host-like PS API for RX: open the
  device, configure RF/PL RX settings, start RX, and receive DMA IQTAXI blocks.
- Real RX/TX requires the PL path to be switched into DMA mode first.
