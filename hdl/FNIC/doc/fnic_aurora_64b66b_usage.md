# FNIC Aurora 64B/66B IP 使用说明

本文记录 FNIC 前传卡中 Aurora 64B/66B IP 的基本用法。当前目标是先把 Aurora 作为 FNIC 和外部 SDR 之间的高速串行接口，后续再把 XDMA 数据面、FNIC 命令面和 Aurora 链路状态统一接入前传卡控制逻辑。

## 参考资料

- `doc/pg074-aurora-64b66b-en-us-13.0.pdf`: Aurora 64B/66B Product Guide，主要参考手册。
- `doc/ds815_aurora_64b66b.pdf`: 较老版本数据手册，可作为概念补充。
- `doc/vendor/amd_xilinx/ug578-ultrascale-gty-transceivers.pdf`: GTY 收发器架构说明。
- `doc/vendor/amd_xilinx/ug575-ultrascale-pkg-pinout.pdf`: KU5P 封装、GTY quad/channel、管脚映射。
- `fnic_xdma/aurora_64b66b_0_ex/imports/aurora_64b66b_0_exdes.v`: Vivado 生成的 Aurora example design。
- `fnic_xdma/aurora_loop/aurora_loop.xpr`: 当前新建的 Aurora loop Vivado 工程。

## 当前 IP 配置

从 `aurora_loop` 工程的 XCI 看，当前 Aurora IP 配置如下：

| 项目 | 当前值 |
| --- | --- |
| 协议 | Aurora 64B/66B |
| 数据流 | Duplex |
| 用户接口 | AXI4-Stream Streaming |
| Lane 数 | 4 |
| 单 lane 线速 | 25 Gbps |
| 参考时钟 | 156.25 MHz |
| Transceiver | GTY |
| 起始 Quad | `Quad_X0Y2` |
| 使用通道 | `X0Y8 X0Y9 X0Y10 X0Y11` |
| Refclk 来源 | `MGTREFCLK0_of_Quad_X0Y2` |
| Flow Control | None |
| CRC | Disabled |
| DRP | Disabled |
| GT refclk | differential |
| init clock | single-ended |

理论串行总线速率为：

```text
25 Gbps/lane * 4 lanes = 100 Gbps line rate
```

64B/66B 编码后的理想数据效率约为：

```text
64 / 66 = 96.97%
100 Gbps * 64 / 66 = 96.97 Gbps
```

实际可用吞吐还要扣除 Aurora 时钟补偿、空闲字符、协议封装、上游/下游 FIFO、跨时钟域、外部 SDR 数据组织等开销。

## 核心端口分组

Aurora IP 对 FNIC 逻辑最重要的是五类端口：用户数据、串行 GT、时钟、复位/控制、状态/错误。

### 用户发送接口

发送方向是从 FNIC 逻辑进入 Aurora，再从 GT TX 发到外部 SDR。

```verilog
s_axi_tx_tdata
s_axi_tx_tvalid
s_axi_tx_tready
```

当前配置是 Streaming interface，所以 example design 中没有 `tlast/tkeep`。数据宽度由 lane 数决定，当前 4 lane 配置对应 256 bit：

```verilog
wire [0:255] tx_tdata_i;
wire         tx_tvalid_i;
wire         tx_tready_i;
```

发送规则：

- 只有 `s_axi_tx_tvalid && s_axi_tx_tready` 同时为 1 时，Aurora 才采样一拍数据。
- `s_axi_tx_tready` 可能因为时钟补偿、链路未就绪或内部状态暂时拉低。
- FNIC 发送侧必须支持 AXI-Stream 反压，不能假设 `tready` 恒为 1。
- 只有 `channel_up == 1` 后才允许发送有效业务数据。

### 用户接收接口

接收方向是从外部 SDR 经过 Aurora RX 输出到 FNIC 逻辑。

```verilog
m_axi_rx_tdata
m_axi_rx_tvalid
```

当前 Streaming 配置下 example design 中没有 `m_axi_rx_tready`。PG074 里也明确说明 Aurora RX 用户接口没有内建用户侧反压端口；如果下游无法持续接收，就需要在 Aurora 后面自己加 FIFO 或启用 Aurora flow control 相关能力。

接收规则：

- `m_axi_rx_tvalid == 1` 时，`m_axi_rx_tdata` 有效。
- `m_axi_rx_tvalid` 可能在帧/流中间暂停。
- 下游 FNIC 数据路径必须能在 `user_clk_out` 域内及时接收，或者先进入异步 FIFO。
- 如果要跨到 XDMA `bus_clk` 域，必须使用 CDC FIFO。

### GT 串行接口

连接外部 SDR 的高速差分收发器：

```verilog
rxp
rxn
txp
txn
```

当前 4 lane 配置对应：

```verilog
input  [0:3] rxp;
input  [0:3] rxn;
output [0:3] txp;
output [0:3] txn;
```

约束时需要把这些端口绑定到 KU5P 对应的 GTY channel 管脚。当前 IP 选择的是 `X0Y8~X0Y11`，属于 `Quad_X0Y2`。具体封装管脚应查 UG575 或 Vivado Device View。

### QSFP 低速管理信号

QSFP 接口除了高速差分线，还需要低速管理信号来控制模块上电、复位、低功耗模式、模块在位检测、中断和 I2C 访问。高速差分线直接连接 GT/Aurora；低速信号由普通 FPGA IO 控制或采样。

常见 QSFP 低速信号如下：

| 信号 | 方向 | 有效电平 | 正常值 | 作用 |
| --- | --- | --- | --- | --- |
| `QSFP0_MODSELL` | FPGA 输出 | 低有效 | `1'b0` | 选中该 QSFP 模块接入 I2C |
| `QSFP0_RESETL` | FPGA 输出 | 低有效 | `1'b1` | QSFP 模块复位控制，正常释放复位 |
| `QSFP0_LPMODE` | FPGA 输出 | 高有效 | `1'b0` | 低功耗模式控制，正常高速工作时退出低功耗 |
| `QSFP0_MODPRSL` | FPGA 输入 | 低有效 | 读到 `0` 表示模块插入 | 模块在位检测 |
| `QSFP0_INTL` | FPGA 输入 | 低有效 | 正常为 `1` | 模块中断、告警或状态变化提示 |
| `QSFP0_I2C_SCL` | FPGA 双向/开漏 | I2C | 空闲高 | I2C 时钟 |
| `QSFP0_I2C_SDA` | FPGA 双向/开漏 | I2C | 空闲高 | I2C 数据 |

最小 bring-up 时可以先固定输出：

```verilog
assign qsfp0_modsell = 1'b0; // 选中模块
assign qsfp0_resetl  = 1'b1; // 不复位
assign qsfp0_lpmode  = 1'b0; // 退出低功耗，允许高速链路工作
```

`MODPRSL` 和 `INTL` 是异步输入，建议同步到 `sys_clk` 或 `init_clk` 后再使用：

```verilog
wire qsfp0_present = ~qsfp0_modprsl_sync;
wire qsfp0_irq     = ~qsfp0_intl_sync;
```

I2C 的 `SCL/SDA` 必须按开漏方式控制。原理图上通常已经有 4.7 kOhm 上拉到 `VCC_3V3`，FPGA 侧只能拉低，不能强推高：

```verilog
assign qsfp0_i2c_scl = scl_oe_low ? 1'b0 : 1'bz;
assign qsfp0_i2c_sda = sda_oe_low ? 1'b0 : 1'bz;
```

不要这样驱动 I2C：

```verilog
assign qsfp0_i2c_sda = 1'b1; // 不推荐，I2C 应该靠上拉变高
```

推荐 QSFP + Aurora 上电顺序：

```text
1. FPGA 配置完成，sys_clk/init_clk 稳定。
2. GT refclk 稳定，例如当前 Aurora 配置使用 156.25 MHz MGT refclk。
3. QSFP 输出保持到安全状态：
   MODSELL = 0
   RESETL  = 0
   LPMODE  = 0
4. 等待若干毫秒，保证 QSFP 电源稳定。
5. 读取 MODPRSL：
   MODPRSL = 0 表示模块已插入。
6. 释放 QSFP 复位：
   RESETL = 1
7. 保持 LPMODE = 0，使模块进入正常功耗/高速工作模式。
8. 通过 I2C 读取 QSFP EEPROM/状态寄存器。
   常见 QSFP 管理 7-bit I2C 地址为 0x50。
9. 确认模块 ready、无关键告警后，释放 Aurora：
   reset_pb = 0
   pma_init 做初始化脉冲或释放。
10. 等待 Aurora 状态：
   lane_up 全 1
   channel_up = 1
11. 开始发送/接收真实业务数据。
```

初期没有 I2C master 时，也可以先固定 `MODSELL=0`、`RESETL=1`、`LPMODE=0`，然后用 ILA 观察 `MODPRSL`、`INTL`、`lane_up` 和 `channel_up`。等高速链路能起来后，再补 I2C master 读取模块类型、温度、电压、LOS/TX fault 等状态。

### 参考时钟和用户时钟

GT 参考时钟：

```verilog
gt_refclk1_p
gt_refclk1_n
```

当前配置为 156.25 MHz 差分参考时钟，来源是 `MGTREFCLK0_of_Quad_X0Y2`。

Aurora 输出的用户时钟：

```verilog
user_clk_out
sync_clk_out
tx_out_clk
init_clk
```

使用建议：

- `init_clk` 用稳定的板级管理时钟，常见为 100 MHz 或配置时指定的 init clock。
- `user_clk_out` 是 Aurora 用户 AXI-Stream 接口所在时钟域。
- 连接 `s_axi_tx_*`、`m_axi_rx_*` 的业务逻辑应优先运行在 `user_clk_out` 域。
- 如果业务逻辑来自 XDMA `bus_clk`，必须用异步 FIFO 做 CDC。

### 复位和控制

常用控制端口：

```verilog
reset_pb
pma_init
power_down
loopback
```

example design 中的典型连接：

```verilog
assign power_down_i = 1'b0;
assign loopback_i   = 3'b000;
```

含义：

- `power_down = 0`: 正常工作，不进入低功耗。
- `loopback = 3'b000`: 关闭 GT 内部 loopback，使用真实外部链路。
- `reset_pb`: Aurora core 逻辑复位。
- `pma_init`: GT/PMA 复位或重新初始化，链路训练异常时可脉冲拉高。

`reset_pb` 和 `pma_init` 都是高有效复位/初始化类信号，但作用层级不同：

| 信号 | 正常工作值 | 作用 | 使用建议 |
| --- | --- | --- | --- |
| `reset_pb` | `1'b0` | 复位 Aurora core、协议状态机和用户接口相关逻辑 | 适合做普通链路逻辑复位 |
| `pma_init` | `1'b0` | 重新初始化 GT/PMA 物理层和收发器链路 | 适合上电初始化、链路异常恢复或手动重训 |

早期 bring-up 时可以用同一个复位信号同时驱动两者：

```verilog
assign reset_pb = aurora_reset;
assign pma_init = aurora_reset;
```

这种接法简单，适合先确认 GT refclk、lane、channel 是否能起来。但正式设计中建议拆开：

```verilog
assign reset_pb = sys_reset | sw_aurora_core_reset;
assign pma_init = sys_reset | sw_aurora_pma_init_pulse;
```

原因是 `pma_init` 比 `reset_pb` 更重。每次触发 `pma_init` 都会让 GT/PMA 重新初始化，链路恢复时间更长；而很多普通协议状态问题只需要拉 `reset_pb`。另外，软件触发的 `pma_init` 最好做成固定宽度脉冲，例如保持 1024 个 `init_clk` 周期，而不是让软件长时间保持为 1。

建议 FNIC 后续寄存器中至少提供：

| 寄存器位 | 用途 |
| --- | --- |
| `aurora_reset` | 拉高 `reset_pb` |
| `aurora_pma_init` | 触发 GT/PMA 重新初始化 |
| `aurora_power_down` | 控制 `power_down`，调试阶段默认 0 |
| `aurora_loopback[2:0]` | GT loopback 调试，正常工作为 0 |

## 状态和错误信号

Aurora 链路能否用于业务数据，主要看：

```verilog
channel_up
lane_up
hard_err
soft_err
```

含义：

- `lane_up[n]`: 第 n 条 lane 已初始化。
- `channel_up`: 整个 Aurora channel 已完成初始化，可以传输业务数据。
- `hard_err`: 严重错误，通常需要复位或重新初始化链路。
- `soft_err`: 可恢复错误，建议计数并上报。

FNIC 后续应该把这些信号接入 32 字节命令协议的状态寄存器，例如：

| 寄存器 | 建议内容 |
| --- | --- |
| `REG_AURORA_STATUS` | `channel_up`、`lane_up[3:0]`、`hard_err`、`soft_err` |
| `REG_AURORA_ERR_COUNT` | soft/hard/data error 计数 |
| `REG_AURORA_CTRL` | reset、pma_init、loopback、power_down |

## Example Design 的学习重点

当前 example design 的结构很适合拆开学习：

```text
frame_gen -> s_axi_tx_* -> Aurora core -> GT TX
GT RX -> Aurora core -> m_axi_rx_* -> frame_check
```

关键文件：

- `aurora_64b66b_0_exdes.v`: 顶层例化、复位、时钟、状态连接。
- `aurora_64b66b_0_frame_gen.v`: AXI4-Stream TX 数据产生器。
- `aurora_64b66b_0_frame_check.v`: AXI4-Stream RX 数据检查器。
- `aurora_64b66b_0_tb.v`: 仿真 testbench。
- `aurora_64b66b_0_exdes.xdc`: example design 约束模板。

建议阅读顺序：

1. 先看 `aurora_64b66b_0_exdes.v` 中 Aurora IP 的例化端口。
2. 再看 `frame_gen` 如何等待 `channel_up` 后发 `tvalid/tdata`。
3. 再看 `frame_check` 如何根据 `rx_tvalid/rx_tdata` 检查数据。
4. 最后看 testbench 如何连 TX/RX，实现仿真 loopback。

## FNIC 前传卡集成建议

后续集成到 FNIC 前传卡时，建议把 Aurora 分成三个层次。

### 1. Aurora PHY/Link Wrapper

封装 Aurora IP 本体，只暴露干净接口：

```verilog
module fnic_aurora_link (
    input  wire        init_clk,
    input  wire        reset,
    input  wire        pma_init,

    input  wire        gt_refclk_p,
    input  wire        gt_refclk_n,
    input  wire [3:0]  rxp,
    input  wire [3:0]  rxn,
    output wire [3:0]  txp,
    output wire [3:0]  txn,

    output wire        user_clk,
    output wire        channel_up,
    output wire [3:0]  lane_up,
    output wire        hard_err,
    output wire        soft_err,

    input  wire [255:0] s_axis_tdata,
    input  wire         s_axis_tvalid,
    output wire         s_axis_tready,

    output wire [255:0] m_axis_tdata,
    output wire         m_axis_tvalid
);
```

这样上层 FNIC 逻辑不用直接碰 Aurora 的大量 GT/QPLL/DRP 细节。

### 2. 数据适配层

负责在 FNIC 内部数据格式和 Aurora Streaming 数据之间转换：

- 把 IQ/sample payload 打包成 256-bit AXI-Stream。
- 给外部 SDR 定义固定帧头、时间戳、流 ID、长度、序号。
- 在 RX 方向解析外部 SDR 发来的 Aurora 数据。
- 处理 `s_axis_tready` 反压。
- 处理 `m_axis_tvalid` 间歇。

如果外部 SDR 也使用类似 FNIC 的 32 字节控制包和数据包头，建议复用现有 `fnic_xdma_protocol.md` 中的包结构思想。

### 3. 控制/状态寄存器层

用现有 FNIC 32 字节命令格式控制 Aurora：

- 查询 `channel_up/lane_up`。
- 清错误计数。
- 触发 `pma_init`。
- 设置 loopback。
- 开关前传 TX/RX 数据流。
- 配置外部 SDR 的链路模式或流 ID。

## 上电和链路 bring-up 流程

建议的最小 bring-up 流程：

1. 提供稳定的 `init_clk` 和 GT refclk。
2. 保持 `power_down = 0`，`loopback = 0`。
3. 释放系统复位。
4. 对 `pma_init` 做一次有效脉冲，或按 example design 的 reset FSM 控制。
5. 等待所有 `lane_up` 变为 1。
6. 等待 `channel_up` 变为 1。
7. 开始发送 test pattern。
8. RX 端检查 pattern、序号和错误计数。
9. 确认无 `hard_err`，`soft_err` 可接受后，再接入真实 SDR payload。

## 调试 checklist

ILA 建议至少抓这些信号：

```text
channel_up
lane_up[3:0]
hard_err
soft_err
pma_init
reset_pb
user_clk alive counter
s_axi_tx_tdata[63:0]
s_axi_tx_tvalid
s_axi_tx_tready
m_axi_rx_tdata[63:0]
m_axi_rx_tvalid
```

常见问题：

- `lane_up` 不起来：优先查 GT refclk、GT 管脚约束、lane 极性、外部光模块/线缆、远端是否发送。
- `lane_up` 起但 `channel_up` 不起：查 lane 顺序、远端 Aurora 配置是否一致、line rate/refclk/lane count 是否一致。
- `channel_up` 起但无 RX 数据：查远端是否发数据、Aurora 是 Streaming 还是 Framing、用户逻辑是否在 `user_clk_out` 域。
- TX 数据丢失：查是否正确遵守 `s_axi_tx_tready` 反压。
- RX 下游丢数据：当前 RX 没有 `tready`，必须保证下游持续接收或增加 FIFO。

## 和外部 SDR 对接时必须一致的参数

FNIC 和外部 SDR 两端必须匹配：

- Aurora 64B/66B，而不是 8B/10B。
- Duplex/Simplex 模式。
- Streaming/Framing 用户接口语义。
- Lane 数：当前 4 lane。
- 每 lane line rate：当前 25 Gbps。
- GT refclk：当前 156.25 MHz。
- GT lane 顺序和物理连接。
- Scrambler/CRC/flow control 等选项。
- 是否使用 loopback 或 polarity inversion。

只要其中一个参数不一致，通常表现为 `lane_up` 或 `channel_up` 无法稳定。
