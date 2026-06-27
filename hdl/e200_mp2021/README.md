# ANTSDR E200 MP2021 FPGA Project

This directory keeps the E200 MP2021 Vivado design in a source-first form.

Tracked source entry points:

- `src/`: hand-maintained RTL. The top-level file is `src/e200_mp2021.v`.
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
hdl/e200_mp2021/scripts/export_current_project_scripts.sh --apply
```

By default this reads:

```text
hdl/e200_mp2021/vivado/project/e200_mp2021/e200_mp2021.xpr
```

and updates:

```text
scripts/vivado/create_e200_fmql_gc080x_bd.tcl
scripts/vivado/create_e200_fmql_gc080x_sources.tcl
```

## Recreate Project

```sh
hdl/e200_mp2021/scripts/recreate_vivado_project.sh
```

The recreated project is written to:

```text
hdl/e200_mp2021/vivado/project/e200_mp2021/e200_mp2021.xpr
```

The Vivado project name is `e200_mp2021`; the top module is `e200_mp2021`.

## Build And Export Artifacts

```sh
hdl/e200_mp2021/scripts/export_e200_mp2021_artifacts.sh
```

Outputs are copied to:

```text
hdl/e200_mp2021/artifacts/e200_mp2021/
```

The artifact directory contains `e200_mp2021.bit`, `e200_mp2021.xsa`, any LTX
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
  `scripts/vivado/create_e200_fmql_gc080x_bd.tcl` and
  `scripts/vivado/create_e200_fmql_gc080x_sources.tcl`.
- A quick archive sanity check is:

```sh
rm -rf hdl/e200_mp2021/vivado/project
hdl/e200_mp2021/scripts/recreate_vivado_project.sh
```
