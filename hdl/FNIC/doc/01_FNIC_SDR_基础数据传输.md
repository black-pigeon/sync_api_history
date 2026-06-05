# 01 FNIC-SDR 基础数据传输开发计划

版本：v0.6 draft

本文档描述 FNIC 前传卡开发中的第一段数据面实现：在 FNIC_XDMA 工程中打通 XDMA 和 Aurora 之间的基础高速数据传输。

当前前提：

1. `FNIC_XDMA` 工程已经具备 XDMA 和 Aurora IP。
2. `T510_FNIC` 工程已经具备对端 Aurora 逻辑。
3. FNIC 和 T510 已经通过 Aurora 链路成功 link up。
4. 数据面已经从早期测试源切到 T510 RFDC ADC I/Q packetizer。
5. 控制面已经具备 HOST -> FNIC -> Aurora -> T510 PS mailbox 的基础透传路径。

目标数据路径：

```text
T510_FNIC
  -> Aurora RX DATA 0x5603
  -> FNIC_XDMA
  -> XDMA C2H RX DATA 0x5503
  -> HOST /dev/xdma0_c2h_1

HOST /dev/xdma0_h2c_1
  -> XDMA H2C TX DATA 0x5504
  -> FNIC_XDMA
  -> Aurora TX DATA 0x5604
  -> T510_FNIC
```

## 0. 当前进展快照

更新时间：2026-06-05

当前主线已恢复为片上 BRAM FIFO RX path，不再通过 DDR FIFO。C2H RX FIFO 已加深到 8192 beats，FNIC RX path 根据 BRAM FIFO 写侧水位生成 Aurora flow-control 帧，通知 T510_FNIC 在帧边界 pause/resume RFDC ADC RX IQ 数据流。DDR FIFO 方案已经从 `system_top.v`、`fnic_ctrl_regs`、`fnic_protocol_core_256`、Vivado source list 和 `fnic_xdma_smoke` 状态打印中移除；DDR4 IP/物理端口暂时仍保留在 block design 中，作为后续可选工程清理项。

已验证状态：

- [x] `system_top.v` 固定走 `fnic_aurora_rx_to_xdma_bridge_256` 的 BRAM FIFO RX path。
- [x] `fnic_aurora_flow_ctrl_tx_256` 已接入 Aurora TX，基于 `bram_rx_fifo_wr_occupancy` 和 `rx_packet_bytes` 产生 `0x5605` flow-control 帧。
- [x] T510_FNIC 侧已接收 `0x5605` flow-control 帧，并在 RFDC ADC RX IQ packetizer 帧边界 pause/resume。
- [x] `fnic_ctrl_regs` 只保留当前有效的 global/Aurora/XDMA/FIFO 状态寄存器，DDR FIFO `0x0004_0000..` 状态区已移除。
- [x] `fnic_xdma_smoke` 输出已清理为 Aurora/XDMA/FIFO 状态，不再打印 DDR debug/counter。
- [x] `fnic_xdma_smoke` 已支持 C2H bulk read，`PACKET_BYTES=65536` 时单次 XDMA char read 实际聚合 15 包。
- [x] `PACKET_BYTES=65536`、`reads=200000`、`--bulk-packets 15` 实机测试已达到零丢包、零 overflow、零 seq jump，HOST payload 吞吐约 `30.2..30.4 Gbit/s`。
- [x] 当前 C2H_1 接收路径已达到 PCIe Gen3 x8 + XDMA char userspace read 下可接受的阶段性验收水平。
- [x] H2C_1 最小数据闭环 RTL 已接入：HOST `0x5504` -> FNIC TX bridge -> Aurora `0x5604` -> T510 sink checker。
- [x] `fnic_h2c_tx_smoke` 已新增，默认写 `/dev/xdma0_h2c_1`，用于首轮 H2C_1 上板验证。
- [x] H2C_1 上位机同步 write 已能发送，当前实测吞吐约 `9.8..12.4 Gbit/s`，瓶颈主要在 host 同步写和测试工具填包开销。
- [x] `fnic_h2c_tx_smoke` 已加入 `--bulk-packets` 和 `--start-seq`，payload 改为预填一次、循环只更新 header/timestamp。
- [x] `fnic_xdma_tx_deframer_256` 已放宽对 XDMA `tlast` 的依赖，可按协议 `length` 切分 bulk write 中的多个 `0x5504` 包。
- [x] T510_FNIC Aurora TX 已切到真实 RFDC ADC RX IQ packetizer，发送 `0x5603` RX IQ 数据帧；早期 `rx_test_source` 不再加入默认 T510 工程。
- [x] T510_FNIC Aurora RX 继续接收 `0x5604` 并由 TX sink checker 校验 HOST H2C 数据。
- [x] HOST -> FNIC control -> Aurora `0x5601` -> T510 PS mailbox -> Aurora `0x5602` RESP 基础链路已接入，用于后续 RFDC/LO/NCO 控制。
- [x] HOST `fnic_loopback_smoke` 已新增 `--duplex` 模式，支持 H2C_1 发送和 C2H_1 接收双线程同时运行，但不要求 TX/RX 数据互相回环。
- [x] 全双工压力测试已定位 RX 丢包根因：HOST `lost_packets` 与 FNIC `aurora_drops/aurora_overflows/aurora_seq_jumps` 完全一致，丢包发生在 FNIC Aurora RX FIFO 入口。
- [ ] 当前上板 bitstream 的 RX FIFO 水位仍贴近 `4091`，表现为 4096-depth FIFO；需要确认/重新生成 `fnic_axis_async_fifo_256_ip` 为 8192-depth 后复测。
- [ ] H2C_1 bulk write 模式需要重新生成/烧录 FNIC bitstream 后做 T510 sink checker 实机验证。

当前推荐验证命令：

```bash
./src/example/fnic_xdma_smoke \
  --reads 200000 \
  --packet-bytes 65536 \
  --read-timeout 3 \
  --bandwidth \
  --bulk-packets 15
```

通过标准：

```text
seq_jumps=0
lost_packets=0
rx_bridge_delta: aurora_drops=0 aurora_overflows=0 aurora_seq_jumps=0
bulk_rx: short_reads=0 partial_reads=0
```

## 0.1 当前整体架构

可编辑 draw.io 原图：[`fnic_current_architecture.drawio`](fnic_current_architecture.drawio)

SVG 预览：[`fnic_current_architecture.svg`](fnic_current_architecture.svg)

![FNIC current architecture](fnic_current_architecture.svg)

```mermaid
flowchart LR
  subgraph host[HOST]
    h2c0[/dev/xdma0_h2c_0<br/>CTRL 0x5501]
    c2h0[/dev/xdma0_c2h_0<br/>RESP 0x5502]
    c2h1[/dev/xdma0_c2h_1<br/>RX IQ 0x5503]
    h2c1[/dev/xdma0_h2c_1<br/>TX DATA 0x5504]
  end

  subgraph fnic[FNIC_XDMA FPGA]
    xh2c0[XDMA H2C0<br/>ctrl_* AXIS]
    xc2h0[XDMA C2H0<br/>resp_* AXIS]
    xc2h1[XDMA C2H1<br/>rx_* AXIS]
    xh2c1[XDMA H2C1<br/>tx_* AXIS]
    rxbridge[fnic_aurora_rx_to_xdma_bridge_256<br/>0x5603 -> 0x5503<br/>8192-beat BRAM async FIFO]
    txbridge[fnic_xdma_tx_to_aurora_bridge_256<br/>0x5504 -> 0x5604<br/>H2C deframer + async FIFO]
    proto[fnic_protocol_core_256<br/>ctrl parser / regs / resp<br/>sdr_ctrl_bridge_256]
    flowtx[fnic_aurora_flow_ctrl_tx_256<br/>0x5605 pause/resume]
    arb[fnic_aurora_tx_arbiter_256<br/>CTRL / FLOW / DATA]
    aurora_f[Aurora 64B/66B x4<br/>256-bit streaming]
  end

  subgraph t510[T510_FNIC FPGA / Zynq MPSoC]
    aurora_t[Aurora 64B/66B x4<br/>256-bit streaming]
    rfdc[RFDC ADC I/Q ch0<br/>rfdc_user_clk]
    pkt[t510_fnic_rfdc_iq_packetizer_256<br/>0x5603 RX IQ<br/>PACKET_BYTES=8192]
    mux[t510_fnic_aurora_tx_mux_256<br/>RESP priority<br/>else RX IQ]
    flowrx[t510_fnic_aurora_flow_ctrl_rx_256<br/>0x5605 frame-boundary pause]
    sink[t510_fnic_aurora_tx_sink_checker_256<br/>checks 0x5604]
    tctrl[ctrl_parser / resp_builder<br/>async FIFO CDC]
    ps[PS mailbox app_rfdc<br/>RFDC control]
  end

  h2c0 --> xh2c0 --> proto
  proto --> xc2h0 --> c2h0
  rxbridge --> xc2h1 --> c2h1
  h2c1 --> xh2c1 --> txbridge
  txbridge -- 0x5604 DATA --> arb
  flowtx -- 0x5605 FLOW --> arb
  proto -- 0x5601 CTRL --> arb
  arb --> aurora_f
  aurora_f <-- QSFP Aurora lanes --> aurora_t
  aurora_t -- 0x5603 --> rxbridge
  rfdc --> pkt --> mux --> aurora_t
  aurora_t -- 0x5605 --> flowrx --> pkt
  aurora_t -- 0x5604 --> sink
  aurora_t -- 0x5601/0x5602 --> tctrl --> ps --> rfdc
```

架构要点：

1. XDMA 通道固定拆分为：H2C0 控制、C2H0 响应、C2H1 RX IQ、H2C1 HOST TX 数据。
2. T510 到 HOST 的正式 RX 路径是 RFDC ADC I/Q -> `t510_fnic_rfdc_iq_packetizer_256` -> Aurora `0x5603` -> FNIC `fnic_aurora_rx_to_xdma_bridge_256` -> XDMA C2H1 `0x5503`。
3. HOST 到 T510 的 TX 验证路径是 XDMA H2C1 `0x5504` -> `fnic_xdma_tx_to_aurora_bridge_256` -> Aurora `0x5604` -> T510 `tx_sink_checker`。
4. 控制面由 HOST XDMA H2C0 进入 `fnic_protocol_core_256`，本地命令由 `fnic_ctrl_regs` 处理，SDR/T510 目标命令经 `fnic_sdr_ctrl_bridge_256` 打包成 Aurora `0x5601`，T510 PS mailbox 执行后返回 `0x5602`，再经 XDMA C2H0 返回 HOST。
5. FNIC 根据 RX FIFO 水位产生 Aurora `0x5605` flow-control，T510 在 packetizer 帧边界暂停或恢复发送，避免 Aurora RX 无 `tready` 时持续灌入。
6. T510 的 Aurora TX mux 当前只有 RESP 与 RX IQ 两类输入，RESP 优先；早期 RX test source 已从默认数据面移除。

## 1. 阶段目标

本阶段完成以下能力：

1. FNIC 能把 T510 通过 Aurora 发来的数据帧转成 XDMA RX DATA 包，送到 HOST。
2. FNIC 能把 HOST 通过 XDMA TX 通道发来的数据包转成 Aurora 数据帧，送到 T510。
3. 两个方向都支持 256-bit AXI-Stream 数据宽度。
4. 两个方向都支持跨时钟域 FIFO。
5. 两个方向都提供基础 counter，方便判断 frame、error、overflow、backpressure。
6. RX 和 TX 可以先分别跑通，再做全双工同时运行。

本阶段当前不做：

1. 不实现复杂 credit-based flow control。当前只实现基于 FNIC RX FIFO 水位的 Aurora pause/resume 流控帧。
2. 不实现 timed TX 播放。
3. 不做多 SDR、多 link 调度。
4. 不做 DAC 播放数据面闭环；HOST H2C 方向当前由 T510 sink checker 验证。

已经接入的控制能力：

1. HOST CTRL 到 T510 PS mailbox 的基础透传路径已经接入。
2. T510 PS 程序可基于 mailbox 执行 RFDC/LO/NCO 等控制命令。
3. 控制响应通过 Aurora `0x5602` 返回 FNIC，再进入 XDMA CTRL RESP。

## 2. 当前 FNIC_XDMA 状态

当前 `system_top.v` 中已有基础信号：

| 接口 | 当前状态 | 本阶段处理 |
| --- | --- | --- |
| `aurora_rx_tdata/tvalid` | 已从 Aurora IP 引出，RX bridge 已接入 | 接入 `aurora_rx_deframer` |
| `aurora_tx_tdata/tvalid/tready` | 已由 `fnic_aurora_tx_arbiter_256` 驱动 | 仲裁 `0x5605` flow-control 帧和 H2C_1 `0x5604` DATA 帧 |
| `h2c_tx_tdata/tkeep/tlast/tvalid/tready` | 已从 XDMA TX 通道引出并接入 TX bridge | `tready` 由 `fnic_xdma_tx_deframer_256`/TX FIFO 链路控制 |
| `c2h_rx_tdata/tkeep/tlast/tvalid/tready` | 已切到 Aurora RX 数据桥 | 后续补齐更完整的 reset / backpressure 策略 |
| `bus_clk` | XDMA AXIS 时钟 | XDMA 侧逻辑使用 |
| `aurora_user_clk` | Aurora 用户时钟 | Aurora 侧逻辑使用 |

当前 Aurora TX 由 `fnic_aurora_tx_arbiter_256` 统一驱动。仲裁器在无数据帧活动时优先发送 `0x5605` pause/resume 流控帧；一旦开始发送 H2C_1 `0x5604` DATA 帧，则保持帧级非抢占，避免 flow-control 帧插入数据帧中间。当前测试生成器 `fnic_rx_framer_256` 可保留为 debug/test mode，但正式 RX 数据路径由 Aurora RX 数据驱动。

## 3. 固定协议

本阶段主要使用数据帧，并新增一个轻量流控帧：

| `magic_type` | 名称 | 方向 |
| --- | --- | --- |
| `0x5603` | `AURORA_RX_DATA` | T510 -> FNIC |
| `0x5604` | `AURORA_TX_DATA` | FNIC -> T510 |
| `0x5605` | `AURORA_FLOW_CTRL` | FNIC -> T510 |
| `0x5503` | `XDMA_RX_DATA` | FNIC -> HOST |
| `0x5504` | `XDMA_TX_DATA` | HOST -> FNIC |

RX/TX DATA 使用 16-byte data prefix。前 8 bytes 是公共 header，后 8 bytes 是 timestamp，`0x10` 开始就是 IQ payload 或测试 payload：

```text
0x00  magic_type[15:0], seq[15:0], sid[7:0], length[23:0]
0x08  timestamp[63:0]
0x10  IQ payload or test payload byte 0
...
```

本阶段约束：

1. `length` 包含 16-byte data prefix。
2. `length` 必须大于等于 16。
3. 首期建议 `length` 为 32-byte 对齐，方便 Aurora Streaming 和 XDMA 256-bit AXIS 每帧整拍传输。
4. 一帧 Aurora DATA 对应一帧 XDMA DATA。
5. FNIC 转发时保留 `seq/sid/timestamp/length`。
6. FNIC 只转换 `magic_type`：
   - `0x5603 -> 0x5503`
   - `0x5504 -> 0x5604`
7. payload 不改写。

`0x5605` flow-control 帧用于当前 RX path 的发送端限速。FNIC 根据 RX FIFO 水位周期性发送 pause/resume 状态，T510_FNIC 收到后在帧边界暂停或恢复 `0x5603` 数据源。该机制不是 credit-based，不保证逐 beat 反压，只用于避免 Aurora RX 无 `tready` 时持续灌入导致 FNIC FIFO 溢出。

## 4. 顶层数据路径

### 4.1 T510 到 HOST

```text
aurora_user_clk domain

aurora_rx_tdata[0:255]
aurora_rx_tvalid
  -> fnic_aurora_rx_deframer_256
  -> rx_async_fifo

bus_clk domain

rx_async_fifo
  -> fnic_xdma_rx_framer_256
  -> c2h_rx_tdata[255:0]
  -> c2h_rx_tkeep[31:0]
  -> c2h_rx_tlast
  -> c2h_rx_tvalid/tready
```

说明：

1. Aurora RX Streaming 接口没有 `tready`，下游必须能连续接收。
2. `aurora_rx_deframer` 在 `aurora_user_clk` 域解析 `0x5603`。
3. FIFO 写满时，首期可以丢弃整帧，并增加 overflow/drop counter。
4. XDMA C2H 侧必须完整遵守 AXI-Stream 反压。
5. 当前通过 `0x5605` flow-control 帧让 T510 侧在 FIFO 接近满之前暂停发送，降低整帧丢弃概率。

### 4.2 HOST 到 T510

```text
bus_clk domain

h2c_tx_tdata[255:0]
h2c_tx_tkeep[31:0]
h2c_tx_tlast
h2c_tx_tvalid/tready
  -> fnic_xdma_tx_deframer_256
  -> tx_async_fifo

aurora_user_clk domain

tx_async_fifo
  -> fnic_aurora_tx_framer_256
  -> aurora_tx_tdata[0:255]
  -> aurora_tx_tvalid/tready
```

说明：

1. `h2c_tx_tready` 不能固定为 1，必须由 TX deframer/FIFO 状态控制。
2. `xdma_tx_deframer` 检查 `0x5504` header、`length`、`tkeep` 和 `tlast`。
3. `aurora_tx_framer` 只在 `channel_up=1` 且 `aurora_tx_tready=1` 时发送。
4. 如果 Aurora TX 长时间 backpressure，TX FIFO almost full 后应反压 XDMA H2C。

### 4.3 FNIC 到 T510 流控

```text
aurora_user_clk domain

BRAM RX FIFO write level
  -> fnic_aurora_flow_ctrl_tx_256
  -> Aurora TX FLOW CTRL 0x5605
  -> T510_FNIC flow_ctrl_rx
  -> T510 RFDC RX IQ packetizer frame-boundary pause/resume
```

策略：

1. FNIC 使用 BRAM RX FIFO 写侧水位判断是否需要 pause。
2. pause 高水位会随 `rx_packet_bytes` 动态收紧，避免大包场景下“收到 pause 时已经放不下一整帧”。
3. resume 低水位低于 pause 高水位，形成滞回，避免频繁抖动。
4. T510 侧只在帧边界响应该 pause，避免截断正在发送的 `0x5603` 帧。

## 5. RTL 模块拆分

### 5.1 `fnic_aurora_rx_deframer_256`

时钟域：`aurora_user_clk`

输入：

```verilog
input  wire        clk
input  wire        rst
input  wire [0:255] s_axis_tdata
input  wire        s_axis_tvalid
```

输出到 FIFO 写侧：

```verilog
output wire [255:0] fifo_wdata
output wire         fifo_wvalid
input  wire         fifo_wready
```

职责：

1. 接收 Aurora RX beat。
2. 在帧头 beat 检查 `magic_type == 16'h5603`。
3. 解析 `seq/sid/length/timestamp`。
4. 根据 `length` 计算本帧 beat 数。
5. 把首拍中的 `magic_type` 改成 `0x5503` 后写入 FIFO。
6. payload beat 原样写入 FIFO。
7. 检测 bad magic、bad length、short frame、FIFO overflow。

### 5.2 `fnic_xdma_rx_framer_256`

时钟域：`bus_clk`

输入来自 FIFO 读侧：

```verilog
input  wire [255:0] fifo_rdata
input  wire         fifo_rvalid
output wire         fifo_rready
```

输出到 XDMA C2H：

```verilog
output wire [255:0] m_axis_tdata
output wire [31:0]  m_axis_tkeep
output wire         m_axis_tlast
output wire         m_axis_tvalid
input  wire         m_axis_tready
```

职责：

1. 根据第一拍 data prefix 中的 `length` 计算 beat 数。
2. 生成 XDMA C2H AXIS。
3. 最后一拍拉高 `tlast`。
4. 本阶段 `length` 32-byte 对齐，所以 `tkeep` 全 1。
5. `m_axis_tready=0` 时保持 `tdata/tkeep/tlast/tvalid` 稳定。

### 5.3 `fnic_xdma_tx_deframer_256`

时钟域：`bus_clk`

输入来自 XDMA H2C：

```verilog
input  wire [255:0] s_axis_tdata
input  wire [31:0]  s_axis_tkeep
input  wire         s_axis_tlast
input  wire         s_axis_tvalid
output wire         s_axis_tready
```

输出到 FIFO 写侧：

```verilog
output wire [255:0] fifo_wdata
output wire         fifo_wvalid
input  wire         fifo_wready
```

职责：

1. 检查第一拍 `magic_type == 16'h5504`。
2. 检查 `length >= 16` 且首期 32-byte 对齐。
3. 检查最后一拍出现 `tlast`。
4. 检查本阶段所有有效拍 `tkeep == 32'hffff_ffff`。
5. 把首拍中的 `magic_type` 改成 `0x5604` 后写入 FIFO。
6. payload beat 原样写入 FIFO。
7. FIFO almost full 时拉低 `s_axis_tready`。

### 5.4 `fnic_aurora_tx_framer_256`

时钟域：`aurora_user_clk`

输入来自 FIFO 读侧：

```verilog
input  wire [255:0] fifo_rdata
input  wire         fifo_rvalid
output wire         fifo_rready
```

输出到 Aurora TX：

```verilog
output wire [0:255] m_axis_tdata
output wire         m_axis_tvalid
input  wire         m_axis_tready
input  wire         aurora_channel_up
```

职责：

1. 从 FIFO 读取已转换成 `0x5604` 的帧。
2. 仅在 `aurora_channel_up=1` 时发送。
3. 遵守 `m_axis_tready` 反压。
4. 链路断开时停止发送，并可选择丢弃残帧。

### 5.5 `fnic_aurora_flow_ctrl_tx_256`

时钟域：`aurora_user_clk`

职责：

1. 根据 RX FIFO write level 生成 pause/resume 状态。
2. 按固定周期发送 `0x5605` flow-control 帧。
3. 根据 `packet_bytes` 计算本轮 packet beats，动态限制 pause high watermark。
4. 输出 `flow_pause` 和 `flow_frame_count`，供 ILA 观测。

当前参数：

```verilog
PAUSE_HIGH_WATERMARK = 3072
RESUME_LOW_WATERMARK = 1024
PERIOD_CYCLES        = 1024
FIFO_DEPTH_BEATS     = 8192
FIFO_GUARD_BEATS     = 16
PAUSE_MARGIN_BEATS   = 512
```

当前实机工程已将 C2H RX FIFO 加深到 8192 beats，对应参数：

```verilog
FIFO_ADDR_WIDTH      = 13
FIFO_DEPTH_BEATS     = 8192
```

64 KiB 包长下，8192 beats 约等于 256 KiB，可吸收约 4 个完整包的短时 host/XDMA 反压；原 4096 beats 约 128 KiB，只能吸收约 2 个完整包，实机高负载下曾出现偶发 1 包 overflow。

### 5.6 `fnic_axis_async_fifo_256`

建议优先使用 Vivado FIFO Generator 或 AXIS Data FIFO IP，配置为：

| 项目 | 建议 |
| --- | --- |
| 数据宽度 | 256 bit |
| 时钟 | independent clock |
| 深度 | RX 当前 8192 beats；TX 首期建议 4096 到 8192 beats |
| almost full | 需要 |
| data count | 建议导出 |

如果用自写 FIFO，必须谨慎处理 Gray code 指针和跨域同步，不建议本阶段手写。

## 6. Counter 和状态寄存器

本阶段至少需要以下 counter：

| Counter | 说明 |
| --- | --- |
| `aurora_rx_frame_cnt` | 收到合法 `0x5603` 帧数 |
| `aurora_rx_bad_magic_cnt` | Aurora RX magic 错误 |
| `aurora_rx_bad_length_cnt` | Aurora RX length 错误 |
| `aurora_rx_fifo_overflow_cnt` | Aurora RX 到 XDMA FIFO 溢出 |
| `aurora_rx_drop_frame_cnt` | 因错误或 FIFO 满丢弃帧 |
| `aurora_flow_frame_cnt` | FNIC 发出的 `0x5605` flow-control 帧数 |
| `xdma_rx_frame_cnt` | 送到 HOST 的 `0x5503` 帧数 |
| `xdma_rx_backpressure_cnt` | C2H `tvalid=1 && tready=0` 周期数 |
| `xdma_tx_frame_cnt` | HOST 输入合法 `0x5504` 帧数 |
| `xdma_tx_bad_magic_cnt` | XDMA TX magic 错误 |
| `xdma_tx_bad_length_cnt` | XDMA TX length 错误 |
| `xdma_tx_short_frame_cnt` | `tlast` 早到或晚到 |
| `xdma_tx_fifo_overflow_cnt` | XDMA TX 到 Aurora FIFO 溢出 |
| `aurora_tx_frame_cnt` | 发到 T510 的 `0x5604` 帧数 |
| `aurora_tx_backpressure_cnt` | Aurora TX `tvalid=1 && tready=0` 周期数 |

建议把 counter 挂到 FNIC 本地寄存器区：

```text
0x0003_0000..0x0003_0fff  XDMA RX/TX 数据桥状态
0x0002_0000..0x0002_0fff  Aurora link 和 Aurora 数据桥状态
```

首期如果寄存器映射还没完全整理，可以先接入 ILA，同时在 RTL 中保留 counter 输出端口，后续统一接入 `fnic_ctrl_regs`。

## 7. 实现顺序

### Step 1: 固定双方测试帧

任务：

- [x] 在 T510_FNIC 侧生成 `0x5603` 测试帧。
- [x] payload 使用递增计数或 PRBS。
- [x] 固定 `length`，建议先用 `16 + 1024` bytes；若希望 payload 为 1024 bytes，可用 `length=1040`。
- [x] FNIC 和 T510 使用相同 endian 和 header bit 定义。

验收：

- [x] ILA 能看到 FNIC `aurora_rx_tvalid` 和 `0x5603` header。
- [x] `seq` 连续递增。

实测记录：

- T510_FNIC Aurora `channel_up=1`，`lane_up=4'hf`，`hard_err=0`，`soft_err=0`。
- T510_FNIC `tx_test_packet_seq/count/beat_count` 持续递增，说明 `0x5603` 测试帧已在 Aurora TX 侧发送。
- FNIC_XDMA Aurora `channel_up=1`，`lane_up=4'hf`，`hard_err=0`，`soft_err=0`。
- FNIC_XDMA ILA 捕获 `aurora_rx_last_header=0x5603ab2500000410`，其中 `magic=0x5603`，`seq=0xab25`，`sid=0`，`length=0x410=1040`。
- FNIC_XDMA `bad_magic/bad_length/seq_jump` 计数为 0，`aurora_rx_frame_good=1`。
- 当前 T510 bring-up 流已切到 `PACKET_BYTES=16384`、`PACKET_GAP_CYCLES=4096`，HOST 侧 `fnic_xdma_smoke --reads 100000 --bandwidth` 实测约 `4.51 Gbit/s`，存在少量 `seq_jump`，说明链路已通但开始进入吞吐边界。

注意：`length=1040` 时总帧长不是 32-byte 整数倍，XDMA C2H 输出最后一拍应使用 `tkeep=32'h0000ffff`。如果希望最后一拍 `tkeep=32'hffffffff`，需要把 `length` 设为 1024、1056、4096 等 32-byte 对齐值；对应 payload 会变为 `length - 16` bytes。

### Step 2: 实现 Aurora RX 到 XDMA C2H

任务：

- [x] 新增 `fnic_aurora_rx_deframer_256`。
- [x] 新增 RX async FIFO。
- [x] 新增或改造 `fnic_xdma_rx_framer_256`。
- [x] 在 `system_top.v` 中把 `c2h_rx_*` 从测试生成器切换到 Aurora RX bridge。
- [ ] 保留测试生成器可选开关，方便回退。

开发约束：

- 本步先只生成 RTL 文件和仿真文件，不直接改动 FNIC_XDMA 顶层或 Vivado 工程。
- FIFO/RAM 这类常用模块优先参考 `/home/wcc/vm_box/xilinx_image_builder/hdl/t510_ai/lib` 中已有的 AXIS FIFO、RAM、同步器封装。
- 不为每个 FIFO 单独重新生成 Vivado IP。若后续需要使用 Xilinx FIFO Generator 或 `t510_ai` 已缓存的 FIFO IP，应通过统一 wrapper 接入。
- 首版 bridge 采用 source wrapper 形式，方便后续在内部实现之间切换：仿真/bring-up 可用内建 async FIFO；正式工程可切换到 `t510_ai/lib/fifo/axi_fifo_2clk.v` 或 XPM FIFO。

验收：

- [ ] HOST 从 `/dev/xdma0_c2h_1` 收到 `0x5503`。
- [ ] HOST 校验 `length/seq/sid/timestamp` 正确。
- [ ] HOST 校验 payload 递增或 PRBS 正确。

当前状态：

- [x] `0x5603 -> 0x5503` bridge 已打通。
- [x] 64-bit header / length / seq / sid 解析已稳定。
- [x] 基础仿真和 xsim 已通过。
- [x] `fnic_xdma_smoke` 能稳定收到 RX 数据包。
- [x] RX async FIFO 已从 1024 beats 调整到 4096 beats，并在高负载阶段继续加深到 8192 beats；FIFO Generator IP、stub、DCP 和 wrapper 参数已对齐。
- [x] RX bridge 关键 counter 已接入 FNIC CTRL 读回路径，HOST `fnic_xdma_smoke --bandwidth` 会打印 `aurora_frames/drops/overflows/seq_jumps/fifo_wr/fifo_rd/xdma_backpressure`。
- [x] 2026-05-21 已通过 iverilog 基础仿真、4096-beat FIFO stress 仿真、xsim FIFO Generator 模型仿真和 Vivado RTL 展开检查。
- [x] 2026-05-25 已恢复到 BRAM FIFO 主路径，DDR FIFO path 和 DDR 状态寄存器已从主工程清理。
- [x] 2026-05-25 已接入 Aurora `0x5605` flow-control 帧，对 T510_FNIC 发送端做帧边界 pause/resume。
- [x] 2026-05-25 高负载实机复测：`--reads 200000 --packet-bytes 65536 --read-timeout 3 --bandwidth --bulk-packets 15`，`seq_jumps=0/lost_packets=0/aurora_drops=0/aurora_overflows=0/aurora_seq_jumps=0`，payload 吞吐约 `30.2..30.4 Gbit/s`。

2026-05-21 RTL 调整记录：

- `fnic_aurora_rx_to_xdma_bridge_256` 的 RX FIFO 深度改为 4096 beats，整帧接收预留 guard 改为 16 beats。
- FIFO 空间不足导致的整帧丢弃现在同时计入 `drop_frame_count` 和 `overflow_count`，便于区分高负载下的真实接收压力。
- `fnic_ctrl_regs` 新增以下状态读回：
  - `0x0002_0000` Aurora status。
  - `0x0002_0010` Aurora RX frame count。
  - `0x0002_0018` Aurora RX drop count。
  - `0x0002_0020` Aurora RX overflow count。
  - `0x0002_0028` Aurora RX seq jump count。
  - `0x0002_0030` RX FIFO write/read level。
  - `0x0003_0000` XDMA status。
  - `0x0003_0010` XDMA RX frame count。
  - `0x0003_0018` XDMA RX backpressure count。

2026-05-25 RTL 调整记录：

- `system_top.v` 移除 `RX_USE_DDR_FIFO` 参数和 DDR FIFO bridge 实例，C2H RX 固定接 BRAM FIFO path。
- DDR AXI master 侧在当前 BD 中保持 idle：`AWVALID/WVALID/ARVALID=0`，`BREADY/RREADY=1`。
- `fnic_protocol_core_256` 和 `fnic_ctrl_regs` 移除 DDR FIFO 状态输入。
- `fnic_ctrl_regs` 不再响应 DDR FIFO `0x0004_0000..0x0004_0fff` 状态寄存器。
- `fnic_xdma_smoke` 不再读取/打印 DDR 状态；bridge empty 判断改为 `fifo_wr == fifo_rd`。
- Vivado source list 移除 DDR FIFO 相关 RTL：`fnic_ddr_axis_fifo_256.v`、`fnic_evt_axis_fifo_256.v`、`fnic_evt_deepfifo_256.v`、`fnic_rx_ddr_deep_fifo_bridge_256.v`。

2026-05-25 C2H 高速收包优化记录：

- `fnic_xdma_smoke` 增加 `--bulk-packets` bulk RX 模式，绕过每包一次 `get_recv_buff()` 的高频 syscall/包装开销。
- 64 KiB 包长下，XDMA char 单次读最大约 `255 * 4096` bytes，因此 `--bulk-packets 64` 会被钳位为实际 `15` 包。
- C2H RX FIFO 从 4096 beats 加深到 8192 beats，并同步更新 `fnic_aurora_flow_ctrl_tx_256.FIFO_DEPTH_BEATS=8192`。
- 注意：全双工复测中 `fifo_wr/fifo_rd` 仍贴近 `4091`，说明当前运行 bitstream 或旧工程脚本中 FIFO Generator IP 仍可能是 4096-depth。已将旧 `create_fnic_xdma_2019_1.tcl` 同步修正为 `Input_Depth/Output_Depth=8192`、data count width `13`，后续需要重新生成 IP/bitstream 后确认水位可到 8191。
- 实机连续复测：
  ```text
  reads=200000 packet_bytes=65536 bulk_packets=15
  bulk_rx: reads=13334 short_reads=0 partial_reads=0
  seq_jumps=0 lost_packets=0
  aurora_drops=0 aurora_overflows=0 aurora_seq_jumps=0
  bandwidth ~= 30.2..30.4 Gbit/s
  ```
- `xdma_backpressure` 在高吞吐下持续增长是正常现象；只要 FIFO 不 overflow 且 seq 连续，说明 FIFO 正在吸收 C2H 反压。

建议下一轮实机复测命令：

```bash
./src/example/fnic_xdma_smoke --reads 200000 --packet-bytes 65536 --read-timeout 3 --bandwidth
```

当前推荐使用 bulk RX：

```bash
./src/example/fnic_xdma_smoke --reads 200000 --packet-bytes 65536 --read-timeout 3 --bandwidth --bulk-packets 15
```

观察目标：

- HOST `seq_jumps/lost_packets` 是否降为 0。
- `rx_bridge_end` 中 `aurora_overflows/aurora_drops/aurora_seq_jumps` 是否保持 0。
- `fifo_wr/fifo_rd` 是否长期贴近 8192；若贴近满水位，说明 HOST C2H 或 XDMA 侧仍是瓶颈。
- `xdma_backpressure` 是否持续增长；若增长明显，需要继续调 T510 `PACKET_GAP_CYCLES` 或 host read 策略。

### Step 3: 实现 XDMA H2C 到 Aurora TX

任务：

- [x] 新增 `fnic_xdma_tx_deframer_256`。
- [x] 新增 TX async FIFO wrapper。
- [x] 新增 `fnic_aurora_tx_framer_256`。
- [x] 在 `system_top.v` 中加入 Aurora TX 仲裁：`0x5605` flow-control 帧和 H2C_1 `0x5604` DATA 帧共享 Aurora TX。
- [x] `h2c_tx_tready` 改为由 TX deframer/FIFO 链路控制。
- [x] HOST 侧新增 H2C_1 TX generator，直接写 `/dev/xdma0_h2c_1`。
- [x] T510_FNIC 侧新增 `0x5604` sink checker，统计 frame/seq/payload/error。

验收：

- [ ] HOST 向 `/dev/xdma0_h2c_1` 写 `0x5504`。
- [ ] T510 收到 `0x5604`。
- [ ] T510 校验 payload 正确。
- [ ] `aurora_tx_tready` 拉低时 FNIC 不丢数据。

首期建议采用最小可跑通路径：

```text
HOST /dev/xdma0_h2c_1
  -> XDMA H2C 0x5504
  -> fnic_xdma_tx_deframer_256
  -> TX async FIFO
  -> fnic_aurora_tx_framer_256
  -> Aurora TX 0x5604
  -> T510_FNIC sink checker
```

实现注意：

1. `h2c_tx_tready` 已不再固定为 1，由 TX deframer/FIFO 链路向 XDMA H2C 反压。
2. `aurora_tx_tdata/tvalid` 已由小型 AXIS arbiter 驱动，同时接收 flow-control 帧和 TX DATA 帧。
3. 仲裁采用帧级非抢占策略：空闲时 `0x5605` flow-control 优先；若 `0x5604` DATA 帧已经开始发送，则不会在帧中插入 flow-control。
4. 首期 TX 包长建议使用 32-byte 对齐值，例如 `4096/16384/65536`，保持 `tkeep=32'hffff_ffff`，降低边界复杂度。
5. T510 sink checker 先只做 magic/length/seq/payload 递增检查，通过 ILA 观察 counter；后续再接入 T510 本地状态寄存器。

### Step 4: 加 counter 和读回路径

任务：

- [ ] 给 RX/TX bridge 增加 frame/error/backpressure counter。
- [ ] 把关键状态接到 `fnic_ctrl_regs`。
- [ ] HOST 增加读 counter 的 smoke 命令。

验收：

- [ ] 正常跑流时 frame counter 递增。
- [ ] 注入 bad magic 时 bad magic counter 递增。
- [ ] 拉低 HOST C2H read 速率时 backpressure counter 递增。

### Step 5: 双向同时运行

任务：

- [ ] 同时开启 T510 -> HOST RX 数据流和 HOST -> T510 TX 数据流。
- [ ] 分别统计两个方向的 seq 和 payload error。
- [ ] 记录 FIFO level 峰值。
- [ ] 调整 FIFO 深度和包长。

验收：

- [ ] RX 和 TX 同时运行 10 分钟无错误。
- [ ] Aurora `channel_up` 不掉。
- [ ] `hard_err/soft_err` 不增加。
- [ ] XDMA 不发生卡死或 host read/write timeout。

## 8. HOST 测试程序需求

本阶段 HOST 至少需要两个测试工具或两个模式：

### 8.1 RX 接收测试

功能：

```text
read /dev/xdma0_c2h_1
parse 0x5503 header
check length
check seq
check sid
check payload pattern
print throughput and error counter
```

注意：

1. XDMA ST C2H host buffer stride 仍按 4096 对齐处理。
2. 协议 `length` 不是 host buffer stride。
3. 每包有效长度由 header `length` 决定。

### 8.2 TX 发送测试

功能：

```text
build 0x5504 packet
fill seq/sid/length/timestamp
fill incrementing or PRBS payload
write /dev/xdma0_h2c_1
print throughput
```

首期 TX 包建议：

```text
length = 4096, 16384, 65536
payload_bytes = length - 16
```

先小包验证正确性，再逐步增大包长和发送速率。

HOST 工具建议：

1. 已新增 `fnic_h2c_tx_smoke`，避免复用当前用于控制面 probe 的 `fnic_h2c_write_probe`。
2. 参数支持 `--packets N`、`--packet-bytes N`、`--bulk-packets N`、`--start-seq N`、`--sid N`、`--bandwidth`、`--gap-us N`。
3. 默认写 `/dev/xdma0_h2c_1`，包头使用 `M300_MAGIC_TX = 0x5504`。
4. payload 使用递增 32-bit word pattern，便于 T510 sink checker 做轻量校验。
5. payload 在发送前预填，循环发送时只更新每个包的 16-byte header/timestamp，避免把 CPU 填包带宽算进 DMA 传输瓶颈。
6. `--bulk-packets > 1` 会把多个协议包合并到一次 `write()` 中，减少 syscall 和 XDMA char 同步提交开销；该模式要求 FNIC bitstream 包含按 `length` 切分 H2C 协议包的新 deframer。

## 9. T510_FNIC 对端需求

本阶段 T510 侧至少需要：

1. Aurora link 状态稳定。
2. 能把 RFDC ADC I/Q 打包成 `0x5603` RX IQ 数据帧并发送到 FNIC。
3. 能接收 `0x5604` HOST TX 数据帧。
4. 能检查 magic、length、seq、payload。
5. 能接收 `0x5605` flow-control，并在 packetizer 帧边界 pause/resume。
6. 能通过 Aurora `0x5601/0x5602` 接入 PS mailbox，服务后续 RFDC 控制。
7. 能把错误计数接到 ILA 或 T510 本地状态寄存器。

T510 侧当前默认模块：

| 模块 | 说明 |
| --- | --- |
| `t510_fnic_rfdc_iq_packetizer_256` | 接收 RFDC ADC I/Q，生成 `0x5603` RX IQ 数据帧 |
| `t510_fnic_aurora_tx_mux_256` | RESP 优先，否则转发 RX IQ 到 Aurora TX |
| `t510_fnic_aurora_flow_ctrl_rx_256` | 接收 `0x5605`，控制 packetizer 帧边界 pause/resume |
| `t510_fnic_aurora_tx_sink_checker_256` | 接收 `0x5604` 并检查 HOST H2C payload |
| `t510_fnic_aurora_ctrl_parser_256` / `resp_builder` | 处理 Aurora CTRL/RESP 与 PS mailbox 的桥接 |

早期 `t510_fnic_aurora_rx_test_source_256` 仍可供仿真和历史 bring-up 复用，但不再加入默认 T510 Aurora 工程数据面。

## 10. 仿真计划

建议先做模块级仿真，再做顶层联调：

| Testbench | 覆盖内容 |
| --- | --- |
| `tb_fnic_aurora_rx_deframer_256` | `0x5603` 解析、magic 转换、length 检查、丢帧 |
| `tb_fnic_xdma_rx_framer_256` | FIFO 到 XDMA C2H，`tlast/tkeep/tready` |
| `tb_fnic_xdma_tx_deframer_256` | `0x5504` 解析、`tlast/tkeep` 错误检测 |
| `tb_fnic_aurora_tx_framer_256` | FIFO 到 Aurora TX，`tready/channel_up` |
| `tb_fnic_data_bridge_loop` | `0x5504 -> 0x5604` 和 `0x5603 -> 0x5503` 端到端 |

必须覆盖的异常：

1. bad magic。
2. bad length。
3. `tlast` 早到。
4. `tlast` 晚到。
5. FIFO full。
6. XDMA C2H backpressure。
7. Aurora TX backpressure。
8. Aurora channel down。

## 11. 实机验收标准

### 11.1 单向 RX

- [x] FNIC Aurora `channel_up=1`。
- [x] T510 发送 `0x5603`。
- [x] HOST 收到 `0x5503`。
- [x] 2026-05-25 `PACKET_BYTES=65536`、`reads=200000`、bulk RX 实测 `seq` 连续。
- [ ] payload 校验 10 分钟无错误。
- [x] `aurora_rx_bad_magic_cnt=0`。
- [x] `aurora_rx_bad_length_cnt=0`。
- [x] 2026-05-25 流控启用后 `aurora_rx_fifo_overflow_cnt=0`。
- [x] 2026-05-25 C2H RX FIFO 加深到 8192 beats 后，`30.2..30.4 Gbit/s` 连续复测无丢包。

### 11.2 单向 TX

- [x] HOST H2C_1 发送工具已能生成 `0x5504`。
- [x] HOST 能向 `/dev/xdma0_h2c_1` 连续同步写入 H2C 数据。
- [x] 初版单线程同步 write 实测吞吐约 `9.8..12.4 Gbit/s`。
- [ ] `--bulk-packets` 优化后的实机吞吐待复测。
- [ ] T510 实机收到 `0x5604`。
- [ ] `seq` 连续。
- [ ] payload 校验 10 分钟无错误。
- [ ] `xdma_tx_bad_magic_cnt=0`。
- [ ] `xdma_tx_bad_length_cnt=0`。
- [ ] `xdma_tx_short_frame_cnt=0`。
- [ ] `xdma_tx_fifo_overflow_cnt=0`。

### 11.3 双向

- [ ] RX 和 TX 同时运行 10 分钟。
- [ ] 两个方向 seq 都连续。
- [ ] 两个方向 payload 都正确。
- [ ] Aurora 不掉链。
- [ ] XDMA host 侧没有 read/write timeout。
- [ ] 所有 error counter 保持 0。

### 11.4 压力测试

- [ ] payload bytes 从 1024 增加到 4096。
- [ ] payload bytes 从 4096 增加到 8192。
- [ ] payload bytes 从 8192 增加到 16384。
- [ ] 记录每档 throughput、FIFO level、backpressure counter。

## 12. 风险和处理策略

| 风险 | 影响 | 策略 |
| --- | --- | --- |
| Aurora RX 无 `tready` | FNIC 接不住时会丢数据 | Aurora RX 后第一时间进 FIFO，FIFO 满则整帧丢弃并计数 |
| XDMA C2H backpressure | HOST 读慢会卡住 RX 输出 | FIFO 吸收短时抖动，counter 暴露 backpressure；当前用 `0x5605` 流控让 T510 在帧边界暂停 |
| XDMA H2C 写速率过高 | TX FIFO 满 | `h2c_tx_tready` 反压，不再固定为 1 |
| XDMA H2C host 同步写开销高 | TX 吞吐偏低 | `fnic_h2c_tx_smoke` 支持 payload 预填和 `--bulk-packets`，后续考虑多缓冲/异步写/驱动层优化 |
| Aurora TX `tready` 抖动 | TX 数据可能暂停 | TX framer 必须保持当前 beat 稳定 |
| `length` 和 host stride 混淆 | HOST 解析错包 | HOST 按 4096 stride 读 buffer，但按 header `length` 校验有效数据 |
| endian/bit order 不一致 | magic/length 错误 | 先用 ILA 验证第一拍 header，再跑 HOST parser |
| 跨时钟域处理不当 | 随机丢包或乱序 | 使用成熟异步 FIFO IP |

## 13. 本阶段交付物

RTL：

- [x] `fnic_aurora_rx_deframer_256.v`
- [x] `fnic_xdma_rx_framer_256.v`
- [x] `fnic_xdma_tx_deframer_256.v`
- [x] `fnic_aurora_tx_framer_256.v`
- [x] RX async FIFO IP 或 wrapper
- [x] TX async FIFO IP 或 wrapper
- [x] `system_top.v` C2H RX 数据路径接入
- [x] `system_top.v` H2C TX 数据路径接入
- [x] C2H RX counter/status 接口
- [ ] H2C TX counter/status 接口，当前先接 ILA/RTL counter

HOST：

- [x] RX stream checker
- [x] TX stream generator
- [x] C2H RX throughput/error 打印
- [x] H2C TX throughput 打印
- [x] H2C TX payload 预填，循环只更新 header/timestamp
- [x] H2C TX `--bulk-packets` 聚合写入模式

T510：

- [x] `0x5603` RFDC ADC RX IQ packetizer
- [x] `0x5604` sink checker
- [x] T510 侧 error counter 已接入 ILA probe

文档：

- [ ] 更新 `fnic_xdma_protocol.md` 中 TX DATA 的实测约束。
- [ ] 更新 `fnic_fronthaul_card_development_plan.md` 中本阶段状态。
- [ ] 记录实机测试命令、包长、throughput 和错误计数。

## 14. H2C_1 发送通路

当前 C2H_1 接收路径已经完成阶段性验收，H2C_1 最小数据闭环 RTL 也已接入：

```text
HOST fnic_h2c_tx_smoke
  -> /dev/xdma0_h2c_1
  -> FNIC xdma_tx_deframer 0x5504 -> 0x5604
  -> TX async FIFO
  -> Aurora TX arbiter
  -> T510 0x5604 sink checker
```

原因：

1. HOST 侧可以先用固定 payload pattern 写 `/dev/xdma0_h2c_1`，不依赖完整 SDR TX API。
2. FNIC 侧只做 `0x5504 -> 0x5604` 转换和跨时钟 FIFO，协议边界清晰。
3. T510 侧 sink checker 可以先通过 ILA/counter 验证 magic、length、seq 和 payload。
4. H2C_1 TX DATA 和现有 `0x5605` flow-control 帧已放到同一个 Aurora TX 仲裁器下，下一步直接做上板验证和压力测试。

首批开发文件建议：

- [x] `fnic_xdma_tx_deframer_256.v`
- [x] `fnic_aurora_tx_framer_256.v`
- [x] `fnic_aurora_tx_arbiter_256.v`
- [x] `t510_fnic_aurora_tx_sink_checker_256.v`
- [x] `fnic_h2c_tx_smoke.cpp`

推荐首轮上板验证：

```bash
./src/example/fnic_h2c_tx_smoke \
  --packets 1024 \
  --packet-bytes 4096 \
  --bandwidth
```

通过 T510 ILA 观察：

```text
tx_sink_frame_count 递增
tx_sink_bad_magic_count = 0
tx_sink_bad_length_count = 0
tx_sink_seq_jump_count = 0
tx_sink_payload_error_count = 0
tx_sink_last_header[63:48] = 16'h5604
```

当前 H2C_1 host 初测记录：

```text
packet_bytes=65536  packets=100000 bandwidth=9.77 Gbit/s
packet_bytes=131072 packets=50000  bandwidth=10.68 Gbit/s
packet_bytes=262144 packets=20000  bandwidth=11.88 Gbit/s
packet_bytes=655360 packets=10240  bandwidth=12.42 Gbit/s
```

判断：

1. 包长增大后吞吐只缓慢上升，说明主要瓶颈不是协议 header 开销，而是 host 单线程同步 `write()` 和工具侧填包开销。
2. 旧版 `fnic_h2c_tx_smoke` 每包都会重填完整 payload，因此测试结果包含 CPU memory fill 时间。
3. 已将 payload 改为预填一次，并加入 `--bulk-packets` 聚合写入，后续建议优先复测：

```bash
./src/example/fnic_h2c_tx_smoke \
  --packets 100000 \
  --packet-bytes 65536 \
  --bulk-packets 15 \
  --bandwidth
```

注意：`--bulk-packets > 1` 依赖 FNIC H2C deframer 按协议 `length` 切包的新 RTL。只更新上位机、不更新 bitstream 时，应先用 `--bulk-packets 1` 验证 payload 预填带来的改善。

## 15. 独立全双工模式

当前主线不再使用协议层 loopback。SDR 正常工作时 RX 和 TX 是两条独立数据流，验证目标改为：

```text
T510 RFDC ADC RX IQ packetizer 0x5603
  -> FNIC Aurora RX
  -> XDMA C2H 0x5503
  -> HOST /dev/xdma0_c2h_1

HOST /dev/xdma0_h2c_1
  -> XDMA H2C 0x5504
  -> FNIC Aurora TX 0x5604
  -> T510 TX sink checker
```

T510 侧当前默认状态：

- `t510_fnic_aurora_bringup_top` 已移除默认 RX test source，Aurora TX 由 `t510_fnic_aurora_tx_mux_256` 在 RESP 和 RFDC RX IQ 之间选择，RESP 优先。
- `t510_fnic_rfdc_iq_packetizer_256` 当前负责发送 `0x5603` RX IQ，`PACKET_BYTES=8192`。
- `t510_fnic_aurora_flow_ctrl_rx_256` 保留，用于响应 FNIC `0x5605` pause/resume 流控，并控制 packetizer 帧边界暂停/恢复。
- `t510_fnic_aurora_tx_sink_checker_256` 保留，用于校验 HOST 发来的 `0x5604`。
- `t510_fnic_aurora_ctrl_parser_256`、`axi_peek_poke_v1_0_S00_AXI` 和 `t510_fnic_aurora_resp_builder_256` 已接入 T510 PS mailbox，用于 SDR 控制闭环。
- loopback RTL 文件可作为历史实验保留，但不再加入默认 T510 Vivado 工程 source list。

HOST 侧新增：

- `fnic_loopback_smoke --duplex`：一个线程写 H2C_1，一个线程读 C2H_1；RX 从收到的第一包开始独立检查 seq 连续性，不要求 RX 包来自 TX 回环。

推荐首轮全双工命令：

```bash
./src/example/fnic_loopback_smoke \
  --duplex \
  --packets 1000 \
  --packet-bytes 65536 \
  --tx-bulk-packets 1 \
  --rx-bulk-packets 15 \
  --read-timeout 3 \
  --bandwidth
```

压力命令：

```bash
./src/example/fnic_loopback_smoke \
  --duplex \
  --packets 100000 \
  --packet-bytes 65536 \
  --tx-bulk-packets 15 \
  --rx-bulk-packets 15 \
  --read-timeout 3 \
  --bandwidth
```

当前全双工实测记录：

```text
packet_bytes=65536 tx_bulk=1  rx_bulk=15 packets=10000
seq_jumps=0 lost_packets=0
tx/rx ~= 21.7 Gbit/s

packet_bytes=65536 tx_bulk=15 rx_bulk=15 packets=10000
seq_jumps=89 lost_packets=100
tx/rx ~= 28.0 Gbit/s

packet_bytes=65536 tx_bulk=4  rx_bulk=15 packets=10000
seq_jumps=72 lost_packets=72
rx_bridge_delta: aurora_drops=72 aurora_overflows=72 aurora_seq_jumps=72
```

结论：提高 H2C TX bulk 会显著降低 host 同步写开销，但也会提高全双工瞬时压力。当前 RX 丢包与 FNIC RX FIFO overflow 完全对应，下一轮优先确认 RX FIFO IP 实际深度和 flow-control 水位，而不是继续调 HOST parser。

通过标准：

```text
tx_done: packets 达到目标
rx_done: packets 达到目标
seq_jumps=0
lost_packets=0
bad_packets=0
```

注意：

1. `--tx-bulk-packets > 1` 依赖 FNIC H2C deframer 按协议 `length` 切包的新 bitstream。
2. `--duplex` 默认关闭 payload check，因为 RFDC RX IQ payload 和 HOST TX payload 不是同一条流。
3. T510 ILA 中应观察 `tx_sink_frame_count` 递增，且 `bad_magic/bad_length/seq_jump/payload_error` 保持 0。
4. 真实 IQ 发送时可以复用该双线程结构，把测试 payload 生成替换成用户层直接填充 packet payload buffer。

## 16. 今日小结

2026-05-21 已经完成：

1. T510 RX test source 支持可调 `PACKET_BYTES` 和 `PACKET_GAP_CYCLES`。
2. FNIC RX bridge 已接入并完成基础仿真、stress 仿真和 xsim 验证。
3. HOST 侧 `fnic_xdma_smoke` 已经能稳定跑通短测和中测。
4. 当前主要问题从“链路不通”变成“吞吐率边界和少量丢包调参”。

2026-05-25 已经完成：

1. 主 RX path 从 DDR FIFO 回退到 BRAM FIFO，并在高负载测试中加深到 8192 beats。
2. FNIC 通过 `fnic_aurora_flow_ctrl_tx_256` 产生 `0x5605` flow-control 帧。
3. T510_FNIC 根据 `0x5605` 在帧边界 pause/resume 当时的 RXIQ/test source 发送端。
4. 清理 DDR FIFO 主路径 RTL、DDR 状态寄存器和 HOST smoke DDR 状态输出。
5. 完成仿真和 RTL 展开检查：
   ```text
   PASS: flow_tx=6 flow_rx=6 src_packets=22
   PASS: bridged 8 frames, last fifo wr=240 rd=236
   PASS: stress bridged 180 frames, seq_jumps=33 drops=301 fifo wr=4048 rd=4044
   FNIC_XDMA RTL elaboration completed, 0 Errors
   ```
6. 完成实机 smoke：
   ```text
   reads=200000 packet_bytes=65536
   seq_jumps=0 lost_packets=0
   aurora_drops=0 aurora_overflows=0 aurora_seq_jumps=0
   bandwidth ~= 30.2..30.4 Gbit/s
   ```
7. HOST C2H bulk RX 已稳定工作：
   ```text
   bulk_packets=15
   bulk_rx reads=13334 short_reads=0 partial_reads=0
   ```
8. H2C_1 最小数据通路 RTL 已接入 FNIC/T510，并完成 iverilog 仿真：
   ```text
   PASS: arbiter flow_grants=2 data_grants=3
   PASS: h2c_tx bridge packets=12 beats=48 backpressure=6
   ```
9. HOST `fnic_h2c_tx_smoke` 完成初版 H2C_1 同步写实测，当前吞吐约 `9.8..12.4 Gbit/s`。
10. HOST `fnic_h2c_tx_smoke` 已加入 payload 预填、`--bulk-packets` 和 `--start-seq`；FNIC H2C deframer 已调整为支持 bulk write 中多个协议包连续进入。
11. 曾实现协议层 loopback 原型，并完成仿真/编译；随后根据 SDR 实际全双工需求，从 T510 默认工程中撤下 loopback，恢复独立 RX test source + TX sink checker：
   ```text
   PASS: protocol_loopback packets=8 tx_beats=32 rx_beats=32
   fnic_loopback_smoke built successfully
   ```

2026-06-05 已经完成：

1. T510 默认 Aurora TX 数据源从 `rx_test_source` 切换到 `t510_fnic_rfdc_iq_packetizer_256`，当前发送真实 RFDC ADC RX IQ `0x5603` 数据帧。
2. T510 Aurora TX mux 简化为 RESP 优先，否则发送 RX IQ；早期 test source 不再加入 T510 默认 Vivado sources。
3. T510 PS mailbox 已接入 Aurora CTRL/RESP，形成 HOST -> FNIC -> T510 PS -> FNIC -> HOST 的控制闭环基础。
4. FNIC 当前架构图已补充 draw.io 原图和 Markdown 预览。

下一步优先做：

1. 重新生成 FNIC_XDMA bitstream，使 H2C deframer 支持 bulk write 按 `length` 切包。
2. 确认 `fnic_axis_async_fifo_256_ip` 在实际 FNIC bitstream 中为 8192-depth，水位计数宽度为 13；若当前 bitstream 仍表现为 4096-depth，重新生成 FIFO IP/DCP 和 FNIC bitstream。
3. 重新生成 T510_FNIC bitstream，使用无 loopback 的独立全双工默认路径。
4. 使用 `fnic_loopback_smoke --duplex --packet-bytes 65536 --tx-bulk-packets 1 --rx-bulk-packets 15 --bandwidth` 做全双工正确性验证。
5. 使用 `--tx-bulk-packets 4/8/15 --rx-bulk-packets 15` 扫描 64 KiB 全双工零丢包边界。
6. 全双工稳定后，再把 HOST payload 填充替换为真实 IQ buffer 生产者，验证用户层 buffer 池和双线程收发模型。
