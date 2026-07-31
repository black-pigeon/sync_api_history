# M300 Golden Vivado Project Scripts

The current M300 source-of-truth is the working Vivado 2019.1 single-image
project:

```text
hdl/m300/vivado/project/m300_golden/m300_golden.xpr
```

The project directory itself is generated and is not versioned.  Git tracks
the inputs needed to recreate it:

```text
hdl/m300/hdl/                 top-level RTL and Flash update RTL
hdl/m300/lib/                 IQ framework, packaged IP and standalone IP
hdl/m300/src/async_fifo/      AD9361 IQ clock-domain crossing RTL
hdl/m300/xdc/                 pin, timing and bitstream constraints
hdl/m300/scripts/             recreate, check, build and export scripts
```

The authoritative project descriptions are:

```text
hdl/m300/scripts/vivado/create_fnic_xdma_project.tcl
hdl/m300/scripts/vivado/create_fnic_xdma_bd.tcl
hdl/m300/scripts/vivado/create_fnic_xdma_sources.tcl
```

Do not commit `vivado/project/`, `.runs/`, `.srcs/`, `.cache/`, `.gen/`,
`.ip_user_files/`, BIT/BIN/PRM files, readback files, or generated export
reports.  Put release bitstreams in a release package rather than using them
as project inputs.

## Export the Current Golden State

After changing the block design or project filesets in the Vivado GUI, export
the current state into a review directory first:

```bash
hdl/m300/scripts/export_current_project_scripts.sh \
  --out-dir /tmp/m300_golden_export
```

The default input is `m300_golden/m300_golden.xpr`.  Review
`create_fnic_xdma_bd.tcl`, `create_fnic_xdma_sources.tcl`, and
`PROJECT_STATE.txt`, then apply the export:

```bash
hdl/m300/scripts/export_current_project_scripts.sh --apply
```

The exporter intentionally excludes Vivado-generated BD wrappers, MIG/XDMA
HDL, IP shared sources and output products.  Only repository RTL/XDC and the
standalone `ila_0.xcix`/`ila_1.xcix` are listed in the recreated project.
Missing tracked inputs cause project creation to fail immediately.

Before committing a hardware baseline, verify that none of those inputs is
still untracked:

```bash
hdl/m300/scripts/check_m300_version_inputs.sh
```

The check is expected to fail until newly created RTL/Tcl files have been
added with `git add`; this prevents a local-only source from being omitted
from the recorded version.

To export an explicitly selected project:

```bash
hdl/m300/scripts/export_current_project_scripts.sh \
  --project /path/to/project.xpr \
  --out-dir /tmp/m300_export
```

## Recreate the Single-image Project

Recreate `m300_golden` from tracked files:

```bash
hdl/m300/scripts/recreate_m300_single_image_project.sh
```

This entry removes and recreates
`hdl/m300/vivado/project/m300_golden`; close that project in the Vivado GUI
first.  For a non-destructive reproducibility test, use an explicit temporary
directory:

```bash
hdl/m300/scripts/recreate_vivado_project.sh \
  --project-name m300_golden_rebuild \
  --project-dir /tmp/m300_golden_rebuild \
  --tag golden \
  --clean
```

Each recreated project writes `project_manifest.txt` with the part, Vivado
version, build time, Git commit and dirty state.  The implementation run is
configured to generate both `system_top.bit` and `system_top.bin`.

The current Flash layout is one image at address `0x00000000`.  The historical
filename `xdc/multiboot_golden.xdc` is retained because the working project
uses it, but it contains no `NEXT_CONFIG_ADDR` or `NEXT_CONFIG_REBOOT` setting.
It sets SPIx4, 50 MHz configuration rate, compression and configuration
fallback for the address-zero image.  The Update-slot/multiboot build scripts
are legacy only and are not part of the supported M300 build flow.

## Check and Build

Build the recreated Golden project:

```bash
hdl/m300/scripts/build_m300_single_image.sh
```

Before synthesis, the build checks the known-working hardware baseline,
including:

- AD9361 `ADC_INIT_DELAY=29` and the two asynchronous IQ FIFOs.
- XDMA `Shared_Logic_Both_7xG2=false` with two H2C and two C2H channels.
- LP8758 completion releasing Clock Wizard reset, then Clock Wizard lock
  releasing MIG.
- AD9361 delay clock and MIG reference-clock connections.

If an older GUI project needs only those baseline repairs, use the existing
Vivado-console helpers and inspect their reported changes before rebuilding:

```tcl
source /home/wcc/vm_box/xilinx_image_builder/hdl/m300/scripts/vivado/restore_m300_working_baseline.tcl
source /home/wcc/vm_box/xilinx_image_builder/hdl/m300/scripts/vivado/apply_m300_power_sequence.tcl
```

## Export Release Artifacts

Export the current implementation result and a raw SPIx4 configuration BIN:

```bash
hdl/m300/scripts/export_m300_artifacts.sh
```

Outputs are generated under `hdl/m300/artifacts/m300/`:

```text
m300_golden.bit
m300_golden.bin
MANIFEST.txt
```

Use `--rebuild` to reset and rerun implementation.  Defaults match the board:

```text
M300_CFGMEM_INTERFACE=SPIx4
M300_CFGMEM_SIZE_MB=32
M300_CFGMEM_LOAD_OFFSET=0x0
```

The implementation-produced `system_top.bin` is also suitable for the M300
host Flash programmer.  See `hdl/m300/M300_MULTIBOOT.md` (historical filename)
for the single-image Flash programming and readback-verification command.

## Tool Version

The reproducible baseline uses:

```text
Vivado 2019.1
xc7a200tfbg484-2
/opt/Xilinx/Vivado/2019.1/settings64.sh
```

Set `VIVADO_SETTINGS_FILE` only when the installation location differs.
`M300_USE_REPO_XILINX_SETTINGS=1` opts into the repository-wide Xilinx setup;
the default deliberately pins Vivado 2019.1.
