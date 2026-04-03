# xilinx_image_builder

这个仓库用于从独立源码构建 Zynq UltraScale+ MPSoC / RFSoC 固件镜像，不依赖 PetaLinux 单体工程。

当前最主要的交付对象是 `T510-AI`。如果你是第一次接手这块板子，建议按下面顺序阅读：

1. [board/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/README.md)
2. [board/t510-ai/app_rfdc/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/README.md)
3. [hdl/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/hdl/t510-ai/README.md)

## 仓库做什么

这个工程把固件拆成独立组件构建：

- `hdl/`: 板级硬件导出物
- `u-boot-xlnx/`: U-Boot
- `linux-xlnx/`: Linux 内核
- `buildroot-xilinx/`: rootfs 和交叉工具链
- `arm-trusted-firmware/`: BL31
- `embeddedsw/`: FSBL / PMUFW
- `device-tree-xlnx/`: DTG 基础设备树
- `board/<board>/`: 板级配置、patch、overlay 和脚本

## 第一次构建 T510-AI

先确认两件事：

- 已安装 `Vivado/Vitis 2022.2`
- `hdl/t510-ai/` 下已经放好板子的 `.xsa` 和 `.bit`

最小命令：

```bash
export VIVADO_SETTINGS=/opt/Xilinx/Vivado/2022.2/settings64.sh
make BOARD=t510-ai
```

如果你想先把外部源码拉下来，再单独开始编：

```bash
make fetch BOARD=t510-ai
make BOARD=t510-ai
```

构建完成后，常用产物在：

```bash
build/t510-ai/BOOT.BIN
build/t510-ai/image.ub
build/t510-ai/sd/
build/t510-ai/qspi/
```

## 主机依赖

至少需要：

- `git`
- `make`
- `gcc`
- `bc`
- `bison`
- `flex`
- `cpio`
- `rsync`
- `unzip`
- `file`
- `python3`
- `device-tree-compiler`

同时必须能使用：

- `xsct`
- `bootgen`

通常通过下面的环境变量提供：

```bash
export VIVADO_SETTINGS=/opt/Xilinx/Vivado/2022.2/settings64.sh
```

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

- [board/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/README.md): T510-AI 上手入口
- `board/t510-ai/board.mk`: T510-AI 板级构建入口
- `board/t510-ai/linux/system-user.dtsi`: T510-AI 设备树补充
- `board/t510-ai/buildroot/defconfig`: T510-AI rootfs 配置
- `board/t510-ai/buildroot/post-build.sh`: T510-AI 启动脚本、网络配置和 overlay 安装逻辑
- `board/t510-ai/patches/`: Linux / Buildroot patch
- [board/t510-ai/app_rfdc/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/README.md): RFDC Linux 用户态示例
- [hdl/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/hdl/t510-ai/README.md): 需要准备的硬件导出物

## 关于 T510-AI

这块板子的当前约定是：

- U-Boot 定制通过板级 DTS 同步到上游树，不单独维护 U-Boot patch
- Linux 和 Buildroot 定制通过 `board/t510-ai/patches/` 应用
- `eth0` 默认静态 IP 为 `192.168.1.10/24`，MAC 来自 QSPI flash 唯一 ID
- `eth1` 默认静态 IP 为 `192.168.10.3/24`，同时会把 UOE 侧 IP/UDP 同步到 FPGA
- `set_eth_params_direct` 在镜像里以预编译二进制交付，不向客户暴露源码

更完整的板级说明见 [board/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/README.md)。
