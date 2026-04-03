# app_rfdc

这是一个运行在 Linux 用户态的 RFDC 最小示例。

这个目录现在自带 RFDC 驱动源码，放在 `xrfdc/` 下面，来源于 `embeddedsw/XilinxProcessorIPLib/drivers/rfdc/src`。同时也把板子原先 Linux 用户态程序里使用的 `LMK04828` SPI 初始化代码带进来了，放在 `lmk04828/` 下面。因此板子上的 Buildroot 只需要提供 `libmetal`，不再依赖单独安装 `librfdc`。

为了让 Linux 程序尽量接近裸机写法，这里把 Linux 特有内容压缩到一个很薄的平台层 [rfdc_platform.c](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/rfdc_platform.c)：

1. 从板级固定节点 `/sys/firmware/devicetree/base/amba_pl@0/usp_rf_data_converter@a0040000/param-list` 读取 `XRFdc_Config`
2. 通过 `/dev/mem` 把 RFDC 寄存器空间映射到用户态，然后把这个映射挂到 `XRFdc` 的 `io` 上

业务代码 [main.c](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/app_rfdc/main.c) 里看到的仍然是标准 `XRFdc_*` API，用法尽量和裸机一致：

1. `app_rfdc_lookup_config()` 获取 `XRFdc_Config`
2. `app_rfdc_initialize()` 完成平台初始化
3. `XRFdc_CfgInitialize()` 完成驱动初始化
5. 用 `XRFdc_CheckTileEnabled()`、`XRFdc_IsADCBlockEnabled()`、`XRFdc_IsDACBlockEnabled()` 找到真实启用的 tile/block
6. 用 `XRFdc_GetBlockStatus()`、`XRFdc_GetMixerSettings()`、`XRFdc_GetPLLConfig()` 读状态
7. 用 `XRFdc_SetMixerSettings()` + `XRFdc_UpdateEvent()` 做一次动态配置

## 当前板子的已知实例

根据当前 BSP / 设备树，这块板子上：

- RFDC device id: `0`
- RFDC base address: `0xA0040000`
- 默认启用的是 `ADC tile 0` 和 `DAC tile 0`
- LMK04828 默认通过 `PS SPI1` 暴露为 `/dev/spidev1.0`
- 程序默认使用旧工程那套 `10 MHz 外部参考输入 -> 254.76 MHz 输出时钟` 的 LMK 初始化表

## 构建

现在使用 CMake 的 out-of-source 方式构建，编译产物默认都在 `build/` 目录，不会再和源码混在一起。

直接构建：

```bash
make -C board/t510-ai/app_rfdc
```

或者显式使用 CMake：

```bash
cmake -S board/t510-ai/app_rfdc \
  -B board/t510-ai/app_rfdc/build \
  -DCMAKE_TOOLCHAIN_FILE=$PWD/buildroot-xilinx/output/t510-ai/host/share/buildroot/toolchainfile.cmake

cmake --build board/t510-ai/app_rfdc/build
```

如果你想切换板卡或 Buildroot 路径，可以继续用包装后的 `Makefile`：

```bash
make -C board/t510-ai/app_rfdc \
  BOARD=t510-ai \
  BUILDROOT_DIR=/path/to/buildroot-xilinx
```

生成的可执行文件在：

```bash
board/t510-ai/app_rfdc/build/app_rfdc
```

## 运行

板上运行时建议使用 `root`，因为程序会同时访问：

- `/dev/spidev1.0` 给 `LMK04828` 下发时钟配置
- `/dev/mem` 直接映射 `RFDC` 寄存器空间

默认运行顺序是：

1. 初始化 `LMK04828`
2. 等待 `LMK PLL` 锁定
3. 读取 RFDC 参数节点并初始化 RFDC
4. 打印当前 RFDC 状态

只读查看当前 LMK + RFDC 状态：

```bash
./app_rfdc
```

给某个 block 设置 NCO 频点：

```bash
./app_rfdc --type dac --tile 0 --block 0 --freq 122.88
./app_rfdc --type adc --tile 0 --block 0 --freq -122.88
```

如果你只想调试 RFDC，暂时跳过 LMK 初始化：

```bash
./app_rfdc --skip-lmk-init
```

如果 SPI 设备节点不是默认的 `/dev/spidev1.0`，可以手动指定：

```bash
./app_rfdc --lmk-spi /dev/spidev1.0 --lmk-chip-id 6
```

如果设备树根路径不是默认的 `/sys/firmware/devicetree/base`，可以手动指定：

```bash
./app_rfdc --dt-root /sys/firmware/devicetree/base
```

## 板级前提

为了让 LMK 初始化在 Linux 用户态可用，这块板子的镜像需要同时满足：

- 内核启用 `CONFIG_SPI_SPIDEV=y`
- 设备树把 `&spi1` 打开
- `spi1` 下挂一个可被 `spidev` 绑定的片选 0 设备

当前工程里这三项已经分别放在：

- [xilinx_zynqmp_defconfig](/home/wcc/vm_box/xilinx_image_builder/linux-xlnx/arch/arm64/configs/xilinx_zynqmp_defconfig)
- [0004-enable-spidev-for-lmk04828-userspace.patch](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/patches/linux/0004-enable-spidev-for-lmk04828-userspace.patch)
- [system-user.dtsi](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/linux/system-user.dtsi)

## 说明

- 这个示例默认只改 mixer 的 `Freq` 和 `EventSource`
- 这版程序默认先做 `LMK04828` 时钟初始化，再做 `RFDC` 初始化；这和你旧的 `rfsoc_ctrl` 程序启动顺序一致
- 如果目标 block 当前并没有启用 fine mixer，程序会直接报错退出，不会强行改一组未知的 mixer mode
- 这版程序绕开了 `XRFdc_LookupConfig()` / `XRFdc_RegisterMetal()` 对 `vfio-platform` 的依赖，适合当前这块板子的 Linux 启动方式
- 和前一版相比，平台层已经不再递归“找设备”，而是按这块板子的固定 RFDC 实例路径工作，应用层使用感更接近裸机
- `lmk04828/` 目录中的代码基本保留了你旧工程的 SPI 初始化方式，便于继续沿用原来的配置表
- `xrfdc/` 目录中的 RFDC 源码是给客户可见、可二次开发的部分
- `xrfdc_g.c` 和 `xrfdc_sinit.c` 也保留在目录里作参考，但当前 Linux 构建不会链接它们
- Linux 相关的板级适配只在 `rfdc_platform.c/.h`，你后续写功能时通常只需要看 `main.c` 和 `xrfdc/`
- `xrfdc` 这里的采样率字段在这条 Linux 路径上常会返回 `4.915200` 这类 GSPS 数值，程序现在会同时打印 `GSPS` 和换算后的 `MHz`
- 真正做业务程序时，通常还会继续加：
  - ADC/DAC 插值/抽取检查
  - Nyquist zone 检查
  - PLL / sample rate 校验
  - 你自己板级链路的 DMA、BRAM 或寄存器控制
