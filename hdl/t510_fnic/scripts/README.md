# T510 FNIC Vivado Scripts

## Recreate the Project

```bash
hdl/t510_fnic/scripts/recreate_vivado_project.sh
```

Default output:

```text
hdl/t510_fnic/vivado/project/t510_fnic_aurora/
```

Versioned output:

```bash
hdl/t510_fnic/scripts/recreate_vivado_project.sh --tag 2026_05_25
```

This creates:

```text
hdl/t510_fnic/vivado/project/t510_fnic_2026_05_25/
```

## Environment

The script uses `scripts/xilinx-settings.sh` when present, otherwise it falls back to:

```text
/opt/Xilinx/Vivado/${XILINX_VERSION:-2022.2}/settings64.sh
```

## Manifest

Each recreated project writes:

```text
project_manifest.txt
```

into the project directory with the project name, tag, git SHA, and timestamp.

Build bitstream:

```bash
hdl/t510_fnic/scripts/build_t510_fnic_aurora_bit.sh
```
