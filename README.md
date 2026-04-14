# xilinx_image_builder

这个仓库用于从独立源码构建 Zynq UltraScale+ MPSoC / RFSoC 固件镜像，不依赖 PetaLinux 单体工程。

当前最主要的交付对象是 `T510-AI`。如果你是第一次接手这块板子，建议按下面顺序阅读：

1. [board/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/README.md)
2. [hdl/t510_ai/README.md](/home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/README.md)
3. [board/t510-ai/app_rfdc/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/README.md)
4. [host_app/T510_AI_DPDK/README.md](/home/wcc/vm_box/xilinx_image_builder/host_app/T510_AI_DPDK/README.md)

## 仓库做什么

这个工程把固件拆成独立组件构建：

- `hdl/`
  - 板级 FPGA 工程和导出物
- `board/<board>/`
  - 板级配置、patch、overlay、rootfs 安装脚本和板端应用
- `u-boot-xlnx/`
  - U-Boot
- `linux-xlnx/`
  - Linux 内核
- `buildroot-xilinx/`
  - rootfs 和交叉工具链
- `arm-trusted-firmware/`
  - BL31
- `embeddedsw/`
  - FSBL / PMUFW
- `device-tree-xlnx/`
  - DTG 基础设备树
- `host_app/T510_AI_DPDK/`
  - T510-AI 的 GUI 上位机程序

## T510-AI 端到端链路

完整闭环分成 4 层：

1. `hdl/t510_ai`
   - 生成 `t510_ai_100g_full_system_top.bit` 和 `t510_ai_100g_full_system_top.xsa`
2. `make BOARD=t510-ai`
   - 用 `.xsa/.bit` 构建 `BOOT.BIN`、`image.ub`、`sd/`、`qspi/`
3. 板端 Linux + `app_rfdc`
   - `app_rfdc` 负责 RFDC 和 FPGA 控制面
4. 主机 GUI + DPDK
   - GUI 通过 UDP 控制板端应用，并通过 100G DPDK 接收 IQ 数据

对应关系可以简化成：

```text
Vivado HDL
  -> bit/xsa
  -> BOOT.BIN + image.ub + sd/
  -> 板子启动 Linux
  -> app_rfdc 提供 UDP control port 49208
  -> FPGA/UOE 把 IQ 通过 eth1/100G 发往主机
  -> t510_ai_gui 用 DPDK 收数并显示频谱/瀑布
```

## 主机准备

至少需要：

- `git`
- `make`
- `gcc`
- `g++`
- `bc`
- `bison`
- `flex`
- `cpio`
- `rsync`
- `unzip`
- `file`
- `python3`
- `cmake`
- `pkg-config`
- `device-tree-compiler`

同时必须能使用：

- `xsct`
- `bootgen`

当前工程按 `Vivado/Vitis 2022.2` 组织，通常先设置：

```bash
export VIVADO_SETTINGS=/opt/Xilinx/Vivado/2022.2/settings64.sh
```

## 完整流程

### 1. 构建 FPGA 工程

`T510-AI` 的 FPGA 工程现在放在 [hdl/t510_ai](/home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai)。

先从脚本恢复 Vivado 工程：

```bash
cd /home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai
bash scripts/recreate_vivado_project.sh
```

这会生成：

```text
hdl/t510_ai/vivado/project/t510_ai_100g_full_system/t510_ai_100g_full_system.xpr
```

然后在 Vivado 里打开这个 `.xpr`，执行综合、实现和 bitstream。常用方式有两种：

- GUI 中直接 `Open Project -> Run Synthesis -> Run Implementation -> Generate Bitstream`
- 或者在 Vivado Tcl Console 中执行：

```tcl
open_project /home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/vivado/project/t510_ai_100g_full_system/t510_ai_100g_full_system.xpr
launch_runs impl_1 -to_step write_bitstream -jobs 16
wait_on_run impl_1
write_hw_platform -fixed -include_bit -force /home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/vivado/project/t510_ai_100g_full_system/t510_ai_100g_full_system_top.xsa
```

生成完成后，把当前工程里的 `bit/ltx/xsa` 同步到归档目录：

```bash
cd /home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai
bash scripts/prepare_archive.sh
```

最终板级镜像构建会使用这两个文件：

- [t510_ai_100g_full_system_top.xsa](/home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/artifacts/t510_ai_100g_full_system/t510_ai_100g_full_system_top.xsa)
- [t510_ai_100g_full_system_top.bit](/home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/artifacts/t510_ai_100g_full_system/t510_ai_100g_full_system_top.bit)

如果这两个文件已经准备好，可以跳过本节，直接开始构建镜像。

### 2. 构建完整镜像

先检查板级配置解析结果，确认 `HW_FILE/HW_BIT` 指向上一步导出的 `artifacts/`：

```bash
cd /home/wcc/vm_box/xilinx_image_builder
make show-config BOARD=t510-ai
```

如果你想先把外部源码拉下来，再单独开始编：

```bash
make fetch BOARD=t510-ai
```

直接构建完整镜像：

```bash
make BOARD=t510-ai
```

构建完成后，常用产物在：

```text
build/t510-ai/BOOT.BIN
build/t510-ai/image.ub
build/t510-ai/sd/
build/t510-ai/qspi/
```

最常用的是 `build/t510-ai/sd/`，里面会包含：

- `BOOT.bin`
- `t510_ai_100g_full_system_top.bit`
- `Image`
- `devicetree.dtb`
- `uramdisk.image.gz`
- `uEnv.txt`

当前这块板子的 `BOOT.bin` 不内嵌 PL bitstream，U-Boot 会在启动阶段单独加载 `t510_ai_100g_full_system_top.bit`。

### 3. 将镜像放到板子上并启动

最常见的方式是使用 SD 卡启动：

1. 准备 FAT 分区或启动分区
2. 把 `build/t510-ai/sd/` 下的文件拷进去
3. 插卡上电启动

如果你走 QSPI 流程，则使用 `build/t510-ai/qspi/` 下的产物。

板子启动后，先检查这些状态：

```bash
ifconfig
show-network-config
nixge-uoe-sync status
tail -f /var/log/nixge-uoe-sync.log
```

当前默认网络约定是：

- `eth0 = 192.168.1.10/24`
- `eth1 = 192.168.10.3/24`
- `eth1` 对应的 FPGA UOE 目标端口默认是 `49200`

其中 `nixge-uoe-sync` 会根据 `eth1` 当前配置，把 FPGA 侧 UOE IP/UDP 参数同步进去。

### 4. 构建并部署板端下位机程序

当前板端控制程序是 [board/t510-ai/app_rfdc](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc)。它不负责 IQ 数据面，只负责：

- RFDC 控制
- FPGA 采集控制
- 对外提供 UDP 控制端口 `49208`

这份程序默认不自动安装进 rootfs，当前推荐流程是单独交叉编译后再拷到板上。

先保证 `make BOARD=t510-ai` 已经跑过至少一次，因为 `app_rfdc` 默认会复用 Buildroot 生成的 toolchain file：

```text
buildroot-xilinx/output/t510-ai/host/share/buildroot/toolchainfile.cmake
```

然后编译：

```bash
cd /home/wcc/vm_box/xilinx_image_builder
make -C board/t510-ai/app_rfdc
```

产物在：

- [board/t510-ai/app_rfdc/build/app_rfdc](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/build/app_rfdc)

把它拷到板子上，最简单的方式是：

```bash
scp /home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/build/app_rfdc root@192.168.1.10:/usr/local/bin/
```

上板后以 `root` 运行：

```bash
chmod +x /usr/local/bin/app_rfdc
/usr/local/bin/app_rfdc --server --no-dump
```

如果你不想占当前终端，可以直接后台运行：

```bash
nohup /usr/local/bin/app_rfdc --server --no-dump >/var/log/app_rfdc.log 2>&1 &
```

`app_rfdc` 运行时会访问：

- `/dev/mem`
- `/dev/spidev1.0`
- `/dev/gpiochip*`

所以建议始终以 `root` 运行。

### 5. 在主机上运行 GUI 并与板子交互

主机 GUI 在 [host_app/T510_AI_DPDK](/home/wcc/vm_box/xilinx_image_builder/host_app/T510_AI_DPDK)。

先配置 DPDK 运行参数：

```bash
export IQ_TAXI_DPDK_PCI_ADDR=0000:01:00.0
export IQ_TAXI_DPDK_LOCAL_IP=192.168.10.10
export IQ_TAXI_DPDK_CORELIST=1-2
```

如果当前环境还没配 hugepage，也可以先走兜底模式：

```bash
export IQ_TAXI_DPDK_NO_HUGE=1
```

然后构建 GUI：

```bash
cd /home/wcc/vm_box/xilinx_image_builder/host_app/T510_AI_DPDK
./tools/build_release.sh
```

启动：

```bash
sudo -E ./build/t510_ai_gui
```

GUI 中最小使用步骤：

1. 确认 `Remote IP = 192.168.10.3`
2. 点击 `Connect`
3. 根据需要设置 `Channel Enable`、`RX/TX Center Freq`、`RX/TX Gain`
4. 选择采集模式：
   - `Capture Once`
   - `Start Stream (4MB Loop)`
   - `Start Record`
   - `Start Drain Test`

当前 GUI 的采样率显示固定为 `245.76 MHz`，运行时不支持改采样率。

## 上下位机如何交互

当前交互关系是：

- 板端 `app_rfdc`
  - 监听 UDP `49208`
  - 接收 GUI 下发的频点、增益、时间戳、采集模式等控制命令
- 板端 Linux `eth1`
  - 默认 `192.168.10.3/24`
  - `nixge-uoe-sync` 会把 `eth1` 的 IP 和 UOE 端口同步到 FPGA
- FPGA 100G/UOE 数据面
  - 把 IQ 数据直接发往主机 `IQ_TAXI_DPDK_LOCAL_IP`
- 主机 `t510_ai_gui`
  - 通过控制面配置板端
  - 通过 DPDK 数据面接收 IQ
  - 实时显示时域、频谱、瀑布图和连续性统计

默认参数对齐如下：

- 板端 `eth1`: `192.168.10.3`
- 主机 DPDK 本地 IP: `192.168.10.10`
- 板端控制端口: `49208`
- 板端 UOE 默认 UDP 端口: `49200`

## 常用命令

列出支持的板子：

```bash
make list-boards
```

查看当前板级配置解析结果：

```bash
make show-config BOARD=t510-ai
```

只拉源码，不编：

```bash
make fetch BOARD=t510-ai
```

只重编 rootfs：

```bash
make rootfs BOARD=t510-ai
```

只打包 SD 启动目录：

```bash
make sd BOARD=t510-ai
```

删除拉下来的上游源码：

```bash
make purge-sources
```

删除构建输出和上游源码：

```bash
make distclean
```

## 目录说明

- [board/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/README.md)
  - T510-AI 板级上手入口
- [board/t510-ai/app_rfdc/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/README.md)
  - 板端控制程序
- [hdl/t510_ai/README.md](/home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/README.md)
  - FPGA 工程重建与归档说明
- [host_app/T510_AI_DPDK/README.md](/home/wcc/vm_box/xilinx_image_builder/host_app/T510_AI_DPDK/README.md)
  - GUI 上位机和 DPDK 使用说明
- [board/t510-ai/buildroot/post-build.sh](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/buildroot/post-build.sh)
  - rootfs 安装、网络脚本和 `nixge-uoe-sync`
