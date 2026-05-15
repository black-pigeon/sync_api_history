# DFONE HDL

本目录保存 DFONE 的 Vivado HDL 源码、IP 配置、约束文件和工程重建脚本。
当前版本是已经经过硬件验证的第一版 DFONE HDL baseline。

## 当前范围

- 器件：`XCZU5EV-2SFVC784I`
- Vivado 版本：`2022.2`
- 工程流程：通过 Tcl 重建 Vivado 工程，并导出 bitstream 和 XSA 给镜像构建流程使用
- PS 端外设配置：
  - QSPI x4：`MIO0..5`
  - eMMC 8-bit：`MIO13..23`
  - I2C1：`MIO24..25`
  - GEM0 RGMII：`MIO26..37`
  - UART1：`MIO40..41`
  - USB0 ULPI：`MIO52..63`，reset 使用 `MIO42`
  - PHY reset：`MIO43`，作为 GPIO 使用
  - SD1 4-bit：`MIO46..51`，card-detect 使用 `MIO45`
  - GEM0 MDIO：`MIO76..77`
  - DDR4：`2 x MT40A512M16LY-062E`，32-bit bus，2 GiB
  - PS 参考时钟：`33.33333333 MHz`

## 已知限制

- 原理图中有 PCIe，但当前第一版可工作 baseline 没有启用 PCIe bring-up。
- Ethernet PHY reset、pad tuning 和 Linux PHY delay tuning 仍需要板级验证。
- DDR 时序目前按 Micron 拓扑配置为相对保守的 ZynqMP DDR4-2400 参数，后续仍建议做硬件稳定性验证。

## 源码布局

建议纳入 Git 跟踪的文件：

- `scripts/recreate_vivado_project.sh`
- `scripts/export_current_project_scripts.sh`
- `scripts/vivado/*.tcl`
- `lib/*.v`
- `lib/center_control_1.0/*.v`
- `lib/coes/*.coe`
- `lib/ip/**/*.xci`
- 其他 Vivado 重建工程所必需的 IP 配置或源码文件
- `xdc/*.xdc`

不建议纳入普通 Git 历史的生成物：

- `vivado/project/`
- `.Xil/`
- `*.runs/`
- `*.cache/`
- `*.gen/`
- `*.dcp`
- `*.bit`
- `*.xsa`

这些生成物已经由仓库根目录的 `.gitignore` 忽略。

## 重建 Vivado 工程

在完整仓库中运行：

```bash
bash hdl/dfone/scripts/recreate_vivado_project.sh
```

如果已经把 `hdl/dfone` 单独拷贝成独立目录，则在该目录内运行：

```bash
bash scripts/recreate_vivado_project.sh
```

默认使用：

```text
/opt/Xilinx/Vivado/2022.2/settings64.sh
/opt/Xilinx/Vitis/2022.2/settings64.sh
```

如果 Xilinx 安装路径不同，可以显式指定：

```bash
VIVADO_SETTINGS_FILE=/path/to/Vivado/settings64.sh \
VITIS_SETTINGS_FILE=/path/to/Vitis/settings64.sh \
bash scripts/recreate_vivado_project.sh
```

重建后会生成：

```text
vivado/project/dfone/dfone.xpr
```

重建工程使用：

- 顶层模块：`system_top`
- block design 生成脚本：`scripts/vivado/create_dfone_bd.tcl`
- 本工程 IP 配置：`lib/ip/`
- ADI HDL IP repository：`lib/library/`
- 约束文件：`xdc/pinmap.xdc`

## 生成硬件交付物

Vivado 工程实现并导出后，期望得到：

```text
artifacts/dfone/dfone_system_top.bit
artifacts/dfone/dfone_system_top.xsa
```

这些二进制文件默认不进入普通源码提交。如果要保存某个已知可工作的 HDL
里程碑，建议把它们作为 GitHub Release assets 发布，或者用 Git LFS 管理。

## 从已验证工程反向导出脚本

如果你在 Vivado GUI 中修改并验证了工程，可以把当前工程状态反向导出成 Tcl，
再回写到源码脚本中。

先只导出，不覆盖现有脚本：

```bash
bash scripts/export_current_project_scripts.sh \
  --project vivado/project/dfone/dfone.xpr
```

导出结果会放在：

```text
scripts/vivado/generated/
```

其中包含：

- Vivado 自动生成的 block design Tcl
- 从当前工程复制回 `lib/ip/` 的顶层 `.xci/.xcix` IP 配置
- `create_dfone_sources.tcl`，包含 HDL、约束和顶层 IP 文件列表
- `PROJECT_STATE.txt`，记录 top、part、sources、constraints、IP 文件等工程状态

确认导出的 Tcl 无误后，再覆盖当前跟踪的 block design 创建脚本：

```bash
bash scripts/export_current_project_scripts.sh \
  --project vivado/project/dfone/dfone.xpr \
  --apply
```

`--apply` 会覆盖：

```text
scripts/vivado/create_dfone_bd.tcl
scripts/vivado/create_dfone_sources.tcl
```

同时保留备份：

```text
scripts/vivado/create_dfone_bd.tcl.bak
scripts/vivado/create_dfone_sources.tcl.bak
```

默认情况下，当前工程中位于 `vivado/project/.../sources_1/ip/` 且不属于 block design
内部自动生成的 IP 会被复制到：

```text
lib/ip/<ip_name>/<ip_name>.xci
```

如果需要导出到其他目录，可以使用：

```bash
bash scripts/export_current_project_scripts.sh \
  --project vivado/project/dfone/dfone.xpr \
  --ip-dir /path/to/ip_dir
```
