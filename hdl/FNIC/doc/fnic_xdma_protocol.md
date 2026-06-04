# FNIC XDMA Host-FPGA Transfer Protocol

版本：v0.1 draft

本文档定义 FNIC FPGA 工程和上位机之间基于 XDMA AXI-Stream 的传输协议。旧版 SDR 设备文档中的 64-bit 对齐帧头、CTRL/RESP/RX/TX 包类型继续沿用；本工程不包含 MicroBlaze，控制命令由 FPGA RTL 直接解析，响应包也由 FPGA RTL 直接生成。

## 1. 目标和范围

本协议覆盖四类数据流：

| 类型 | 方向 | 用途 |
| --- | --- | --- |
| CTRL | Host -> FPGA | 上位机下发控制命令，例如读写寄存器、启动/停止 RX、设置包长 |
| RESP | FPGA -> Host | FPGA 对 CTRL 命令的响应，也可扩展为低速事件上报 |
| RX | FPGA -> Host | FPGA 采集或生成的高速 RX IQ 数据 |
| TX | Host -> FPGA | 上位机下发的高速 TX IQ 数据，当前可作为后续扩展 |

当前测试工程已经验证 RX 数据包格式和 XDMA ST C2H 主机接收规则。后续 CTRL/RESP 模块应按本文档实现，替代旧系统中由 MicroBlaze 参与处理的 peek/poke 流程。

## 2. XDMA 通道映射

FNIC XDMA 工程建议保留如下通道含义：

| 逻辑流 | XDMA 方向 | Linux 设备节点 | FPGA AXIS 端口 | 说明 |
| --- | --- | --- | --- | --- |
| CTRL | H2C | `/dev/xdma0_h2c_0` | `ctrl_tdata/tkeep/tlast/tvalid/tready` | Host 写入命令包，FPGA 解析 |
| TX | H2C | `/dev/xdma0_h2c_1` | `tx_tdata/tkeep/tlast/tvalid/tready` | Host 写入 TX 数据包 |
| RESP | C2H | `/dev/xdma0_c2h_0` | `resp_tdata/tkeep/tlast/tvalid/tready` | FPGA 返回命令响应 |
| RX | C2H | `/dev/xdma0_c2h_1` | `rx_tdata/tkeep/tlast/tvalid/tready` | FPGA 返回 RX 数据包 |

7 系列单通道测试工程可以临时把 RX 生成器接到 `/dev/xdma0_c2h_0` 做链路和带宽验证，但正式 FNIC 设计中应区分 RESP 和 RX。

## 3. 字节序和对齐

所有协议字段以 64-bit 为基本对齐单位。FPGA 在 AXIS `tdata[63:0]` 放置首个 64-bit header word；x86 主机从设备文件读到的是 little-endian 字节序。

公共包头的逻辑字段定义如下：

| bit | 字段 | 宽度 | 说明 |
| --- | --- | --- | --- |
| `[63:48]` | `magic_type` | 16 bit | 帧标识和包类型，高字节固定为 `0x55` |
| `[47:32]` | `seq` | 16 bit | 对应方向、对应流内的包序号 |
| `[31:24]` | `sid` | 8 bit | 逻辑端点或通道号 |
| `[23:0]` | `length` | 24 bit | 本协议包的有效字节数，包含 header 和 timestamp |

主机解析方式：

```c
length     = raw & 0x00ffffff;
sid        = (raw >> 24) & 0xff;
seq        = (raw >> 32) & 0xffff;
magic_type = (raw >> 48) & 0xffff;
```

例如 `magic_type=0x5503, seq=0, sid=0, length=17024` 时，主机读到的前 8 字节为：

```text
80 42 00 00 00 00 03 55
```

## 4. 包类型

| `magic_type` | 名称 | 方向 | 状态 |
| --- | --- | --- | --- |
| `0x5501` | CTRL | Host -> FPGA | 本文档定义 |
| `0x5502` | RESP | FPGA -> Host | 本文档定义 |
| `0x5503` | RX DATA | FPGA -> Host | 已在 `axis_gen.v` 和 `fnic_rx.c` 中验证 |
| `0x5504` | TX DATA | Host -> FPGA | 预留，格式与 RX DATA 类似 |
| `0x5505` | TX FLOW | FPGA -> Host | 预留，用于 TX 流控或 credit |

所有包必须包含：

```text
bit       63             48 47             32 31     24 23                     0
          +----------------+----------------+---------+------------------------+
0x00      | MAGIC_TYPE     | SEQ            | SID     | length[23:0]           |
          +-------------------------------------------------------------------+
0x08      | Time Stamp[63:0]                                                  |
          +-------------------------------------------------------------------+
0x10      | PAYLOAD word 0, format depends on MAGIC_TYPE                      |
          +-------------------------------------------------------------------+
0x18      | PAYLOAD word 1, optional                                          |
          +-------------------------------------------------------------------+
...       | ...                                                               |
          +-------------------------------------------------------------------+
```

如果某类包不使用时间戳，timestamp 必须保留并填 0。

## 5. CTRL 命令包

CTRL 包固定 32 字节，`length=32`，由 Host 通过 CTRL H2C 通道写入 FPGA。这样一个命令包正好可以放入 256-bit AXIS 的一拍，也能在 128-bit AXIS 上用两拍传输。

```text
bit       63             48 47             32 31     24 23     16 15          0
          +----------------+----------------+---------+---------+-------------+
0x00      | MAGIC_TYPE     | SEQ            | SID     | length[23:0]          |
          | 0x5501         |                |         | 32                    |
          +-------------------------------------------------------------------+
0x08      | Time Stamp[63:0], unused command writes 0                         |
          +-----------------------------------+---------+---------+-------------+
0x10      | arg0[31:0]                       | target  | flags   | cmd_id      |
          +-----------------------------------+-------------------------------+
0x18      | arg2[31:0]                       | arg1[31:0]                     |
          +-----------------------------------+-------------------------------+
```

Payload byte layout:

| offset | size | name |
| --- | --- | --- |
| `0x10` | 2 | `cmd_id` |
| `0x12` | 1 | `flags` |
| `0x13` | 1 | `target` |
| `0x14` | 4 | `arg0` |
| `0x18` | 4 | `arg1` |
| `0x1c` | 4 | `arg2` |

字段含义：

| 字段 | 说明 |
| --- | --- |
| `seq` | Host 侧 CTRL 序号，每发一个 CTRL 包自增，RESP 必须原样返回 |
| `sid` | 目标逻辑端点。建议 `0x00` 表示全局控制，`0x01..0x7f` 表示具体 RX/TX/射频通道 |
| `timestamp` | 定时命令可使用；普通命令填 0 |
| `cmd_id` | 命令 ID；基础控制建议优先使用 `WRITE_REG/READ_REG`，寄存器编号沿用 E100 当前命令表 |
| `flags` | bit0: read 操作；bit1: write 操作；bit2: apply at timestamp；其它保留为 0 |
| `target` | 子模块编号，例如 RX framer、TX deframer、timestamp、debug |
| `arg0/arg1/arg2` | 命令参数，具体由 `cmd_id` 定义，未使用字段填 0 |

正式 CTRL 包固定使用上述 32-byte 格式。为了让 host 侧继续复用 E100 当前 `local_ctrl::poke32/peek32` 的组织方式，基础控制命令建议映射为寄存器读写：

| 操作 | `cmd_id` | `arg0` | `arg1` | `arg2` |
| --- | --- | --- | --- | --- |
| WRITE_REG | `0x0002` | 32-bit E100 set register address | write value low32 | write value high32 |
| READ_REG | `0x0003` | 32-bit E100 readback register address | 0 | 0 |

寄存器地址固定为 32 bit，寄存器数据按 64 bit 传输。host 侧的 `poke32(addr, data)` 应发送 `cmd_id=WRITE_REG, flags=write, arg0=addr, arg1=data, arg2=0`；`poke64(addr, data)` 应发送 `arg1=data[31:0], arg2=data[63:32]`。`peek32(addr)` 和 `peek64(addr)` 都发送 `cmd_id=READ_REG, flags=read, arg0=addr`，FPGA 在 RESP 中返回 `value0=read_value[31:0]`、`value1=read_value[63:32]`；32-bit 寄存器的 `value1` 必须为 0。这样 XDMA 传输层是新的 32-byte 协议，上层设备 API 仍能保持 E100 现在的 `setSampleRate()`、`set_rx_freq()`、`set_rx_gain()` 这类组织方式。

历史 UDP 协议中 CTRL 包曾为 24 字节，第三个 64-bit payload 为 `{addr[31:0], data[31:0]}`。当前 E100 UDP 控制面和 FNIC XDMA 控制面统一只使用本文档的 32-byte `WRITE_REG/READ_REG`；下位机不再接收 24-byte CTRL，RESP 也固定为 32 bytes。

## 6. RESP 响应包

RESP 包固定 32 字节，`length=32`，由 FPGA 在处理完 CTRL 后通过 RESP C2H 通道返回。

```text
bit       63             48 47             32 31     24 23     16 15          0
          +----------------+----------------+---------+---------+-------------+
0x00      | MAGIC_TYPE     | SEQ            | SID     | length[23:0]          |
          | 0x5502         |                |         | 32                    |
          +-------------------------------------------------------------------+
0x08      | Time Stamp[63:0]                                                  |
          +-----------------------------------+-----------------+-------------+
0x10      | value0[31:0]                     | status[15:0]    | cmd_id      |
          +-----------------------------------+-------------------------------+
0x18      | value2[31:0]                     | value1[31:0]                   |
          +-----------------------------------+-------------------------------+
```

Payload byte layout:

| offset | size | name |
| --- | --- | --- |
| `0x10` | 2 | `cmd_id` |
| `0x12` | 2 | `status` |
| `0x14` | 4 | `value0` |
| `0x18` | 4 | `value1` |
| `0x1c` | 4 | `value2` |

RESP 规则：

| 字段 | 规则 |
| --- | --- |
| `seq` | 必须等于对应 CTRL 包的 `seq` |
| `sid` | 必须等于对应 CTRL 包的 `sid`，除非是异步事件 |
| `timestamp` | 默认返回 FPGA 当前 timestamp；无 timestamp 时填 0 |
| `cmd_id` | 返回原命令 ID |
| `status` | 0 表示成功，非 0 表示错误 |
| `value0/value1/value2` | 读回值、错误细节或命令返回值，未使用字段填 0 |

状态码建议：

| `status` | 含义 |
| --- | --- |
| `0x0000` | OK |
| `0x0001` | BAD_MAGIC |
| `0x0002` | BAD_LENGTH |
| `0x0003` | BAD_CMD |
| `0x0004` | BAD_SID |
| `0x0005` | BUSY |
| `0x0006` | DENIED |
| `0x0007` | TIMEOUT |

FPGA 收到格式错误的 CTRL 包时，如果能解析出 `seq/sid`，应返回 RESP 并给出错误状态；如果连 header 都无效，可以丢弃并增加错误计数寄存器。

## 7. 命令集和 E100 寄存器组织

基础命令集：

| `cmd_id` | 名称 | 参数 | 返回 |
| --- | --- | --- | --- |
| `0x0000` | NOP | 无 | OK |
| `0x0001` | GET_VERSION | 无 | `value0=version`, `value1=build_id` |
| `0x0002` | WRITE_REG | `arg0=addr32`, `arg1=value[31:0]`, `arg2=value[63:32]` | `value0=0` 或命令返回值 |
| `0x0003` | READ_REG | `arg0=addr32` | `value0=read_value[31:0]`, `value1=read_value[63:32]` |
| `0x0010` | GET_STATUS | `arg0=status_group` | `value0/value1=status` |
| `0x0040` | CLEAR_COUNTERS | `arg0=counter_mask` | OK |
| `0x0041` | GET_COUNTER | `arg0=counter_id` | `value0/value1=counter` |

设备控制类操作默认通过 `WRITE_REG/READ_REG` 承载，寄存器地址使用 E100 当前命令表。下表列出 FNIC 首期需要 RTL 支持的 set 寄存器：

host 若要写入 64-bit 频率或 timestamp，应使用单条 `poke64` 写入新的逻辑寄存器。下表中带 `_LOW_ADDR/_HIGH_ADDR` 的地址仅保留为历史命令编号，不建议新代码继续拆成两次 `poke32`。

| 地址 | 名称 | 参数/行为 |
| --- | --- | --- |
| `0x0000` | `CUSTOM_SET_RX_CH1_GAIN_ADDR` | `value64=rx_gain` |
| `0x0002` | `CUSTOM_SET_TX_CH1_GAIN_ADDR` | `value64=tx_gain/atten`，语义与 E100 server 保持一致 |
| `0x0006` | `CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR` | `value64=sample_rate_hz`，可返回最终生效采样率 |
| `0x0008` | `CUSTOM_SET_RX_CH1_LO_FREQ_LOW_ADDR` | 历史拆分写法，`arg1=rx_lo[31:0]` |
| `0x0009` | `CUSTOM_SET_RX_CH1_LO_FREQ_HIGH_ADDR` | 历史拆分写法，`arg1=rx_lo[63:32]`，写高 32 bit 时提交设置 |
| `0x000a` | `CUSTOM_SET_TX_CH1_LO_FREQ_LOW_ADDR` | 历史拆分写法，`arg1=tx_lo[31:0]` |
| `0x000b` | `CUSTOM_SET_TX_CH1_LO_FREQ_HIGH_ADDR` | 历史拆分写法，`arg1=tx_lo[63:32]`，写高 32 bit 时提交设置 |
| `0x000d` | `CUSTOM_SET_TIME_MODE_ADDR` | `value64=time_mode` |
| `0x000e` | `CUSTOM_SET_VITA_TIMESTAMP_LOW_ADDR` | 历史拆分写法，`arg1=timestamp[31:0]` |
| `0x000f` | `CUSTOM_SET_VITA_TIMESTAMP_HIGH_ADDR` | 历史拆分写法，`arg1=timestamp[63:32]`，写高 32 bit 时提交设置 |
| `0x0012` | `CUSTOM_SET_CHANNEL_ENABLE_ADDR` | `value64=enable_mask` |
| `0x0013` | `CUSTOM_SET_RX_SAMPLE_NUMS_ADDR` | `value64=sample_count`，RTL 换算或使用对应 byte 数配置 RX 包 |
| `0x0015` | `CUSTOM_SET_RX_MODE` | `value64=mode` |
| `0x0016` | `CUSTOM_SET_RX_MODE_EXIT` | `value64` 任意，停止当前 RX mode |
| `0x0018` | `CUSTOM_SET_RX_MAX_PACKET_BYTES` | `value64=packet_bytes`，设置 RX DATA header 中的协议有效长度或 payload 上限 |
| `0x001b` | `CUSTOM_SET_START_RX` | `value64=enable_mask` |
| `0x001c` | `CUSTOM_SET_STOP_RX` | `value64=disable_mask` |
| `0x001e` | `CUSTOM_SET_TX_SAMPLES_PER_PACKET` | `value64=sample_count` |
| `0x001f` | `CUSTOM_SET_TX_SOURCE_SEL` | `value64=source_sel` |
| `0x0020` | `CUSTOM_SET_TX_IGNORE_TIMESTAMPS` | `value64=0/1` |
| `0x0023` | `CUSTOM_SET_TX_DDS_CTRL_WORD` | `value64=dds_ctrl_word` |
| `0x0024` | `CUSTOM_SET_SWAP_IQ` | `value64[0]=swap_rx_iq, value64[1]=swap_tx_iq` |
| `0x0025` | `CUSTOM_SET_START_TX` | `value64=1` |
| `0x0026` | `CUSTOM_SET_STOP_TX` | `value64=1` |
| `0x002c` | `CUSTOM_SET_SAMPLE_RATE_DY` | `value64=sample_rate_hz`，动态切采样率，host 可使用较长超时 |
| `0x002d` | `CUSTOM_SET_DMA_MODE` | `value64=0` 表示 UOE/UDP 数据路径，`value64=1` 表示 XDMA 数据路径 |
| `0x0030` | `CUSTOM_SET_RB_ADDR` | 仅用于旧 UDP `peek32` selector；XDMA 新 host 应优先使用 `READ_REG` |
| `0x0031` | `CUSTOM_SET_RX_CH1_LO_FREQ_ADDR` | `value64=rx_lo_hz`，新 32-byte host 推荐使用，一条命令提交 RX LO |
| `0x0032` | `CUSTOM_SET_TX_CH1_LO_FREQ_ADDR` | `value64=tx_lo_hz`，新 32-byte host 推荐使用，一条命令提交 TX LO |
| `0x0033` | `CUSTOM_SET_VITA_TIMESTAMP_ADDR` | `value64=timestamp`，新 32-byte host 推荐使用，一条命令提交 VITA time |
| `0x0034` | `CUSTOM_SET_TX_TIMESTAMP_ADDR` | `value64=timestamp`，新 32-byte host 推荐使用，一条命令提交 TX timestamp |

FNIC 首期需要 RTL 支持的 readback 寄存器：

| 地址 | 名称 | 返回 |
| --- | --- | --- |
| `0x0001` | `CUSTOM_RB_GET_RX_CH1_GAIN_ADDR` | `value0=rx_gain` |
| `0x0003` | `CUSTOM_RB_GET_TX_CH1_GAIN_ADDR` | `value0=tx_gain/atten` |
| `0x0007` | `CUSTOM_RB_GET_SAMPLE_CLOCK_RATE_ADDR` | `value0=sample_rate_hz` |
| `0x0008` | `CUSTOM_RB_GET_ACTIVE_CHANNEL_ADDR` | `value0=enabled_channel` |
| `0x0009` | `CUSTOM_RB_GET_RX_CH1_LO_FREQ_LOW_ADDR` | `value0=rx_lo[31:0]` |
| `0x000a` | `CUSTOM_RB_GET_RX_CH1_LO_FREQ_HIGH_ADDR` | `value0=rx_lo[63:32]` |
| `0x000b` | `CUSTOM_RB_GET_TX_CH1_LO_FREQ_LOW_ADDR` | `value0=tx_lo[31:0]` |
| `0x000c` | `CUSTOM_RB_GET_TX_CH1_LO_FREQ_HIGH_ADDR` | `value0=tx_lo[63:32]` |
| `0x000f` | `CUSTOM_RB_GET_TIMING_MODE_ADDR` | `value0=time_mode` |
| `0x0010` | `CUSTOM_RB_GET_VITA_TIME_ADDR` | `value0=time[31:0]`, `value1=time[63:32]` |
| `0x0011` | `CUSTOM_RB_GET_VITA_TIME_LAST_PPS_ADDR` | `value0=pps_time[31:0]`, `value1=pps_time[63:32]` |
| `0x0012` | `CUSTOM_RB_GET_RX_PACKET` | `value0=rx_packet_timestamp/status low`，具体语义由 RTL 实现确定 |
| `0x0014` | `CUSTOM_RB_TX_STREAM_BUFFER_STATUS` | `value0=tx_buffer_status` |

`CUSTOM_SET_RX_MAX_PACKET_BYTES` 或相关 RX 包长寄存器设置的是协议包有效长度，也就是 RX DATA header 中的 `length`。主机侧 XDMA ST C2H 的 buffer slot stride 需要单独按 4096 对齐计算，不能把它写进协议 `length`。

## 8. RX DATA 包

RX DATA 包用于 FPGA 到 Host 的高速数据流，`magic_type=0x5503`。

```text
bit       63             48 47             32 31     24 23                     0
          +----------------+----------------+---------+------------------------+
0x00      | MAGIC_TYPE     | SEQ            | SID     | length[23:0]           |
          | 0x5503         |                |         | packet bytes           |
          +-------------------------------------------------------------------+
0x08      | Time Stamp[63:0], timestamp of first sample                       |
          +-------------------------------------------------------------------+
0x10      | IQ payload or test payload word 0                                  |
          +-------------------------------------------------------------------+
0x18      | IQ payload or test payload word 1                                  |
          +-------------------------------------------------------------------+
...       | ...                                                               |
          +-------------------------------------------------------------------+
```

当前测试生成器使用：

| 参数 | 值 |
| --- | --- |
| `length` | `17024` bytes |
| `sid` | `0x00` |
| `timestamp` | `0` |
| payload | 递增 32-bit 测试字 |
| 7 系列 AXIS 宽度 | 128 bit，每拍 16 bytes |
| FNIC AXIS 宽度 | 256 bit，每拍 32 bytes |

RX `seq` 必须每个 RX DATA 包自增 1，16-bit 回卷是正常行为。主机判断丢包时应使用 16-bit 差值：

```c
uint16_t lost = (uint16_t)(got_seq - expected_seq);
```

如果 `lost != 0`，表示两个有效 RX 包之间至少跳过了 `lost` 个序号。

## 9. TX DATA 包

TX DATA 包预留用于 Host 到 FPGA 的高速发射数据，建议与 RX DATA 保持相同结构，`magic_type=0x5504`。

```text
bit       63             48 47             32 31     24 23                     0
          +----------------+----------------+---------+------------------------+
0x00      | MAGIC_TYPE     | SEQ            | SID     | length[23:0]           |
          | 0x5504         |                |         | packet bytes           |
          +-------------------------------------------------------------------+
0x08      | Time Stamp[63:0], desired transmit timestamp                      |
          +-------------------------------------------------------------------+
0x10      | IQ payload word 0                                                  |
          +-------------------------------------------------------------------+
0x18      | IQ payload word 1                                                  |
          +-------------------------------------------------------------------+
...       | ...                                                               |
          +-------------------------------------------------------------------+
```

TX deframer 应检查 `magic_type/length/tlast/tkeep/seq`，并根据 timestamp 决定立即发送、定时发送或丢弃过期包。TX 流控可通过 RESP 或 `0x5505` TX FLOW 包返回。

## 10. 主机接收规则

XDMA ST C2H 在非 EOP flush 模式下，主机用户 buffer 的槽位跨度可能大于协议包有效长度。当前测试结论：

```text
packet_length = 17024
host_stride   = align_up(packet_length, 4096) = 20480
```

因此主机接收 RX DATA 时必须区分：

| 名称 | 含义 |
| --- | --- |
| `length` | 协议包有效字节数，由 FPGA header 给出 |
| `packet_stride` | 主机用户 buffer 中相邻包起点的距离 |
| `read_bytes` | 每次 read 请求的用户 buffer 大小 |
| `actual recv size` | `read()` 返回的有效 DMA 字节数，不一定等于 `read_bytes` |

推荐读取方式：

```bash
sudo ./host/fnic_rx -s $((20480*50)) -r 1000
```

当包长由 CTRL 命令修改后，主机应同步更新：

```text
packet_stride = align_up(packet_bytes, 4096)
read_bytes    = packet_stride * N
```

其中 `N` 为每次 read 希望容纳的包数。对于当前 XDMA char driver，单次 read 建议不超过 `255*4096` bytes；如果超过，driver 可能拆成多个内部传输，ST 流中间可能产生不期望的边界行为。

EOP flush 模式可用于调试包边界：

```bash
sudo ./host/fnic_rx -E -s 17024 -r 100
```

但带宽测试和长时间稳定传输应使用非 EOP flush 模式，并按 `packet_stride` 解析。

## 11. FPGA RTL 实现建议

无 MicroBlaze 架构下，FPGA 至少需要以下模块：

| 模块 | 责任 |
| --- | --- |
| `ctrl_parser` | 从 CTRL H2C AXIS 接收 32-byte 命令包，解析 header/timestamp/payload |
| `command_dispatch` | 根据 `cmd_id/sid/target` 更新内部寄存器或读取状态 |
| `resp_builder` | 生成 32-byte RESP 包，返回原 `seq/sid/cmd_id` 和状态 |
| `rx_framer` | 根据配置把 IQ 或测试数据封成 RX DATA 包 |
| `tx_deframer` | 解析 TX DATA 包，输出 IQ 数据和 timestamp |
| `counter_bank` | 维护错误计数、包计数、丢弃计数、状态寄存器 |

CTRL 解析最小状态机：

```text
IDLE
  wait ctrl_tvalid
RC_HEAD
  latch header and timestamp
  check magic_type == 0x5501, length == 32
RC_PAYLOAD
  latch cmd_id/flags/target/arg0/arg1
  require tlast at end of command
EXEC
  execute simple register command, or wait one/few cycles for submodule ack
RESP
  send one 32-byte response packet on RESP C2H
DUMP
  discard malformed CTRL until tlast
```

当 AXIS 位宽为 256 bit 时，32-byte CTRL/RESP 可以在一拍内完成，`tkeep` 应为全 1；当 AXIS 位宽为 128 bit 时，32-byte CTRL/RESP 使用两拍传输，第二拍拉高 `tlast`。

## 12. 错误处理和同步

主机侧：

| 现象 | 处理 |
| --- | --- |
| 第一次读到 payload 中间 | 扫描下一个有效 header，计入 `sync_drops`，不算正式丢包 |
| `seq` 跳变 | 计入 `seq_jumps/lost_packets` |
| `magic_type` 错误 | 扫描重同步，计入 `bad_headers` |
| `length` 超过配置最大值 | 丢弃并重同步 |
| RESP 超时 | 重发 CTRL 或上报控制链路错误 |

FPGA 侧：

| 现象 | 处理 |
| --- | --- |
| CTRL magic 错误 | 丢弃到 `tlast`，增加错误计数 |
| CTRL length 错误 | 若能获取 `seq/sid`，返回 `BAD_LENGTH` |
| 未知 cmd | 返回 `BAD_CMD` |
| 命令执行中收到新 CTRL | 若不支持队列，返回 `BUSY` 或通过 `ctrl_tready` 背压 |
| RX 下游 `tready` 拉低 | 必须保持当前包的 `tdata/tkeep/tlast/tvalid` 稳定，直到握手完成 |

## 13. 示例

设置 RX 包长为 17024：

```text
CTRL:
  magic_type = 0x5501
  seq        = 0x0100
  sid        = 0x00
  length     = 32
  timestamp  = 0
  cmd_id     = 0x0002  (WRITE_REG)
  flags      = write
  target     = 0
  arg0       = 0x0018  (CUSTOM_SET_RX_MAX_PACKET_BYTES)
  arg1       = 17024   (value64[31:0])
  arg2       = 0

RESP:
  magic_type = 0x5502
  seq        = 0x0100
  sid        = 0x00
  length     = 32
  cmd_id     = 0x0002
  status     = 0x0000
```

启动 RX：

```text
CTRL:
  cmd_id = 0x0002  (WRITE_REG)
  flags  = write
  arg0   = 0x001b  (CUSTOM_SET_START_RX)
  arg1   = 0x00000001
  arg2   = 0x00000000

RESP:
  cmd_id = 0x0002
  status = OK
```

读取 FPGA 时间戳：

```text
CTRL:
  cmd_id = 0x0003  (READ_REG)
  flags  = read
  arg0   = 0x0010  (CUSTOM_RB_GET_VITA_TIME_ADDR)
  arg1   = 0
  arg2   = 0

RESP:
  cmd_id = 0x0003
  status = OK
  value0 = timestamp[31:0]
  value1 = timestamp[63:32]
```

## 14. 待确认项

以下内容需要在 RTL 和 host library 实现前最终确认：

1. 正式 FNIC 工程中 RESP 和 RX 的 C2H 通道编号是否固定为 `c2h_0` 和 `c2h_1`。
2. 若后续仍需要支持旧 UDP 24-byte CTRL，应在单独分支或独立适配层实现；当前主线协议只接收 32-byte CTRL/RESP。
3. `sid` 的分配表，例如全局控制、RX0/RX1、TX0/TX1、debug/status。
4. RX/TX payload 的 IQ 格式，例如 `int16 I + int16 Q`、通道交织顺序和采样点数量计算方式。
5. 是否需要 CTRL 命令队列；如果不需要，FPGA 可用 `ctrl_tready` 或 `BUSY` 限制并发。
6. TX FLOW `0x5505` 是否单独实现，还是先通过 RESP/GET_STATUS 查询流控状态。
