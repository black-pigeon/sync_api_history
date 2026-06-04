# FNIC Fronthaul Card Development Plan

版本：v0.1 draft

本文档描述把 FNIC 做成 SDR 前传卡的开发计划。整体结构按当前框图理解为：

```text
HOST
  <-> XDMA
  <-> FNIC protocol/control/data plane
  <-> Aurora
  <-> SDR PL
  <-> ADC/DAC
```

FNIC 对 HOST 暴露 XDMA 四通道，对 SDR 暴露 Aurora 链路。控制面和状态面统一使用当前已经定义的 32-byte CTRL/RESP 包；高速 IQ 数据使用 RX DATA/TX DATA 包。

系统架构图：

![FNIC fronthaul architecture](fnic_fronthaul_architecture.svg)

相关协议定义见 `doc/fnic_xdma_protocol.md`。本文只列开发路线、模块边界和验收项。

## 1. 开发目标

首期目标：

1. HOST 可以通过 FNIC 配置 SDR，包括采样率、RX/TX 频率、增益、timestamp、启停 RX/TX。
2. 寄存器地址固定为 32 bit，寄存器数据固定按 64 bit 传输。
3. 频率和 timestamp 这类 64-bit 参数必须用一次 `WRITE_REG` 命令完成，不再拆成 low/high 两次命令。
4. SDR 到 HOST 的 RX IQ 数据经 Aurora 进入 FNIC，再由 XDMA RX 通道送给 HOST。
5. HOST 到 SDR 的 TX IQ 数据经 XDMA TX 通道进入 FNIC，再由 Aurora 送给 SDR。
6. FNIC 需要提供基础 debug/status/counter，方便定位 XDMA、Aurora、协议和数据链路问题。

非首期目标：

1. 不兼容旧 24-byte CTRL 包。
2. 不先做复杂多队列调度，首期 CTRL 可一条命令处理完成后再接收下一条。
3. 不先实现完整流控协议，TX FLOW `0x5505` 可后续加入。

## 2. 固定协议约束

HOST 和 FNIC 之间继续使用当前协议：

| 逻辑流 | XDMA 方向 | Linux 节点 | 包类型 |
| --- | --- | --- | --- |
| CTRL | H2C | `/dev/xdma0_h2c_0` | `0x5501` |
| TX | H2C | `/dev/xdma0_h2c_1` | `0x5504` |
| RESP | C2H | `/dev/xdma0_c2h_0` | `0x5502` |
| RX | C2H | `/dev/xdma0_c2h_1` | `0x5503` |

CTRL 固定 32 bytes：

```text
0x00  header: magic_type=0x5501, seq, sid, length=32
0x08  timestamp[63:0]
0x10  cmd_id[15:0], flags[7:0], target[7:0], arg0[31:0]
0x18  arg1[31:0], arg2[31:0]
```

RESP 固定 32 bytes：

```text
0x00  header: magic_type=0x5502, seq, sid, length=32
0x08  timestamp[63:0]
0x10  cmd_id[15:0], status[15:0], value0[31:0]
0x18  value1[31:0], value2[31:0]
```

基础命令固定使用：

| `cmd_id` | 名称 | 用法 |
| --- | --- | --- |
| `0x0001` | `GET_VERSION` | 读取 FNIC/SDR 协议版本 |
| `0x0002` | `WRITE_REG` | `arg0=addr32`, `arg1=value[31:0]`, `arg2=value[63:32]` |
| `0x0003` | `READ_REG` | `arg0=addr32`，RESP 返回 `value0/value1` |
| `0x0010` | `GET_STATUS` | 读取链路和模块状态 |
| `0x0040` | `CLEAR_COUNTERS` | 清计数器 |
| `0x0041` | `GET_COUNTER` | 读计数器 |

64-bit 频率设置示例：

```text
WRITE_REG
  arg0 = 0x0031  CUSTOM_SET_RX_CH1_LO_FREQ_ADDR
  arg1 = rx_lo_hz[31:0]
  arg2 = rx_lo_hz[63:32]
```

TX 频率同理使用 `CUSTOM_SET_TX_CH1_LO_FREQ_ADDR = 0x0032`。

## 3. Target 和地址规划

建议用 `target` 区分命令最终处理位置：

| `target` | 名称 | 处理位置 |
| --- | --- | --- |
| `0x00` | `FNIC_GLOBAL` | FNIC 本地全局寄存器、版本、计数器 |
| `0x01` | `FNIC_RX` | FNIC RX framer、RX XDMA 输出 |
| `0x02` | `FNIC_TX` | FNIC TX deframer、TX XDMA 输入 |
| `0x03` | `FNIC_AURORA` | Aurora 链路、lane 状态、复位 |
| `0x10` | `SDR_GLOBAL` | 透传到 SDR PL 的全局寄存器 |
| `0x11` | `SDR_RX` | 透传到 SDR RX/ADC/RF 控制 |
| `0x12` | `SDR_TX` | 透传到 SDR TX/DAC/RF 控制 |
| `0x13` | `SDR_TIME` | 透传到 SDR timestamp/PPS 控制 |

首期可以把 `target=0x10..0x13` 的 `WRITE_REG/READ_REG` 直接封装后经 Aurora 发给 SDR。SDR 返回 RESP 后，FNIC 再把 RESP 原样或转换后送回 HOST。

寄存器地址建议分两段：

| 地址范围 | 用途 |
| --- | --- |
| `0x0000_0000..0x0000_0fff` | 沿用 E100/SDR 设备控制寄存器编号 |
| `0x0001_0000..0x0001_0fff` | FNIC 本地控制和状态寄存器 |
| `0x0002_0000..0x0002_0fff` | Aurora debug/status/counter |
| `0x0003_0000..0x0003_0fff` | XDMA RX/TX framer/deframer debug |

## 4. Aurora x4 前传数据传输规划

当前 FNIC 到外部 SDR 只使用一条 4-lane Aurora 64B/66B 链路。Aurora 是全双工链路，因此规划为：

```text
SDR -> FNIC:  SDR RX IQ 数据、SDR RESP、SDR 状态/事件
FNIC -> SDR:  HOST TX IQ 数据、HOST CTRL 透传、FNIC 状态/流控
```

首期不引入 Ethernet MAC、UDP/IP 或 eCPRI。Aurora 只作为低开销点对点 AXI-Stream 管道，链路内协议由 FNIC/SDR 自己定义。

### 4.1 基本原则

1. Aurora 用户接口按当前 IP 配置使用 256-bit，即每拍 32 bytes。
2. 所有 Aurora 内部数据帧建议按 32-byte 对齐；RX/TX DATA 的首部为 16 bytes，包含 8-byte 公共 header 和 8-byte timestamp。
3. 控制帧直接复用现有 32-byte CTRL/RESP 结构，保持 `cmd_id/target/arg0/arg1/arg2` 不变。
4. 数据帧使用和 XDMA RX/TX DATA 相同的公共 header 思路，包含 `magic_type/seq/sid/length/timestamp`。
5. 因当前 Aurora Streaming 接口没有 `tkeep/tlast`，帧边界必须由 in-band header 和 `length` 字段恢复。
6. 高速 IQ 数据不能阻塞控制响应。首期用小型异步 FIFO 和仲裁优先级保证 CTRL/RESP 优先。
7. 首期只支持单 SDR、单 4-lane Aurora link；多 SDR、多链路以后再扩展 `sid` 或 link id。

### 4.2 Aurora 内部帧类型

Aurora 内部帧建议使用新的 `magic_type` 段，避免和 HOST-XDMA 侧 `0x550x` 混淆：

| `magic_type` | 名称 | 方向 | 说明 |
| --- | --- | --- | --- |
| `0x5601` | AURORA_CTRL | FNIC -> SDR | FNIC 透传 HOST CTRL，固定 32 bytes |
| `0x5602` | AURORA_RESP | SDR -> FNIC | SDR 返回命令响应，固定 32 bytes |
| `0x5603` | AURORA_RX_DATA | SDR -> FNIC | SDR RX/ADC IQ 数据 |
| `0x5604` | AURORA_TX_DATA | FNIC -> SDR | HOST TX/DAC IQ 数据 |
| `0x5605` | AURORA_FLOW | 双向 | FIFO 水位、暂停、恢复、credit，首期可只做状态 |
| `0x5606` | AURORA_EVENT | 双向 | 异步状态事件，例如 PLL unlock、overflow |
| `0x56ff` | AURORA_IDLE/TEST | 双向 | 测试模式或保活，首期可选 |

RX/TX DATA 使用 16-byte data prefix。CTRL/RESP 仍然是固定 32-byte 控制包。

DATA prefix：

```text
0x00  header: magic_type[15:0], seq[15:0], sid[7:0], length[23:0]
0x08  timestamp[63:0]
0x10  IQ/test payload byte 0
...
```

对 CTRL/RESP，`length=32`，`0x10/0x18` 保持和 XDMA CTRL/RESP payload 一致。对 DATA，`length` 表示有效字节数，包含 16-byte data prefix；实际 Aurora 发送拍数为 `ceil(length / 32)`，最后一拍不足 32 bytes 时补 0。

### 4.3 控制面传输

HOST 到 SDR 的控制路径：

```text
HOST /dev/xdma0_h2c_0
  -> FNIC ctrl_parser
  -> command_dispatch target=SDR_*
  -> aurora_cmd_bridge
  -> AURORA_CTRL 0x5601
  -> SDR ctrl_parser
  -> SDR reg_bank/RF control
```

SDR 到 HOST 的响应路径：

```text
SDR resp_builder
  -> AURORA_RESP 0x5602
  -> FNIC aurora_cmd_bridge
  -> FNIC resp_builder
  -> HOST /dev/xdma0_c2h_0
```

建议 CTRL/RESP 透传时保持 `seq/sid/cmd_id/status/value0/value1/value2` 原样。FNIC 只负责把 HOST-XDMA 侧的 `0x5501/0x5502` 和 Aurora 侧的 `0x5601/0x5602` 互相转换，并增加 timeout、bad response、busy counter。

首期控制面实现限制：

- 同一时间只允许 1 条 outstanding SDR CTRL。
- FNIC 本地命令不需要走 Aurora，直接本地响应。
- `target=SDR_*` 的命令等待 SDR RESP；超时后 FNIC 给 HOST 返回 `TIMEOUT`。
- 64-bit 频率、timestamp 仍然使用一条 32-byte `WRITE_REG` 完成。

### 4.4 SDR RX IQ 数据流

SDR RX 指 ADC/SDR 接收方向，数据路径是：

```text
SDR ADC/PL
  -> sdr_rx_packetizer
  -> AURORA_RX_DATA 0x5603
  -> FNIC aurora_rx_deframer
  -> xdma_rx_framer
  -> HOST /dev/xdma0_c2h_1, RX DATA 0x5503
```

建议首期 RX IQ payload 格式：

| 字段 | 建议 |
| --- | --- |
| sample format | `int16 I + int16 Q` |
| sample size | 4 bytes/sample |
| channel count | 首期 1 channel |
| byte order | little-endian |
| payload alignment | 32-byte aligned |
| timestamp | 包内第一个 sample 的时间 |
| `sid` | RX 通道号，首期 `0` |
| `seq` | SDR RX stream 内递增，FNIC 转成 HOST RX seq |

首期建议每个 Aurora RX DATA 帧使用固定大小，例如：

```text
length = 16 + rx_payload_bytes
rx_payload_bytes = 8176, 16368, 32752 或按 XDMA 包长配置
```

FNIC 可以选择一帧 Aurora RX DATA 直接转换成一帧 HOST RX DATA，也可以把多个 Aurora 小帧合并成一个 XDMA 大包。为了先打通链路，首期建议一对一转换，方便 seq、timestamp 和错误定位。

### 4.5 HOST TX IQ 数据流

HOST TX 指主机发送到 SDR 发射方向，数据路径是：

```text
HOST /dev/xdma0_h2c_1, TX DATA 0x5504
  -> FNIC xdma_tx_deframer
  -> aurora_tx_framer
  -> AURORA_TX_DATA 0x5604
  -> SDR tx_depacketizer
  -> SDR DAC/PL
```

TX DATA payload 建议和 RX 保持同样的 IQ 格式。`timestamp` 字段用于定时发送：

| 模式 | 行为 |
| --- | --- |
| immediate | SDR 收到后尽快送入 TX FIFO/DAC |
| timed | SDR 根据 packet timestamp 在指定时间播放第一个 sample |

首期为了降低复杂度，可以先实现 immediate TX；timed TX 只保留字段和寄存器开关，等 RX-only 和 TX-only 都稳定后再加入精确定时。

### 4.6 仲裁和优先级

FNIC -> SDR 方向同时有 CTRL 和 TX DATA。建议仲裁优先级：

```text
CTRL > FLOW/EVENT > TX DATA
```

SDR -> FNIC 方向同时有 RESP、EVENT 和 RX DATA。建议仲裁优先级：

```text
RESP > FLOW/EVENT > RX DATA
```

原因是数据流可以短暂停顿，控制响应不能被大包长期饿死。每个方向至少需要：

- 1 个 CTRL/RESP 小 FIFO。
- 1 个 DATA 异步 FIFO。
- 1 个 frame arbiter。
- 1 组 bad magic、bad length、seq jump、fifo overflow、fifo underflow counter。

### 4.7 流控策略

首期建议采用简单策略：

1. RX 方向 SDR 只在 FNIC 配置 `stream_enable.rx=1` 且 Aurora `channel_up=1` 后发送 RX DATA。
2. FNIC RX FIFO 接近满时先计数并丢弃整帧，不在首期做复杂逐拍反压。
3. TX 方向 HOST 发送速率由 host 程序控制，FNIC 暴露 TX FIFO level、overflow、underflow。
4. `AURORA_FLOW 0x5605` 首期只用于周期性上报 FIFO 水位，暂不实现 credit-based flow control。

后续若要长时间满速双向运行，应升级为 credit 或 pause/resume 流控，避免 RX/TX FIFO 依赖超大缓存。

### 4.8 时钟域和 CDC

需要明确以下时钟域：

| 时钟域 | 典型模块 |
| --- | --- |
| XDMA AXIS clock | XDMA CTRL/TX/RESP/RX 接口 |
| Aurora user_clk | Aurora TX/RX framer/deframer |
| SDR sample clock | ADC/DAC sample 侧 |
| system/init clock | reset、低速控制、状态同步 |

所有跨域边界都用异步 FIFO 或寄存器同步：

- XDMA TX -> Aurora TX：异步 FIFO。
- Aurora RX -> XDMA RX：异步 FIFO。
- SDR sample -> Aurora：异步 FIFO 或 packetizer 内部 CDC。
- 单 bit 状态：两级同步。
- 多 bit counter/status：锁存后握手或通过寄存器 bank 同步读取。

### 4.9 首期验收标准

Aurora x4 前传数据通路分四步验收：

1. Link only：`lane_up=4'hf`、`channel_up=1`、`hard_err=0`、`soft_err=0` 连续稳定。
2. CTRL passthrough：HOST 通过 FNIC 设置 SDR 64-bit RX/TX 频率，一条 `WRITE_REG` 生效。
3. RX data：SDR 发送递增/PRBS IQ，HOST 收到 `0x5503`，无 seq jump，无 payload error。
4. TX data：HOST 发送递增/单音 IQ，SDR 收到 `0x5604`，无 underflow/overflow，DAC 或 loopback 可验证。

## 5. 模块拆分

### 5.1 HOST 软件

需要实现或整理：

| 模块 | 责任 |
| --- | --- |
| `fnic_xdma_ctrl` | 发送 32-byte CTRL，等待 32-byte RESP，提供 `write_reg32/write_reg64/read_reg32/read_reg64` |
| `fnic_fronthaul_impl` | 面向设备的高层 API：采样率、频率、增益、timestamp、启停流 |
| `fnic_rx_streamer` | 从 XDMA RX 通道接收 `0x5503` 包，检查 header/seq/length/sid |
| `fnic_tx_streamer` | 把 HOST IQ 数据封成 `0x5504` 包，通过 XDMA TX 发送 |
| `fnic_smoke` | 命令面、RX、TX、Aurora loopback 的统一测试程序 |

首期可以复用 M300 XDMA host 的代码结构，再补齐 64-bit register API。

### 5.2 FNIC FPGA

需要实现或迁移：

| 模块 | 责任 |
| --- | --- |
| `ctrl_parser` | 接收 XDMA CTRL，严格解析 32-byte `0x5501` |
| `command_dispatch` | 按 `target/cmd_id/addr` 分发本地命令或 Aurora 透传命令 |
| `resp_builder` | 生成 XDMA RESP，严格输出 32-byte `0x5502` |
| `aurora_cmd_bridge` | 把 HOST CTRL 转为 Aurora 控制包，把 SDR RESP 转回 HOST RESP |
| `aurora_rx_deframer` | 从 Aurora 接收 SDR RX IQ 包，恢复 timestamp/sid/payload |
| `xdma_rx_framer` | 把 SDR RX IQ 封成 `0x5503` RX DATA 发往 HOST |
| `xdma_tx_deframer` | 从 HOST 解析 `0x5504` TX DATA，检查 seq/length/timestamp |
| `aurora_tx_framer` | 把 TX IQ 发给 SDR |
| `counter_bank` | 统计控制包、数据包、错误包、丢包、背压、Aurora 状态 |

现有 `xdma_c2h_test` 里的 `fnic_ctrl_parser_128.v`、`fnic_resp_builder_128.v`、`fnic_ctrl_regs.v` 可以作为首期协议核心参考。

### 5.3 SDR PL

需要实现：

| 模块 | 责任 |
| --- | --- |
| `sdr_aurora_ctrl` | 接收 FNIC 透传 CTRL，执行 SDR 寄存器读写，返回 RESP |
| `sdr_rx_packetizer` | ADC/PL RX IQ 加 timestamp 后送 Aurora |
| `sdr_tx_depacketizer` | 接收 Aurora TX IQ，按 timestamp 或立即模式送 DAC |
| `sdr_reg_bank` | 支持 E100 当前寄存器组织，尤其是 64-bit 频率/timestamp 单命令写入 |
| `sdr_status_counter` | 返回 PLL、RF、FIFO、Aurora、IQ 流状态 |

## 6. 分阶段计划

### Phase 0: 协议冻结和接口表

任务：

- [ ] 固化 `doc/fnic_xdma_protocol.md` 中的 32-byte CTRL/RESP，不再保留 24-byte 兼容分支。
- [ ] 确认 `target` 分配表。
- [ ] 确认 SDR 侧寄存器地址表，至少包含采样率、RX/TX LO、RX/TX gain、timestamp、RX/TX start/stop。
- [ ] 确认 RX/TX IQ payload 格式：例如 `int16 I + int16 Q`，通道交织顺序和每包采样点数。

验收：

- [ ] HOST、FNIC RTL、SDR PL 三侧都使用同一份常量表。
- [ ] 文档中能明确写出“设置 RX 频率只需要一条 `WRITE_REG`”。

### Phase 1: HOST 到 FNIC 本地控制面

任务：

- [ ] 在 host library 中抽象 `fnic_xdma_ctrl`。
- [ ] 支持 `write_reg64(addr, value)` 和 `read_reg64(addr)`。
- [ ] 支持 RESP 超时、seq 校验、sid 校验、status 错误上报。
- [ ] 写 `fnic_smoke --get-version --write-reg --read-reg --write-reg64 --read-reg64`。

验收：

- [ ] HOST 可以通过 `/dev/xdma0_h2c_0` 发 CTRL。
- [ ] HOST 可以从 `/dev/xdma0_c2h_0` 收到 RESP。
- [ ] `GET_VERSION`、`WRITE_REG`、`READ_REG` 可连续运行 1000 次无 seq 错误。
- [ ] 64-bit 测试值 `0x1122334455667788` 写读一致。

### Phase 2: FNIC 本地协议核心

任务：

- [ ] 把 `ctrl_parser/resp_builder/fnic_ctrl_regs` 整理到正式 `fnic_xdma` 工程。
- [ ] 适配正式 XDMA 256-bit AXIS 宽度；若保留 128-bit 测试工程，需要同源参数化。
- [ ] 增加 FNIC 本地寄存器：版本、build id、rx packet bytes、tx packet bytes、timestamp、counter。
- [ ] 增加错误计数：bad magic、bad length、bad cmd、bad target、resp timeout。

验收：

- [ ] 仿真覆盖 32-byte 单拍和两拍两种 CTRL/RESP。
- [ ] 格式错误命令返回对应 status 或被计数。
- [ ] XDMA 实机 smoke 能通过 Phase 1 的全部测试。

### Phase 3: Aurora 链路 bring-up

任务：

- [ ] 完成 FNIC Aurora IP 和 SDR Aurora IP 的 lane/clock/reset 对接。
- [ ] 增加 Aurora link up、hard error、soft error、channel up 状态寄存器。
- [ ] 实现 Aurora loopback 测试包，不接 ADC/DAC，先验证链路可靠性。
- [ ] 在 HOST 增加 `--aurora-status` 和 `--aurora-loopback` 测试项。

验收：

- [ ] Aurora link up 后状态稳定。
- [ ] loopback 包持续传输 10 分钟无 header 错误、无 seq 跳变。
- [ ] HOST 可读到 Aurora 错误计数器。

### Phase 4: HOST CTRL 透传到 SDR

任务：

- [ ] FNIC 增加 `aurora_cmd_bridge`，转发 `target=SDR_*` 的 CTRL。
- [ ] SDR PL 增加 32-byte CTRL parser 和 32-byte RESP builder。
- [ ] SDR 寄存器支持 `WRITE_REG/READ_REG`，数据宽度为 64 bit。
- [ ] SDR 支持新的 64-bit 逻辑寄存器：
  - `0x0031 CUSTOM_SET_RX_CH1_LO_FREQ_ADDR`
  - `0x0032 CUSTOM_SET_TX_CH1_LO_FREQ_ADDR`
  - `0x0033 CUSTOM_SET_VITA_TIMESTAMP_ADDR`
  - `0x0034 CUSTOM_SET_TX_TIMESTAMP_ADDR`

验收：

- [ ] HOST 发一条 `WRITE_REG target=SDR_RX addr=0x0031 value=rx_lo_hz`，SDR RX LO 生效。
- [ ] HOST 发一条 `WRITE_REG target=SDR_TX addr=0x0032 value=tx_lo_hz`，SDR TX LO 生效。
- [ ] `READ_REG` 能读回 64-bit timestamp。
- [ ] FNIC 透传命令超时时能返回 `TIMEOUT`，并增加 counter。

### Phase 5: SDR RX 到 HOST 数据链路

任务：

- [ ] SDR 把 ADC/PL RX IQ 封装为 Aurora RX stream。
- [ ] FNIC 从 Aurora RX stream 接收 IQ，生成 `0x5503` RX DATA。
- [ ] RX DATA header 填写 `seq/sid/length/timestamp`。
- [ ] HOST RX streamer 按 `length` 和 `packet_stride=align_up(length,4096)` 解析。
- [ ] 增加丢包、乱序、bad header、length mismatch 统计。

验收：

- [ ] 固定测试数据模式下，HOST 可验证 payload 递增或 PRBS 正确。
- [ ] ADC 实数据信号下，HOST 可连续接收并保存 IQ 文件。
- [ ] RX 长时间测试至少 30 分钟无 XDMA 阻塞。
- [ ] 调整 `CUSTOM_SET_RX_MAX_PACKET_BYTES` 后 HOST 和 FPGA 包长一致。

### Phase 6: HOST TX 到 SDR 数据链路

任务：

- [ ] HOST TX streamer 生成 `0x5504` TX DATA。
- [ ] FNIC `xdma_tx_deframer` 解析 TX DATA 并转 Aurora。
- [ ] SDR 接收 TX IQ，送 PL/DAC。
- [ ] 支持立即发送和 timestamp 发送两种模式。
- [ ] 首期若不实现 TX FLOW，至少提供 TX FIFO level 和 underflow/overflow counter。

验收：

- [ ] HOST 发送单音 IQ，SDR DAC 输出可观测到对应频谱。
- [ ] TX seq 错误、length 错误能被计数。
- [ ] TX FIFO underflow/overflow 可读。
- [ ] timestamp 发送模式下，延迟和触发时间符合预期。

### Phase 7: 系统级联调

任务：

- [ ] 串起完整配置流程：reset、get version、set sample rate、set frequency、set gain、set timestamp、start rx/tx。
- [ ] 做 RX-only、TX-only、RX+TX 同时运行测试。
- [ ] 增加异常恢复：Aurora 断链、XDMA read timeout、RESP timeout、SDR busy。
- [ ] 整理 host 使用文档和 bring-up checklist。

验收：

- [ ] 冷启动后 HOST 一条脚本可以完成配置并开始 RX。
- [ ] 修改 RX/TX 频率不需要重启数据链路。
- [ ] RX+TX 同时运行时控制命令仍可正常响应。
- [ ] 所有关键 counter 都能通过 `GET_COUNTER` 或 `READ_REG` 读出。

## 7. 推荐寄存器清单

FNIC 本地寄存器首期建议：

| 地址 | 名称 | 方向 | 说明 |
| --- | --- | --- | --- |
| `0x00010000` | `FNIC_REG_VERSION` | R | 协议/RTL 版本 |
| `0x00010008` | `FNIC_REG_BUILD_ID` | R | build id |
| `0x00010010` | `FNIC_REG_TIMESTAMP` | R/W 64 | FNIC 本地 timestamp |
| `0x00010018` | `FNIC_REG_RX_PACKET_BYTES` | R/W | RX DATA 包长 |
| `0x00010020` | `FNIC_REG_TX_PACKET_BYTES` | R/W | TX DATA 包长 |
| `0x00010028` | `FNIC_REG_STREAM_ENABLE` | R/W | bit0 RX, bit1 TX |
| `0x00020000` | `FNIC_REG_AURORA_STATUS` | R | link/channel/error 状态 |
| `0x00020008` | `FNIC_REG_AURORA_RESET` | W | Aurora reset |
| `0x00030000` | `FNIC_REG_XDMA_STATUS` | R | XDMA stream 状态 |

SDR 侧首期必须支持：

| 地址 | 名称 | 宽度 |
| --- | --- | --- |
| `0x0031` | `CUSTOM_SET_RX_CH1_LO_FREQ_ADDR` | W 64 |
| `0x0032` | `CUSTOM_SET_TX_CH1_LO_FREQ_ADDR` | W 64 |
| `0x0033` | `CUSTOM_SET_VITA_TIMESTAMP_ADDR` | W 64 |
| `0x0034` | `CUSTOM_SET_TX_TIMESTAMP_ADDR` | W 64 |
| `CUSTOM_RB_GET_VITA_TIME_ADDR` | VITA time readback | R 64 |
| `CUSTOM_RB_GET_SAMPLE_CLOCK_RATE_ADDR` | sample rate readback | R 32/64 |

## 8. Host 典型使用流程

```text
open /dev/xdma0
GET_VERSION target=FNIC_GLOBAL
GET_STATUS  target=FNIC_AURORA

WRITE_REG target=SDR_GLOBAL addr=CUSTOM_SET_SAMPLE_RATE_DY value=sample_rate_hz
WRITE_REG target=SDR_RX     addr=CUSTOM_SET_RX_CH1_LO_FREQ_ADDR value=rx_lo_hz
WRITE_REG target=SDR_TX     addr=CUSTOM_SET_TX_CH1_LO_FREQ_ADDR value=tx_lo_hz
WRITE_REG target=SDR_TIME   addr=CUSTOM_SET_VITA_TIMESTAMP_ADDR value=timestamp

WRITE_REG target=FNIC_RX    addr=FNIC_REG_RX_PACKET_BYTES value=packet_bytes
WRITE_REG target=FNIC_GLOBAL addr=FNIC_REG_STREAM_ENABLE value=rx_enable

read RX DATA from /dev/xdma0_c2h_1
write TX DATA to /dev/xdma0_h2c_1 when TX is enabled
```

## 9. 测试矩阵

| 测试 | HOST | FNIC | SDR | 通过条件 |
| --- | --- | --- | --- | --- |
| CTRL local smoke | required | local regs | not used | 1000 次读写无错误 |
| CTRL SDR passthrough | required | Aurora bridge | reg bank | 64-bit 频率一次命令生效 |
| RX test pattern | required | RX framer | test generator | seq 连续，payload 正确 |
| RX ADC data | required | RX framer | ADC path | HOST 保存 IQ 正常 |
| TX loopback | required | TX deframer | loopback | HOST 发包被 SDR 收到 |
| TX DAC output | required | TX deframer | DAC path | 频谱可观测 |
| reset recovery | required | all | all | 断链/复位后可重新初始化 |

## 10. 风险和注意事项

1. XDMA ST C2H 的 host buffer stride 和协议 `length` 不是同一个概念，HOST 必须继续按 4096 对齐 stride。
2. Aurora 和 XDMA 可能处于不同时钟域，所有控制脉冲和数据 FIFO 都需要明确 CDC。
3. CTRL 透传到 SDR 后，RESP 可能变慢，HOST timeout 需要比本地寄存器访问更长。
4. RX/TX 数据流不能阻塞 RESP 通道；控制面和数据面必须保持独立通道或明确仲裁优先级。
5. 64-bit 寄存器读写必须在 RTL 中保持原子语义，不能再让 host 分两次提交频率。
6. 首期 debug counter 要尽早做，否则 Aurora 和 XDMA 同时参与后很难定位问题。

## 11. 首批实现顺序建议

推荐先做这 6 件事：

1. 把 M300 host 控制面整理成 FNIC 通用 `fnic_xdma_ctrl`，补 `write_reg64/read_reg64`。
2. 把 `xdma_c2h_test` 的协议 RTL 迁到正式 `fnic_xdma` 工程，先只跑本地寄存器。
3. 在 FNIC 上验证 32-byte CTRL/RESP 和 64-bit register smoke。
4. 打通 Aurora loopback 和状态寄存器。
5. 实现 CTRL 透传到 SDR，并用一条命令设置 RX/TX 频率。
6. 最后再接高速 RX/TX IQ 数据路径。
