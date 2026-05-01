# Source Management

This repository is intended to track source, board configuration, patch files,
and reproducible build scripts. Generated Vivado projects, CMake build trees,
captured IQ data, and fetched upstream source trees should stay out of normal
Git history.

## DFONE source layout

The DFONE work is split across these directories:

- `hdl/dfone/`
  - RTL, constraints, Vivado Tcl project recreation scripts, and checked-in IP
    configuration files needed to rebuild the FPGA design.
- `board/dfone/`
  - Board configuration, boot files, Buildroot/Linux/U-Boot patches, device
    tree fragments, rootfs hooks, and the board-side `init_ad9361_dfone`
    application source.
- `host_app/DFONE/`
  - Host-side CMake project, CLI/GUI source, protocol definitions, transport
    layer, and DFONE operation notes.
- `scripts/`
  - Shared build, reset, source-fetch, image-generation, and board-management
    scripts.

## Track in Git

Track these file classes:

- `*.c`, `*.h`, `*.cpp`, `*.hpp`, `CMakeLists.txt`
- `*.v`, `*.sv`, `*.vhd`, `*.xdc`, `*.xci`, `*.coe`
- `*.tcl`, `*.sh`, `*.py`, `Makefile`, `*.mk`
- board files under `board/dfone/boot`, `board/dfone/buildroot`,
  `board/dfone/linux`, `board/dfone/u-boot`, and `board/dfone/patches`
- documentation under `README.md`, `docs/`, and board/app-specific notes

For DFONE, a good first commit usually includes:

```bash
git add README.md docs/SOURCE_MANAGEMENT.md .gitignore Makefile board/common.mk scripts
git add board/dfone hdl/dfone host_app/DFONE
git status --short
```

Review `git status` before committing. If a generated file appears, update
`.gitignore` or add it intentionally with a short reason in the commit message.

## Do not track by default

Keep these out of normal Git history:

- fetched upstream trees: `linux-xlnx/`, `u-boot-xlnx/`, `buildroot-xilinx/`,
  `arm-trusted-firmware/`, `embeddedsw/`, `device-tree-xlnx/`
- Vivado generated projects and run outputs: `hdl/**/vivado/project/`,
  `.Xil/`, `*.runs/`, `*.cache/`, `*.gen/`, `*.hw/`, `*.sim/`, `*.dcp`
- CMake build directories and binaries: `build/`, `build-*`, `CMakeFiles/`,
  `CMakeCache.txt`, `cmake_install.cmake`
- local test captures and GUI state: `*.cs16`, `*.bin`, `imgui.ini`
- copied nested repository metadata such as `board/dfone/init_ad9361_dfone/.git/`

## Hardware artifacts

The source repository should be able to recreate the Vivado project from Tcl:

```bash
bash hdl/dfone/scripts/recreate_vivado_project.sh
```

The generated `*.bit`, `*.xsa`, and `*.ltx` files are ignored by default. For a
known-working DFONE HDL milestone, publish those files as a GitHub Release
asset or track them with Git LFS if the team wants binary artifacts in the repo.

Recommended release asset set:

```text
dfone_system_top.bit
dfone_system_top.xsa
SHA256SUMS
```

## Cleanup checks

Preview ignored files that Git would remove from the working tree:

```bash
git clean -ndX
```

Preview all untracked files, including files not ignored:

```bash
git clean -nd
```

Use the preview output to decide whether a file should be tracked, ignored, or
kept only as a local build artifact.
