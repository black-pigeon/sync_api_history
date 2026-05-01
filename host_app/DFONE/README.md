# DFONE Host App

这个目录是 `DFONE` 上位机程序的新骨架，当前目标不是一次性把功能写满，而是先把后续开发的边界和分层定稳。

## 当前状态

当前已经建好：

- 独立的 `CMake` 工程
- `protocol / transport / device / example` 四层目录
- 一个可编译的 `dfone_cli` 入口
- 面向后续开发的高层接口和占位实现
- 功能需求和校准流程记录在 `FUNCTIONAL_PLAN.md`

当前已经接入下位机现有 TCP 控制/数据复用协议，并实现了 IQ 接收、文件保存、相位差计算、ImGui 界面和校准表文件加载/保存。

## 为什么这样分层

结合板侧 `board/dfone/init_ad9361_dfone/main.c` 和 `dfone_manager.c`，DFONE 下位机当前实际使用一条 TCP 链路：

- 控制/数据复用链路
  - 默认命令口 `49208`
  - 负责 `rx_lo`、`rx_gain`、`sample_rate`、相位补偿、触发采集、IQ 数据传输等
- 数据端口字段
  - 默认数据口 `49209`
  - 当前下位机保留了这个字段，但没有单独建立数据 socket

所以这里先把职责拆成：

- `protocol`
  - 放命令字、包类型、默认端口、公共数据结构
- `transport`
  - 只管 TCP 会话、收发、超时、错误处理
- `device`
  - 对外提供 `DfOneHost` 这种高层业务接口
- `example`
  - 放 CLI 或联调程序，优先作为第一阶段的主入口

## 第一阶段开发建议

建议按这个顺序往里填：

1. 基于 IP 地址的 TCP 连接。已实现。
2. 采样率、RX 频率、RX 增益、TX 衰减配置。已实现。
3. TX 频率字段。已保留；当前下位机 RX LO 命令会同时设置活动 TX LO。
4. 内部模式和外部模式下的 8 通道 IQ 获取。已实现。
5. 通道 `1..7` 相对于通道 `0` 的相位差计算。已实现。
6. 建立 `采样率-频率-相位差` 校准表。已实现内存表和文件加载/保存。
7. 正常工作模式按当前采样率和频率查表，下发相位差，再获取补偿后的同步 IQ。已实现精确匹配查表。
8. 接入 ImGui，做连接、配置、校准、采集和显示界面。已实现初版。

建议第一批落地的 API：

- `set_rx_gain`
- `set_tx_attenuation`
- `set_tx_cal_source`
- `set_ref_clock_source`
- `set_sample_rate`
- `set_rx_lo_frequency`
- `set_tx_lo_frequency`
- `set_rf_switch`
- `run_calibration_once`
- `capture_once`

## 功能目标摘要

DFONE 上位机最终需要支持两种模式：

- 校准模式：先取开关 `0` 的 8 通道 IQ，计算各通道相对通道 `0` 的相位差；再取开关 `1` 的 8 通道 IQ，计算同样的相位差；最后计算两侧相位差的差值，并写入校准表。
- 正常工作模式：根据当前采样率和频率查校准表，取出开关相位差，下发到 SDR，然后获取经过内部校准和补偿后的同步 IQ。

GUI 显示目标：

- 校准模式下绘制内部/外部两组 8 通道 IQ，并在图下方绘制每个通道相对通道 `0` 的相位差。
- 正常模式下绘制同步后的 8 通道 IQ，并在图下方绘制每个通道相对通道 `0` 的相位差。

完整流程见 `FUNCTIONAL_PLAN.md`。

## 编译

```bash
cd host_app/DFONE
cmake -S . -B build
cmake --build build -j
```

构建完成后会得到：

- `build/dfone_cli`
- `build/dfone_gui`

## 运行示例

```bash
./build/dfone_cli status
./build/dfone_cli calibrate-once --output cal_iq.cs16 --samples 65536
./build/dfone_cli capture-once --output iq_once.cs16 --samples 65536
./build/dfone_gui
```

`calibrate-once` 会保存内部/外部两份 IQ 文件，并打印 `internal_phase`、`external_phase` 和 `switch_phase_delta`。`capture-once` 会按当前配置触发下位机同步采集并保存 IQ。当前下位机采集长度固定为 `4MiB`，所以 `--samples` 只控制上位机保存文件时截取多少帧。
默认设备 IP 是 `192.168.7.2`。

GUI 中的 `Calibration Table` 字段用于指定校准表文件。点击 `Calibration Mode Capture` 后，当前频点的校准结果会写入内存表并自动保存到该文件；点击 `Normal Sync Capture` 前会加载该表，并按 `sample_rate_hz + rx_lo_hz` 精确匹配后下发 `switch_phase_delta[7]`。

校准表文件为文本格式：

```text
# DFONE calibration table v2
# sample_rate_hz rx_lo_hz switch_phase_delta[7]
30720000 2400000000 ...
```
