# FNIC XDMA Vivado Project Scripts

These scripts manage the FNIC XDMA + Aurora Vivado 2019.1 project in the same style as `hdl/dfone/scripts`.
The canonical recreate path is the exported Tcl under `scripts/vivado/`; the
older hand-written `scripts/create_fnic_xdma_2019_1.tcl` is kept only as a
legacy reference.

## Recreate the Project

```bash
hdl/FNIC/fnic_xdma/scripts/recreate_vivado_project.sh
```

By default this recreates:

```text
hdl/FNIC/fnic_xdma/fnic_xdma_2019_1/fnic_xdma_2019_1.xpr
```

The default recreate flow removes the target project directory first. This is
intentional: Vivado `.xpr` files can retain stale `$PSRCDIR/sources_1/ip/...`
references after IP files are moved into versioned `lib/ip`. Use `--no-clean`
only when you deliberately want to reuse an existing project directory.

To test regeneration without touching the checked-out project directory:

```bash
hdl/FNIC/fnic_xdma/scripts/recreate_vivado_project.sh \
  --project-name fnic_xdma_recreate_test \
  --project-dir /tmp/fnic_xdma_recreate_test \
  --clean
```

To create a versioned project directory:

```bash
hdl/FNIC/fnic_xdma/scripts/recreate_vivado_project.sh --tag 2026_05_25
```

This creates:

```text
hdl/FNIC/fnic_xdma/fnic_xdma_2026_05_25/
```

## Export the Current GUI Project State

After changing the block design or filesets in Vivado, export the current state:

```bash
hdl/FNIC/fnic_xdma/scripts/export_current_project_scripts.sh --apply
```

To refresh the scripts from the known-good reference project:

```bash
hdl/FNIC/fnic_xdma/scripts/export_current_project_scripts.sh \
  --project hdl/FNIC/fnic_xdma/fnic_xdma_2019_1_ok/fnic_xdma_2019_1.xpr \
  --apply
```

This updates:

```text
hdl/FNIC/fnic_xdma/scripts/vivado/create_fnic_xdma_bd.tcl
hdl/FNIC/fnic_xdma/scripts/vivado/create_fnic_xdma_sources.tcl
```

It also leaves generated copies and a report under:

```text
hdl/FNIC/fnic_xdma/scripts/vivado/generated/
```

## Vivado Version

`fnic_xdma` uses Vivado 2019.1 by default:

```text
/opt/Xilinx/Vivado/2019.1/settings64.sh
```

Build bitstream:

```bash
hdl/FNIC/fnic_xdma/scripts/build_fnic_xdma_2019_1_bit.sh
```

Each recreated project writes a `project_manifest.txt` file into the project
directory with the tag, git SHA, and timestamp.

## GT Placement

## Block Design and IP Ownership

`create_fnic_xdma_bd.tcl` recreates the top `design_1` block design, including
XDMA, Aurora, and DDR4. Do not add BD-generated IP such as
`design_1_ddr4_0_0.xci`, `design_1_xdma_0_0.xci`, or `bd_45eb_*` into
`lib/ip`; Vivado regenerates those under the recreated project's `.srcs`
directory.

The versioned `lib/ip` directory should contain only top-level project IP:

```text
lib/ip/fnic_axis_async_fifo_256_ip/fnic_axis_async_fifo_256_ip.xci
lib/ip/ila_0/ila_0.xci
lib/ip/ila_1/ila_1.xci
```

The exported block design pins the XDMA GT selection to:

```text
CONFIG.en_gt_selection = true
CONFIG.select_quad = GTY_Quad_225
```

Aurora remains on:

```text
CONFIG.CHANNEL_ENABLE = X0Y12 X0Y13 X0Y14 X0Y15
```

This keeps PCIe x8 on the lower two quads and Aurora x4 on the schematic's Aurora quad, avoiding the XDMA/Aurora `GTYE4_CHANNEL_X0Y12` placement conflict.
