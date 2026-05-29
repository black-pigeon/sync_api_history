# DFONE Host 上位机架构

本文档说明 DFONE Host 侧软件的工程结构、分层边界、网络协议封装、公共 API、内部 GUI/CLI、校准/采集/DOA 处理流程，以及它与板端 `init_ad9361_dfone` 服务的对应关系。

Host 工程位于：

```text
host_app/DFONE/
```

当前工程同时服务两类使用场景：

- 客户程序：只使用公开头文件 `dfone/session.hpp` 和静态库 `dfone_host`。
- 内部工具：使用 `dfone/internal/*` 和静态库 `dfone_factory_host`，支持工厂校准、校准表维护、补偿验证、DOA、调试绘图和 GUI。

## 1. 总体定位

DFONE Host 上位机是 PS/Linux 下位机服务与用户应用之间的 C++ SDK/工具层。它不直接访问 FPGA 寄存器，也不直接操作 AD9361 SPI；这些硬件动作由板端 `init_ad9361_dfone` 完成。Host 侧负责：

```text
用户 / GUI / CLI
        |
        v
DFONE Host SDK
        |
        +-- TCP command client：下发采样率、RX LO、RX gain、参考时钟、采集命令
        +-- TCP data client：接收 IQ 数据包
        +-- Public API facade：隐藏协议、校准表、内部相位算法
        +-- Internal host API：工厂校准、表文件、调试采集、DOA
        +-- Processing：IQ 解包、相位估计、DOA 谱计算
        +-- GUI/CLI：内部生产、维护、调试工具
        |
        v
板端 init_ad9361_dfone
        |
        v
FPGA / AD9361 / ADF4002 / DMA
```

## 2. 工程结构

```text
host_app/DFONE/
  CMakeLists.txt
  README.md
  SOURCE_LAYOUT.md
  HOST_GUI_API_BOUNDARY.md
  HOST_ARCHITECTURE.md
  PUBLIC_API_MANUAL.md

  public/include/dfone/
    session.hpp                         客户公开 API，稳定交付边界

  src/common/include/dfone/internal/
    protocol.hpp                        内部协议常量、命令地址、数据结构
    control_client.hpp                  TCP 控制通道封装
    stream_client.hpp                   TCP 数据通道封装
    log.hpp                             内部日志辅助

  src/
    public/session.cpp                  public DfOneSession 的实现
    transport/control_client.cpp        command socket、命令包、响应解析
    transport/stream_client.cpp         data socket、IQ 包接收

  factory/include/dfone/internal/
    dfone_host.hpp                      内部 Host/factory API
    iq_processing.hpp                   IQ 解包、相位计算、分析数据构建
    doa_processing.hpp                  DOA 配置、结果和估计入口

  factory/src/
    dfone_host.cpp                      内部设备状态机、校准和采集流程
    iq_processing.cpp                   CS16 解析、相位估计
    doa_processing.cpp                  beamforming DOA

  apps/
    cli/dfone_cli.cpp                   内部联调 CLI
    calibration_gui/dfone_gui.cpp       内部校准/采集 GUI
    factory_gui/dfone_factory_gui.cpp   内部维护 GUI
    gui_common/                         内部 GUI 共用绘图和工具

  user_gui/
    src/user_cli.cpp                    只使用 public API 的客户 CLI 示例
    src/user_gui.cpp                    只使用 public API 的客户 GUI 示例
    README.md                           public API 示例说明

  tools/
    build_release.sh                    发布构建辅助脚本
```

## 3. 分层架构

```mermaid
flowchart TD
    User["客户应用\nuser code"]
    UserCli["user_gui/dfone_user_cli\npublic API example"]
    UserGui["user_gui/dfone_user_gui\npublic API example"]
    InternalCli["internal dfone_cli"]
    InternalGui["internal dfone_gui"]

    Public["Public API\npublic/include/dfone/session.hpp\nDfOneSession"]
    SessionImpl["session.cpp\npublic facade implementation"]

    Host["DfOneHost\ninternal host/factory API"]
    Control["ControlClient\nTCP command 49208"]
    Stream["StreamClient\nTCP data 49209"]
    Protocol["protocol.hpp\npacket types / command IDs"]
    IQ["iq_processing\nCS16 unpack / phase"]
    DOA["doa_processing\nbeamforming"]

    Board["init_ad9361_dfone\nboard service"]
    CalSvc["board calibration table service\nTCP 49310"]

    User --> Public
    UserCli --> Public
    UserGui --> Public
    Public --> SessionImpl
    SessionImpl --> Control
    SessionImpl --> Stream

    InternalCli --> Host
    InternalGui --> Host
    InternalGui --> IQ
    InternalGui --> DOA
    InternalGui --> CalSvc

    Host --> Control
    Host --> Stream
    Host --> IQ
    Host --> Protocol
    DOA --> IQ
    Control <-->|control packets| Board
    Stream <-->|IQ packets| Board
```

关键原则：

- `public/include/dfone/session.hpp` 是客户交付边界。
- `src/common/include/dfone/internal/*` 是公开库私有通信层头文件，不作为客户 API 安装。
- `factory/include/dfone/internal/*` 是内部工厂工具边界，不建议客户包含。
- `DfOneSession` 隐藏 TCP 协议、校准表、phase counts、工厂校准和 GUI 细节。
- `DfOneHost` 是内部功能入口，用于 GUI、CLI、工厂校准和调试。
- GUI 是 Host API 的使用者，不拥有底层硬件协议。

## 4. 构建目标

顶层 `CMakeLists.txt` 定义：

| Target | 类型 | 说明 |
| --- | --- | --- |
| `dfone_host` | static library | 客户公开库，包含 public facade 和普通采集所需 TCP transport |
| `dfone_factory_host` | static library | 内部工厂库，包含 `DfOneHost`、工厂校准、IQ/DOA processing 和完整内部控制命令 |
| `dfone_cli` | executable | 内部 CLI，使用 `dfone/internal/dfone_host.hpp` |
| `dfone_gui` | executable | 内部 ImGui 校准/采集 GUI，链接 `dfone_factory_host` |
| `dfone_factory_gui` | executable | 内部维护 GUI，包含授权、固件更新和网口配置 |

`user_gui/CMakeLists.txt` 定义：

| Target | 类型 | 说明 |
| --- | --- | --- |
| `dfone_user_cli` | executable | 客户 CLI 示例，只包含 `dfone/session.hpp` |
| `dfone_user_gui` | executable | 客户 GUI 示例，只包含 `dfone/session.hpp` |

安装规则只安装：

```text
dfone_host
public/include/
```

不会安装 `dfone_factory_host`、`src/common/include`、`factory/include` 和内部 GUI/CLI 源码。

## 5. Public API 层

Public API 位于：

```text
public/include/dfone/session.hpp
src/public/session.cpp
```

`DfOneSession` 直接使用普通采集所需的 `ControlClient` / `StreamClient` 命令，不依赖 `DfOneHost`。这样客户链接 `dfone_host` 时，静态库中不会带出 `run_calibration_once()`、校准表读写、硬件授权或固件维护入口。

公开类型：

| 类型 | 说明 |
| --- | --- |
| `DfOneEndpoint` | 设备 IP、command port、data port |
| `DfOneCaptureConfig` | 同步采集配置：工作模式、参考时钟、采样率、RX LO、RX gain |
| `DfOneIqCapture` | 一次采集结果：类型、格式、采样率、LO、frame 数、payload |
| `DfOneSession` | 连接、配置和 IQ 采集入口 |

Public API 能力：

- 通过构造函数或 `open()` 连接设备。
- 断开设备。
- 一次性配置同步采集参数。
- 单独设置参考时钟、RX LO、RX gain、sample rate。
- 通过直观对象接口获取校准后 IQ：`get_iq()`。
- 通过直观对象接口获取未补偿 IQ：`get_uncorrected_iq()`。
- 保留显式输出参数接口：`capture_iq()` / `capture_uncorrected_iq()`。
- 读取最近配置和错误字符串。

推荐用户写法：

```cpp
dfone::DfOneDevice dev("192.168.7.2");
dev.set_sample_rate_hz(30'720'000);
dev.set_frequency_hz(2'400'000'000ULL);
dev.set_gain_db(30);

auto iq = dev.get_iq(65536);
```

构造函数会立即连接设备；连接失败时抛出 `std::runtime_error`。不希望使用异常的程序可以使用默认构造 + `open()`。

Public API 不暴露：

- 校准表格式和上传/下载。
- internal/external uncalibrated IQ 工厂流程。
- phase counts 和相位差计算函数。
- TX attenuation、TX calibration source、ADF4002 重新配置。
- DOA、GUI 状态、worker thread、绘图对象。

## 6. Internal Host 层

内部 Host 入口：

```text
factory/include/dfone/internal/dfone_host.hpp
factory/src/dfone_host.cpp
```

`DfOneHost` 负责把较高层的“采集/校准/配置”动作编排成一组 `ControlClient` 命令和 `StreamClient` 数据接收。

主要能力：

| 能力 | 接口 |
| --- | --- |
| 连接生命周期 | `initialize()` / `shutdown()` |
| 一次性配置 | `apply_stream_config()` |
| 单独配置 | `set_sample_rate()` / `set_rx_gain()` / `set_rx_lo_frequency()` |
| 内部调试配置 | `set_tx_attenuation()` / `set_tx_cal_source()` / `configure_adf4002()` |
| 普通采集 | `capture_once()` |
| 未补偿采集 | `capture_uncorrected_once()` |
| 工厂校准 | `run_calibration_once()` |
| 校准表文件 | `load_calibration_table()` / `save_calibration_table()` |
| 最近结果 | `last_calibration()` / `last_capture_snapshot()` |

内部状态：

| 字段 | 作用 |
| --- | --- |
| `endpoint_` | 设备 IP 和端口 |
| `last_config_` | 最近一次 stream 配置 |
| `last_calibration_` | 最近一次工厂校准结果 |
| `calibration_table_` | Host 侧校准表内存副本 |
| `last_capture_snapshot_` | 最近一次 internal/external/synchronized/uncorrected IQ |
| `work_mode_` | 内部 normal/calibration 状态 |
| `control_` | TCP command client |
| `stream_` | TCP data client |

## 7. Transport 层

### 7.1 ControlClient

`ControlClient` 位于：

```text
src/common/include/dfone/internal/control_client.hpp
src/transport/control_client.cpp
```

职责：

- 连接板端 command TCP 端口，默认 `49208`。
- 发送固定 24 字节控制包。
- 读取 `PACKET_TYPE_RESP` 响应。
- 对采集命令，先发命令，再通过 `StreamClient` 读取 IQ 包，最后读取响应。

命令发送格式：

```text
16 bytes packet header
uint32 data
uint32 addr
```

包头序列化与板端一致：

```text
word0 = sid << 24 | packet_len
word1 = magic_type << 16 | seq
word2 = timestamp low
word3 = timestamp high
```

Host 侧使用：

```text
sid         = 0x70
magic_type  = PACKET_TYPE_CTRL
packet_len  = 24
timestamp   = 0
```

### 7.2 StreamClient

`StreamClient` 位于：

```text
src/common/include/dfone/internal/stream_client.hpp
src/transport/stream_client.cpp
```

职责：

- 连接板端 data TCP 端口，默认 `49209`。
- 设置较大的 socket receive buffer。
- 读取 16 字节 DFONE 包头。
- 检查 packet length，最大限制为 64 MiB。
- 读取 IQ payload。
- 接收包类型允许 `PACKET_TYPE_RX_IQ` 和 `PACKET_TYPE_CAL`。

正常 IQ 获取由 `ControlClient::send_command_for_capture()` 协调：

```text
send command on 49208
        |
        v
read IQ packet on 49209
        |
        v
read response on 49208
```

## 8. 协议定义

内部协议定义位于：

```text
src/common/include/dfone/internal/protocol.hpp
```

常量：

| 名称 | 值 | 说明 |
| --- | --- | --- |
| `kDefaultCommandPort` | `49208` | 板端控制端口 |
| `kDefaultDataPort` | `49209` | 板端 IQ 数据端口 |
| `kPhaseCompCount` | `7` | CH1..CH7 相对 CH0 的相位补偿项数量 |
| `kIqChannelCount` | `8` | IQ 通道数量 |

包类型：

| 类型 | 值 | 说明 |
| --- | --- | --- |
| `PacketType::kControl` | `0x5501` | 控制命令 |
| `PacketType::kResponse` | `0x5502` | 控制响应 |
| `PacketType::kRxIq` | `0x5503` | RX IQ 数据 |
| `PacketType::kTxIq` | `0x5504` | 预留 |
| `PacketType::kTxFlowControl` | `0x5505` | 预留 |
| `PacketType::kCalibration` | `0x5506` | 校准结果 |

Host 内部命令地址与板端 `dfone_manager.h` 保持一致。Public API 常用命令映射：

| Public API | 内部命令 |
| --- | --- |
| `set_reference_clock()` | `CommandAddress::kSetRefClockSource` |
| `set_sample_rate()` | `CommandAddress::kSetSampleClockRate` |
| `set_rx_gain()` | `CommandAddress::kSetRxGain` |
| `set_rx_lo()` | `kSetRxLoFreqLow` + `kSetRxLoFreqHigh` |
| `capture_iq()` | `CommandAddress::kGetIq` |
| `capture_uncorrected_iq()` | `CommandAddress::kGetUncorrectedIq` |

## 9. 采集数据格式

Public API 返回 `DfOneIqCapture::payload`，格式为：

```text
DfOneIqSampleFormat::kCs16LeInterleavedChannels
```

每 frame 32 字节：

```text
CH0_I int16 little-endian
CH0_Q int16 little-endian
CH1_I int16 little-endian
CH1_Q int16 little-endian
...
CH7_I int16 little-endian
CH7_Q int16 little-endian
```

即：

```text
8 channels x 2 values/channel x 2 bytes = 32 bytes/frame
```

Public 常量：

```cpp
dfone::kDfOneApiChannelCount == 8
dfone::kDfOneApiBytesPerFrame == 32
```

## 10. 普通采集流程

```mermaid
sequenceDiagram
    participant App as User App / GUI
    participant Session as DfOneSession
    participant Host as DfOneHost
    participant Ctrl as ControlClient
    participant Stream as StreamClient
    participant Board as init_ad9361_dfone

    App->>Session: connect(endpoint)
    Session->>Host: initialize()
    Host->>Ctrl: connect 49208
    Host->>Stream: connect 49209

    App->>Session: configure(config)
    Session->>Host: apply_stream_config()
    Host->>Ctrl: set ref clock / sample rate / gain / RX LO
    Ctrl->>Board: command packets
    Board-->>Ctrl: response packets

    App->>Session: capture_iq(frames)
    Session->>Host: capture_once()
    Host->>Ctrl: kGetIq(frames)
    Ctrl->>Board: command packet
    Board-->>Stream: PACKET_TYPE_RX_IQ + payload
    Stream-->>Host: IqCapture
    Board-->>Ctrl: response
    Host-->>Session: synchronized_iq
    Session-->>App: DfOneIqCapture
```

`capture_uncorrected_iq()` 的流程类似，但命令为 `kGetUncorrectedIq`，板端会临时切换 DMA 源为 raw IQ。

## 11. 工厂校准流程

工厂校准属于内部工具能力，不进入客户常规 API。入口是：

```cpp
DfOneHost::run_calibration_once()
```

内部流程：

```mermaid
flowchart TD
    A["run_calibration_once"] --> B["设置 calibration RX LO"]
    B --> C["设置 RX gain = 30 dB"]
    C --> D["自动调整 TX attenuation\n目标 IQ peak 约 1024"]
    D --> E["采集 internal uncalibrated IQ"]
    E --> F["计算 internal phase CH1..CH7 vs CH0"]
    F --> G["采集 external uncalibrated IQ"]
    G --> H["计算 external phase CH1..CH7 vs CH0"]
    H --> I["多次 repeat 做 circular mean"]
    I --> J["switch_phase_delta = external - internal"]
    J --> K["更新 CalibrationEntry"]
    K --> L["可选保存 internal/external .cs16"]
```

校准表保存格式由 `DfOneHost::save_calibration_table()` 生成：

```text
# DFONE calibration table v2
# tx_cal_source 0 zc
# sample_rate_hz rx_lo_hz switch_phase_delta[7]
30720000 2400000000 ...
```

Host 内部也兼容读取包含 21 个 phase 值的记录：

```text
internal_phase[7] external_phase[7] switch_phase_delta[7]
```

但保存到正式表时只写 `switch_phase_delta[7]`。

## 12. IQ 处理模块

`iq_processing` 负责：

- 写 `.cs16` 文件。
- 计算 CH1..CH7 相对 CH0 的相位。
- phase count 和 degree 转换。
- internal/external phase 相减。
- 为 GUI 构建绘图用的 `IqAnalysis`。

相位估计方式：

1. 按 8 通道 CS16 frame 解包。
2. 对 CH0 和目标通道分别去 DC。
3. 计算目标通道与 CH0 的复相关。
4. `atan2(sum_im, sum_re)` 得到相位。
5. 多个 block 使用 circular mean，避免 `+180/-180` 跳变。
6. 转换为 phase counts：

```text
16384 counts = 360 deg
[-8192, 8191] 对应 [-180 deg, +180 deg)
```

## 13. DOA 处理模块

`doa_processing` 是内部 GUI 的分析能力，不属于 public capture API。

当前支持：

| 算法 | 说明 |
| --- | --- |
| `DoaAlgorithm::kConventional` | 一维 ULA conventional beamforming |
| `DoaAlgorithm::kConventionalCircular` | 8 通道圆阵 conventional beamforming |
| `DoaAlgorithm::kMusicCircular` | 8 通道圆阵 MUSIC 子空间 DOA，使用协方差矩阵和信号/噪声子空间伪谱 |

输入：

- `IqAnalysis`，通常来自校准后同步 IQ。
- `DoaConfig`，包含中心频率、阵元间距或圆阵半径、MUSIC 信号数、角度扫描范围、样本范围、通道使能等。

输出：

- 角度数组。
- 归一化 dB 谱。
- 峰值列表。
- 半波长间距警告。
- 错误字符串。

## 14. 内部 GUI

内部 GUI 位于：

```text
apps/calibration_gui/
apps/factory_gui/
apps/gui_common/
```

主要职责：

- 连接设备，配置 RF 参数。
- 执行工厂校准和频点 sweep。
- 读取/保存校准表。
- 上传/下载板端 eMMC active calibration table。
- 执行补偿验证。
- 普通 IQ、未补偿 IQ、internal/external IQ 显示。
- DOA 窗口显示。
- 使用 worker thread 避免采集和校准阻塞界面。

GUI 状态由：

```text
GuiModel
GuiRuntime
```

保存。这些类型是 GUI 内部实现细节，不向用户 API 暴露。

## 15. 客户示例程序

客户示例位于：

```text
host_app/DFONE/user_gui/
```

它们只允许包含：

```cpp
#include "dfone/session.hpp"
```

示例程序：

| 程序 | 说明 |
| --- | --- |
| `dfone_user_cli` | public API 命令行采集示例 |
| `dfone_user_gui` | public API 简化 GUI，支持连接、配置、校准后/未校准 IQ 采集和基础绘图 |

这两个示例是客户开发的参考入口；内部 `dfone_cli` 和 `dfone_gui` 是生产/维护/调试工具。

## 16. 与下位机文档的对应关系

| Host 侧模块 | 下位机对应模块 |
| --- | --- |
| `ControlClient` | `dfone_manager.c` command TCP socket |
| `StreamClient` | `dfone_manager.c` data TCP socket |
| `CommandAddress` | `dfone_manager.h` 中的 `CUSTOM_*` |
| `DfOneHost::apply_stream_config()` | `handle_control()` 中 sample rate、gain、LO、ref clock 命令 |
| `DfOneHost::capture_once()` | `CUSTOM_SET_GET_IQ` -> `dfone_capture_and_send_iq()` |
| `DfOneHost::capture_uncorrected_once()` | `CUSTOM_SET_GET_UNCORR_IQ` |
| `DfOneHost::run_calibration_once()` | `CUSTOM_SET_GET_INTERNAL_UNCAL_IQ` / `CUSTOM_SET_GET_EXTERNAL_UNCAL_IQ` |
| GUI board table upload/download | `dfone_cal_table_service.c` TCP 49310 |
| `DfOneIqCapture::payload` | 板端 DMA 输出 CS16 8 通道 payload |

## 17. 发布边界建议

客户 SDK 包建议包含：

```text
public/include/dfone/session.hpp
libdfone_host.a
PUBLIC_API_MANUAL.md
user_gui/src/user_cli.cpp
user_gui/src/user_gui.cpp
```

内部工具包才包含：

```text
src/common/include/
factory/
apps/
HOST_GUI_API_BOUNDARY.md
FUNCTIONAL_PLAN.md
```

这样客户只看到稳定、简洁的采集 API，工厂校准和维护工具仍然可以保留完整能力。
