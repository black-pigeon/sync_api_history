# mpsoc_image_builder

这个工程按 `plutosdr-fw` 的思路，把 Zynq UltraScale+ MPSoC/RFSoC 固件拆成独立组件构建:

- `hdl/` 负责 FPGA 硬件工程
- `u-boot-xlnx/` 负责二阶段引导
- `linux-xlnx/` 负责内核
- `buildroot-xilinx/` 负责 rootfs 和交叉工具链
- `arm-trusted-firmware/` 负责 `bl31.elf`
- `embeddedsw/` 负责 `FSBL` 和 `PMUFW`
- `device-tree-xlnx/` 负责从 HDF/XSA 生成基础设备树

最终产物:

- `build/<board>/BOOT.BIN`
- `build/<board>/image.ub`
- `build/<board>/sd/BOOT.bin`
- `build/<board>/sd/uEnv.txt`
- `build/<board>/sd/devicetree.dtb`
- `build/<board>/sd/uramdisk.image.gz`
- `build/<board>/qspi/flash_<board>.bin`

## 版本策略

当前这条分支按 `Vivado/Vitis 2022.2` 组织，所以 Xilinx 侧仓库默认使用这些 `tag/branch`:

- `linux-xlnx`: `xilinx-v2022.2`
- `u-boot-xlnx`: `xilinx-v2022.2`
- `embeddedsw`: `xilinx_v2022.2`
- `device-tree-xlnx`: `xilinx_v2022.2`
- `arm-trusted-firmware`: `xilinx-v2022.2`

Buildroot 默认使用 `2022.02.12`。

这里不额外要求 `commit SHA` 级别锁定，工程只依赖 `versions.mk` 里的 `URL + tag/branch`。  
如果你后面要切版本，直接改 `versions.mk` 即可。

## 目录说明

- `versions.mk`: 外部仓库 URL 和 tag/branch
- `board/common.mk`: 所有板子共享的默认变量
- `board/<board>/board.mk`: 板级路径、启动链、QSPI 布局
- `board/<board>/boot/uEnv.txt`: SD 启动参数
- `board/<board>/linux/system-user.dtsi`: 自定义设备树扩展入口
- `board/<board>/u-boot/fragment.config`: U-Boot 配置补丁
- `board/<board>/buildroot/defconfig`: 板级 Buildroot 配置
- `board/<board>/buildroot/post-build.sh`: Buildroot post-build 脚本
- `board/<board>/buildroot/rootfs-overlay/`: 板级 rootfs overlay
- `build/<board>/console-uart<0|1>/`: 构建时生成的控制台联动配置
- `buildroot-external/`: Buildroot 外部树
- `scripts/`: 拉取、XSCT、FIT、QSPI 组包脚本
- `templates/new-board/`: 新板脚手架模板

## 主机依赖

至少需要:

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

另外必须安装 `Vivado/Vitis 2022.2` 或者至少保证以下工具可用:

- `xsct`
- `bootgen`

通常这样设置:

```bash
export VIVADO_SETTINGS=/opt/Xilinx/Vivado/2022.2/settings64.sh
```

## 最小流程

最简单的用法只有两步:

```bash
export VIVADO_SETTINGS=/opt/Xilinx/Vivado/2022.2/settings64.sh
make BOARD=antsdr_t355
```

如果你要显式指定控制台走哪个 `PS UART`，可以直接传:

```bash
make BOARD=antsdr_t355 CONSOLE_UART=1
```

第一次构建如果本地还没有外部源码，`make` 会自动进入缺失组件的构建链；如果你希望先显式把源码拉齐，也可以先跑:

```bash
make fetch BOARD=antsdr_t355
make BOARD=antsdr_t355
```

构建完成后，SD 卡文件在:

```bash
build/antsdr_t355/sd/
```

## 瘦仓库流程

如果你希望平时仓库里不保留大组件源码，只保留板级文件和脚本:

```bash
make purge-sources
```

后面需要重新完整构建时:

```bash
make fetch BOARD=antsdr_t355
make BOARD=antsdr_t355
```

如果你想把构建输出也一起清掉，回到接近初始仓库状态:

```bash
make distclean
```

## 其他命令

先看当前有哪些板子:

```bash
make list-boards
```

查看当前板级配置解析结果:

```bash
make show-config BOARD=antsdr_t355
```

查看切到另一个 `PS UART` 之后的解析结果:

```bash
make show-config BOARD=t510-ai CONSOLE_UART=0
```

只构建某个组件:

```bash
make toolchain
make rootfs
make kernel
make u-boot
make dt
make bootbin
make imageub
```

所有目标都支持 `BOARD=<name>`，并且每块板子的输出目录独立:

```bash
make BOARD=antsdr_t355 sd
ls build/antsdr_t355/sd
```

## 串口控制台联动

当前工程把启动日志串口统一收敛到一个变量:

- `CONSOLE_UART=0` 表示使用 `PS UART0`
- `CONSOLE_UART=1` 表示使用 `PS UART1`

它会联动这些阶段:

- `FSBL`
- `PMUFW`
- `ATF`
- `U-Boot` early/debug UART
- `U-Boot` DTS `stdout-path`
- Linux DTS `stdout-path`
- Linux `bootargs` 里的 `earlycon`
- Buildroot `getty`
- SD 启动目录里的 `uEnv.txt`

典型用法:

```bash
make BOARD=t510-ai CONSOLE_UART=1 all
make BOARD=t510-ai CONSOLE_UART=0 all
```

注意两点:

- `CONSOLE_UART` 选的是物理 `PS UART`，不是 Linux 里的 `ttyPSx` 编号
- Linux 和 `getty` 侧固定使用 `ttyPS0`，因为构建时会把选中的物理 UART 重映射成设备树里的 `serial0`

构建时会生成一套联动后的配置文件，放在:

```bash
build/<board>/console-uart0/
build/<board>/console-uart1/
```

这些生成文件会被主构建流程实际使用，而不是直接拿板级源码里写死的串口参数。

## 现有硬件输入

当前 `antsdr_t355` 默认直接复用你已经准备好的硬件导出物:

- `hdl/spi_t355/spi_t350.sdk/system_adrv9009.hdf`
- `hdl/spi_t355/spi_t350.runs/impl_2/system_adrv9009.bit`

如果后面你把 HDL 导出路径改成 `XSA` 或其他目录，只需要改 `board/antsdr_t355/board.mk`。

## T510-AI 交付约定

`t510-ai` 目前按下面方式组织给客户:

- U-Boot 定制使用板级文件 `board/t510-ai/u-boot/zynqmp-t510-ai.dts` 和同步脚本写入上游树，不额外维护 U-Boot patch
- `set_eth_params_direct` 作为预编译二进制放在 `board/t510-ai/buildroot/rootfs-overlay/usr/bin/set_eth_params_direct`
- Linux 和 Buildroot 的定制继续通过 `board/t510-ai/patches/` 下的 patch 应用

`t510-ai` 默认假设 Xilinx 2022.2 交叉工具链安装在:

```bash
/opt/Xilinx/Vitis/2022.2/gnu/aarch64/lin/aarch64-linux/bin/
/opt/Xilinx/Vitis/2022.2/gnu/aarch64/lin/aarch64-none/bin/
```

如果客户机器上的安装路径不同，可以在构建时显式覆盖:

```bash
make BOARD=t510-ai \
  CROSS_COMPILE=/path/to/aarch64-linux-gnu- \
  ATF_CROSS_COMPILE=/path/to/aarch64-none-elf-
```

## 新增板子

新增一块板子的最小入口:

```bash
make scaffold-board NAME=my_rfsoc DESC="My RFSoC Board"
```

它会自动生成:

- `board/my_rfsoc/board.mk`
- `board/my_rfsoc/boot/uEnv.txt`
- `board/my_rfsoc/linux/system-user.dtsi`
- `board/my_rfsoc/u-boot/fragment.config`
- `board/my_rfsoc/buildroot/defconfig`
- `board/my_rfsoc/buildroot/post-build.sh`
- `board/my_rfsoc/buildroot/rootfs-overlay/etc/{issue,motd}`

新增板子后通常只需要改这几个地方:

1. `board/<board>/board.mk`
   填板子的 `HW_FILE`、`HW_BIT`、U-Boot defconfig、`CONSOLE_UART`、QSPI 布局
2. `board/<board>/linux/system-user.dtsi`
   填 PS 外设、PL/RF/JESD/DMA 节点、mmc alias、flash 分区
3. `board/<board>/boot/uEnv.txt`
   只保留板级启动参数模板；控制台相关字段会在构建时自动联动改写
4. `board/<board>/u-boot/fragment.config`
   填默认设备树、启动命令；早期 UART 基地址会在构建时自动联动改写
5. `board/<board>/buildroot/defconfig`
   填 toolchain 路径、hostname、overlay/post-build 路径；`getty` 会在构建时自动联动改写

对于大多数 ZynqMP/RFSoC 板子，主 Makefile 和脚本不需要再改。

## RFDC 用户态库

当前 Buildroot 外部树已经内置:

- `libmetal`
- `librfdc`

也就是 Linux 用户态可以直接链接 `xrfdc` 相关运行时库。  
RFDC 参数仍然建议由 `DTG + system-user.dtsi` 合成后的设备树提供，例如 `usp_rf_data_converter` 节点里的 `param-list`。

## 和 PlutoSDR 风格的对应关系

对应关系大致是:

- Pluto 的 `boot.bin` 对应这里的 `build/<board>/BOOT.BIN`
- Pluto 的 `itb`/`frm` 对应这里的 `build/<board>/image.ub`
- 组件仍然各自独立构建，不走 PetaLinux 单体工程

## 当前已覆盖的内容

- 独立拉取仓库
- 独立构建 Buildroot rootfs 和工具链
- 独立构建 Linux
- 独立构建 U-Boot
- 独立构建 ATF/FSBL/PMUFW
- 从 HDF 生成基础设备树
- 生成 `BOOT.BIN`
- 生成 `image.ub`
- 生成 SD 启动目录
- 生成原始 QSPI 镜像
- 按 `BOARD` 隔离输出目录
- 新板脚手架生成

## 你后续大概率还要补的板级项

当前我只放了最小可启动骨架，下面这些通常需要你继续按板卡细节补:

- `system-user.dtsi` 里的 PS 外设启用
- SPI NOR 分区的精确容量和偏移
- JESD/AXI DMA/RF 器件节点
- 如果 `xilinx_zynqmp_zcu102_revA_defconfig` 的默认板级初始化不适合你的板子，需要在 `board.mk` 里切换 U-Boot defconfig，或再加一个更强的 fragment

如果你下一步愿意，我可以继续做两件事之一:

1. 继续把 `system-user.dtsi` 往你的 `ADRV9009/JESD` 方向补齐
2. 把 `hdl/spi_t355` 再往前接，补一个从 Vivado 工程自动导出 `HDF/XSA` 的脚本
