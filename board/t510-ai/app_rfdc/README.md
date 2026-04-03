# app_rfdc

这是 `T510-AI` 的 Linux 用户态 RFDC 示例程序。

如果你还没了解这块板子的整体构建方式，先看：
[board/t510-ai/README.md](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/README.md)

## 这个示例做什么

程序默认按下面顺序运行：

1. 通过 `/dev/spidev1.0` 初始化 `LMK04828`
2. 等待 `LMK` 锁定
3. 从设备树 `param-list` 读取 `XRFdc_Config`
4. 通过 `/dev/mem` 映射 RFDC 寄存器
5. 调用标准 `XRFdc_*` API 读取状态或修改 mixer NCO

这版程序的目标不是复刻完整业务链路，而是提供一个最小、可继续扩展的 Linux 用户态 RFDC 控制入口。

## 目录结构

- `main.c`: 示例入口
- `rfdc_platform.c/.h`: Linux 侧薄平台层
- `xrfdc/`: 本地随附的 RFDC 驱动源码
- `lmk04828/`: 本地随附的 LMK04828 SPI 初始化代码

## 构建

直接构建：

```bash
make -C board/t510-ai/app_rfdc
```

显式使用 CMake：

```bash
cmake -S board/t510-ai/app_rfdc \
  -B board/t510-ai/app_rfdc/build \
  -DCMAKE_TOOLCHAIN_FILE=$PWD/buildroot-xilinx/output/t510-ai/host/share/buildroot/toolchainfile.cmake

cmake --build board/t510-ai/app_rfdc/build
```

产物路径：

```bash
board/t510-ai/app_rfdc/build/app_rfdc
```

## 运行前提

板上建议以 `root` 运行，因为程序会访问：

- `/dev/spidev1.0`
- `/dev/mem`

另外镜像必须已经包含这些前提：

- `CONFIG_SPI_SPIDEV=y`
- `&spi1` 已启用
- RFDC 节点的 `param-list` 正常存在

这些板级前提已经接在当前工程里，对应文件是：

- [xilinx_zynqmp_defconfig](/home/wcc/vm_box/xilinx_image_builder/linux-xlnx/arch/arm64/configs/xilinx_zynqmp_defconfig)
- [system-user.dtsi](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/linux/system-user.dtsi)

## 常用用法

只读打印当前 RFDC 状态：

```bash
./app_rfdc
```

修改 DAC NCO：

```bash
./app_rfdc --type dac --tile 0 --block 0 --freq 122.88
```

修改 ADC NCO：

```bash
./app_rfdc --type adc --tile 0 --block 0 --freq -122.88
```

调试 RFDC，本次先跳过 LMK 初始化：

```bash
./app_rfdc --skip-lmk-init
```

手动指定 LMK 的 SPI 设备节点：

```bash
./app_rfdc --lmk-spi /dev/spidev1.0 --lmk-chip-id 6
```

## 说明

- 这版程序默认使用你旧工程里的 `10 MHz 外部参考输入 -> 254.76 MHz 输出` 的 LMK 初始化表
- RFDC 初始化不走 `vfio-platform`，而是当前板子更稳定的 `/dev/mem + param-list` 路径
- 程序默认只示范状态读取和 mixer NCO 修改
- 真正做业务程序时，通常还要继续补 DMA、采样率校验、Nyquist zone、插值/抽取和链路控制
