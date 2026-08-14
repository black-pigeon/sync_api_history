# ANTSDR E206 Build and Release Guide

本文说明 E206 从 FPGA 工程到系统镜像、QSPI/SD 固件包、板端烧录更新、上位机编译和常用验证的完整流程。所有命令默认在仓库根目录执行：

```sh
cd /home/wcc/vm_box/xilinx_image_builder
```

## 1. 工程结构

E206 是 Zynq-7000 平台，镜像构建配置位于 `board/e206/`。

关键路径：

- FPGA 工程：`hdl/e206/vivado/project/e206/e206.xpr`
- FPGA 工程脚本：`hdl/e206/scripts/vivado/`
- FPGA 导出脚本：`hdl/e206/scripts/export_e206_artifacts.sh`
- 镜像构建输入：`hdl/e206/artifacts/e206/e206.xsa`、`hdl/e206/artifacts/e206/e206.bit`
- 板端程序：`board/e206/init_gc080x_e206/`
- 固件更新服务：`board/e206/tools/e206-firmware-updated/`
- Buildroot 包：`buildroot-external/package/e206-*`
- 上位机：`host_app/e200/MICROPHASE_IQ_TAXI`

查看当前 E206 配置：

```sh
make show-config BOARD=e206
```

当前核心配置：

- `SOC_FAMILY=zynq`
- `BOOTGEN_ARCH=zynq`
- `CONSOLE_TTY=ttyPS0`
- `HW_FILE=hdl/e206/artifacts/e206/e206.xsa`
- `HW_BIT=hdl/e206/artifacts/e206/e206.bit`

## 2. FPGA 工程编译

打开工程：

```sh
source scripts/xilinx-settings.sh
vivado hdl/e206/vivado/project/e206/e206.xpr
```

在 Vivado 中正常运行综合、实现、生成 bitstream。生成完成后导出 XSA 和 bit：

```sh
hdl/e206/scripts/export_e206_artifacts.sh
```

如果希望脚本重跑实现并重新生成 bitstream：

```sh
hdl/e206/scripts/export_e206_artifacts.sh --rebuild
```

导出后检查：

```sh
ls -lh hdl/e206/artifacts/e206/
cat hdl/e206/artifacts/e206/MANIFEST.txt
```

镜像构建只消费 `hdl/e206/artifacts/e206/` 下的产物；Vivado 工程目录是 FPGA 开发输入，不直接作为系统镜像输入。

## 3. FPGA 工程追踪

Vivado 工程建议用脚本追踪，而不是依赖 `.xpr` 里所有临时文件。当前 E206 工程脚本位于：

```sh
hdl/e206/scripts/vivado/
```

从当前 Vivado 工程导出可重建脚本：

```sh
hdl/e206/scripts/export_current_project_scripts.sh
```

从脚本重建 Vivado 工程：

```sh
hdl/e206/scripts/recreate_vivado_project.sh
```

推荐流程：

1. 在 Vivado 中修改 block design、IP、约束或顶层。
2. 生成 bitstream 并确认功能。
3. 运行 `export_current_project_scripts.sh` 更新工程脚本。
4. 运行 `export_e206_artifacts.sh` 导出 `e206.xsa` 和 `e206.bit`。
5. 提交源码、TCL 脚本、约束、关键 IP 配置和 `artifacts/e206/MANIFEST.txt`。

## 4. 系统固件编译

构建 SD 卡启动文件：

```sh
make sd BOARD=e206
```

输出目录：

```sh
build/e206/sd/
```

典型文件：

- `BOOT.BIN`
- `zImage`
- `devicetree.dtb`
- `rootfs.cpio.gz`
- `uEnv.txt`
- `e206.bit`

构建 QSPI 原始镜像：

```sh
make qspi BOARD=e206
```

输出：

- `build/e206/qspi/BOOT.BIN`
- `build/e206/qspi/image.ub`
- `build/e206/qspi/flash_e206.bin`
- `build/e206/qspi/layout.txt`

一次性构建主要产物：

```sh
make all BOARD=e206
```

说明：如果修改了 `board/e206/` 或 `buildroot-external/package/e206-*` 下的本地包源码，当前 Makefile 会触发对应 Buildroot 本地包重建并重新生成 rootfs。

## 5. 固件更新包

生成 QSPI 在线更新包：

```sh
make firmware-qspi-frm BOARD=e206
```

输出：

```sh
build/e206/firmware/e206-qspi.frm
```

生成 SD BOOT 分区在线更新包：

```sh
make firmware-sd-frm BOARD=e206
```

输出：

```sh
build/e206/firmware/e206-sd.frm
```

`e206-qspi.frm` 用于更新板载 QSPI Flash 的 `qspi-boot` 和 `qspi-image` 分区。`e206-sd.frm` 用于替换 SD 卡 BOOT 分区内的启动文件。

## 6. SD 卡烧录

将 SD 卡第一个 FAT BOOT 分区挂载到主机后，复制：

```sh
sudo cp build/e206/sd/* /media/$USER/<BOOT分区>/
sync
```

板卡拨码选择 SD 启动后上电。启动后确认：

```sh
cat /etc/issue
ls /usr/sbin/e206_v25_server /usr/sbin/e206-firmware-updated
```

E206 默认网络地址为：

```text
192.168.1.10
```

主机可以配置：

```sh
sudo ip addr add 192.168.1.100/24 dev <your-eth>
sudo ip link set <your-eth> up
ping 192.168.1.10
```

## 7. QSPI Flash 烧录和启动

E206 当前使用 W25Q256，容量 32 MiB。QSPI 分区：

- `qspi-boot`：4 MiB
- `qspi-image`：28 MiB

推荐先用 SD 镜像启动系统，再通过网络更新 QSPI：

```sh
make firmware-qspi-frm BOARD=e206
python3 scripts/e206_fw_tcp_update.py \
  --host 192.168.1.10 \
  --port 49312 \
  update \
  --mode qspi \
  build/e206/firmware/e206-qspi.frm \
  --reboot
```

也可以使用 GUI 更新工具，见后文。

更新完成后拨码选择 QSPI 启动。U-Boot 会根据启动模式选择启动介质，QSPI 启动时从 Flash 读取 `BOOT.BIN` 和 `image.ub`。

## 8. 板端服务

系统启动后会自动启动：

- `/etc/init.d/S45e206-firmware-updated`
- `/etc/init.d/S46init-mp2021`

关键程序：

- `/usr/sbin/e206_v25_server`：MP2021/GC080X 初始化和 IQTAXI 控制服务
- `/usr/sbin/e206-firmware-updated`：TCP 固件更新服务，默认端口 `49312`
- `/usr/sbin/e206-fw-update`：板端实际写 QSPI/SD 的脚本
- `/usr/sbin/e206_get_dna`：读取 FPGA DNA
- `/usr/sbin/e206_auth`：legacy auth 检查/写入
- `/usr/sbin/e206-status-led`：PS MIO0 状态灯控制

状态灯行为：

- `e206_v25_server` 成功进入事件循环后：心跳闪烁
- QSPI/SD 固件更新期间：快速闪烁
- 更新完成后：恢复心跳

手动检查服务：

```sh
/etc/init.d/S46init-mp2021 status
ps | grep e206-firmware-updated
netstat -ltn 2>/dev/null | grep 49312
```

查看日志：

```sh
cat /var/log/e206_v25_server.log
```

### GC080x 参考时钟 PLL 和 TPC116S1 DAC 控制

E206 使用 30.72 MHz VCTCXO 为 GC080x 提供参考时钟，并通过 TPC116S1
DAC 调整 VCTCXO 控制电压。FPGA 支持以下三种控制源：

闭环计数时钟不再使用独立的 PS 200 MHz FCLK。30.72 MHz VCTCXO 先经
FPGA `PLLE2_ADV` 产生 153.6 MHz 环路时钟，外部参考检测、R/N 分频、
误差计算和 DAC SPI 都在这个时钟域运行。因此 DAC 对 VCTCXO 的调整会
直接反映到测量结果中，形成真正的频率闭环；PS 时钟只负责寄存器控制和
跨时钟域同步。

| 控制源 | 值 | 行为 |
|---|---:|---|
| PPS | `0` | 使用外部 PPS 闭环校准，锁定状态有效 |
| 10 MHz | `1` | 使用外部 10 MHz 闭环校准，锁定状态有效 |
| 手动 DAC | `2` | 关闭外部参考闭环，直接使用用户设置的 16 位 DAC 值 |

系统启动时 `e206_v25_server` 默认选择 PPS 外部参考，并把手动 DAC
预设值设置为 `0x8000`。建议在 `/var/run/e206-v25-server.ready` 出现后
再由上位机改变配置，避免启动默认配置覆盖提前写入的值。

#### 上位机 UDP 控制接口

上位机使用现有 IQTaxi 控制协议，相关命令定义在
`board/e206/init_gc080x_e206/include/e100_manager.h`：

| 操作 | 命令/读回地址 | 数据 |
|---|---:|---|
| 选择参考源 | `0x003D` | `0=PPS`、`1=10 MHz`、`2=手动 DAC` |
| 设置手动 DAC | `0x003E` | `0x0000`～`0xFFFF` |
| 获取 PLL/DAC 状态 | 读回地址 `0x0020` | 返回下面定义的 32 位状态字 |

状态读取仍遵循 IQTaxi 通用读回流程：发送地址 `0xFFFF`
（`CUSTOM_SET_RB_ADDR`），并将其数据字段设置为 `0x0020`
（`CUSTOM_RB_GET_VCXO_STATUS`）。

手动模式推荐按以下顺序操作：

1. 使用 `0x003E` 写入目标 DAC 值。
2. 使用 `0x003D` 写入 `2`，切换到手动 DAC 模式。
3. 读取 `0x0020`，确认状态字 `[31:16]` 已等于目标 DAC 值。

切换回外部参考时，先使用 `0x003D` 写入 `0`（PPS）或 `1`
（10 MHz），然后轮询状态。`REF_VALID=1` 只表示所选外部参考的频率
有效；只有 `LOCKED=1` 才表示闭环已经满足锁定判据。PPS 的检测和锁定
以秒为测量周期，因此通常明显慢于 10 MHz。

手动模式不运行外部参考闭环，所以 `REF_VALID` 和 `LOCKED` 始终为 `0`，
这不是故障。

#### PS 侧 AXI 寄存器

PS 也可以直接访问 `axi_center_control`，基地址为 `0x43C20000`：

| 偏移 | 绝对地址 | 访问 | 含义 |
|---:|---:|---|---|
| `0xD4` | `0x43C200D4` | 读写 | 模式：`0=外部参考闭环`，`1=手动 DAC` |
| `0xD8` | `0x43C200D8` | 读写 | 手动 DAC，低 16 位有效 |
| `0xDC` | `0x43C200DC` | 读写 | 外部参考：`0=PPS`，`1=10 MHz` |
| `0xE4` | `0x43C200E4` | 只读 | PLL/DAC 状态字 |

例如，在板端直接选择 10 MHz 并读取状态：

```sh
# 先选择 10 MHz，再启用外部参考闭环
devmem 0x43C200DC 32 1
devmem 0x43C200D4 32 0

# 轮询状态
devmem 0x43C200E4 32
```

手动设置 DAC 为 `0x8000`：

```sh
# 先写 DAC，再进入手动模式
devmem 0x43C200D8 32 0x8000
devmem 0x43C200D4 32 1
devmem 0x43C200E4 32
```

#### 状态字定义

`0xE4` AXI 状态寄存器和 UDP 读回地址 `0x0020` 返回相同的 32 位内容：

| 位 | 名称 | 含义 |
|---:|---|---|
| `[31:16]` | `DAC_VALUE` | 当前实际送往 TPC116S1 的 DAC 值 |
| `[5:4]` | `SOURCE` | `0=PPS`、`1=10 MHz`、`2=手动 DAC` |
| `3` | `REF_PPS` | 已检测到有效 PPS |
| `2` | `REF_10MHZ` | 已检测到有效 10 MHz |
| `1` | `REF_VALID` | 当前所选外部参考有效 |
| `0` | `LOCKED` | 外部参考闭环已经锁定 |

C 程序可以使用 `axi_sdr_ctrl.h` 中的现有接口：

```c
axi_sdr_ctrl_set_vcxo_dac_user_value(&sdr_ctrl, 0x8000u);
axi_sdr_ctrl_set_vcxo_dac_mode(&sdr_ctrl, VCXO_DAC_MODE_MANUAL);

uint32_t status = axi_sdr_ctrl_get_vcxo_dac_status(&sdr_ctrl);
uint32_t locked = (status & VCXO_DAC_STATUS_LOCKED) != 0u;
uint32_t dac = (status & VCXO_DAC_STATUS_VALUE_MASK) >>
               VCXO_DAC_STATUS_VALUE_SHIFT;
```

FPGA 重新生成前应先通过工程脚本刷新 Vivado 工程，确保使用
`gc080x_ref_pll.v` 和 `TPC116S1_spi.v`：

```sh
hdl/e206/scripts/recreate_vivado_project.sh
```

## 9. 固件在线更新

板端 TCP 服务端口：

```text
49312
```

检查服务：

```sh
python3 scripts/e206_fw_tcp_update.py --host 192.168.1.10 --port 49312 status
```

更新 QSPI：

```sh
python3 scripts/e206_fw_tcp_update.py \
  --host 192.168.1.10 \
  --port 49312 \
  update \
  --mode qspi \
  build/e206/firmware/e206-qspi.frm \
  --reboot
```

更新 SD 卡 BOOT 分区：

```sh
python3 scripts/e206_fw_tcp_update.py \
  --host 192.168.1.10 \
  --port 49312 \
  update \
  --mode sd \
  build/e206/firmware/e206-sd.frm \
  --reboot
```

SD 更新要求板端 Linux 能看到 SD BOOT 分区，通常是 `/dev/mmcblk0p1` 或 `/dev/mmcblk1p1`。更新脚本会挂载该分区并替换包内文件。

## 10. 上位机编译

进入 IQTAXI 上位机目录：

```sh
cd host_app/e200/MICROPHASE_IQ_TAXI
```

安装常见依赖后配置工程。没有 GNU Radio 依赖时可关闭 GNU Radio block：

```sh
cmake -S . -B build -DENABLE_GNURADIO_IQTAXI=OFF
```

编译常用示例和固件更新 GUI：

```sh
cmake --build build --target \
  e200_iq_example \
  e200_dual_rx_capture \
  e206_record_iq_test \
  e206_replay_iq_test \
  iqtaxi_firmware_update_gui \
  -j
```

运行固件更新 GUI：

```sh
./build/src/example/iqtaxi_firmware_update_gui
```

GUI 功能：

- `Check Service`：检查板端更新服务
- `Update QSPI`：上传并更新 `e206-qspi.frm`
- `Update SD`：上传并更新 `e206-sd.frm`
- `Reboot after update`：更新后延迟重启板卡

GUI 中 QSPI FRM 和 SD FRM 是两个独立路径，避免误把 QSPI 包用于 SD 更新。

## 11. 上位机常用验证

进入示例程序目录：

```sh
cd host_app/e200/MICROPHASE_IQ_TAXI/build/src/example
```

RX 验证：

```sh
./e200_iq_example \
  --addr 192.168.1.10 \
  --mode rx \
  --duration 10 \
  --sample-rate 15360000 \
  --rx-lo 2400000000 \
  --rx-gain 20 \
  --rx-request 4096
```

TX 验证：

```sh
./e200_iq_example \
  --addr 192.168.1.10 \
  --mode tx \
  --duration 10 \
  --sample-rate 15360000 \
  --tx-lo 2400000000 \
  --tx-atten 10 \
  --tx-tone 1000000 \
  --tx-amp 0.10 \
  --tx-packet 1024
```

录制：

```sh
./e206_record_iq_test \
  --addr 192.168.1.10 \
  --sample-rate 15360000 \
  --rx-lo 2400000000 \
  --rx-gain 20 \
  --length-mb 64 \
  --output rx.cs16
```

`--length-mb` 使用 MiB 作为单位，E206 要求录制长度为 4～240 MiB，且必须是
4 MiB 的整数倍；例如 `--length-mb 64` 等价于 67108864 字节。仍可使用
`--bytes` 传入字节数以兼容旧脚本。

回放：

```sh
./e206_replay_iq_test \
  --addr 192.168.1.10 \
  --sample-rate 15360000 \
  --tx-lo 2400000000 \
  --tx-atten 10 \
  --input rx.cs16
```

`e206_record_iq_test` 和 `e206_replay_iq_test` 都使用 E206 专用设备
profile。回放程序使用 E206 的单次 64 位 TX LO 读回协议，不再依赖 E200
的 LOW/HIGH 分段读回地址。回放成功启动后会循环发送，按 `Ctrl+C` 可发送
stop 命令并安全退出。

两者支持 E206 的五档采样率：7.68、15.36、30.72、61.44 和
122.88 MSPS。录制与回放文件均为交织 `int16 I, int16 Q` 的裸 `cs16`
格式，最大长度为 240 MiB。

更多上位机示例见：

```sh
host_app/e200/MICROPHASE_IQ_TAXI/E200_EXAMPLES_USAGE.md
```

## 12. GNU Radio

如果编译时启用了 GNU Radio block，可直接打开 E206 示例：

```sh
cd host_app/e200/MICROPHASE_IQ_TAXI
gnuradio-companion src/gnuradio/e206_test.grc
```

或运行生成的 Python 示例：

```sh
python3 src/gnuradio/e206_test.py
```

## 13. 认证和 DNA

读取 DNA：

```sh
/usr/sbin/e206_get_dna
```

检查授权：

```sh
/usr/sbin/e206_auth check
```

写入授权信息：

```sh
/usr/sbin/e206_auth lock E206
```

`e206_v25_server` 启动初期会进行 legacy authentication 检查，失败时不会继续初始化 MP2021。

## 14. 常见问题

### make sd 好像没有触发更新

如果只是重新运行 `make sd BOARD=e206`，Make 会根据依赖时间戳判断是否需要重建。修改本地 Buildroot 包、板端程序或 `board/e206/` 后，当前 Makefile 会通过本地包 stamp 触发 rootfs 重建。若仍怀疑产物未刷新，可清理对应 stamp 或直接：

```sh
rm -f buildroot-xilinx/output/e206/.local-package-e206-init-gc080x.stamp
rm -f buildroot-xilinx/output/e206/.local-package-e206-firmware-updated.stamp
make sd BOARD=e206
```

### QSPI 更新后不能启动

先确认 U-Boot 能识别 Flash：

```text
SF: Detected w25q256 ... total 32 MiB
```

再确认分区大小和 FIT：

```sh
cat /proc/mtd
ls -lh build/e206/qspi/BOOT.BIN build/e206/qspi/image.ub
```

`image.ub` 必须小于 `qspi-image` 分区大小，即 28 MiB。

### SD 更新失败

确认板端能看到 SD BOOT 分区：

```sh
ls /dev/mmcblk*p1
cat /proc/mounts
```

`e206-fw-update --mode sd` 会尝试挂载 `/dev/mmcblk0p1` 或 `/dev/mmcblk1p1`。

### 状态灯不闪

确认 sysfs GPIO 存在：

```sh
ls /sys/class/gpio
/usr/sbin/e206-status-led heartbeat
```

如果 LED 极性反了，可设置：

```sh
E206_STATUS_LED_ACTIVE_LOW=1 /usr/sbin/e206-status-led heartbeat
```

如果 MIO0 在当前硬件中映射到非默认 GPIO 编号，可用：

```sh
E206_STATUS_LED_GPIO=<linux-gpio-number> /usr/sbin/e206-status-led heartbeat
```

## 15. 推荐发布流程

一次完整发布建议按顺序执行：

```sh
# 1. 导出 FPGA 产物
hdl/e206/scripts/export_e206_artifacts.sh

# 2. 构建 SD 启动文件
make sd BOARD=e206

# 3. 构建 QSPI 镜像
make qspi BOARD=e206

# 4. 构建在线更新包
make firmware-qspi-frm BOARD=e206
make firmware-sd-frm BOARD=e206

# 5. 编译上位机
cd host_app/e200/MICROPHASE_IQ_TAXI
cmake -S . -B build -DENABLE_GNURADIO_IQTAXI=OFF
cmake --build build --target iqtaxi_firmware_update_gui e200_iq_example e206_record_iq_test e206_replay_iq_test -j
```

发布产物：

- `build/e206/sd/`
- `build/e206/qspi/flash_e206.bin`
- `build/e206/firmware/e206-qspi.frm`
- `build/e206/firmware/e206-sd.frm`
- `host_app/e200/MICROPHASE_IQ_TAXI/build/src/example/iqtaxi_firmware_update_gui`
