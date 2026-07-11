# M300 Vivado Project Scripts

These scripts keep the M300 Vivado 2019.1 project reproducible from tracked
sources, matching the E200/E206 management flow.

The checked-in source of truth is:

```text
hdl/m300/hdl/
hdl/m300/xdc/
hdl/m300/lib/
hdl/m300/scripts/vivado/create_fnic_xdma_project.tcl
hdl/m300/scripts/vivado/create_fnic_xdma_bd.tcl
hdl/m300/scripts/vivado/create_fnic_xdma_sources.tcl
```

Vivado-generated project directories under `vivado/project/`, plus `.runs/`,
`.srcs/`, `.cache/`, and `.ip_user_files/` are generated state and are ignored.

## 1. Export the Current Vivado State

After changing the block design or project filesets in Vivado, export the
current project state back into Tcl:

```bash
hdl/m300/scripts/export_current_project_scripts.sh --apply
```

By default this reads:

```text
hdl/m300/vivado/project/m300/m300.xpr
```

and updates:

```text
hdl/m300/scripts/vivado/create_fnic_xdma_bd.tcl
hdl/m300/scripts/vivado/create_fnic_xdma_sources.tcl
```

Generated review copies and a project report are left under:

```text
hdl/m300/scripts/vivado/generated/
```

To export from another Vivado project:

```bash
hdl/m300/scripts/export_current_project_scripts.sh \
  --project /path/to/m300.xpr \
  --apply
```

## 2. Recreate the Vivado Project

Recreate the canonical project from tracked Tcl:

```bash
hdl/m300/scripts/recreate_vivado_project.sh
```

This creates:

```text
hdl/m300/vivado/project/m300/m300.xpr
```

The default flow removes the target project directory first. To test
regeneration without touching the checked-out project directory:

```bash
hdl/m300/scripts/recreate_vivado_project.sh \
  --project-name m300_recreate_test \
  --project-dir /tmp/m300_recreate_test \
  --clean
```

To create a tagged project directory:

```bash
hdl/m300/scripts/recreate_vivado_project.sh --tag 2026_07_11
```

This creates:

```text
hdl/m300/vivado/project/m300_2026_07_11/
```

Each recreated project writes `project_manifest.txt` with the tag, timestamp,
git SHA, and git dirty state.

## 3. Build and Export bit/BIN

Build the bitstream only:

```bash
hdl/m300/scripts/build_m300_bit.sh
```

Export the current bitstream and raw configuration BIN:

```bash
hdl/m300/scripts/export_m300_artifacts.sh
```

The export script writes:

```text
hdl/m300/artifacts/m300/m300.bit
hdl/m300/artifacts/m300/m300.bin
hdl/m300/artifacts/m300/MANIFEST.txt
```

If no bitstream exists, it launches the selected implementation run. To force a
fresh implementation:

```bash
hdl/m300/scripts/export_m300_artifacts.sh --rebuild
```

The current GUI project uses `impl_2`; recreated projects may use `impl_1`.
Both build/export scripts select the available top-level implementation run
automatically.

The BIN is generated with Vivado `write_cfgmem`. Defaults are:

```text
M300_CFGMEM_INTERFACE=SPIx1
M300_CFGMEM_SIZE_MB=32
M300_CFGMEM_LOAD_OFFSET=0x0
```

Override them from the environment if the target flash geometry changes:

```bash
M300_CFGMEM_SIZE_MB=64 hdl/m300/scripts/export_m300_artifacts.sh
```

## Vivado Version

M300 uses Vivado 2019.1 and the Artix-7 200T target part by default:

```text
/opt/Xilinx/Vivado/2019.1/settings64.sh
xc7a200tfbg484-2
```

Set `XILINX_VERSION` or `VIVADO_SETTINGS_FILE` to override this. The
repository-level `scripts/xilinx-settings.sh` is used only when
`M300_USE_REPO_XILINX_SETTINGS=1`, because the global default may point at a
newer Vivado release.
