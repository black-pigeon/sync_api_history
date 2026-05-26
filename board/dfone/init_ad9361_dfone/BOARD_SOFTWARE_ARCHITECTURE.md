# DFONE 下位机软件架构

本文档说明 `init_ad9361_dfone` 下位机程序的工程结构、启动流程、网络协议、硬件控制路径、IQ 采集流程以及相位校准流程。该程序运行在 ZynqMP PS 侧 Linux 上，负责把上位机 GUI/API 的控制命令转换为 AD9361、ADF4002、FPGA 中心控制寄存器和 DMA 的具体操作，并把采集到的 8 通道 IQ 数据通过 TCP 发送给上位机。

## 1. 工程定位

下位机软件是 DFONE 系统中连接上位机和 FPGA/RF 前端的控制层。FPGA 负责高速 IQ 接收、相位补偿、采样缓存和 DMA 输出；下位机软件负责配置射频芯片、设置 FPGA 控制寄存器、启动 DMA 采集、维护校准表，并提供网络服务。

整体职责可以概括为：

```text
Host GUI / Public API
        |
        | TCP command / TCP IQ data / calibration table service
        v
init_ad9361_dfone
        |
        +-- AD9361 配置：采样率、带宽、RX LO、TX LO、RX Gain、TX Atten、MCS
        +-- ADF4002 配置：外部参考锁相相关寄存器
        +-- FPGA center_control：复位、采集触发、相位补偿、RF 开关、DMA 源选择
        +-- AXI DMA：S2MM 采集到 DDR mmap buffer
        +-- 校准表：加载、更新、按采样率和 LO 匹配相位补偿量
        +-- 数据回传：把 CS16 IQ payload 按 DFONE 数据包格式发送给上位机
```

## 2. 目录结构

主要代码位于 `board/dfone/init_ad9361_dfone/`：

```text
init_ad9361_dfone/
  main.c                         主程序，包含启动流程、命令分发、采集和校准业务逻辑
  CMakeLists.txt                 交叉编译工程配置
  dfone_cal_table.c              板级校准表加载、解析、查找
  dfone_cal_table_service.c      校准表 TCP 上传/下载服务
  include/
    dfone_manager.h              DFONE 网络协议、命令 ID、包头结构
    axi_center_ctrl.h            FPGA center_control 寄存器地址和访问封装
    axi_dma_control.h            AXI DMA 驱动 ioctl/mmap 封装
    dfone_cal_table.h            校准表数据结构
    dfone_cal_table_service.h    校准表服务接口
    dfone_ad9361_config.h        AD9361 初始化参数声明
    adf4002.h                    ADF4002 SPI 配置接口
    epoll_loop.h                 epoll 事件循环封装
    soapy_discover.h             SoapySDR 风格 UDP 发现服务
    uhd_discover.h               UHD 风格 UDP 发现服务
  lib/
    platform/
      dfone_manager.c            TCP command/data socket 管理
      axi_center_ctrl.c          /dev/mem mmap 访问 FPGA AXI-Lite 寄存器
      axi_dma_control.c          /dev/my-axi-dma-driver_00 ioctl + mmap
      dfone_ad9361_config.c      AD9361 默认配置、FIR 配置、ADC/DAC core 参数
      adf4002.c                  ADF4002 初始化序列
      epoll_loop.c               epoll_wait 调度
      soapy_discover.c           UDP 49210 设备发现
      uhd_discover.c             UHD 发现协议响应
    ad9361/                      ADI no-OS AD9361 驱动及 AXI ADC/DAC core 驱动
    no_os/                       no-OS SPI/GPIO/Delay 基础适配
    linux_platform/              Linux GPIO 平台适配
    chdr/                        sequence FIFO 等轻量协议辅助代码
```

## 3. 总体架构图

```mermaid
flowchart LR
    Host["Host GUI / API"]

    subgraph Linux["ZynqMP PS Linux"]
        App["main.c\n业务状态机 / 命令分发"]
        Net["dfone_manager\nTCP command 49208\nTCP data 49209"]
        CalSvc["cal table service\nTCP 49310"]
        Discover["UDP discovery\nSoapy 49210 / UHD"]
        CalTable["dfone_cal_table\n/etc/dfone/calibration"]
        AD9361Cfg["AD9361 no-OS API\n4 x AD9361"]
        ADF["ADF4002 SPI"]
        Ctrl["axi_center_ctrl\n/dev/mem mmap\n0x8005_0000"]
        DMA["axi_dma_control\n/dev/my-axi-dma-driver_00"]
        DDR["DMA coherent mmap buffer\n4 MiB"]
    end

    subgraph PL["FPGA PL"]
        Center["center_control_v1_0"]
        DmaIp["AXI DMA S2MM"]
        Phase["phase compensation"]
        Fifo["pingpong_fifo_wrapper"]
        Ad9361Ip["axi_ad9361 x4"]
    end

    subgraph RF["RF Front-End"]
        R0["AD9361_A"]
        R1["AD9361_B"]
        R2["AD9361_C\nactive TX calibration source"]
        R3["AD9361_D"]
        ADF4002["ADF4002"]
        Switch["RF switch matrix"]
    end

    Host <-->|control packets| Net
    Host <-->|IQ packets| Net
    Host <-->|PUT / GET calibration table| CalSvc
    Host <-->|UDP discovery| Discover

    Net --> App
    App --> AD9361Cfg
    App --> ADF
    App --> Ctrl
    App --> DMA
    App --> CalTable
    CalSvc --> CalTable

    Ctrl --> Center
    DMA --> DmaIp
    DmaIp --> DDR
    DDR --> Net

    AD9361Cfg --> R0
    AD9361Cfg --> R1
    AD9361Cfg --> R2
    AD9361Cfg --> R3
    ADF --> ADF4002
    Center --> Switch
    Center --> Phase
    Center --> Fifo
    Ad9361Ip <--> R0
    Ad9361Ip <--> R1
    Ad9361Ip <--> R2
    Ad9361Ip <--> R3
```

## 4. 线程和网络服务

程序启动后主要有以下运行单元：

| 运行单元 | 入口 | 作用 |
| --- | --- | --- |
| 主线程 | `main()` | 初始化硬件和网络，进入 epoll 主循环，处理上位机控制命令 |
| command/data TCP 服务 | `dfone_manager_init()` + `handle_control()` | 监听 49208/49209，接收控制命令，发送响应和 IQ 数据 |
| Soapy 发现线程 | `soapy_discover()` | 监听 UDP 49210，收到 `SDR_DISCOVER` 后返回设备信息 |
| UHD 发现线程 | `udp_check_thread()` | 响应 MicroPhase/UHD 风格的 UDP 发现包 |
| 校准表服务线程 | `dfone_cal_table_service_start()` | 监听 TCP 49310，支持校准表上传/下载 |

主线程使用 `epoll` 同时监听 command listen socket 和 data listen socket。当上位机连接后，command client socket 也会加入 epoll；所有控制命令最终进入 `handle_control()`。

## 5. 启动流程

`main()` 的启动顺序如下：

```mermaid
flowchart TD
    A["进程启动"] --> B["初始化 state_t"]
    B --> C["加载校准表\n/etc/dfone/calibration/dfone_calibration_table.txt"]
    C --> D["创建 dfone_manager\nTCP 49208 / 49209"]
    D --> E["mmap FPGA center_control\nbase 0x8005_0000"]
    E --> F["设置 ref_clk_sel = 0"]
    F --> G["初始化 AXI DMA\n/dev/my-axi-dma-driver_00\n分配并 mmap 4 MiB buffer"]
    G --> H["初始化 ADF4002"]
    H --> I["初始化 4 片 AD9361"]
    I --> J["配置 AD9361_C 为校准 TX 源\nTX1 / TXA / DAC DMA source"]
    J --> K["设置所有 RX channel 为 MGC"]
    K --> L["应用默认采样率和 RF 带宽"]
    L --> M["FPGA baseband sync + DMA reset"]
    M --> N["注册 epoll socket"]
    N --> O["启动 UDP discovery 线程"]
    O --> P["启动校准表 TCP 服务"]
    P --> Q["进入 EPOLL_LOOP_Run 主循环"]
```

几个关键初始化点：

| 初始化项 | 说明 |
| --- | --- |
| AD9361 数量 | 4 片，每片 2 个 RX 通道，共 8 路 RX IQ |
| MCS master | `AD9361_MCS_MASTER_PHY_INDEX = 0` |
| 校准 TX 芯片 | `TX_ACTIVE_PHY_INDEX = 2`，即 `AD9361_C` |
| 校准 TX 通道 | `TX_ACTIVE_CH = TX1`，RF 端口 `TXA` |
| 空闲 TX 状态 | TX LO powerdown，TX active channel 之后会被 mute 到 `89750 mdB` |
| 默认 command port | `49208` |
| 默认 data port | `49209` |
| 校准表服务端口 | `49310` |
| IQ DMA buffer | 4 MiB |

## 6. 全局状态 `state_t`

主程序用 `state_t` 保存当前运行状态：

| 字段 | 作用 |
| --- | --- |
| `dfone_dev` | 网络管理对象，保存 command/data socket、seq、epoll 信息 |
| `dma_dev` | DMA 控制对象，保存 ioctl fd、S2MM/MM2S mmap buffer 和长度 |
| `ctrl_dev` | FPGA center_control 寄存器访问对象 |
| `adf4002_spi` | ADF4002 SPI 描述符 |
| `rx_lo_low/high/freq` | 上位机分两次下发的 RX LO 频率 |
| `cal_rx_lo_low/high/freq` | 校准用 RX LO 频率 |
| `rx_gain` | 当前 RX 增益 |
| `sample_rate` | 当前采样率 |
| `phase_comp_mask` | 7 个外部 switch phase 是否全部收到 |
| `phase_comp[7]` | CH1..CH7 相对 CH0 的板级相位补偿量 |
| `cal_table` | 校准表对象，带 mutex，支持运行时 reload |

## 7. 网络协议

### 7.1 连接和端口

| 端口 | 协议 | 用途 |
| --- | --- | --- |
| 49208 | TCP | 控制命令，固定 24 字节 command packet |
| 49209 | TCP | IQ 数据优先从 data socket 发送；若 data socket 未连接，则回退到 command socket |
| 49210 | UDP | Soapy 风格设备发现 |
| 49310 | TCP | 校准表上传/下载服务 |

### 7.2 DFONE 包头

DFONE 数据包使用 16 字节头部，对应 `dfone_header_t`：

| 字段 | 位宽 | 说明 |
| --- | --- | --- |
| `magic_type` | 16 bit | 包类型，例如 control、response、RX IQ、calibration |
| `seq` | 16 bit | 序号 |
| `sid` | 8 bit | stream/session id，当前发送时固定为 `0x70` |
| `packet_len` | 24 bit | 整包长度，包含 16 字节头和 payload |
| `timestamp` | 64 bit | 当前实现中发送为 0 |

序列化方式：

```text
word0 = sid[7:0] << 24 | packet_len[23:0]
word1 = magic_type[15:0] << 16 | seq[15:0]
word2 = timestamp[31:0]
word3 = timestamp[63:32]
```

包类型：

| 类型 | 值 | 用途 |
| --- | --- | --- |
| `PACKET_TYPE_CTRL` | `0x5501` | 控制命令 |
| `PACKET_TYPE_RESP` | `0x5502` | 控制响应 |
| `PACKET_TYPE_RX_IQ` | `0x5503` | RX IQ 数据 |
| `PACKET_TYPE_TX_IQ` | `0x5504` | 预留 TX IQ |
| `PACKET_TYPE_TX_FC` | `0x5505` | 预留 TX frequency control |
| `PACKET_TYPE_CAL` | `0x5506` | 校准结果数据 |

### 7.3 控制命令格式

控制命令固定 24 字节：

```text
16 bytes dfone_header
uint32 data
uint32 addr
```

`dfone_cmd_wait_for_command()` 会读取 24 字节，解析包头中的 `seq`，把 `seq` 放入 FIFO，然后提取 `data` 和 `addr`。响应由 `dfone_cmd_send_response()` 发送，payload 是 64 bit response，通常 `0` 表示成功，`1` 表示失败。

### 7.4 命令表

| 命令 | 地址 | 行为 |
| --- | --- | --- |
| `CUSTOM_SET_RX_GAIN_ADDR` | `0x0000` | 设置 4 片 AD9361 的 8 路 RX 增益，模式为 MGC |
| `CUSTOM_SET_SAMPLE_CLOCK_RATE_ADDR` | `0x0001` | 设置 RX/TX 采样率和 RF 带宽，应用板级校准表，并触发内部相位校准 |
| `CUSTOM_SET_RX_LO_FREQ_LOW_ADDR` | `0x0002` | 写 RX LO 低 32 bit，等待 high word |
| `CUSTOM_SET_RX_LO_FREQ_HIGH_ADDR` | `0x0003` | 组合 64 bit RX LO，设置所有 RX LO 和 active TX LO，执行 AD9361 MCS + FPGA baseband sync，应用校准表并执行内部校准 |
| `CUSTOM_SET_GET_IQ` | `0x0006` | 按当前 DMA 源采集并发送 IQ |
| `CUSTOM_SET_TX_ATTEN_ADDR` | `0x0007` | 设置 active TX 通道衰减，范围限制为 0..60 dB |
| `CUSTOM_SET_TX_CAL_SRC_SEL` | `0x0008` | 设置 FPGA 内部校准源选择，0/1 |
| `CUSTOM_SET_SWITCH_PHASE0..6` | `0x0010..0x0016` | 设置 CH1..CH7 外部/板级 switch phase，7 个都收到后一次写入 FPGA |
| `CUSTOM_SET_DMA_SRC` | `0x0017` | 设置 DMA 输出源，0 为未补偿 IQ，1 为补偿后 IQ |
| `CUSTOM_SET_RF_SWITCH_ADDR` | `0x0018` | 设置 RF switch，0 内部校准路径，1 外部天线路径 |
| `CUSTOM_SET_GET_INTERNAL_UNCAL_IQ` | `0x0019` | 打开 TX 参考，切内部路径，采集未补偿 IQ |
| `CUSTOM_SET_GET_EXTERNAL_UNCAL_IQ` | `0x001A` | 打开 TX 参考，切外部路径，采集未补偿 IQ |
| `CUSTOM_SET_GET_UNCORR_IQ` | `0x001B` | 临时切 DMA 源为 raw IQ，采集后恢复补偿后 IQ |
| `CUSTOM_SET_CAL_RX_LO_FREQ_LOW_ADDR` | `0x001C` | 写校准 RX LO 低 32 bit |
| `CUSTOM_SET_CAL_RX_LO_FREQ_HIGH_ADDR` | `0x001D` | 设置校准 RX LO 到 4 片 AD9361 RX 和 active TX，并做 FPGA baseband sync |
| `CUSTOM_SET_REF_CLK_SEL` | `0x001E` | 设置 FPGA 参考时钟选择寄存器，低 2 bit 有效 |

`CUSTOM_SET_CMD_PORT` 和 `CUSTOM_SET_DATA_PORT` 当前只返回成功，不动态重建监听端口。

## 8. 硬件控制模块

### 8.1 AD9361 控制

AD9361 相关驱动来自 ADI no-OS，并通过工程中的 Linux/no-OS 适配层访问 SPI、GPIO 和 AXI ADC/DAC core。

初始化函数 `init_ad9361_device()` 对每片 AD9361 做以下工作：

1. 设置 SPI chip select。
2. 设置 reset GPIO 和 sync GPIO。
3. 启用外部参考时钟：`xo_disable_use_ext_refclk_enable = 1`。
4. 跳过数字接口自动 tune：`digital_interface_tune_skip_mode = 1`。
5. 设置对应的 RX ADC core base 和 TX DAC core base。
6. 调用 `ad9361_init()`。
7. 设置 TX FIR 和 RX FIR 配置。

4 片 AD9361 分别映射为：

| 逻辑名 | phy index | 作用 |
| --- | --- | --- |
| `AD9361_A` | 0 | RX CH0/CH1，对应系统 CH0/CH1 |
| `AD9361_B` | 1 | RX CH2/CH3 |
| `AD9361_C` | 2 | RX CH4/CH5，同时作为内部校准 TX 源 |
| `AD9361_D` | 3 | RX CH6/CH7 |

active TX path 固定在 `AD9361_C`：

```text
TX_ACTIVE_PHY_INDEX = 2
TX_ACTIVE_CH        = TX1
TX_INACTIVE_CH      = TX2
TX_ACTIVE_RF_PORT   = TXA
```

内部校准或未校准 IQ 检查时，下位机会打开 AD9361_C 的 TX LO、打开 FPGA `tx_pa_en` 和 `tx_cal_send_en`，通过 PL 的 `internal_cal_src` 输出参考信号。

### 8.2 ADF4002 控制

`adf4002_init()` 通过 no-OS SPI 创建 SPI descriptor，然后调用 `adf4002_configure()`。配置函数向 ADF4002 连续写入 8 组 24 bit 寄存器值，用于参考锁相链路初始化。ADF4002 只在下位机上电初始化流程中配置一次，不提供上位机运行时重新配置命令。

### 8.3 FPGA center_control 控制

`axi_center_ctrl` 通过 `/dev/mem` mmap 访问 FPGA AXI-Lite 寄存器：

```text
base  = 0x8005_0000
range = 0x0001_0000
```

常用封装如下：

| 函数 | 寄存器 | 作用 |
| --- | --- | --- |
| `axi_center_ctrl_set_baseband_adc_sync()` | reg0 | 脉冲 FPGA baseband ADC 同步复位 |
| `axi_center_ctrl_set_tx_cal_send_en()` | reg3 | 打开/关闭内部校准 TX 数据发送 |
| `axi_center_ctrl_set_tx_cal_src_sel()` | reg4 | 选择内部校准信号源 |
| `axi_center_ctrl_set_sample_caprure_en()` | reg5 | 脉冲采集触发 |
| `axi_center_ctrl_set_sample_caprure_len()` | reg6 | 设置采集 frame 数 |
| `axi_center_ctrl_set_switch_phase()` | reg7..13 | 设置 CH1..CH7 的板级 switch phase |
| `axi_center_ctrl_set_cal_phase()` | reg14..20 | 设置 CH1..CH7 的内部校准 phase |
| `axi_center_ctrl_set_ref_clk_sel()` | reg21 | 设置参考时钟选择 |
| `axi_center_ctrl_set_rf_switch()` | reg28 | 设置 RF 开关路径 |
| `axi_center_ctrl_set_dma_src()` | reg29 | 设置 DMA 输出源 |
| `axi_center_ctrl_set_tx_pa_en()` | reg30 | 打开/关闭 TX PA |
| `axi_center_ctrl_set_user_gpio()` | reg31 | 设置 user GPIO |

### 8.4 AXI DMA 控制

`axi_dma_control` 访问自定义 DMA 驱动节点：

```text
/dev/my-axi-dma-driver_00
```

初始化流程：

1. 打开驱动节点。
2. 通过 ioctl reset DMA。
3. 设置 S2MM/MM2S block size 为 4 MiB。
4. 设置 S2MM/MM2S buffer 数量为 1。
5. 申请 coherent memory。
6. mmap S2MM buffer 和 MM2S buffer。
7. 再次 reset，并设置传输 block 数为 1。

采集使用 S2MM：

```text
axi_dma_control_s2mm_transfer(len)
  -> 必要时更新 S2MM transfer block size
  -> IOCTL_MY_DMA_START_S2MM
  -> 轮询 IOCTL_MY_DMA_GET_S2MM_STATUS
  -> 超时时间约 0.1 s
```

如果 DMA 超时或失败，业务层会调用 `axi_dma_control_reset()` 尝试恢复。

## 9. IQ 数据格式

采集帧固定 32 字节：

```text
CH0_I int16
CH0_Q int16
CH1_I int16
CH1_Q int16
...
CH7_I int16
CH7_Q int16
```

即：

```text
8 channels x I/Q x int16 = 8 x 2 x 2 bytes = 32 bytes/frame
```

主程序中相关常量：

```text
IQ_SIZE_BYTES  = 4 MiB
IQ_FRAME_BYTES = 32
SAMPLE_SIZE    = IQ_SIZE_BYTES / IQ_FRAME_BYTES
```

上位机请求采集时，`data` 字段表示请求的 frame 数。下位机会把请求长度转换为字节数，并限制在 DMA buffer 和 4 MiB 范围内，同时按 32 字节 frame 对齐。

## 10. IQ 采集流程

普通 IQ 采集由 `dfone_capture_and_send_iq()` 完成：

```mermaid
sequenceDiagram
    participant Host as Host GUI/API
    participant App as init_ad9361_dfone
    participant Ctrl as center_control
    participant FIFO as pingpong_fifo
    participant DMA as AXI DMA
    participant DDR as mmap DDR buffer

    Host->>App: CUSTOM_SET_GET_IQ(data = requested frames)
    App->>App: 计算 capture_bytes，限制到 4 MiB
    App->>Ctrl: 写 capture_sample_len
    App->>Ctrl: 脉冲 sample_capture_en
    Ctrl->>FIFO: 开始锁存指定长度 IQ
    App->>DMA: 启动 S2MM transfer
    FIFO->>DMA: 256-bit AXI-Stream IQ
    DMA->>DDR: 写入 coherent mmap buffer
    App->>DMA: 轮询完成状态
    App->>Host: PACKET_TYPE_RX_IQ header + CS16 payload
    App->>Host: PACKET_TYPE_RESP success/fail
```

采集到的数据包类型为 `PACKET_TYPE_RX_IQ`，包头之后直接跟 CS16 payload。

DMA 输出源由 FPGA `dma_src_sel` 决定：

| `dma_src_sel` | 输出 |
| --- | --- |
| 0 | 未补偿 raw IQ |
| 1 | 相位补偿后的 IQ |

## 11. 相位补偿和校准逻辑

DFONE 的相位修正由两部分组成：

| 补偿来源 | 下位机变量/寄存器 | 作用 |
| --- | --- | --- |
| 板级/开关路径补偿 | `switch_phase`，FPGA reg7..13 | 由校准表或上位机下发，用于补偿 RF switch、线缆、固定通道差异 |
| 内部实时校准补偿 | `cal_phase`，FPGA reg14..20 | 下位机在当前 LO/采样率下测量 CH1..CH7 相对 CH0 的相位差后写入 |

FPGA 中最终的补偿逻辑由 `multi_channel_phase_compensation` 使用这些寄存器完成。

### 11.1 相位单位

程序内部使用 signed 16 bit phase count 表示相位：

```text
16384 counts = 360 deg
8192 counts  = 180 deg
1 count      = 360 / 16384 deg ~= 0.02197 deg
```

`wrap_phase_counts()` 会把相位包装到：

```text
[-8192, 8191]
```

### 11.2 校准表匹配

校准表默认路径：

```text
/etc/dfone/calibration/dfone_calibration_table.txt
```

每条有效记录至少包含：

```text
sample_rate_hz rx_lo_hz phase_ch1 phase_ch2 ... phase_ch7
```

也兼容包含更多列的 23 token 行，此时 phase 从第 16 列之后取 7 个值。

`dfone_cal_table_find()` 的匹配策略：

1. 优先寻找采样率完全相同的记录。
2. 在采样率相同的记录中选择 RX LO 最接近的一条。
3. 如果采样率没有完全匹配，则选择 RX LO 最接近的一条；LO 差值相同时再比较采样率差值。

匹配成功后，`apply_board_calibration_from_table()` 会：

1. 把 7 个 phase 写入 `state->phase_comp`。
2. 设置 `phase_comp_mask = 0x7F`。
3. 调用 `axi_center_ctrl_set_switch_phase()` 写 FPGA reg7..13。

### 11.3 内部相位校准流程

内部相位校准由 `dfone_calibrate_internal_phase_to_ch0()` 完成。它会使用 AD9361_C 的 TX1 输出内部参考信号，经 RF switch 走内部校准路径，采集 raw IQ，并计算 CH1..CH7 相对 CH0 的相位差。

```mermaid
flowchart TD
    A["进入内部校准"] --> B["根据 RX LO 选择 TX attenuation"]
    B --> C["打开 active TX LO"]
    C --> D["tx_pa_en = 1"]
    D --> E["tx_cal_send_en = 1"]
    E --> F["rf_switch = 0\n内部校准路径"]
    F --> G["dma_src = 0\n采集 raw IQ"]
    G --> H["采集 65536 frames"]
    H --> I["对每个通道去 DC"]
    I --> J["计算 sig * conj(CH0) 复相关"]
    J --> K["atan2 得到 block phase"]
    K --> L["多个 block 做 circular mean"]
    L --> M["转为 16384 counts / 2pi"]
    M --> N["写 cal_phase reg14..20"]
    N --> O["rf_switch = 1\n恢复外部路径"]
    O --> P["dma_src = 1\n恢复补偿后 IQ"]
    P --> Q["关闭 TX 参考并 mute TX"]
```

计算细节在 `compute_phase_from_dma()` 和 `compute_block_phase_dc_removed()` 中：

1. 先按 frame 读取 8 通道 CS16 IQ。
2. 对 CH0 和目标通道分别计算 I/Q 均值并去 DC。
3. 计算目标通道与 CH0 的复相关：

```text
sum_re += sig_i * ref_i + sig_q * ref_q
sum_im += sig_q * ref_i - sig_i * ref_q
phase  = atan2(sum_im, sum_re)
```

4. 对多个 block 的 phase 使用 `cos/sin` 累加做圆均值，避免 `+180/-180` 跳变造成平均错误。
5. 转换为 FPGA 使用的 phase count 并写入 `cal_phase`。

### 11.4 何时触发校准

当前程序会在以下情况下触发内部相位校准：

| 触发点 | 行为 |
| --- | --- |
| 设置采样率 | 设置所有 AD9361 RX/TX sample rate 和带宽，应用校准表，然后执行内部校准 |
| 设置 RX LO high word | 设置所有 RX LO 和 active TX LO，执行 AD9361 MCS + FPGA baseband sync，应用校准表，然后执行内部校准 |

单独设置 `cal_rx_lo` 只设置 LO 并做 FPGA baseband sync，不会自动执行完整内部校准。

## 12. 不同 IQ 获取命令的区别

| 命令 | RF switch | DMA source | TX reference | 用途 |
| --- | --- | --- | --- | --- |
| `CUSTOM_SET_GET_IQ` | 保持当前状态 | 保持当前状态，正常应为 1 | 不主动打开 | 获取当前配置下的 IQ，通常是补偿后 IQ |
| `CUSTOM_SET_GET_UNCORR_IQ` | 保持当前状态 | 临时设为 0，采集后恢复 1 | 不主动打开 | 获取未补偿 raw IQ |
| `CUSTOM_SET_GET_INTERNAL_UNCAL_IQ` | 0，内部路径 | 0，raw IQ | 打开 | 观察内部校准路径下的未补偿 IQ |
| `CUSTOM_SET_GET_EXTERNAL_UNCAL_IQ` | 1，外部路径 | 0，raw IQ | 打开 | 观察外部路径下的未补偿 IQ |

## 13. 频率、采样率和同步

### 13.1 采样率和带宽

`apply_sample_rate_and_bandwidth()` 会对 4 片 AD9361 同时设置：

```text
RX sampling freq = sample_rate_hz
TX sampling freq = sample_rate_hz
RX RF bandwidth  = min(sample_rate_hz, 56 MHz)
TX RF bandwidth  = min(sample_rate_hz, 56 MHz)
```

设置成功后更新 `state->sample_rate`。

### 13.2 RX LO 设置

RX LO 通过两个 32 bit 命令下发：

```text
low  word -> CUSTOM_SET_RX_LO_FREQ_LOW_ADDR
high word -> CUSTOM_SET_RX_LO_FREQ_HIGH_ADDR
rx_lo_freq = high << 32 | low
```

收到 high word 后，程序会：

1. 设置 4 片 AD9361 的 RX LO。
2. 设置 active TX 芯片 AD9361_C 的 TX LO。
3. 执行 `ad9361_baseband_mcs_sync()`。
4. 应用板级校准表。
5. 延时 50 ms。
6. 执行内部相位校准。

### 13.3 MCS 和 FPGA baseband sync

`ad9361_baseband_mcs_sync()` 包含两部分：

1. `ad9361_do_mcs_all()`：让 4 片 AD9361 进入 ALERT，按 step 0..5 执行 MCS，再恢复原 ENSM 模式。
2. `axi_center_ctrl_set_baseband_adc_sync()`：脉冲 FPGA baseband ADC 同步复位。

`ad9361_baseband_sync()` 只做 FPGA baseband sync，不做 AD9361 MCS。

## 14. 校准表 TCP 服务

校准表服务监听 `49310`，支持简单文本头 + binary payload 的协议。

### 14.1 PUT

```text
PUT <path_len> <data_len>\n
<path bytes>
<file bytes>
```

限制：

| 项目 | 规则 |
| --- | --- |
| 路径前缀 | 必须在 `/etc/dfone/calibration/` 下 |
| 路径内容 | 不允许 `..`，不允许子目录 |
| 写入方式 | 先写 `.tmp`，fsync 后 rename |
| 备份 | 覆盖前备份到 `/etc/dfone/calibration/backup/` |

如果上传的是默认校准表路径，服务会触发回调 `board_calibration_table_updated()`，该回调会 reload 校准表，并按当前采样率和 RX LO 立即应用新的 board calibration。

### 14.2 GET

```text
GET <path_len>\n
<path bytes>
```

响应：

```text
OK <file_size>\n
<file bytes>
```

失败时返回：

```text
ERR <reason>\n
```

## 15. 设备发现

### 15.1 Soapy 风格发现

`soapy_discover()` 监听 UDP `49210`。当收到字符串：

```text
SDR_DISCOVER
```

程序返回 `unit_t`：

| 字段 | 内容 |
| --- | --- |
| `name` | `ANTSDR-E100` |
| `sn` | `SN-20240701-001` |
| `ip` | 当前非回环 IPv4 地址 |
| `port` | `49210`，网络字节序 |

### 15.2 UHD 风格发现

`udp_check_thread()` 监听 `MICROPHASE_E200_UDP_FIND_PORT`，收到长度和 magic 匹配的发现包后，返回 MicroPhase/UHD 风格的 board version、serial、auth/check 信息。

## 16. 关键设计关系

### 16.1 下位机和 FPGA 的边界

| 功能 | 下位机软件负责 | FPGA 负责 |
| --- | --- | --- |
| AD9361 初始化 | SPI/GPIO/no-OS API 配置 | `axi_ad9361` 数据接口 |
| 多片同步 | 触发 AD9361 MCS 和 FPGA sync | 复位/对齐 baseband 数据路径 |
| 相位测量 | 从 DMA raw IQ 计算相位差 | 提供 raw IQ 采样 |
| 相位补偿 | 写 `switch_phase` / `cal_phase` | 实时旋转 8 路 IQ |
| 采集控制 | 写采集长度、触发采集、启动 DMA | 缓存指定长度 IQ 并输出 AXI-Stream |
| 数据发送 | TCP 封包和发送 | 无 |
| 校准表 | 文件维护、查找、应用 | 无 |

### 16.2 `rf_switch` 与 `dma_src` 的组合

| 场景 | `rf_switch` | `dma_src` | 说明 |
| --- | --- | --- | --- |
| 内部相位校准 | 0 | 0 | 内部 TX 参考进入 RX，采集 raw IQ 用于测相 |
| 外部天线正常接收 | 1 | 1 | 采集补偿后 IQ |
| 未补偿 IQ 调试 | 由命令决定 | 0 | 用于上位机查看原始一致性 |
| 内部路径未校准观察 | 0 | 0 | 打开 TX 参考，发送 raw IQ 给上位机 |
| 外部路径未校准观察 | 1 | 0 | 打开 TX 参考，发送 raw IQ 给上位机 |

## 17. 构建方式

工程使用 CMake，默认从 Buildroot 输出目录寻找交叉编译工具链：

```text
buildroot-xilinx/output/dfone/host/share/buildroot/toolchainfile.cmake
```

`CMakeLists.txt` 会把以下代码编译进 `init_ad9361`：

```text
main.c
dfone_cal_table.c
dfone_cal_table_service.c
lib/ad9361/*.c
lib/platform/*.c
lib/linux_platform/*.c
lib/chdr/*.c
lib/no_os/*.c
```

链接库：

```text
pthread
m
```

## 18. 常见故障点和排查方向

| 现象 | 可能位置 | 排查方向 |
| --- | --- | --- |
| 上位机连不上 | `dfone_manager_init()` / socket bind | 确认 49208/49209 是否被占用，板卡 IP 是否正确 |
| IQ 没有数据或长度异常 | `dfone_capture_and_send_iq()` / DMA | 确认 `sample_capture_en`、`capture_sample_len`、DMA S2MM 状态 |
| DMA 超时 | `axi_dma_control_s2mm_transfer()` | 检查 FPGA AXI-Stream 是否输出、`tready/tvalid/tlast` 是否正常 |
| 相位补偿不生效 | `switch_phase`/`cal_phase` 写入 | 检查 `dma_src_sel` 是否为 1，寄存器 reg7..20 是否写入 |
| 内部校准失败 | TX 参考或 raw IQ 质量 | 检查 TX LO 是否打开、PA 是否使能、RF switch 是否为内部路径 |
| 频点切换后相位漂移 | MCS/baseband sync/校准表 | 检查 RX LO high word 后是否执行 MCS 和内部校准 |
| 校准表未应用 | `dfone_cal_table_find()` | 检查文件路径、采样率、RX LO 记录和格式 |
| ADF4002 不锁 | `adf4002_configure()` / FPGA ref clk sel | 检查 SPI CS、参考时钟选择、`adf4002_mux_out` |

## 19. 和 FPGA 架构文档的对应关系

下位机软件文档主要描述 PS/Linux 程序如何驱动系统；FPGA 文档主要描述 PL 内部的数据通路。二者的接口关系如下：

| 下位机动作 | FPGA 文档对应模块 |
| --- | --- |
| 写 `baseband_adc_sync_rst` | `center_control_v1_0`、`ad9361_clock_convert` |
| 写 `capture_sample_len` / `sample_capture_en` | `center_control_v1_0`、`pingpong_fifo_wrapper` |
| 写 `dma_src_sel` | raw/compensated IQ mux |
| 写 `rf_switch_sel` | RF switch 控制输出 |
| 写 `ch1..ch7_switch_phase` | `multi_channel_phase_compensation` |
| 写 `ch01..ch07_cal_phase` | `multi_channel_phase_compensation` |
| 启动 AXI DMA S2MM | `dfone_ps_bd_wrapper` 中的 AXI DMA |
| 发送 active TX reference | `internal_cal_src` -> `ad9361_clock_convert` -> AD9361_C TX |
