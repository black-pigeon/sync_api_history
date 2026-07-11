# IQTAXI E200 系统架构解析

本文以 E200 为例，梳理 IQTAXI 系统的整体结构、上下位机通信机制、上位机软件分层，以及下位机 FPGA 侧的数据链路和控制链路。本文档作为内部开发文档的第一版框架，后续可以继续补充模块时序图、完整寄存器表、状态机说明和调试案例。

## 1. 文档范围

本文关注 E200 当前工程中的 IQTAXI 主链路：

- 上位机 C++ SDK、示例程序、GUI、SoapySDR/GNU Radio 适配。
- 上位机与板端之间的 UDP 控制面、RX 数据面、TX 数据面和录制/回放数据面。
- FPGA 侧 AXI 控制寄存器、IQ framing/deframing、FIFO/DMA、时间戳、流控和 AD9361 数据接口。
- E200 特有的 IQ 录制与回放通路。

本文不展开 Linux 镜像构建、板级硬件原理图、AD9361 驱动细节和 Vivado 工程重建流程。相关内容可在对应工程目录继续补充引用。

## 2. 代码入口

E200 IQTAXI 相关代码主要分为上位机和 FPGA 两部分。

| 范围 | 路径 | 说明 |
| --- | --- | --- |
| 上位机工程 | `host_app/e200/MICROPHASE_IQ_TAXI` | C++ SDK、driver、示例程序、GUI、GNU Radio/SoapySDR 适配 |
| 上位机统一 API | `host_app/e200/MICROPHASE_IQ_TAXI/include/sdr/api` | `Device`、`rx_streamer`、`tx_streamer` 等抽象接口 |
| 上位机核心传输 | `host_app/e200/MICROPHASE_IQ_TAXI/include/sdr/core` 和 `src/core` | UDP/zero-copy、CHDR header、time spec 等基础能力 |
| 上位机设备实现 | `host_app/e200/MICROPHASE_IQ_TAXI/src/driver` | IQTAXI UDP 设备、E200/E206/E100/M300 具体实现 |
| 示例程序 | `host_app/e200/MICROPHASE_IQ_TAXI/src/example` | RX/TX/duplex/record/replay/GUI 示例 |
| FPGA 工程 | `hdl/antsdr_e200` | E200 Vivado 工程、RTL、IP、约束和导出脚本 |
| FPGA 顶层 | `hdl/antsdr_e200/src/e200_iqtaxi.v` | E200 IQTAXI 顶层连接 |
| FPGA IQ 框架 | `hdl/antsdr_e200/lib/iq_framework` | RX/TX framing、timekeeper、pack/unpack、TX source 等 |
| FPGA AXI 控制 | `hdl/antsdr_e200/lib/axi_center_control` | AXI-Lite 寄存器到控制信号的映射 |
| FPGA VFIFO/Deep FIFO | `hdl/antsdr_e200/lib/axi_vfifo` | DDR-backed FIFO、录制/回放相关缓冲 |

## 3. 整体结构

E200 IQTAXI 可以从控制面和数据面两条线理解。控制面负责配置和状态回读，数据面负责高吞吐 IQ 数据收发。

```text
应用 / GUI / GNU Radio / SoapySDR
          |
          v
上位机 Device API / RX Streamer / TX Streamer
          |
          v
UDP 控制通道 + RX 数据通道 + TX 数据通道 + Record/Replay 通道
          |
          v
E200 以太网 / UOE / 控制协议解析
          |
          v
AXI Center Control + IQ Framework + FIFO/DMA
          |
          v
AD9361 LVDS 接口 / RF 前端
```

系统内部可以进一步分为以下层次：

| 层次 | 主要职责 |
| --- | --- |
| 应用层 | 录制、回放、收发测试、GUI、GNU Radio block |
| 设备抽象层 | 对外提供统一的 `Device`、`rx_streamer`、`tx_streamer` 接口 |
| 传输层 | 建立 UDP socket、管理 zero-copy buffer、收发 packet |
| 协议层 | 处理控制包、响应包、RX IQ 包、TX IQ 包、TX flow-control 包 |
| FPGA 控制层 | 将上位机寄存器命令映射为 FPGA 内部控制信号 |
| FPGA IQ 层 | RX 封包、TX 解包、时间戳、流控、数据格式适配 |
| FPGA 缓冲层 | 普通 FIFO、跨时钟 FIFO、DDR-backed FIFO、record/replay buffer |
| 射频接口层 | AD9361 LVDS RX/TX、SPI 控制、时钟和 GPIO |

## 4. 上位机结构分层

### 4.1 应用层

应用层直接面向开发者或测试人员，典型入口包括：

- `e200_iq_example`：单通道 RX、TX、全双工示例。
- `e200_dual_rx_capture`：双通道 RX 采集示例。
- `e200_record_iq_test`：E200 FPGA 侧 DDR record buffer 录制示例。
- `e200_replay_iq_test`：E200 FPGA 侧 replay buffer 回放示例。
- `e100_gui`：基于 ImGui 的图形化调试界面。
- `src/gnuradio`：GNU Radio IQTAXI RX Source / TX Sink。

示例程序使用方法见 `host_app/e200/MICROPHASE_IQ_TAXI/E200_EXAMPLES_USAGE.md`。

### 4.2 设备抽象层

设备抽象层位于 `include/sdr/api`，核心概念是：

- `Device`：统一设备对象，暴露频率、增益、采样率、时间戳、stream 获取等接口。
- `rx_streamer`：接收流接口，负责 RX 模式配置和 IQ 数据读取。
- `tx_streamer`：发送流接口，负责 TX 参数配置、数据发送和流控状态处理。
- `DeviceProfile`：描述设备能力边界，例如采样率范围、增益范围、产品名称。

E200 具体实现位于 `src/driver/E200/e200_impl.*`。当前 `E200Impl` 继承自 `IqtaxiUdpImpl`，复用通用 IQTAXI UDP 控制和 streaming 能力，并额外增加 E200 record/replay 能力。

### 4.3 IQTAXI UDP 设备层

`IqtaxiUdpImpl` 位于 `src/driver/IQTAXI/iqtaxi_udp_impl.*`，是 UDP 设备的主要实现。它负责：

- 创建控制通道、RX 数据通道和 TX 数据通道。
- 初始化 `local_ctrl` 对象，分别绑定不同 SID。
- 发送 RX/TX hello 包，使 FPGA/UOE 学习主机源 IP 和端口。
- 封装采样率、LO、增益、衰减、通道使能、DMA 模式等设置。
- 创建 `recv_packet_streamer` 和 `send_packet_streamer`。

当前通道端口定义如下：

| 通道 | 端口宏 | 默认端口 | 说明 |
| --- | --- | --- | --- |
| 发现端口 | `MICROPHASE_IQTAXI_UDP_FIND_PORT` | `49100` | 设备发现预留 |
| 控制端口 | `MICROPHASE_IQTAXI_UDP_CTRL_PORT` | `49208` | 控制命令与响应 |
| RX 数据端口 | `MICROPHASE_IQTAXI_UDP_DATA_RX_PORT` | `49200` | FPGA 到上位机的 RX IQ |
| TX 数据端口 | `MICROPHASE_IQTAXI_UDP_DATA_TX_PORT` | `49202` | 上位机到 FPGA 的 TX IQ |
| TX1 数据端口 | `MICROPHASE_IQTAXI_UDP_DATA_TX1_PORT` | `49203` | 多通道 TX 预留或扩展 |
| E200 Record 端口 | `MICROPHASE_E200_UDP_RECORD_PORT` | `49209` | E200 record/replay 数据搬运 |

### 4.4 传输与协议层

传输层核心文件：

- `include/sdr/core/udp_zero_copy.hpp`
- `src/core/udp_zero_copy.cpp`
- `src/driver/transport/local_ctrl.*`
- `src/driver/transport/super_recv_packet_handler.hpp`
- `src/driver/transport/super_send_packet_handler.hpp`

`local_ctrl` 是控制包和数据包 header 的基础封装。当前 packet 类型定义为：

| Packet Type | 值 | 说明 |
| --- | --- | --- |
| `PACKET_TYPE_CTRL` | `0x5501` | 控制请求 |
| `PACKET_TYPE_RESP` | `0x5502` | 控制响应 |
| `PACKET_TYPE_RX_IQ` | `0x5503` | FPGA 到上位机的 RX IQ |
| `PACKET_TYPE_TX_IQ` | `0x5504` | 上位机到 FPGA 的 TX IQ |
| `PACKET_TYPE_TX_FC` | `0x5505` | TX flow control |

当前基础包头 `sdr_header_t` 包含：

| 字段 | 宽度 | 说明 |
| --- | --- | --- |
| `magic_type` | 16 bit | packet 类型 |
| `seq` | 16 bit | 序号，用于控制响应匹配和数据连续性检查 |
| `sid` | 8 bit | stream/channel 标识，当前控制/RX/TX 使用不同 SID |
| `packet_len` | 32 bit | packet 总长度 |
| `timestamp` | 64 bit | VITA/设备时间戳 |

当前 `IqtaxiUdpImpl` 中的 SID 使用习惯：

| SID | 用途 |
| --- | --- |
| `0x70` | 控制通道 |
| `0x71` | RX stream 通道 |
| `0x72` | TX stream 通道 |
| `0x73` | E200 record/replay 数据通道 |

## 5. 上下位机通信机制

### 5.1 控制面

控制面采用请求/响应模型。上位机通过 `local_ctrl::poke32`、`poke64`、`peek32`、`peek64` 访问设备寄存器语义，底层发送 `PACKET_TYPE_CTRL`，等待 `PACKET_TYPE_RESP`。

典型控制命令包括：

- 设置采样率：`CUSTOM_SET_SAMPLE_RATE_DY`
- 设置 RX LO：`CUSTOM_SET_RX_CH1_LO_FREQ_ADDR`
- 设置 TX LO：`CUSTOM_SET_TX_CH1_LO_FREQ_ADDR`
- 设置 RX gain：`CUSTOM_SET_RX_CH1_GAIN_ADDR`
- 设置 TX atten：`CUSTOM_SET_TX_CH1_ATTEN_ADDR`
- 设置通道使能：`CUSTOM_SET_CHANNEL_ENABLE_ADDR`
- 设置 RX 模式、采样点数、最大包长、start/stop。
- 设置 TX 每包样点数、TX source、是否忽略 TX timestamp。
- 设置 E200 record/replay 长度、启动、停止和 DMA chunk 搬运。

控制寄存器地址定义主要在：

- `src/driver/E100/local_e100_regs.hpp`
- `src/driver/transport/local_regs.hpp`

其中 `local_e100_regs.hpp` 当前承担了较多 IQTAXI 通用寄存器定义，E200/E206 也复用其中一部分命名。

### 5.2 RX 数据面

RX 数据面负责把 FPGA 采集到的 ADC IQ 数据送到上位机：

```text
AD9361 ADC
  -> AD9361 LVDS RX
  -> ad9361_iq_clock_convert
  -> iq_framework_wrapper
  -> custom_rx_cpack
  -> rx_framer_v2 / rx_dma_framer
  -> UOE/UDP packet
  -> recv_packet_streamer
  -> 应用层 buffer
```

上位机侧 `recv_packet_streamer` 负责：

- 配置 RX 模式：stream、packet、sync。
- 配置每包样点数和最大 packet bytes。
- 下发 RX start/stop。
- 接收 RX IQ packet。
- 检查 packet sequence、timestamp 连续性和主机队列状态。
- 将 payload 转成应用层需要的 IQ buffer。

### 5.3 TX 数据面

TX 数据面负责把上位机 IQ 数据送到 FPGA，并最终输出到 AD9361 DAC：

```text
应用层 IQ buffer
  -> send_packet_streamer
  -> PACKET_TYPE_TX_IQ
  -> UOE/UDP RX
  -> iq_framework_wrapper
  -> custom_tx_control
  -> custom_tx_frame_unpacke
  -> custom_tx_deframer
  -> custom_tx_upack
  -> TX source mux
  -> AD9361 LVDS TX
```

FPGA 侧 TX source 当前支持多种来源，典型包括：

- 上位机 IQ stream。
- FPGA 内部 DDS。
- FPGA 内部 noise。
- E200 replay buffer 输出。

`custom_tx_control` 根据 `tx_source_sel` 选择实际 DAC 数据源。E200 顶层还包含 `tx_dac0_replay_mux`，用于将 replay 数据接入 DAC0 路径。

### 5.4 TX 流控

TX 链路需要避免上位机发送速度超过 FPGA/FIFO 消费能力。当前协议中保留 `PACKET_TYPE_TX_FC` 用于 flow-control。上位机 `send_packet_streamer` 根据 FPGA 返回的 flow-control 状态决定是否继续发送、等待或统计 timeout。

GUI 中可以观察 TX flow 相关统计，例如 ready/paused、pause count、wait timeout、send buffer timeout 等。

### 5.5 Record/Replay 数据面

E200 在通用 RX/TX stream 外，还支持 FPGA 侧 DDR-backed IQ record/replay：

- Record：FPGA 将 RX IQ 写入 DDR-backed buffer，上位机按 chunk 读回。
- Replay：上位机将 IQ 文件按 chunk 写入 FPGA buffer，FPGA 从 buffer 回放到 TX 路径。

上位机实现位于 `E200Impl`：

- `configure_iq_record`
- `start_iq_record`
- `read_iq_record_chunk`
- `read_iq_record_all`
- `configure_iq_replay`
- `start_iq_replay`
- `write_iq_replay_chunk`
- `write_iq_replay_all`

当前 record 长度约束：

- 最小 4 MiB。
- 最大 256 MiB。
- 必须按 4 MiB 对齐。
- IQ replay 长度需 4 byte 对齐，最大 256 MiB。

## 6. FPGA 结构分层

### 6.1 顶层连接

FPGA 顶层 `e200_iqtaxi.v` 负责连接以下模块和接口：

- PS DDR / FIXED IO / PS MIO。
- AD9361 LVDS RX/TX、SPI、GPIO。
- RGMII 以太网。
- UOE 相关 AXI-stream 网络数据路径。
- AXI-Lite 控制路径。
- IQ framework。
- DDR-backed VFIFO、record、replay AXI master 接口。
- reset、clock、PPS、10 MHz reference 等板级信号。

### 6.2 AXI 控制层

`axi_center_control` 是 FPGA 控制面的核心模块。它将 AXI-Lite 寄存器映射为 FPGA 内部控制信号，例如：

- `set_vita_timestamp`
- `set_time_mode`
- `tx_timestamp`
- `rx_sample_bytes`
- `max_sample_bytes_per_packet`
- `rx_sync_timestamp`
- `rx_mode`
- `stream_start`
- `channel_enable`
- `tx_samples_per_packet`
- `tx_source_sel`
- `ignore_tx_timestamps`
- `tx_dds_freq_ctrl_word`
- `dma_rx_start`
- `iq_frame_sor_sel`
- `capture_len`
- `dma_block_size`
- `capture_start`
- `replay_len`
- `replay_start`
- `replay_stop`

后续建议在本章补一张完整寄存器表，将上位机 `CUSTOM_SET_*` / `CUSTOM_RB_*` 与 `axi_center_control` 中的 `slv_reg*`、FPGA 输出信号一一对应。

### 6.3 IQ Framework 层

`iq_framework_wrapper` 是 E200 IQ 数据处理的核心封装，主要职责包括：

- 跨时钟域同步控制信号。
- 管理 VITA 时间戳。
- 将 AD9361 ADC IQ 转换为 RX packet stream。
- 将上位机 TX packet stream 还原为 DAC IQ。
- 支持 RX stream、packet、sync 等模式。
- 支持 TX timestamp 或 ignore timestamp 模式。
- 支持 DDS/noise/IQ 等 TX source 选择。
- 提供 RX DMA port 和 UOE RX port。

关键子模块包括：

| 模块 | 说明 |
| --- | --- |
| `custom_timekeeper` | 维护 VITA 时间、PPS 对齐和时间设置 |
| `custom_rx_cpack` | 将 ADC I/Q 数据打包为内部复数数据流 |
| `rx_framer_v2` | 面向 UOE/UDP 的 RX 数据封包 |
| `rx_dma_framer` | 面向 DMA 的 RX 数据封包 |
| `custom_tx_control` | TX packet 解包、source 选择和 DAC 数据输出 |
| `custom_tx_deframer` | 解析 TX packet，处理 timestamp/样点调度 |
| `custom_tx_upack` | 将内部 TX 数据流拆成 DAC I/Q |
| `tx_fc_gen` / `tx_fc_monitor` | TX flow-control 产生和监控 |

### 6.4 AD9361 接口层

AD9361 相关 RTL 主要包括：

- `src/ad9361_lvds.v`
- `src/ad9361_lvds_rx.v`
- `src/ad9361_lvds_tx.v`
- `lib/iq_framework/ad9361_iq_clock_convert.v`

该层负责：

- 接收 AD9361 LVDS RX clock/frame/data。
- 输出 AD9361 LVDS TX clock/frame/data。
- 将 AD9361 时钟域数据转换到 IQ framework 使用的 radio clock 域。
- 维护通道 I/Q 映射和 valid 信号。

### 6.5 FIFO / DMA / DDR-backed Buffer 层

E200 设计中存在多类缓冲：

- 小型异步 FIFO：处理跨时钟域和短突发。
- RX/TX stream FIFO：吸收 UDP/UOE 和 radio clock 之间的速率差。
- Deep FIFO / VFIFO：使用 DDR 作为大容量缓冲。
- Record buffer：将 RX IQ 写入 DDR，供上位机分块读回。
- Replay buffer：上位机写入 IQ 文件，FPGA 侧按 TX 节奏读取。

顶层中可见 `m_axi_vfifo_*`、`m_axi_record_*`、`m_axi_replay_*` 等 AXI master 信号，说明 FPGA 侧有多条面向 DDR 的数据搬运路径。

## 7. 关键业务流程

### 7.1 设备初始化

```text
应用创建 Device
  -> E200Impl(port)
  -> IqtaxiUdpImpl(port, e200_udp_profile())
  -> 创建控制/RX/TX UDP zero-copy transport
  -> 创建 local_ctrl: SID 0x70/0x71/0x72
  -> 下发 SET_CMD_PORT
  -> 发送 RX-HELLO / TX-HELLO
  -> 默认 set_channel_enable(1)
  -> E200Impl 额外创建 record UDP transport, SID 0x73
```

### 7.2 RX Stream

```text
应用配置 sample rate / rx lo / rx gain
  -> 获取 rx_streamer
  -> 设置 RX mode、每包样点数、最大 packet bytes
  -> 下发 SET_START_RX
  -> FPGA 持续封包 RX IQ
  -> 上位机 recv() 读取 IQ
  -> 应用检查 samples、rate、timestamp gaps、seq errors
  -> 下发 SET_STOP_RX / mode_exit
```

### 7.3 TX Stream

```text
应用配置 sample rate / tx lo / tx atten
  -> 获取 tx_streamer
  -> 设置 TX source、每包样点数、timestamp 策略
  -> 应用生成或读取 IQ buffer
  -> send_packet_streamer 组 PACKET_TYPE_TX_IQ
  -> FPGA deframer 解包
  -> 按 timestamp 或立即模式送入 DAC
  -> 必要时根据 TX_FC 限速
  -> 下发 TX stop
```

### 7.4 Record

```text
应用 configure_iq_record(length, dma_block_size)
  -> 下发 record 长度和 DMA block size
  -> start_iq_record()
  -> FPGA 将 RX IQ 写入 DDR-backed record buffer
  -> 上位机轮询 record status
  -> done 后循环 read_iq_record_chunk()
  -> 每次请求 CUSTOM_SET_RECORD_DMA_READ_NEXT
  -> FPGA 通过 record UDP 端口发送 IQ chunk
  -> 上位机写入 .cs16 文件
```

### 7.5 Replay

```text
应用读取 .cs16 文件
  -> configure_iq_replay(length)
  -> 循环 write_iq_replay_chunk()
  -> FPGA 写入 DDR-backed replay buffer
  -> start_iq_replay()
  -> replay 数据进入 TX DAC mux
  -> stop_iq_replay()
```

## 8. 数据格式

当前示例程序默认使用 `cs16` IQ 数据格式：

- 每个复数样点由 `I:int16` 和 `Q:int16` 组成。
- 每个复数样点占 4 字节。
- 文件为小端序裸二进制，无文件头。
- 单通道布局为 `I0 Q0 I1 Q1 ...`。
- 双通道接收示例当前会拆成两个独立文件。

UDP IQ packet 中，header 后的 payload 通常承载连续 `cs16` 样点。每包最大 payload 受 MTU、UDP/IP header 和 IQ packet header 共同限制。当前上位机代码中常见计算为：

```text
UDP payload bytes = 1500 - 20 - 8
IQ header bytes   = 16
IQ payload bytes  = UDP payload bytes - IQ header bytes
```

## 9. 调试关注点

### 9.1 上位机侧

优先观察：

- 控制命令是否 timeout。
- `poke32` 是否收到 ACK。
- RX packet sequence 是否连续。
- RX timestamp 是否连续。
- 主机 socket buffer 是否丢包。
- TX flow-control 是否长期 paused。
- TX send buffer 是否超时。
- record/replay chunk 长度是否符合预期。

常见定位入口：

- `e200_iq_example` 的 `timestamp gaps`、`wire seq errors`、`host drops`。
- GUI 的 RX/TX stats。
- `recv_packet_streamer` / `send_packet_streamer` 内部统计。

### 9.2 FPGA 侧

优先观察：

- AXI-Lite 控制寄存器写入是否到达 `axi_center_control`。
- `rx_mode`、`stream_start`、`mode_exit`、`tx_source_sel` 是否符合上位机预期。
- RX framer 输出 `tvalid/tready/tlast` 是否正常。
- TX deframer 输入 packet 是否完整。
- TX source mux 是否选中正确来源。
- FIFO level、pause 信号、flow-control 信号是否异常。
- AD9361 LVDS RX/TX valid 是否持续。
- record/replay AXI master 是否正常发起读写。

### 9.3 常见问题

| 现象 | 优先排查 |
| --- | --- |
| 控制命令超时 | IP/端口、控制 UDP、FPGA UOE、`PACKET_TYPE_RESP` |
| 能配置但没有 RX IQ | RX start、RX mode、AD9361 valid、RX framer、UOE RX 通道 |
| RX 有数据但时间戳跳变 | packet loss、host buffer、FPGA framer timestamp、streamer 连续性统计 |
| TX 断续 | TX flow-control、TX FIFO、send buffer timeout、packet size |
| TX 无输出 | `tx_source_sel`、TX deframer、timestamp 策略、DAC valid、replay mux |
| Record 读回长度不对 | record length、DMA block size、record status、chunk ack value |
| Replay 不出波形 | replay buffer 写入、replay start、DAC0 replay mux、TX path reset |

## 10. 后续完善计划

建议后续按以下顺序继续细化：

1. 补充完整上下位机 packet 格式图，包括字节序、字段偏移和示例 dump。
2. 补充完整寄存器表，建立 `CUSTOM_SET_*` / `CUSTOM_RB_*` 到 `slv_reg*` 和 FPGA 信号的映射。
3. 为 RX stream、TX stream、record、replay 各补一张时序图。
4. 补充 ILA 推荐观测点和典型触发条件。
5. 区分 E200、E206、E100 在上位机复用层和 FPGA 实现上的差异。
6. 增加“新同学快速阅读路径”：先看哪些文件、跑哪些示例、如何判断链路正常。
