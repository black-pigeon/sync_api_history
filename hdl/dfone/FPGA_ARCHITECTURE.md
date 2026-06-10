# DFONE FPGA Architecture

本文档说明 DFONE FPGA 工程的整体实现方式、主要数据流、控制流、寄存器接口以及各 HDL 模块职责。当前工程顶层为 `system_top`，目标器件为 Zynq UltraScale+ `XCZU5EV-2SFVC784I`，Vivado 版本为 `2022.2`。

## 1. 工程总体结构

DFONE FPGA 由 PS 侧 ZynqMP 处理系统、ADI AD9361 接口 IP、中心控制 AXI-Lite IP、相位补偿链路、采样缓冲链路和 AXI DMA 组成。PL 负责 4 片 AD9361 的并行 IQ 接收、内部校准信号发送、8 路 IQ 相位补偿、采样打包和 DMA 输出；PS 侧 Linux 程序负责配置 AD9361、设置中心控制寄存器、启动 DMA，并通过网络服务把 IQ 数据发送给上位机。

顶层数据路径可以概括为：

```text
4 x AD9361 LVDS RX
        |
        v
ADI axi_ad9361 IP x4
        |
        v
ad9361_clock_convert
  - 每片 AD9361 独立时钟域 -> radio_clk 域
  - ch2 TX 数据从 radio_clk 域 -> AD9361 TX 时钟域
        |
        v
8 路 CS16 IQ
        |
        +----------------------------+
        |                            |
        v                            v
原始 IQ                         multi_channel_phase_compensation
                                 phase_compensation x8
                                      |
                                      v
                                 校准后 IQ
        |                            |
        +------------- dma_src_sel --+
                      |
                      v
pingpong_fifo_wrapper
  - 8 路 IQ 打包为 256-bit AXI-Stream
  - radio_clk -> bus_clk 异步 FIFO
                      |
                      v
AXI DMA S2MM -> DDR
                      |
                      v
PS/Linux 网络服务 -> Host GUI/API
```

控制路径可以概括为：

```text
Host GUI/API
   |
   v
板端 init_ad9361_dfone 服务
   |
   +-- AD9361 SPI/ADI axi_ad9361 控制
   |
   +-- AXI DMA 控制
   |
   +-- AXI-Lite center_control @ 0x8005_0000
        |
        +-- baseband reset / capture trigger / capture length
        +-- RF switch select / DMA source select
        +-- factory phase / switch phase
        +-- reference clock mux / TX PA / user GPIO
```

### 1.1 FPGA 工程架构图

```mermaid
flowchart LR
    Host["Host GUI / CLI / Public API"]
    Net["板端网络服务\ninit_ad9361_dfone"]

    subgraph PS["ZynqMP PS / Linux"]
        App["应用层控制\nAD9361 / 校准 / 采集流程"]
        Mem["DDR Buffer"]
        SPI["EMIO SPI0"]
        GPIO["EMIO GPIO"]
        HPMLPD["M_AXI_HPM0_LPD\nAXI-Lite Master"]
        HPC0["S_AXI_HPC0_FPD\nDMA DDR Port"]
    end

    subgraph PL["FPGA PL"]
        subgraph BD["dfone_ps_bd Block Design"]
            AXIL["ps_axi_periph\nAXI-Lite Interconnect"]
            DMA["axi_dma_0\nS2MM 256-bit"]
            SMC["axi_smc\nSmartConnect"]
            AD0["axi_ad9361_0"]
            AD1["axi_ad9361_1"]
            AD2["axi_ad9361_2\nRX + TX"]
            AD3["axi_ad9361_3"]
        end

        CTRL["center_control_v1_0\n0x8005_0000"]
        CALSRC["internal_cal_src\nZC / DDS TX ref"]
        CDC["ad9361_clock_convert\nAD9361 clk -> radio_clk"]
        PHASE["multi_channel_phase_compensation\n8ch phase rotate"]
        MUX["dma_src_sel\n0 raw / 1 compensated"]
        FIFO["pingpong_fifo_wrapper\nradio_clk -> bus_clk"]
        RF["RF switch / ref clk / TX PA / user GPIO"]
    end

    subgraph RFIC["RF Front-End"]
        R0["AD9361 CH0"]
        R1["AD9361 CH1"]
        R2["AD9361 CH2\nTX calibration source"]
        R3["AD9361 CH3"]
        SW["RF Switch Matrix"]
        ADF["ADF4002"]
    end

    Host <-->|TCP command / IQ data| Net
    Net <--> App
    App --> HPMLPD
    HPMLPD --> AXIL
    AXIL --> AD0
    AXIL --> AD1
    AXIL --> AD2
    AXIL --> AD3
    AXIL --> DMA
    AXIL --> CTRL

    SPI --> R0
    SPI --> R1
    SPI --> R2
    SPI --> R3
    SPI --> ADF
    GPIO --> R0
    GPIO --> R1
    GPIO --> R2
    GPIO --> R3

    R0 -->|LVDS RX| AD0
    R1 -->|LVDS RX| AD1
    R2 -->|LVDS RX| AD2
    R3 -->|LVDS RX| AD3
    AD0 --> CDC
    AD1 --> CDC
    AD2 --> CDC
    AD3 --> CDC

    CTRL -->|tx_cal_send_en / cal_src_sel| CALSRC
    CALSRC --> CDC
    CDC -->|TX IQ| AD2
    AD2 -->|LVDS TX| R2

    CDC -->|raw 8ch IQ| MUX
    CDC -->|raw 8ch IQ| PHASE
    CTRL -->|cal_phase / switch_phase| PHASE
    PHASE -->|compensated 8ch IQ| MUX
    CTRL -->|dma_src_sel| MUX
    MUX --> FIFO
    FIFO -->|AXI-Stream 256-bit| DMA
    DMA --> SMC
    SMC --> HPC0
    HPC0 --> Mem
    Mem --> App

    CTRL --> RF
    RF --> SW
    RF --> ADF
```

### 1.2 采集数据流图

```mermaid
flowchart TD
    A["Host 请求采集 N frames"] --> B["板端软件写 capture_sample_len=N"]
    B --> C["板端软件脉冲 sample_capture_en"]
    C --> D["pingpong_fifo 锁存采集长度"]
    D --> E["radio_clk 域连续接收 8ch IQ"]
    E --> F{"dma_src_sel"}
    F -->|0| G["原始 IQ\nchX_sample_rx_ext_*"]
    F -->|1| H["相位补偿后 IQ\nchX_adc_comp_*"]
    G --> I["打包 256-bit AXI-Stream"]
    H --> I
    I --> J["异步 FIFO\nradio_clk -> bus_clk"]
    J --> K["AXI DMA S2MM"]
    K --> L["DDR Buffer"]
    L --> M["板端网络服务发送 IQ payload"]
    M --> N["Host GUI/API 显示或保存"]
```

### 1.3 校准控制流图

```mermaid
flowchart TD
    A["开始校准"] --> B["使能 TX PA"]
    B --> C["使能 internal_cal_src"]
    C --> D["rf_switch_sel=0\n内部校准路径"]
    D --> E["dma_src_sel=0\n采原始 IQ"]
    E --> F["采集内部路径 IQ"]
    F --> G["软件计算 CH1..CH7 相对 CH0 相位"]
    G --> H["写 ch01..ch07_cal_phase"]
    H --> I["rf_switch_sel=1\n外部/天线路径"]
    I --> J["采集外部路径 IQ"]
    J --> K["软件计算 external_phase"]
    K --> L["switch_phase_delta = external - internal"]
    L --> M["写 ch1..ch7_switch_phase"]
    M --> N["dma_src_sel=1\n正常输出补偿后 IQ"]
```

## 2. 顶层模块 `system_top`

文件：`hdl/dfone/lib/system_top.v`

`system_top` 是整个 PL 工程顶层，负责把板级引脚、Block Design wrapper 和自研处理链路连接起来。主要职责如下：

- 连接 PS DDR、MIO、复位、时钟等 ZynqMP 固定 IO。
- 连接 4 片 AD9361 的 LVDS RX 接口，其中 CH2 同时连接 TX LVDS 接口。
- 将 PS EMIO SPI0 分配到 4 片 AD9361 和 ADF4002。
- 通过 EMIO GPIO 控制 AD9361 resetb 和 MCS sync。
- 实例化内部校准源 `internal_cal_src`，产生 TX 校准 IQ。
- 实例化 `ad9361_clock_convert`，把 4 片 AD9361 的 IQ 数据统一到 `radio_clk` 域。
- 实例化 `center_control_v1_0_S00_AXI`，提供 PS 可写的控制寄存器。
- 实例化 `multi_channel_phase_compensation`，对 8 个接收通道执行相位旋转。
- 根据 `dma_src_sel` 选择 DMA 输出原始 IQ 或补偿后 IQ。
- 实例化 `pingpong_fifo_wrapper`，将 8 路 IQ 打包成 AXI-Stream 并跨到 `bus_clk`。
- 实例化 `dfone_ps_bd_wrapper`，接入 PS、AXI DMA、ADI IP 和 AXI interconnect。
- 输出 RF switch、TX PA、参考时钟选择、用户 GPIO 等板级控制信号。
- 实例化 ILA，用于观测 SPI、GPIO、开关控制、DMA 源选择等调试信号。

### 2.1 AD9361 通道映射

工程中 4 片 AD9361 每片提供两路 RX，因此总共形成 8 路 IQ：

| 逻辑通道 | 来源 |
| --- | --- |
| CH0 | AD9361-0 RX1：`ch0_sample_rx_ext_i0/q0` |
| CH1 | AD9361-0 RX2：`ch0_sample_rx_ext_i1/q1` |
| CH2 | AD9361-1 RX1：`ch1_sample_rx_ext_i0/q0` |
| CH3 | AD9361-1 RX2：`ch1_sample_rx_ext_i1/q1` |
| CH4 | AD9361-2 RX1：`ch2_sample_rx_ext_i0/q0` |
| CH5 | AD9361-2 RX2：`ch2_sample_rx_ext_i1/q1` |
| CH6 | AD9361-3 RX1：`ch3_sample_rx_ext_i0/q0` |
| CH7 | AD9361-3 RX2：`ch3_sample_rx_ext_i1/q1` |

CH0 作为相位参考通道，不做相位旋转；CH1..CH7 相对 CH0 做补偿。

### 2.2 DMA 数据格式

每个采样点打包 8 个通道，每个通道为 `I16 + Q16`，总宽度 256 bit：

```text
adc_tdata[255:0] =
{
  ch7_q, ch7_i,
  ch6_q, ch6_i,
  ch5_q, ch5_i,
  ch4_q, ch4_i,
  ch3_q, ch3_i,
  ch2_q, ch2_i,
  ch1_q, ch1_i,
  ch0_q, ch0_i
}
```

在上位机和 public API 中，payload 表示为 CS16 little-endian interleaved channels：

```text
CH0_I, CH0_Q, CH1_I, CH1_Q, ... CH7_I, CH7_Q
```

每帧 8 通道 x 2 分量 x 16 bit = 32 bytes。

## 3. PS Block Design `dfone_ps_bd`

文件：`hdl/dfone/scripts/vivado/create_dfone_bd.tcl`

Block Design 由 Tcl 脚本重建，主要包含：

- `zynq_ultra_ps_e`：ZynqMP PS，提供 DDR、MIO、EMIO GPIO、EMIO SPI0、UART、PL clocks 和 AXI master/slave 端口。
- `axi_ad9361_0..3`：ADI AD9361 接口 IP，每片 AD9361 一个实例。
- `axi_dma_0`：Xilinx AXI DMA，用 S2MM 通道把 `multi_chan_rx` AXI-Stream 写入 DDR。
- `axi_smc`：SmartConnect，将 AXI DMA memory mapped master 连接到 PS `S_AXI_HPC0_FPD`。
- `ps_axi_periph`：AXI interconnect，把 PS `M_AXI_HPM0_LPD` 分发到 AD9361、DMA 和中心控制寄存器。
- `proc_sys_reset`：不同时钟域的复位同步。
- `xlconcat`：将 DMA 中断拼接到 PS IRQ。

### 3.1 主要时钟

| 时钟 | 来源 | 典型频率 | 用途 |
| --- | --- | --- | --- |
| `axil_clk` | PS PL0 | 100 MHz | AXI-Lite、AD9361 控制、DMA lite、center_control |
| `bus_clk` | PS PL1 | 250 MHz | AXI DMA S2MM、AXI-Stream、SmartConnect |
| `delay_clk` | PS PL2 | 300 MHz | AD9361 IDELAY reference |
| `radio_clk` | CH0 AD9361 RX clock 分频 | 由 `ad9361_clock_convert` 产生 | 8 路 IQ 统一处理域 |

### 3.2 地址映射

| 外设 | 基地址 | 范围 | 说明 |
| --- | --- | --- | --- |
| `axi_dma_0/S_AXI_LITE` | `0x8004_0000` | `0x10000` | AXI DMA 控制寄存器 |
| `m_sdr_ctrl/Reg` | `0x8005_0000` | `0x10000` | DFONE 中心控制寄存器 |
| AXI DMA DDR 访问 | `0xC000_0000` 起 | `0x2000_0000` | DMA 通过 PS HPC0 访问 DDR/QSPI aperture |

## 4. 中心控制模块 `center_control_v1_0_S00_AXI`

文件：`hdl/dfone/lib/center_control_1.0/center_control_v1_0_S00_AXI.v`

该模块是 DFONE PL 自定义控制寄存器模块，通过 AXI4-Lite 暴露给 PS，基地址为 `0x8005_0000`。板端软件通过 `/dev/mem` mmap 访问该区域。

### 4.1 寄存器映射

| Offset | 名称 | 方向 | 位域 | 功能 |
| --- | --- | --- | --- | --- |
| `0x00` | `baseband_adc_sync_rst` | W | bit0 | 拉高产生 AD9361 baseband 同步复位 |
| `0x04` | `phase_cal_done` | R | bit0 | 相位校准完成状态，当前顶层未实际驱动复杂状态 |
| `0x08` | `multi_channle_sync_en` | W | bit0 | 多通道同步使能预留 |
| `0x0C` | `tx_cal_send_en` | W | bit0 | 内部 TX 校准源输出使能 |
| `0x10` | `cal_src_sel` | W | bit0 | TX 校准源选择：0=ZC ROM，1=DDS tone |
| `0x14` | `sample_capture_en` | W | bit0 | 采样启动脉冲 |
| `0x18` | `capture_sample_len` | W/R | [31:0] | 本次采集帧数，每帧 8 通道 IQ |
| `0x1C..0x34` | `ch1..ch7_switch_phase` | W/R | [15:0] signed | 外部/内部 RF switch 相位补偿 |
| `0x38..0x50` | `ch01..ch07_cal_phase` | W/R | [15:0] signed | 工厂/内部校准得到的通道相位补偿 |
| `0x54` | `ref_clk_sel` | W/R | [1:0] | 参考时钟选择，输出到 `ref_clk_sel1/0` |
| `0x58..0x6C` | reserved | W/R | - | 预留用户相位寄存器，目前未接入 |
| `0x70` | `rf_switch_sel` | W/R | [3:0] | RF 开关路径选择 |
| `0x74` | `dma_src_sel` | W/R | bit0 | DMA 源选择：0=原始 IQ，1=相位补偿后 IQ |
| `0x78` | `tx_pa_en` | W/R | bit0 | TX PA 使能 |
| `0x7C` | `user_gpio` | W/R | [11:0] | 12 路用户 GPIO 输出 |

`phase` 寄存器的单位不是度，而是 16-bit 相位计数。当前实现以 16384 counts 表示 360°，因此：

```text
counts = degrees / 360 * 16384
degrees = counts * 360 / 16384
```

寄存器有效范围按有符号相位处理，通常使用 `[-8192, 8191]` 表示 `[-180°, +180°)`。

## 5. AD9361 接口与时钟域转换

文件：`hdl/dfone/lib/ad9361_clock_convert.v`

ADI `axi_ad9361` IP 负责 AD9361 LVDS 接口收发、IDELAY、PN/接口状态和 AXI-Lite 配置。由于 4 片 AD9361 各自输出 `l_clk`，工程中使用 `ad9361_clock_convert` 将所有 RX IQ 数据统一搬移到一个公共处理时钟域 `radio_clk`。

主要逻辑：

- 以 CH0 AD9361 RX clock 为基准。
- 使用 `BUFR_DIVIDE("4")` 从 CH0 AD9361 clock 生成 `sdr_clk`，再通过 BUFG 输出 `radio_clk`。
- 每片 AD9361 的 RX 数据通过 `ad9361_clock_convert_fifo` 从各自 `chX_ad9361_clk` 跨到 `radio_clk`。
- 4 片 AD9361 每片一次写入 64 bit：`{q1, i1, q0, i0}`。
- CH2 的 TX 数据通过另一个异步 FIFO 从 `radio_clk` 跨到 `ch2_ad9361_clk`，送给 AD9361 TX LVDS。
- `radio_rst` 由各 RX FIFO reset busy 合并生成，用于后级 radio 域逻辑复位。

该模块本质上是 AD9361 多片同步后的数据汇聚点，后级所有相位补偿和采样打包都工作在 `radio_clk`。

## 6. 内部校准源 `internal_cal_src`

文件：`hdl/dfone/lib/internal_cal_src.v`

该模块产生内部校准时需要发送到 TX 链路的 IQ 信号。输出连接到 `ad9361_clock_convert` 的 TX 输入，然后送入 CH2 AD9361 TX。

支持两种源：

- `cal_src_sel = 0`：ZC 序列，由 `cal_src_rom_i` 和 `cal_src_q` ROM 输出，长度 1024 sample。
- `cal_src_sel = 1`：DDS tone，由 `dds_compiler_0` 输出。

`tx_cal_send_en` 为 0 时，DDS 输出被清零；ROM 地址只在 `tx_cal_send_en` 为 1 时递增，地址到 1023 后回绕。

该模块配合 RF switch 和 TX PA，用于内部校准、外部校准或 compensation verification 时提供可控参考信号。

## 7. 相位补偿链路

### 7.1 `multi_channel_phase_compensation`

文件：`hdl/dfone/lib/multi_channel_phase_compensation.v`

该模块对 8 路 IQ 并行实例化 `phase_compensation`。CH0 作为参考通道，`phase=0`、`phase_switch=0`，输出只经过同样的处理流水线；CH1..CH7 分别使用对应的：

- `ch0X_cal_phase`：内部/工厂校准相位。
- `chX_switch_phase`：外部 RF switch 路径差异补偿。
- `phase_user`：当前固定为 0，预留用户相位补偿入口。

输出 `adc_comp_valid` 取自 CH0 的 `phase_compensation` 输出有效信号。由于 8 路使用同样模块和同样 valid 输入，默认认为各通道流水线延迟一致。

### 7.2 `phase_compensation`

文件：`hdl/dfone/lib/phase_compensation.v`

单通道相位旋转模块。数学上对输入复数 IQ 执行：

```text
Iout + jQout = (Iin + jQin) * exp(-j * phase_total)
phase_total = phase + phase_switch + phase_user
```

实现步骤：

1. 将三路相位输入相加得到 `phase_combine`。
2. 将相位折回 `[-8192, 8191]` 或更大范围折回后的等效区间。
3. 用 `phase_unwrap[15]` 和 `phase_unwrap[12:4]` 生成 10-bit ROM 地址。
4. 读取 `rom_cos` 和 `rom_sin`，得到旋转系数。
5. 对 sin 取负，形成共轭旋转因子 `cos - j sin`。
6. 使用 Xilinx complex multiplier IP `cmpy_corr` 完成复乘。
7. 使用 `round_sat_iq` 将 32-bit 乘法结果右移 15 bit、四舍五入并饱和到 16 bit。

### 7.3 `round_sat` / `round_sat_iq`

文件：

- `hdl/dfone/lib/round_sat.v`
- `hdl/dfone/lib/round_sat_iq.v`

`round_sat` 实现有符号定点数右移、四舍五入和饱和输出。`round_sat_iq` 对 I/Q 两路分别实例化 `round_sat`。当前相位补偿中参数为：

```text
DIN_WIDTH  = 32
DOUT_WIDTH = 16
SHIFT      = 15
```

因此 complex multiplier 的 Q1.15 系数乘积会被缩回到 16-bit IQ。

## 8. DMA 采样缓冲链路

### 8.1 `pingpong_fifo`

文件：`hdl/dfone/lib/pingpong_fifo.v`

该模块工作在 `radio_clk` 域，将 8 路 IQ 打包为 256-bit AXI-Stream。设计采用两个 1024-depth FIFO 交替填充和弹出：

- 输入侧 FSM：
  - `IDLE`
  - `FILL_BUFFER0`
  - `WAIT_FILL_BUFFER1`
  - `FILL_BUFFER1`
  - `WAIT_FILL_BUFFER0`
- 输出侧 FSM：
  - `OUT_IDLE`
  - `OUT_WAIT_POP_BUFFER0`
  - `OUT_POP_BUFFER0`
  - `OUT_WAIT_POP_BUFFER1`
  - `OUT_POP_BUFFER1`

启动条件为 `sample_capture_en` 的上升沿，同时 `capture_sample_len` 非 0。模块会锁存本次采集长度 `capture_sample_len_active`，然后按照 `adc_valid` 计数采样。输出端根据 AXI-Stream `adc_tready` 弹出数据，并在最后一个采样帧输出 `adc_tlast`。

`BUF_LEN = 1024`，因此每个 ping-pong FIFO block 为 1024 个 256-bit sample。该设计允许输入侧和输出侧交替操作，降低 DMA ready 抖动对 radio 域采样连续性的影响。

### 8.2 `pingpong_fifo_wrapper`

文件：`hdl/dfone/lib/pingpong_fifo_wrapper.v`

该模块在 `pingpong_fifo` 后面增加一个异步 FIFO `async_fifo_buffer_sample`，完成 `radio_clk` 到 `bus_clk` 的跨时钟域转换。

职责：

- 接收 `pingpong_fifo` 输出的 256-bit `adc_tdata` 和 `adc_tlast`。
- 打包为 257 bit `{tlast, tdata}` 写入异步 FIFO。
- 在 `bus_clk` 域输出 AXI-Stream 给 AXI DMA。
- 固定 `adc_tkeep = 32'hFFFF_FFFF`，表示 256-bit 数据全字节有效。

## 9. RF switch 和 DMA 源选择

`system_top` 中 RF switch 由 `rf_switch_sel` 控制，目前使用 bit0 语义：

```verilog
assign trx_sel0 = (rf_switch_sel == 1'b0) ? 1'b0 : 1'b1;
assign trx_sel1 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
...
assign trx_sel8 = (rf_switch_sel == 1'b0) ? 1'b1 : 1'b0;
```

按源码注释：

- `rf_switch_sel = 0`：内部校准路径。
- `rf_switch_sel = 1`：外部/天线路径。
- `trx_sel0` 是 TX 校准路径开关。
- `trx_sel1..8` 是 CH0_RX1 到 CH3_RX2 的 RX path 开关。

DMA 源由 `dma_src_sel` 控制：

```text
dma_src_sel = 0 -> 原始 IQ：chX_sample_rx_ext_*
dma_src_sel = 1 -> 相位补偿后 IQ：chX_adc_comp_*
```

板端软件中的典型用法：

- 内部相位校准：`rf_switch_sel=0`，`dma_src_sel=0`，采原始内部路径 IQ，计算 `cal_phase`。
- 外部未校准 IQ：`rf_switch_sel=1`，`dma_src_sel=0`，采原始外部路径 IQ。
- 正常同步 IQ：`dma_src_sel=1`，采相位补偿后 IQ。
- Uncorrected IQ：临时设置 `dma_src_sel=0`，采原始 IQ，然后恢复为 1。

## 10. 校准和正常采集流程

### 10.1 内部相位校准

板端软件流程：

1. 使能 TX PA 和 TX 校准源。
2. 设置 RF switch 到内部校准路径：`rf_switch_sel=0`。
3. 设置 DMA 源为原始 IQ：`dma_src_sel=0`。
4. 设置采样长度 `capture_sample_len`。
5. 触发 `sample_capture_en`。
6. AXI DMA S2MM 把 IQ 写入 DDR。
7. 软件从 DMA buffer 计算 CH1..CH7 相对 CH0 的相位。
8. 写入 `ch01_cal_phase..ch07_cal_phase`。
9. 切换 RF switch 到外部路径，并恢复 `dma_src_sel=1`。

### 10.2 外部路径 / switch phase 校准

外部路径校准会比较外部路径相位和内部路径相位，得到：

```text
switch_phase_delta = external_phase - internal_phase
```

该值写入 `ch1_switch_phase..ch7_switch_phase`，用于补偿 RF switch、线缆、外部通道路径差异。Host GUI 中显示的 `switch_phase_delta` 就对应这些寄存器所需的补偿值。

### 10.3 正常同步采集

正常采集时：

1. 板端根据当前 sample rate 和 RX LO 查找校准表。
2. 将匹配的 `switch_phase_delta[7]` 写入 `ch1_switch_phase..ch7_switch_phase`。
3. 保持 `ch01_cal_phase..ch07_cal_phase` 为内部/工厂校准值。
4. 设置 `dma_src_sel=1`。
5. 写 `capture_sample_len` 并脉冲 `sample_capture_en`。
6. DMA 输出补偿后的 8 通道同步 IQ。

## 11. SPI、GPIO 和外部器件控制

PS SPI0 通过 EMIO 输出到 PL，`system_top` 将 3-bit CS 解码为 5 个片选目标：

| `spi0_cs_n` | 目标 |
| --- | --- |
| `0` | CH0 AD9361 |
| `1` | CH1 AD9361 |
| `2` | CH2 AD9361 |
| `3` | CH3 AD9361 |
| `4` | ADF4002 |

`spi0_miso` 只从 4 片 AD9361 中选择返回；ADF4002 当前没有 MISO 返回路径。

AD9361 resetb 和同步信号通过 PS EMIO GPIO + `ad_iobuf` 接到 PL 外部管脚：

- `gpio_o[1]` -> CH0 resetb
- `gpio_o[2]` -> CH1 resetb
- `gpio_o[3]` -> CH2 resetb
- `gpio_o[4]` -> CH3 resetb
- `gpio_o[0]` -> MCS sync 输入源

`system_top` 对 `gpio_o[0]` 在 `fpga_gclk` 域做边沿检测，产生单周期 `mcs_sync` 脉冲。

## 12. 复位和辅助逻辑

### 12.1 `baseband_adc_sync_rst`

`baseband_adc_sync_rst` 由中心控制寄存器 bit0 产生，连接到 `ad9361_clock_convert` 的各通道 reset 输入，用于同步 reset AD9361 baseband 数据路径。板端软件通常写 1、延时、再写 0 形成脉冲。

### 12.2 `sys_rst_gen`

`sys_rst_gen` 用于在 AXI DMA S2MM reset 释放时，给采样缓冲链路产生短时间同步复位。`system_top` 中连接为：

```verilog
sys_rst_gen_inst (
    .clk(axil_clk),
    .rst(~axil_rst_n),
    .rst_n_i(s2mm_rst_n),
    .rst_sync_o(axi_sample_rst_n)
);
```

`axi_sample_rst_n` 再被取反后作为 `pingpong_fifo_wrapper` 的 reset。

### 12.3 GPS reset 和 LED

`gps_rst_n` 由 `clk_50m` 域计数器产生，上电/复位后保持低一段时间再释放。`pl_led0` 连接到 `adf4002_mux_out`，用于显示 ADF4002 lock/mux 状态；其余 PL LED 当前固定为 0。

## 13. 主要文件索引

| 文件 | 作用 |
| --- | --- |
| `lib/system_top.v` | 顶层，连接板级 IO、PS BD、自研链路 |
| `lib/ad9361_clock_convert.v` | AD9361 多时钟域 IQ 汇聚和 TX 跨域 |
| `lib/internal_cal_src.v` | 内部校准 ZC/DDS TX 信号源 |
| `lib/multi_channel_phase_compensation.v` | 8 通道相位补偿顶层 |
| `lib/phase_compensation.v` | 单通道复数相位旋转 |
| `lib/round_sat.v` | 定点右移、四舍五入、饱和 |
| `lib/round_sat_iq.v` | IQ 双路 round/saturate |
| `lib/pingpong_fifo.v` | radio_clk 域 ping-pong 采样缓冲和 AXI-Stream 输出 |
| `lib/pingpong_fifo_wrapper.v` | radio_clk -> bus_clk 异步 FIFO wrapper |
| `lib/sys_rst_gen.v` | reset release 检测和同步复位脉冲 |
| `lib/center_control_1.0/center_control_v1_0_S00_AXI.v` | AXI-Lite 中心控制寄存器 |
| `scripts/vivado/create_dfone_bd.tcl` | Vivado Block Design 重建脚本 |
| `xdc/pinmap.xdc` | 顶层引脚约束 |

## 14. 与软件的边界

FPGA 只负责实时数据搬运和相位旋转，不负责计算校准相位。相位计算、校准表管理、根据频点查表、网络协议和文件保存都在板端软件和 host 侧完成。

边界划分如下：

- FPGA：
  - AD9361 LVDS 接口。
  - 多通道 IQ 同步到统一处理时钟域。
  - 内部校准源输出。
  - 根据寄存器执行相位补偿。
  - 根据寄存器选择 RF switch 和 DMA source。
  - 将 IQ 打包为 AXI-Stream 并交给 DMA。
- 板端软件：
  - AD9361 初始化、采样率、LO、gain 配置。
  - ADF4002 配置。
  - 触发采样和 DMA transfer。
  - 计算 internal/external phase。
  - 写入 `cal_phase` 和 `switch_phase` 寄存器。
  - 管理 eMMC 校准表。
  - 通过 TCP/UDP 协议向 host 发送 IQ。
- Host 软件：
  - 用户 GUI/CLI/API。
  - 发起配置和采集命令。
  - 显示 IQ 波形、相位曲线、DOA 等分析结果。

---

## 15. Project 4：纯 PL NVMe SSD 直接记录工程

### 15.1 工程背景

`project_4` 是独立于 DFONE 主工程的 NVMe SSD 记录子系统，顶层为 `nvme_top_test` / `record_big_test`，目标同样是 Zynq UltraScale+ `XCZU5EV-2SFVC784I`。此工程不使用 ZynqMP PS 侧处理器，而是以纯 PL 方式驱动 NVMe 固态硬盘，将 SDR 无线电采样数据直接写入 SSD，避开了 PS DDR 和网络传输的瓶颈。

当 DFONE 主工程使用 PS 侧 Linux 通过 AXI DMA 将 IQ 写入 DDR 再经网络发送时，大带宽连续 IQ 记录会受到 DDR 容量和网络带宽的限制。`project_4` 采用 PCIe Rootport 硬核直接连接 NVMe SSD，可实现更高速、更持久的连续记录。

两个顶层测试文件提供了不同粒度的测试方案：

| 文件 | 测试模式 | 说明 |
| --- | --- | --- |
| `nvme_top_test.v` | `NVME_TOP_TEST_MODE_RADIO` (default) / `NVME_TOP_TEST_MODE_AXIS` | RADIO 模式：无线电记录器 + 数据校验；AXIS 模式：AXI-Stream 读写回环测试 |
| `record_big_test.v` | 独立顶层记录测试 | 实例化 `sample_big_record` + Block Design + VIO 控制，用于更大规模记录验证 |

### 15.2 整体架构

```text
PCIe Gen3 x4 PHY (硬核)
        |
        v
pcie_rootport_core (Xilinx PCIe IP 包装器)
  - user_clk (250 MHz, PCIe core clock)
  - user_reset, user_lnk_up
  - AXI-Stream 接口：
        RQ (Request)  —— 上行 TLP 写入/读取请求
        RC (Completion) —— 下行 TLP 完成
        CQ (Completion Queue) —— 下行 CQ
        CC (Completion) —— 上行 CC
        |
        v
axis_arbit (AXI-Stream 仲裁器)
  按照初始化顺序，将下列 4 个客户端的 RQ/CC/CQ 桥接到 PCIe core：
  +--------+---------+--------+---------+
  | PCIe   | NVMe    | Admin  | RW      |
  | Init   | Init    | Cmds   | Engine  |
  +--------+---------+--------+---------+
        |
        v
+------------------------------+
| 启动序列                      |
| module_start                 |
|  1. pcie_init_start_reg      |
|  2. nvme_init_start          |
|  3. admin_start              |
|  4. (iorw_start) -> 外部启动  |
+------------------------------+
        |
        v
pcie_init -> PCIe 配置空间初始化
  - BAR0/BAR1 映射
  - EP BDF 配置
        |
        v
nvme_init -> NVMe 控制器初始化
  - Set Feature (队列深度, MPS)
  - Create IO CQ / Create IO SQ
  - 获取 MQES (最大队列深度)
        |
        v
admin_cmds -> NVMe Admin 命令
  - Identify (控制器、命名空间)
  - 获取 LBA 格式、MDTS、命名空间大小
        |
        v
rw_engine -> 读写引擎
  接收外部 rd_start / wr_start 脉冲
  发送 NVMe 读写命令 + 处理 PRP
  通过 AXI-Stream 接口交换用户数据
```

### 15.3 模块层次图

```mermaid
flowchart TB
    subgraph NVME_TOP["nvme_top (PCIe/NVMe 核)"]
        direction TB
        
        PCIE_CORE["pcie_rootport_core\nPCIe Gen3 x4 硬核包装器"]
        
        PCIE_INIT["pcie_init\nPCIe 配置空间初始化\nBAR/BDF 映射"]
        
        NVME_INIT["nvme_init\nNVMe 控制器初始化\nSet Feature / Create IOSQ/IOCQ"]
        
        ADMIN["admin_cmds\nAdmin 命令\nIdentify / 获取 LBA 格式"]
        
        RW["rw_engine\n读写引擎\nNVMe 读写命令 + PRP 处理"]
        
        ARB["axis_arbit\nRQ/CC/CQ AXIS 仲裁器\n按初始化顺序选通"]
        
        STARTUP["module_start\n启动序列控制器\nLED / Init done 寄存"]
        
        PCIE_CORE <--> ARB
        ARB <--> PCIE_INIT
        ARB <--> NVME_INIT
        ARB <--> ADMIN
        ARB <--> RW
        
        STARTUP --> PCIE_INIT
        STARTUP --> NVME_INIT
        STARTUP --> ADMIN
    end
    
    subgraph TEST_WRAPPER["测试顶层"]
        direction TB
        
        subgraph RADIO_MODE["NVME_TOP_TEST_MODE_RADIO"]
            TX_GEN["radio_data 生成器\n递增计数器"]
            CAPTURE_FSM["采样 FSM\nIDLE→WAIT→DELAY→RUN→DONE"]
            DMA_MON["DMA 数据监视器\n计数校验 / keep/data/last 错误检测"]
        end
        
        subgraph AXIS_MODE["NVME_TOP_TEST_MODE_AXIS (else 分支)"]
            WR_GEN["写数据生成器\ntx_data_cnt 递增"]
            RD_CHECK["读数据校验器\nrx_data_error / rx_byte_count 校验"]
            WR_START["写启动 FSM\nIDLE→WR→RD_DELAY→RD→DONE"]
        end
    end
    
    subgraph SDR_RECORD["nvme_radio_record\n无线电记录器顶层"]
        FIFO_CDC["cross_clk_fifo\nradio_clk → user_clk\n128→256 位 CDC FIFO"]
        RECORD_FSM["记录状态机\nIDLE→WR_FILL→WR→RD_DELAY→RD→DONE"]
        DMA_HI["DMA 半字缓冲\ndma_hi_valid / data / keep / last"]
        MEASURE["读写测速\nwr/rd_measure_cycle_count"]
    end
    
    subgraph RADIO_SRC["无线电时钟域 (radio_clk)"]
        RADIO_CNT["radio_data_cnt 递增\ndata 生成器"]
        RADIO_SYNC["CDC 同步逻辑\ncapture_start / dma_ready 同步"]
    end
    
    subgraph BIG_TEST["record_big_test\n独立记录测试顶层"]
        SAMPLE_BIG["sample_big_record\n大型记录模块"]
        VIO["VIO 控制\n记录长度 / 通道 / 启动"]
        DESIGN1["design_1_wrapper\nPS/DDR Block Design"]
        CLK_WIZ["clk_wiz_0\n125→30 MHz\nradio_clk"]
    end
    
    NVME_TOP <-->|AXIS 接口| TEST_WRAPPER
    NVME_TOP <-->|AXIS 接口| SDR_RECORD
    
    RADIO_SRC <--> SDR_RECORD
    
    BIG_TEST --> NVME_TOP
    
    subgraph PCIE_PHY["板级 PCIe"]
        SSD["NVMe SSD"]
    end
    
    PCIE_CORE <-->|PCIe Gen3 x4| PCIE_PHY
```

### 15.4 核心模块详解

#### 15.4.1 `pcie_rootport_core`

文件：`rtl/pcie_cfg_init/pcie_rootport_core.v`

此模块是 Xilinx PCIe 硬核 IP 的薄包装器，主要职责：

- 实例化 `pcie_7x_0` (PCIe Gen3 x4) 和 `reset_ctrl` 复位控制器。
- 输出 `user_clk` (250 MHz) 给整个 NVMe 子系统。
- 输出 `user_reset`、`user_lnk_up` 状态。
- 连接 PCIe 串行收发器到板级引脚。
- 提供 AXI-Stream TLP 接口：RQ/RC/CQ/CC 四路独立流。
- 提供 `cfg_mgmt` 接口供 `pcie_init` 模块做配置空间读写。
- 输出 `localID` (BDF ID)、`MaxPayloadSize`、`MaxReadReqSize` 等参数。

#### 15.4.2 `pcie_init`

文件：`rtl/pcie_cfg_init/pcie_init.v`

PCIe 配置空间初始化模块，在 `user_clk` 域通过 `cfg_mgmt` 接口操作 PCIe 配置空间：

- 写入 RC (Root Complex) BDF ID。
- 写入 EP (Endpoint) BDF ID。
- 配置 EP BAR0/BAR1 地址映射（BAR0=0x6000_0004, BAR1=0x0000_0000）。
- 设置 MaxPayloadSize 和 MaxReadReqSize。
- 完成后产生 `init_done` 信号，启动序列进入下一步。

#### 15.4.3 `nvme_init`

文件：`rtl/nvme_init/nvme_init.v`

NVMe 控制器初始化模块，负责发送初始化阶段的 NVMe Admin 命令：

- **Set Feature**：设置队列深度、MPL (Maximum Payload Length)。
- **Create IO CQ**：创建 IO 完成队列。
- **Create IO SQ**：创建 IO 提交队列。
- 输出 `nvme_mqes` (Maximum Queue Entries Supported) 和 `nvme_mpsmin` (Minimum Memory Page Size) 供后续模块使用。
- 初始化完成后产生 `init_done` 信号。

#### 15.4.4 `admin_cmds`

文件：`rtl/admin/admin_cmds.v`

NVMe Admin 命令处理模块，支持以下命令：

- **Identify**：获取控制器和命名空间信息。
- **Get Log Page**：获取错误日志等。
- 输出解析后的参数：
  - `mdts` (Maximum Data Transfer Size)
  - `namespace_count` / `active_namespace_id` / `namespace_size`
  - `formatted_lba_size` / `lbads` / `lba_size_bytes`
  - `last_cpl_status`：最后一条命令的完成状态

这些参数被 `rw_engine` 用于计算 PRP 列表和分片读写。

#### 15.4.5 `rw_engine`

文件：`rtl/io_wr_rd/rw_engine.v`

读写引擎是核心数据通路，负责：

- 接收外部启动信号 `rd_start` / `wr_start`。
- 根据 LBA 范围、命名空间参数、MDTS 计算 NVMe 读写命令并分段。
- 生成 PRP 列表（物理区域页，Physical Region Page）。
- 通过 `cmd_transaction_mult_wr` / `cmd_transaction_one_rd` 发送 NVMe 命令。
- 管理 IO 队列的 SQ 和 CQ 指针。
- 连接到 `tx_data_test` / `rx_data_test` 生成或校验用户数据。
- 输出 `rd_busy/done/error` 和 `wr_busy/done/error` 状态。

关键子模块：

| 文件 | 功能 |
| --- | --- |
| `cmd_transaction_admin.v` | 单条 Admin 命令发送和完成处理 |
| `cmd_transaction_mult_wr.v` | 多条写命令（WRITE），带数据发送 |
| `cmd_transaction_one_rd.v` | 单条读命令（READ），带完成数据接收 |
| `cmd_transaction_one_wr.v` | 单条写命令 |
| `rd_request_planner.v` | 读请求规划器，将大范围读拆分为多个 NVMe 读命令 |
| `wr_request_planner.v` | 写请求规划器，将大范围写拆分为多个 NVMe 写命令 |
| `tx_data_test.v` | 发送 AXIS 数据生成器（测试用途） |
| `rx_data_test.v` | 接收 AXIS 数据校验器（测试用途） |

AXIS 数据接口宽度为 256 bit，对应每次数据传送 32 字节。NVMe 读写命令的单次最大传输量受 `mdts` (Maximum Data Transfer Size) 约束。

#### 15.4.6 `axis_arbit`

文件：`rtl/top/axis_arbit.v`

AXI-Stream 仲裁器，负责将 4 个客户端（PCIe Init, NVMe Init, Admin, RW Engine）的 RQ/CC/CQ 流复用到 PCIe core 的单组接口上：

- RQ (Request) 向上：4 选 1 仲裁，按 `pcie_axis_sel` > `nvme_axis_sel` > `admin_axis_sel` > `rw_axis_sel` 优先级。
- RC (Completion) 向下：需要分发到正确的客户端，`pcie_init` 和 `nvme_init` 都需要监视 RC 完成包。
- CC (Completion) 向下：CQ 完成包分发到 `admin_cmds` 或 `rw_engine` 的 CC 输入。
- CQ (Completion Queue) 向上：CQ 完成队列更新需要同时监视，`admin_cmds` 和 `rw_engine` 都会读取 CQ。

#### 15.4.7 `module_start`

文件：`rtl/top/module_start.v`

启动序列控制器，控制片上 LED 指示启动进度：

1. 等待 `user_lnk_up` (PCIe 链路就绪)。
2. 脉冲 `module_pcie_init_start`。
3. 等待 `pcie_init_done`，锁存 `pcie_init_done_reg`。
4. 脉冲 `module_nvme_init_start`。
5. 等待 `nvme_init_done`，锁存 `nvme_init_done_reg`。
6. 脉冲 `module_admin_start`。
7. 等待 `admin_done`，锁存 `admin_done_reg`。
8. 可选输出 `module_iorw_start` 供外部使用。

LED 行为：

- 启动阶段：闪烁（50 MHz 时钟分频）。
- 全部初始化完成：常亮。

### 15.5 测试模式详解

#### 15.5.1 模式 A：`NVME_TOP_TEST_MODE_RADIO` (默认)

顶层 `nvme_top_test` 默认工作在 RADIO 模式，此模式模拟无线电记录器 + DMA 数据校验：

**数据流**：

```
radio_clk (50 MHz) 域：
  radio_data_cnt (128 bit 递增计数器)
  → radio_data[127:0]
  → nvme_radio_record (cross_clk_fifo)
  → user_clk (PCIe 250 MHz) 域
  → nvme_top (内部 rw_engine)
  → SSD 写入 (NVMe WRITE)

SSD 读出：
  nvme_top (内部 rw_engine)
  → dma_axis_tdata[127:0] (128 bit 读出)
  → 检验逻辑 (dma_data_cnt 校验)
```

**校验机制**：

| 错误标志 | 条件 |
| --- | --- |
| `dma_keep_error_w` | dma_axis_tkeep ≠ 16'hFFFF（所有字节必须有效） |
| `dma_data_error_w` | dma_axis_tdata ≠ dma_data_cnt（数据顺序错乱） |
| `dma_last_error_w` | dma_axis_tlast 与预期不符 |
| `test_error` | 上述任何错误，或最终字节数不匹配 `CAPTURE_LEN_BYTES` |

**参数**：

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| `CAPTURE_LEN_BYTES` | 64'h0000_0000_4000_0000 (1 GiB) | 记录总字节数 |
| `CAPTURE_START_DELAY_CYCLES` | 32'd1024 | admin_done 后延迟启动的 user_clk 周期数 |

**状态机** (`user_clk` 域)：

```
ST_IDLE → (admin_done) → ST_WAIT_RDY → ST_DELAY → ST_START_PLS → ST_RUN → ST_DONE
```

`radio_clk` 域逻辑通过跨时钟域握手接收 `capture_start` 脉冲和 `dma_is_ready` 信号。

#### 15.5.2 模式 B：`NVME_TOP_TEST_MODE_AXIS`

当取消注释 `define NVME_TOP_TEST_MODE_AXIS` 时，顶层进入 AXIS 模式，直接使用 `nvme_top` 的 AXI-Stream 接口做读写回环测试，不经过 `nvme_radio_record`：

**数据流**：

```
写路径 (user_clk 域)：
  tx_data_cnt (256 bit) → tx_axis_tdata → nvme_top.rw_engine → SSD WRITE

读路径 (user_clk 域)：
  SSD READ → nvme_top.rw_engine → rx_axis_tdata → rx_data_cnt 校验
```

**状态机**：

```
ST_IDLE → (admin_done) → ST_WR_PLS → ST_WR_WAIT → (wr_done)
       → ST_RD_DELAY → ST_RD_PLS → ST_RD_WAIT → (rd_done) → ST_DONE
```

**参数**：

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| `TEST_START_LBA` | 64'd0 | 读写起始 LBA |
| `TEST_BYTE_LEN` | 32'h4000_0000 (1 GiB) | 读写总字节数 |
| `TEST_RD_BUF_BASE` / `TEST_WR_BUF_BASE` | 不同 64 位地址 | 读/写 PRP 基地址 |
| `RD_START_DELAY_CYCLES` | 32'd1024 | 写完成后延迟发起读的周期数 |

此模式下还会测量读写耗时 (`wr_measure_cycle_count` / `rd_measure_cycle_count`)，用于带宽估算。

### 15.6 无线电记录器 `nvme_radio_record`

文件：`rtl/top/nvme_radio_record.v`

`nvme_radio_record` 是 `NVME_TOP_TEST_MODE_RADIO` 的核心包装模块，在 `nvme_top` 外面封装了适合 SDR 数据记录的接口：

**接口**：

| 信号 | 方向 | 说明 |
| --- | --- | --- |
| `radio_clk / radio_rstn` | 输入 | 无线电采样时钟域 (50 MHz) |
| `radio_data[127:0]` | 输入 | 无线电采样数据 |
| `radio_ready` | 输出 | FIFO 可写指示 |
| `radio_valid` | 输入 | 采样数据有效 |
| `capture_len[63:0]` | 输入 | 记录总字节数（低 5 位必须为 0） |
| `capture_start` | 输入 | 记录启动脉冲 |
| `dma_is_ready` | 输出 | SSD 写入完成指示 |
| `dma_axis_*` | 输出 | 读出数据 AXIS 接口 (128 bit) |

**架构关键点**：

1. **跨时钟域 FIFO**：`cross_clk_fifo` 是异步 FIFO，将 `radio_clk` 域的 128-bit 数据转换为 `user_clk` 域的 256-bit 数据（NVMe 写 AXIS 接口需要 256 bit）。

2. **写准备检测**：状态机在 `ST_WR_FILL` 阶段等待 FIFO 中的数据量达到 `WR_START_FIFO_RD_COUNT`（4096-30=4066 条目），然后才启动 NVMe WRITE 命令，确保 FIFO 不会下溢。

3. **读半字缓冲**：NVMe 读回的数据是 256 bit (32 字节)，但 `dma_axis_*` 输出接口是 128 bit (16 字节)。`dma_hi_valid` 逻辑先将读数据的低 128 位存入半字缓冲，下一个时钟输出高 128 位。

4. **参数约束**：
   - `capture_byte_len` 必须 ≥ 32 字节，且低 5 位为 0（32 字节对齐）。
   - `DESIGN_MAX_CMD_BYTES = 32'd131072` (128 KiB)，单次 NVMe 命令最大传输量。

### 15.7 独立记录测试 `record_big_test`

文件：`project_4/project_4.srcs/sources_1/new/record_big_test.v`

此文件是另一个独立的顶层测试，用于 `sample_big_record` 模块的更全面验证：

**特点**：

- 实例化 `sample_big_record`（比 `nvme_radio_record` 更完整的记录路径，包含 AXI 接口）。
- 使用 VIO (Virtual I/O) 核手动控制 `record_byte_len`、`record_enable_chan` 和 `record_start`，方便调试。
- 包含 `design_1_wrapper` (PS/DDR Block Design)，为记录模块提供 AXI slave 接口。
- 使用 `clk_wiz_0` 从 125 MHz `bus_clk` 生成 30 MHz `radio_clk`。

**关键参数**：
- `DMA_BLOCK_SIZE = 32'h0040_0000` (4 MiB)，DMA 块传输大小。

**架构**：

```
radio_clk (30 MHz) ← clk_wiz_0 (125 MHz → 30 MHz)
       |
sample_big_record
  - 接收 4 路复信号 (CH0/CH2/CH4/CH6 的 I+Q)
  - radio_clk 域处理
  - 输出 AXI master 接口
       |
design_1_wrapper (Block Design)
  - zynq_ultra_ps_e PS
  - AXI interconnect
  - DDR 控制器
       |
VIO 控制
  - record_byte_len [63:0]
  - record_enable_chan [3:0]
  - record_start [0:0]
```

`pcie_sys_rst_n` 在 `record_big_test` 中被取反后送给 `sample_big_record`，注意极性与 `nvme_top_test` 不同。

### 15.8 PRP 重排序模块

文件：`rtl/prp_reorder/`

NVMe 使用 PRP (Physical Region Page) 描述数据缓冲区。当读写缓冲区跨 4 KB 页边界时，需要 PRP 列表。该目录下的模块专门处理 PRP 重排序和流管理：

| 文件 | 功能 |
| --- | --- |
| `prp_reorder.v` | PRP 条目重排序，确保 PRP 列表按正确顺序输出 |
| `prp_reorder_pingpong.v` | 带 ping-pong FIFO 的 PRP 重排序，支持双缓冲 |
| `prp_tx_stream.v` | PRP 发送流控制，将 PRP 映射到 AXI-Stream 传输 |

这些模块在 `rw_engine` 内部使用，当 NVMe 读写命令需要多个 PRP 条目时确保 PRP 列表正确生成。

### 15.9 PCIe AXIS 接口模块

文件：`rtl/pcie_axis_if/`

这些模块处理 PCIe TLP (Transaction Layer Packet) 与 AXI-Stream 之间的转换：

| 文件 | 功能 |
| --- | --- |
| `rq_axis_tx.v` | RQ (Request) 方向上，将 NVMe 命令打包为 TLP 通过 AXI-Stream 发送到 PCIe core |
| `rc_axis_rx.v` | RC (Completion) 方向下，从 PCIe core 接收 TLP 完成包，解析后送给 NVMe 模块 |
| `cc_axis_tx.v` | CC (Completion) 方向上，将 CQ 完成队列更新打包为 TLP 发送 |
| `cq_axis_rx.v` | CQ (Completion Queue) 方向下，接收 PCIe core 的 CQ 完成包，解析后更新 SQ/CQ 指针 |

### 15.10 与 DFONE 主工程的异同

| 维度 | DFONE 主工程 | Project 4 (NVMe 记录) |
| --- | --- | --- |
| **顶层** | `system_top` | `nvme_top_test` / `record_big_test` |
| **存储介质** | PS DDR + 网络 | NVMe SSD (PCIe 直连) |
| **控制器** | ZynqMP PS (Linux) | 纯 PL PCIe Rootport + NVMe 协议栈 |
| **数据接口** | AXI DMA S2MM (256-bit) | NVMe 读写命令 (AXI-Stream 256-bit) |
| **时钟域** | PS PL 时钟 + radio_clk | PCIe user_clk (250 MHz) + radio_clk |
| **采集触发** | center_control 寄存器 | capture_start 脉冲 (VIO / 内部 FSM) |
| **校准** | 片上相位补偿链路 | 不涉及，数据记录为主 |
| **数据格式** | 8 通道 IQ 打包 256-bit | 128-bit 无线电数据 |
| **测试模式** | 无独立测试模式 | RADIO / AXIS 两种测试模式 |

### 15.11 主要文件索引

| 文件 | 作用 |
| --- | --- |
| `rtl/top/nvme_top_test.v` | 顶层测试文件，RADIO/AXIS 双模式 |
| `rtl/top/nvme_top.v` | NVMe 子系统顶层，实例化 PCIe/NVMe/Admin/RW 模块 |
| `rtl/top/nvme_radio_record.v` | 无线电记录器包装，FIFO + DMA 输出 |
| `rtl/top/axis_arbit.v` | AXI-Stream 仲裁器 |
| `rtl/top/module_start.v` | 启动序列控制器 |
| `rtl/top/delay.v` | 通用延迟模块 |
| `rtl/pcie_cfg_init/pcie_rootport_core.v` | PCIe 硬核包装器 |
| `rtl/pcie_cfg_init/pcie_init.v` | PCIe 配置空间初始化 |
| `rtl/pcie_cfg_init/reset_ctrl.v` | PCIe 复位控制器 |
| `rtl/nvme_init/nvme_init.v` | NVMe 控制器初始化 |
| `rtl/admin/admin_cmds.v` | Admin 命令处理模块 |
| `rtl/io_wr_rd/rw_engine.v` | 读写引擎 |
| `rtl/io_wr_rd/cmd_transaction_mult_wr.v` | 多写命令处理 |
| `rtl/io_wr_rd/cmd_transaction_one_rd.v` | 单读命令处理 |
| `rtl/io_wr_rd/rd_request_planner.v` | 读请求规划器 |
| `rtl/io_wr_rd/wr_request_planner.v` | 写请求规划器 |
| `rtl/io_wr_rd/tx_data_test.v` | 发送数据生成器 |
| `rtl/io_wr_rd/rx_data_test.v` | 接收数据校验器 |
| `rtl/prp_reorder/prp_reorder.v` | PRP 重排序 |
| `rtl/prp_reorder/prp_reorder_pingpong.v` | PRP 乒乓重排序 |
| `rtl/prp_reorder/prp_tx_stream.v` | PRP 发送流控制 |
| `project_4.srcs/.../record_big_test.v` | 独立记录测试顶层 |
| `rtl/pcie_axis_if/rq_axis_tx.v` | RQ AXIS 发送处理 |
| `rtl/pcie_axis_if/rc_axis_rx.v` | RC AXIS 接收处理 |
| `rtl/pcie_axis_if/cc_axis_tx.v` | CC AXIS 发送处理 |
| `rtl/pcie_axis_if/cq_axis_rx.v` | CQ AXIS 接收处理 |
