# M300 加入 IQTAXI 的开发计划

## 目标

将 M300 按照 E100、E200、E206 类似的方式加入 IQTAXI 软件和 FPGA 工程，使上层软件能够用统一接口完成：

- 设置采样率、频点、增益、衰减等射频参数。
- 通过 GNU Radio block 选择并使用 `M300_XDMA`。
- 后续通过 UHD 插件使用 M300。
- 通过 XDMA 完成控制、响应、RX IQ 和 TX IQ 数据传输。
- 在 M300 没有嵌入式 CPU 的前提下，由 host 侧完成 AD9361 和外围配置。

## 当前状态

目前 M300 已经完成或基本完成以下内容：

- PCIe XDMA 可以被系统识别。
- XDMA control/response 通道可以工作。
- host 侧已经移植 AD9361 no-OS 初始化流程。
- AD9361 SPI 时序问题已经修正，初始化和数字接口校准可以通过。
- RX C2H 数据通道已经通过 XDMA driver ring 方式稳定接收。
- 真实 RX IQ 在 `61.44 MSPS` 下已经测试：
  - 双通道 RX：无丢包，吞吐接近理论值。
  - 单通道 RX：无丢包，吞吐接近理论值。
- `M300_XDMA` 已经加入 IQTAXI 的设备创建路径。
- M300 RX 已经接入 IQTAXI 的 `rx_streamer` 框架。

## 阶段一：M300 原生 IQTAXI RX 支持

状态：基本完成。

主要任务：

- 保留并完善 `Device::makeDevice("M300_XDMA", "/dev/xdma0")` 路径。
- M300 PCIe 设备默认使用 `/dev/xdma0` 这一类设备路径。
- 保留 AD9361 自动检测和自动初始化逻辑。
- M300 RX 默认使用 XDMA C2H driver ring，避免同步 `read()` 提交间隙导致丢包。
- 增加 RX 回归测试：
  - `61.44 MSPS` 单通道 RX。
  - `61.44 MSPS` 双通道 RX。
  - 长时间接收和包序号连续性检查。

验收标准：

- 单通道和双通道 RX 均无 `seq_jumps`。
- 实际吞吐接近当前采样率下的理论 payload rate。
- 测试结束后 XDMA driver 无残留进程、无内核错误。

## 阶段二：M300 TX 通道调试

状态：下一步重点。

目的：

验证 host 通过 XDMA H2C 写入的 TX IQ 包，在 FPGA 内部可以被正确接收、拆帧、处理时间戳、拆成样本，并送到 AD9361 DAC 数据路径。

FPGA 侧任务：

- 在 `custom_tx_control.v` 中插入 ILA。
- ILA 使用已有 `ila_0` IP，并且探针端口命名为 `probe0`。
- 观察以下 TX 相关信号：
  - XDMA/framework 送入的 TX AXIS 数据。
  - `custom_tx_frame_unpacke` 输出。
  - `custom_tx_deframer` 输出到 `custom_tx_upack` 的数据。
  - `custom_tx_upack` 拆出的 channel 0 / channel 1 DAC I/Q。
  - `tx_source_sel`、`channel_enable`、`ignore_tx_timestamps` 等控制信号。

需要验证的 TX 场景：

- host IQ 作为 TX 源。
- FPGA DDS 作为 TX 源。
- 单通道 TX。
- 双通道 TX。
- 忽略时间戳发送。
- 启用时间戳发送。

host 侧任务：

- 实现 M300 TX streamer，使用 `/dev/xdma0_h2c_1`。
- 按 FPGA 当前 TX deframer 需要的格式封装 TX 包。
- 增加 TX probe 程序：
  - 发送确定性的 ramp 或 tone IQ 数据。
  - 支持单通道和双通道。
  - 支持配置 packet size。
  - 支持连续发送。

验收标准：

- ILA 中可以看到 H2C TX AXIS 包。
- ILA 中拆出的 header、timestamp、payload 与 host 发送内容一致。
- ILA 中 `iq_tx_i/q` 和 `iq_tx_i1/q1` 的样本顺序正确。
- 单通道和双通道的 `channel_enable` 行为正确。
- 后续可通过频谱仪、环回或 RX 侧验证 TX 输出。

## 阶段三：GNU Radio 支持

状态：已有部分入口，需要继续完善。

主要任务：

- GNU Radio block 中保留 `M300_XDMA` 设备选项。
- M300 的地址参数使用 `/dev/xdma0`，而不是 E 系列的 IP 地址。
- RX Source 默认走 M300 原生 RX streamer。
- TX streamer 完成后接入 TX Sink。
- 增加 GNU Radio 示例：
  - M300 RX capture。
  - M300 TX tone。
  - M300 loopback。

验收标准：

- GNU Radio 中选择 `M300_XDMA` 后可以正常创建设备。
- RX Source 可以稳定输出 GNU Radio complex stream。
- TX Sink 完成后可以正常发送 GNU Radio complex stream。

## 阶段四：UHD 插件支持

状态：尚未完成。

主要任务：

- UHD 插件中增加 M300 PCIe/XDMA 后端路径。
- M300 不应伪装成 E 系列 UDP 设备。
- 将 UHD 的 stream command 映射到 M300 RX/TX streamer。
- 将 UHD 属性映射到 M300 RF 控制：
  - sample rate
  - RX LO
  - TX LO
  - RX gain
  - TX attenuation
  - time/timestamp

推进顺序：

1. 先实现 UHD RX-only。
2. 再加入 UHD TX。
3. 最后补充 timed command 和更完整的元数据行为。

## 阶段五：整理和鲁棒性

主要任务：

- 修复 `m300_ad9361_status_probe` 的用户态内存问题。
- 整理 M300 host 侧重复代码，尽量收敛到 driver 层。
- 增加清晰的 M300 probe 使用说明。
- 当 XDMA ring ioctl 不可用时，提供明确报错或 fallback。
- 补充修改版 XDMA driver 的加载说明。

## 当前立即执行项

当前优先做 M300 TX bring-up：

1. 在 `custom_tx_control.v` 中添加 TX ILA，端口名为 `probe0`。
2. 重新综合并生成 bitstream。
3. host 侧发送确定性 TX IQ 包。
4. 使用 ILA 检查：
   - H2C TX stream 是否进入 FPGA。
   - TX frame header 和 timestamp 是否正确。
   - payload 样本顺序是否正确。
   - `channel_enable` 对单通道/双通道 TX 的影响是否正确。
5. ILA 确认后，实现正式 M300 TX streamer，并接入 IQTAXI/GNU Radio。
