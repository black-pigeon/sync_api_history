# ANTSDR E200 Build and Release Guide

本文说明 E200 IQTAXI 工程从 FPGA 产物导出、系统镜像构建、SD 固件包、板端在线更新、认证和上位机验证的常用流程。所有命令默认在仓库根目录执行：

```sh
cd /home/wcc/vm_box/xilinx_image_builder
```

## 1. 工程结构

E200 是 Zynq-7000 + AD9361 平台，镜像构建配置位于 `board/e200/`。

关键路径：

- FPGA 工程：`hdl/antsdr_e200/vivado/project/e200_iqtaxi/e200_iqtaxi.xpr`
- FPGA 导出脚本：`hdl/antsdr_e200/scripts/export_e200_iqtaxi_artifacts.sh`
- 镜像构建输入：`hdl/antsdr_e200/artifacts/e200_iqtaxi/e200_iqtaxi.xsa`、`hdl/antsdr_e200/artifacts/e200_iqtaxi/e200_iqtaxi.bit`
- 板端 AD9361/IQTAXI 服务：`board/e200/init_ad9361_e200/`
- 固件更新服务：`board/e200/tools/e200-firmware-updated/`
- Buildroot 包：`buildroot-external/package/e200-*`
- 上位机：`host_app/e200/MICROPHASE_IQ_TAXI`

查看当前 E200 配置：

```sh
make show-config BOARD=e200
```

当前核心配置：

- `SOC_FAMILY=zynq`
- `BOOTGEN_ARCH=zynq`
- `CONSOLE_TTY=ttyPS0`
- `HW_FILE=hdl/antsdr_e200/artifacts/e200_iqtaxi/e200_iqtaxi.xsa`
- `HW_BIT=hdl/antsdr_e200/artifacts/e200_iqtaxi/e200_iqtaxi.bit`

## 2. FPGA 工程编译

打开工程：

```sh
source scripts/xilinx-settings.sh
vivado hdl/antsdr_e200/vivado/project/e200_iqtaxi/e200_iqtaxi.xpr
```

在 Vivado 中运行综合、实现、生成 bitstream。生成完成后导出 XSA 和 bit：

```sh
hdl/antsdr_e200/scripts/export_e200_iqtaxi_artifacts.sh
```

如果希望脚本重跑实现并重新生成 bitstream：

```sh
hdl/antsdr_e200/scripts/export_e200_iqtaxi_artifacts.sh --rebuild
```

导出后检查：

```sh
ls -lh hdl/antsdr_e200/artifacts/e200_iqtaxi/
cat hdl/antsdr_e200/artifacts/e200_iqtaxi/MANIFEST.txt
```

镜像构建只消费 `artifacts/e200_iqtaxi/` 下的产物；Vivado 工程目录是 FPGA 开发输入，不直接作为系统镜像输入。

## 3. FPGA 工程追踪

E200 工程建议用脚本追踪 Vivado 工程状态，避免依赖 `.xpr` 中的临时路径。

常用脚本位于：

```sh
hdl/antsdr_e200/scripts/
hdl/antsdr_e200/scripts/vivado/
```

推荐流程：

1. 在 Vivado 中修改 block design、IP、约束或顶层。
2. 生成 bitstream 并确认功能。
3. 导出或更新工程脚本。
4. 运行 `export_e200_iqtaxi_artifacts.sh` 导出 `e200_iqtaxi.xsa` 和 `e200_iqtaxi.bit`。
5. 提交源码、TCL 脚本、约束、关键 IP 配置和 `artifacts/e200_iqtaxi/MANIFEST.txt`。

## 4. 系统固件编译

构建 SD 卡启动文件：

```sh
make sd BOARD=e200
```

输出目录：

```sh
build/e200/sd/
```

典型文件：

- `BOOT.BIN`
- `zImage`
- `devicetree.dtb`
- `rootfs.cpio.gz`
- `uEnv.txt`
- `e200_iqtaxi.bit`

一次性构建主要 SD 产物：

```sh
make sd BOARD=e200
make firmware-sd-frm BOARD=e200
```

说明：E200 当前不要求 QSPI 支持 IQTAXI 固件，需要保留原 PlutoSDR QSPI 固件路径。因此 E200 发布流程以 SD BOOT 分区为准。

## 5. 固件更新包

生成 SD BOOT 分区在线更新包：

```sh
make firmware-sd-frm BOARD=e200
```

输出：

```sh
build/e200/firmware/e200-sd.frm
```

`e200-sd.frm` 用于替换 SD 卡 BOOT 分区内的启动文件。E200 的在线更新服务只接受 `mode=sd`。

E200 不生成、不发布、不在线写入 IQTAXI QSPI 固件包。如果误使用 QSPI 更新，板端服务和上位机工具都会提示：

```text
E200 QSPI firmware update is disabled; use SD update.
```

## 6. SD 卡烧录

将 SD 卡第一个 FAT BOOT 分区挂载到主机后，复制：

```sh
sudo cp build/e200/sd/* /media/$USER/<BOOT分区>/
sync
```

板卡选择 SD 启动后上电。启动后确认：

```sh
cat /etc/issue
ls /usr/sbin/e200_v25_server /usr/sbin/e200-firmware-updated
```

E200 默认网络地址为：

```text
192.168.1.10
```

主机可以配置：

```sh
sudo ip addr add 192.168.1.100/24 dev <your-eth>
sudo ip link set <your-eth> up
ping 192.168.1.10
```

## 7. QSPI 说明

E200 当前保留原 PlutoSDR QSPI 固件路径，IQTAXI 工程不通过本仓库在线更新 E200 的 QSPI Flash。

不要对 E200 执行：

```sh
python3 scripts/e206_fw_tcp_update.py --host 192.168.1.10 update --mode qspi <package.frm>
```

如果误操作，新的 E200 服务端会直接拒绝；GUI 选择 `E200` 时也会禁用 `Update QSPI`。

## 8. 板端服务

系统启动后会自动启动：

- `/etc/init.d/S45e200-firmware-updated`
- `/etc/init.d/S46init-ad9361`

关键程序：

- `/usr/sbin/e200_v25_server`：AD9361 初始化、E100-compatible UDP 控制服务、IQTAXI 运行时控制
- `/usr/sbin/e200-firmware-updated`：TCP 固件更新服务，默认端口 `49312`
- `/usr/sbin/e200-fw-update`：板端实际更新 SD BOOT 分区的脚本
- `/usr/sbin/e200_get_dna`：读取 FPGA DNA
- `/usr/sbin/e200_auth`：legacy auth 检查/写入
- `/usr/sbin/e200-status-led`：状态灯控制
- `/usr/sbin/init_ad9361`：独立 AD9361 初始化工具

状态灯行为：

- `S46init-ad9361` 启动下位机时：常亮
- `e200_v25_server` 成功进入事件循环后：心跳闪烁
- SD 固件在线更新期间：快速闪烁
- 服务停止或退出：熄灭

手动检查服务：

```sh
/etc/init.d/S46init-ad9361 status
ps | grep e200-firmware-updated
netstat -ltn 2>/dev/null | grep 49312
```

查看日志：

```sh
cat /var/log/e200_v25_server.log
```

如果需要手动启动下位机服务：

```sh
NO_OS_GPIOCHIP=/dev/gpiochip0 /usr/sbin/e200_v25_server
```

手动控制状态灯：

```sh
/usr/sbin/e200-status-led heartbeat
/usr/sbin/e200-status-led fast
/usr/sbin/e200-status-led stop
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

更新 SD 卡 BOOT 分区：

```sh
python3 scripts/e206_fw_tcp_update.py \
  --host 192.168.1.10 \
  --port 49312 \
  update \
  --mode sd \
  build/e200/firmware/e200-sd.frm \
  --reboot
```

SD 更新要求板端 Linux 能看到 SD BOOT 分区，E200 板端脚本默认使用 `/dev/mmcblk0p1`。更新脚本会挂载该分区并替换包内文件。

使用 GUI 更新工具时，选择设备 `E200`，然后使用 `Update SD` 上传 `build/e200/firmware/e200-sd.frm`。选择 `E200` 后，`Update QSPI` 会被禁用。

## 10. 上位机编译

进入 IQTAXI 上位机目录：

```sh
cd host_app/e200/MICROPHASE_IQ_TAXI
```

没有 GNU Radio 依赖时可关闭 GNU Radio block：

```sh
cmake -S . -B build -DENABLE_GNURADIO_IQTAXI=OFF
```

编译常用示例和固件更新 GUI：

```sh
cmake --build build --target \
  e200_iq_example \
  e200_dual_rx_capture \
  e200_record_iq_test \
  e200_replay_iq_test \
  iqtaxi_firmware_update_gui \
  -j
```

运行固件更新 GUI：

```sh
./build/src/example/iqtaxi_firmware_update_gui
```

GUI 功能：

- `Check Service`：检查板端更新服务
- `Update SD`：上传并更新 `e200-sd.frm`
- `Update QSPI`：选择 `E200` 时禁用
- `Reboot after update`：更新后延迟重启板卡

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
./e200_record_iq_test \
  --addr 192.168.1.10 \
  --sample-rate 15360000 \
  --rx-lo 2400000000 \
  --rx-gain 20 \
  --bytes 67108864 \
  --output rx.cs16
```

回放：

```sh
./e200_replay_iq_test \
  --addr 192.168.1.10 \
  --sample-rate 15360000 \
  --tx-lo 2400000000 \
  --tx-atten 10 \
  --input rx.cs16
```

更多上位机示例见：

```sh
host_app/e200/MICROPHASE_IQ_TAXI/E200_EXAMPLES_USAGE.md
```

## 12. GNU Radio

如果编译时启用了 GNU Radio block，可打开 E200/E100 示例：

```sh
cd host_app/e200/MICROPHASE_IQ_TAXI
gnuradio-companion src/gnuradio/e100_test.grc
```

或运行生成的 Python 示例：

```sh
python3 src/gnuradio/e100_test.py
```

## 13. 认证和 DNA

读取 DNA：

```sh
/usr/sbin/e200_get_dna
```

检查授权：

```sh
/usr/sbin/e200_auth check
```

写入授权信息：

```sh
/usr/sbin/e200_auth lock E200
```

`e200_v25_server` 启动初期会进行 legacy authentication 检查，失败时不会继续初始化 AD9361 和 IQTAXI 服务。

## 14. 常见问题

### make sd / firmware-sd-frm 好像没有触发更新

`make sd BOARD=e200` 会依赖 `rootfs.cpio.gz`，`make firmware-sd-frm BOARD=e200` 又会依赖 `sd`，所以这两个目标都会自动经过 Buildroot 本地包构建流程。E200 当前的本地包包括：

- `e200-init-ad9361`：下位机主程序，包括 `e200_v25_server`、`e200_auth`、`e200_get_dna`、`init_ad9361`
- `e200-firmware-updated`：固件更新服务，包括 `e200-firmware-updated` 和 `e200-fw-update`

Make 会根据 stamp 判断是否需要 rebuild。修改本地 Buildroot 包、板端程序或 `board/e200/` 后，当前 Makefile 理论上会通过本地包 stamp 触发 rootfs 重建。若仍怀疑产物未刷新，可清理对应 stamp 后再构建：

```sh
rm -f buildroot-xilinx/output/e200/.local-package-e200-init-ad9361.stamp
rm -f buildroot-xilinx/output/e200/.local-package-e200-firmware-updated.stamp
make firmware-sd-frm BOARD=e200
```

如果只修改了固件更新服务，通常清理 `.local-package-e200-firmware-updated.stamp` 即可；如果修改了下位机主程序或授权/DNA 工具，则清理 `.local-package-e200-init-ad9361.stamp`。

### SD 在线更新失败

确认板端能看到 SD BOOT 分区：

```sh
ls /dev/mmcblk*p1
cat /proc/mounts
```

E200 的 `e200-fw-update --mode sd` 默认更新 `/dev/mmcblk0p1`。

### 误点 QSPI 更新

E200 不支持通过本仓库更新 IQTAXI QSPI 固件。选择 E200 时 GUI 会禁用 `Update QSPI`；命令行工具连到 E200 并使用 `--mode qspi` 时会先读服务端状态并报错。

正确做法：

```sh
make firmware-sd-frm BOARD=e200
python3 scripts/e206_fw_tcp_update.py --host 192.168.1.10 update --mode sd build/e200/firmware/e200-sd.frm --reboot
```

### 下位机服务没有起来

查看状态和日志：

```sh
/etc/init.d/S46init-ad9361 status
cat /var/log/e200_v25_server.log
```

认证失败时，先检查：

```sh
/usr/sbin/e200_get_dna
/usr/sbin/e200_auth check
```

## 15. 推荐发布流程

一次完整发布建议按顺序执行：

```sh
# 1. 导出 FPGA 产物
hdl/antsdr_e200/scripts/export_e200_iqtaxi_artifacts.sh

# 2. 构建 SD 启动文件
make sd BOARD=e200

# 3. 构建 SD 在线更新包
make firmware-sd-frm BOARD=e200

# 4. 编译上位机
cd host_app/e200/MICROPHASE_IQ_TAXI
cmake -S . -B build -DENABLE_GNURADIO_IQTAXI=OFF
cmake --build build --target iqtaxi_firmware_update_gui e200_iq_example e200_record_iq_test -j
```

发布产物：

- `build/e200/sd/`
- `build/e200/firmware/e200-sd.frm`
- `host_app/e200/MICROPHASE_IQ_TAXI/build/src/example/iqtaxi_firmware_update_gui`
