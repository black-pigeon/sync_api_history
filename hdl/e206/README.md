# ANTSDR E206 FPGA Project

This directory keeps the E206 Vivado design in a source-first form.

Tracked source entry points:

- `src/`: hand-maintained RTL. The top-level file is `src/e206.v`.
- `ip_repo/`: local packaged IP and checked-in `.xci` IP definitions.
- `src/library/`: ADI/local IP repository used by the block design.
- `lib/external/`: staged copies of legacy HDL sources.
- `xdc/`: canonical board/timing constraints.
- `scripts/vivado/`: Tcl used to recreate the Vivado project and export
  bitstream/XSA artifacts.

Generated Vivado folders such as `*.runs`, `*.gen`, `*.cache`, `.Xil`, and the
working `.xpr` are intentionally ignored. If the block design changes, export
the current project scripts again and review the generated diff.

## Export Current Project State

From this repository:

```sh
hdl/e206/scripts/export_current_project_scripts.sh --apply
```

By default this reads:

```text
hdl/e206/vivado/project/e206/e206.xpr
```

and updates:

```text
scripts/vivado/create_e206_bd.tcl
scripts/vivado/create_e206_sources.tcl
```

## Recreate Project

```sh
hdl/e206/scripts/recreate_vivado_project.sh
```

The recreated project is written to:

```text
hdl/e206/vivado/project/e206/e206.xpr
```

The Vivado project name is `e206`; the top module is `e206`.

## Build And Export Artifacts

```sh
hdl/e206/scripts/export_e206_artifacts.sh
```

Outputs are copied to:

```text
hdl/e206/artifacts/e206/
```

The artifact directory contains `e206.bit`, `e206.xsa`, any LTX
debug files, and `MANIFEST.txt`. The manifest records Vivado version, project
path, source bitstream path, git branch/commit, dirty state, and generation
time.

The image builder consumes the exported `.bit` and `.xsa` from this artifact
directory. The export script uses the existing `impl_1` bitstream by default.
To force a fresh implementation run before exporting, pass `--rebuild`.

## Maintenance Notes

- Treat `vivado/project/` as disposable. Recreate it from scripts instead of
  editing it directly for long-term storage.
- After editing the block design in Vivado, run
  `scripts/export_current_project_scripts.sh --apply` and review the changes to
  `scripts/vivado/create_e206_bd.tcl` and
  `scripts/vivado/create_e206_sources.tcl`.
- A quick archive sanity check is:

```sh
rm -rf hdl/e206/vivado/project
hdl/e206/scripts/recreate_vivado_project.sh
```
