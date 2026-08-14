# ANTSDR E200 IQTaxi FPGA Project

This directory keeps the E200 Vivado design in a source-first form, similar to
`hdl/dfone`.

Tracked source entry points:

- `src/`: hand-maintained RTL.
- `ip_repo/`: local packaged IP and checked-in `.xci` IP definitions.
- `src/library/`: ADI/local IP repository used by the block design.
- `lib/external/`: staged copies of legacy HDL sources that the original
  project referenced from outside this repository.
- `xdc/`: canonical board/timing constraints.
- `scripts/vivado/`: Tcl used to recreate the Vivado project and export
  bitstream/XSA artifacts.

Generated Vivado folders such as `*.runs`, `*.gen`, `*.cache`, `.Xil`, and the
working `.xpr` are intentionally ignored. If the block design changes, export
the current project scripts again and review the generated diff.

## Export Current Project State

From this repository:

```sh
hdl/antsdr_e200/scripts/export_current_project_scripts.sh --apply
```

By default this reads:

```text
hdl/antsdr_e200/e200_iqtaxi.xpr
```

and updates:

```text
scripts/vivado/create_e200_fmql_gc080x_bd.tcl
scripts/vivado/create_e200_fmql_gc080x_sources.tcl
```

## Recreate Project

```sh
hdl/antsdr_e200/scripts/recreate_vivado_project.sh
```

## E200 Reference PLL Control

E200 uses `src/top/ppsloop.v` to discipline its 40 MHz VCTCXO from either the
external PPS input or the external 10 MHz input. The module derives its own
200 MHz measurement clock from that VCTCXO and drives the board LTC2630 DAC.
The default DAC code is `42580`.

The AXI SDR control block at `0x43c20000` exposes:

| Register | Offset | Direction | Description |
|---|---:|---|---|
| 53 | `0xD4` | R/W | `0`: external-reference loop, `1`: manual DAC |
| 54 | `0xD8` | R/W | Manual LTC2630 value in bits `[15:0]` |
| 55 | `0xDC` | R/W | External reference: `0`: PPS, `1`: 10 MHz |
| 57 | `0xE4` | R/O | PLL status and active DAC value |

Register 57 contains `locked` at bit 0, `reference valid` at bit 1,
`10 MHz detected` at bit 2, `PPS detected` at bit 3, selected source at bits
`[5:4]` (`0=PPS`, `1=10 MHz`, `2=manual`), and the active LTC2630 value at
bits `[31:16]`.

The recreated project is written to:

```text
hdl/antsdr_e200/vivado/project/e200_iqtaxi/e200_iqtaxi.xpr
```

## Build And Export Artifacts

```sh
hdl/antsdr_e200/scripts/export_e200_iqtaxi_artifacts.sh
```

Outputs are copied to:

```text
hdl/antsdr_e200/artifacts/e200_iqtaxi/
```

The image builder should consume the exported `.bit` and `.xsa` from that
artifact directory when a reproducible hardware handoff is needed.

The artifact export script uses the existing `impl_1` bitstream by default. To
force a fresh implementation run before exporting, pass `--rebuild`.

## Maintenance Notes

- Treat `vivado/project/` as disposable. Recreate it from scripts instead of
  editing it directly for long-term storage.
- After editing the block design in Vivado, run
  `scripts/export_current_project_scripts.sh --apply` and review the changes to
  `scripts/vivado/create_e200_fmql_gc080x_bd.tcl` and
  `scripts/vivado/create_e200_fmql_gc080x_sources.tcl`.
- If the Vivado fileset references new HDL outside this directory, the export
  script stages known legacy sources into `lib/external/` so this project stays
  self-contained.
- A quick archive sanity check is:

```sh
rm -rf hdl/antsdr_e200/vivado/project
hdl/antsdr_e200/scripts/recreate_vivado_project.sh
```
