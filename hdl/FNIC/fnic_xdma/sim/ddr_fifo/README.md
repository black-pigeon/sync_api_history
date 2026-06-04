# FNIC DDR FIFO Simulation Notes

This directory is for the DDR deep FIFO simulation work.

## Two Simulation Levels

1. Fast FIFO logic simulation

Use `fnic_axi_ram_256_model.v` as a behavioral AXI4 memory. This is the preferred loop while developing:

- DDR ring pointer arithmetic
- whole-frame admission/drop
- AXI burst writer and reader
- backpressure and underflow/overflow counters

This model does not simulate DDR4 PHY calibration, byte-lane training, or real DDR timing. It is intentionally fast.

2. Xilinx DDR4 IP integration simulation

Use Vivado 2019.1 to export the simulation scripts for the generated `design_1_ddr4_0_0` IP:

```bash
hdl/FNIC/fnic_xdma/scripts/sim/export_ddr4_xsim_2019_1.sh
```

The exported files will be placed under:

```text
hdl/FNIC/fnic_xdma/sim/ddr_fifo/xilinx_ddr4_xsim
```

Vivado's DDR4 IP sources live under:

```text
/opt/Xilinx/Vivado/2019.1/data/ip/xilinx/ddr4_v2_2
```

The bundled DDR4 memory model files are in:

```text
/opt/Xilinx/Vivado/2019.1/data/ip/xilinx/ddr4_v2_2/data/dlib/ultrascale/ddr4_sdram/tb/ddr4_model
```

The DDR4 full model path is useful after the FIFO core passes the fast AXI RAM simulation. It will be much slower than the behavioral AXI RAM path.

Current Vivado xsim 2019.1 caveat:

- The Xilinx/Micron DDR4 memory model testbench style uses Verilog `tran` primitives to connect bidirectional DQ/DQS wires.
- xsim 2019.1 rejects `tran` during elaboration.
- Replacing `tran` with SystemVerilog `alias` is not usable either; xsim 2019.1 reports that net alias is not supported for simulation.
- Therefore the full DDR4 component model is kept as an integration target, but the practical CI/development regression uses the AXI DDR jitter model below.
- If full DDR4 component-level simulation is required, use a simulator that supports this model style, such as Questa/VCS, or retry with a newer Vivado simulator.

## Current FNIC DDR AXI Shape

The FNIC block design exports a 256-bit AXI4 DDR port:

```text
ddr_axi_aw*
ddr_axi_w*
ddr_axi_b*
ddr_axi_ar*
ddr_axi_r*
```

The first FIFO simulations should keep the same width:

```text
AXI_DATA_WIDTH = 256
AXI_ADDR_WIDTH = 32
AXI_ID_WIDTH   = 4
AXI_BURST_LEN  = 64 beats
```

## Fast DDR FIFO Unit Test

Current files:

```text
../../hdl/fnic_axis_fifo_256.v
../../hdl/fnic_ddr_axis_fifo_256.v
fnic_axi_ram_256_model.v
tb_fnic_ddr_axis_fifo_256.v
run_tb_fnic_ddr_axis_fifo_256.sh
```

Run:

```bash
./run_tb_fnic_ddr_axis_fifo_256.sh
```

Expected output:

```text
PASS: frames=5 beats=1473 used_peak=1351 wr_stall=32 rd_stall=0
```

Current coverage:

1. Instantiate `fnic_ddr_axis_fifo_256`.
2. Connect its AXI port to `fnic_axi_ram_256_model`.
3. Push mixed frames with `0x5503` headers.
4. Randomize output backpressure.
5. Check frame order, `length`, `seq`, and payload.
6. Exercise 256-bit AXI burst write/read through the DDR ring buffer.

Remaining testbench work:

1. Force near-full ring conditions and verify whole-frame drops.
2. Inject bad magic and bad length frames.
3. Add long random regression with variable read latency and AXI stalls.

## Long DDR Jitter Regression

The AXI RAM model now supports DDR-like jitter:

- `READ_LATENCY`
- `READ_LATENCY_JITTER`
- `AW_STALL_PERCENT`
- `W_STALL_PERCENT`
- `AR_STALL_PERCENT`
- `R_STALL_PERCENT`

The long regression drives MiB-scale packet traffic through the DDR FIFO and randomizes AXI write/read acceptance and output backpressure.

Run 4 MiB with 32 KiB packets:

```bash
TOTAL_BYTES=4194304 PACKET_BYTES=32768 ./run_tb_fnic_ddr_axis_fifo_256_long.sh
```

Expected output includes:

```text
PASS DDR FIFO long jitter: frames=128 bytes=4194304 beats=131072 used_peak=128507 wr_stall=9161 rd_stall=233 underflow=368
```

This test is not a DDR PHY calibration test. It is intended to validate the DDR FIFO controller behavior under realistic AXI-side effects:

1. Large buffered occupancy, several MiB.
2. Random command and data channel stalls.
3. Variable read latency.
4. XDMA-side output backpressure.
5. Frame ordering and payload integrity across the DDR ring.
