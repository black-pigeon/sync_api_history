# DFONE 上位机驱动层、GUI 层与后续 API 边界

## 目标

本文记录当前上位机侧的职责划分：基础 API 层、内部 API 层、GUI 层和底层硬件交互层分别负责什么，以及后续给客户提供的 API 应该暴露到什么程度。

结论：API 层应该作为统一基础层，用户程序和我们的内部 API/GUI 都基于这一层使用设备。客户常规使用只暴露“设备配置 + 获取校准后的 IQ 数据”；校准表、相位差计算、phase counts、工厂校准细节作为内部 API 在基础 API 之上扩展，不进入客户常规接口。

当前已经新增基础 API facade：

- `public/include/dfone/session.hpp`
- `internal/src/device/session.cpp`

客户侧和内部普通采集流程都应优先包含 `dfone/session.hpp`，不要直接依赖内部头文件
`dfone/internal/dfone_host.hpp`。

源码目录已经按交付边界拆分：

- `public/include/dfone/`：客户可交付 API 头文件。
- `internal/include/dfone/internal/`：内部 host、协议、transport、processing 头文件。
- `internal/src/`：内部实现。
- `internal/programs/gui/` 和 `internal/programs/cli/`：内部 GUI 与联调工具。

## 目标分层

```text
用户程序                         内部 GUI 程序
   |                                  |
   v                                  v
基础 API 层: dfone/session.hpp   内部 API: factory/calibration/service
   |                                  |
   +---------------+------------------+
                   |
                   v
连接与硬件交互层: DfOneHost / ControlClient / StreamClient
                   |
                   v
                 SDR
```

这个结构的关键点：

- 用户程序和内部 GUI 都不直接碰 TCP 协议和寄存器命令。
- 基础 API 层是双方共同使用的设备访问层。
- 内部 API 在基础 API 之上增加工厂校准、表文件生成、补偿验证、调试绘图等自有功能。
- 校准相关实现可以使用更底层的 `DfOneHost`，但这属于内部 API，不向客户常规接口暴露。
- GUI 只是内部 API 和基础 API 的一个使用者，不应该成为硬件控制逻辑的所有者。

## 连接与硬件交互层职责

主要位置：

- `internal/include/dfone/internal/`
- `internal/src/device/`
- `internal/src/transport/`
- `internal/src/processing/`

连接与硬件交互层负责把 C++ 调用转换成板端控制命令和 IQ 数据流。这里可以包含校准表和相位计算所需的底层能力，但这些内容不等于基础 API，也不直接面向客户。

职责范围：

- 连接生命周期：
  - 板卡 IP、命令端口、数据端口
  - 初始化和关闭设备连接
- RF 和板端控制：
  - 采样率
  - RX LO
  - RX Gain
  - 参考时钟源
  - TX 校准源
  - 校准模式 / 正常模式
- 校准后 IQ 获取：
  - 只使用板端 active calibration table
  - 上位机 normal capture 不再从本地校准表查相位并下发补偿
  - 通过 `DfOneHost::capture_once()` 获取同步后的 IQ
- 未校准 / 校准模式 IQ 获取：
  - internal switch IQ
  - external switch IQ
  - uncorrected normal IQ
- 校准逻辑：
  - 通过 `DfOneHost::run_calibration_once()` 执行一次校准采集
  - 计算 internal/external 相对相位
  - 生成 `CalibrationEntry`
  - 保存和加载校准表
  - 维护最近一次校准结果和最近一次采集快照
- 处理算法：
  - IQ payload 解包
  - 相对相位计算
  - IQ 分析数据构建
  - DOA 估计

当前内部重要类型和函数：

- `dfone::DeviceEndpoint`
- `dfone::StreamConfig`
- `dfone::CaptureRequest`
- `dfone::CaptureSnapshot`
- `dfone::CalibrationEntry`
- `dfone::DfOneHost`
- `dfone::build_iq_analysis()`
- `dfone::compute_relative_phase_counts()`
- `dfone::estimate_doa()`

其中 `DfOneHost` 是内部硬件交互入口；`CalibrationEntry`、`compute_relative_phase_counts()`、工厂校准 sweep、校准表读写等只应作为内部/工厂接口使用，不应进入基础 API 的客户常规使用面。

## 基础 API 层职责

主要位置：

- `public/include/dfone/session.hpp`
- `internal/src/device/session.cpp`

基础 API 层是用户程序和内部 API 共同使用的设备访问入口。

职责范围：

- 连接 / 断开设备。
- 设置工作模式。
- 设置同步采集模式下的共同 RX LO。
- 设置同步采集模式下的共同 RX gain。
- 设置同步采集模式下的共同采样率。
- 选择参考时钟。
- 获取板端已经校准好的 IQ。
- 获取未经过校准的 IQ。
- 返回必要采集元数据和错误信息。

基础 API 层不负责：

- 生成校准表。
- 暴露校准表格式。
- 暴露相位差计算。
- 暴露 phase counts。
- 执行工厂校准 sweep。
- 执行外部补偿验证。

## 客户公开 API 边界

客户公开 API 是基础 API 层的客户使用面。它的职责只应包括：

- 连接设备。
- 设置客户需要的采集参数：
  - device IP
  - sample rate
  - RX LO
  - RX gain
  - capture frame count
- 获取板端已经校准好的 IQ 数据。
- 返回必要的采集元数据：
  - sample rate
  - RX LO
  - frame count
  - channel count
  - IQ payload 格式
- 返回错误状态。

## 现有内部 API 列表

当前 `dfone::DfOneHost` 已经具备的内部接口如下。这里列出来是为了说明客户 API 可以如何封装它们，但这些函数本身不一定直接暴露给客户。

连接相关：

| 现有接口 | 说明 | 客户 API 暴露建议 |
| --- | --- | --- |
| `DfOneHost(DeviceEndpoint)` | 构造 host 对象，保存 IP/端口 | 封装进 `connect()` |
| `initialize()` | 建立控制通道和数据通道 | 封装进 `connect()` |
| `shutdown()` | 关闭控制通道和数据通道 | 封装进 `disconnect()` |

同步采集配置相关：

| 现有接口 | 说明 | 客户 API 暴露建议 |
| --- | --- | --- |
| `apply_stream_config(StreamConfig)` | 一次性应用 sample rate、RX gain、RX LO、参考时钟等配置 | 可作为内部实现 |
| `set_rx_lo_frequency(rx_lo_hz)` | 设置共同 RX LO | 暴露为 `set_rx_lo()` 或并入 `configure()` |
| `set_rx_gain(gain_db)` | 设置共同 RX gain | 暴露为 `set_rx_gain()` 或并入 `configure()` |
| `set_sample_rate(sample_rate_hz)` | 设置共同采样率 | 暴露为 `set_sample_rate()` 或并入 `configure()` |
| `set_ref_clock_source(source)` | 选择参考时钟 | 暴露为 `set_reference_clock()` 或并入 `configure()` |

IQ 获取相关：

| 现有接口 | 说明 | 客户 API 暴露建议 |
| --- | --- | --- |
| `capture_once(CaptureRequest)` | 获取板端已经补偿后的同步 IQ，结果在 `last_capture_snapshot().synchronized_iq` | 暴露为 `capture_iq()` |
| `capture_uncorrected_once(CaptureRequest)` | 获取未经过补偿的 IQ，结果在 `last_capture_snapshot().uncorrected_iq` | 如客户确实需要，可暴露为 `capture_uncorrected_iq()` |
| `last_capture_snapshot()` | 返回最近一次采集快照 | 客户 API 内部使用，客户看到更窄的 `DfOneIqCapture` |

内部/工厂接口，不建议进入客户常规 API：

| 现有接口 | 说明 |
| --- | --- |
| `run_calibration_once()` | 工厂校准采集 |
| `load_calibration_table()` | 内部加载校准表，用于工厂/验证流程 |
| `save_calibration_table()` | 保存工厂校准表 |
| `set_calibration_entry()` | 内部维护校准表 entry |
| `calibration_entries()` | 内部查看校准表 |
| `current_tx_attenuation_db()` / `last_calibration_iq_peak()` | 工厂校准辅助状态 |
| `set_tx_attenuation()` / `set_tx_cal_source()` / `set_tx_lo_frequency()` / `tune_lo_frequency()` | 校准和内部调试相关 |
| `build_iq_analysis()` / `compute_relative_phase_counts()` / `estimate_doa()` | 处理和调试分析相关，不属于基础 IQ capture API |

## 内部 API 层职责

内部 API 层位于基础 API 层之上，也可以在必要时调用更底层的 `DfOneHost` 工厂接口。它服务于内部 GUI、工厂校准工具和售后维护工具。

内部 API 可以包含：

- 工厂校准 sweep。
- 校准表生成。
- 校准表上传到板端 active calibration table。
- 从板端下载 active calibration table。
- 外部补偿验证。
- PlutoSDR 控制脚本集成。
- IQ/phase/DOA 调试分析。
- GUI 专用的异步 worker 编排。

内部 API 不应该改变基础 API 的语义。也就是说，内部 GUI 在做普通 IQ 采集时，应和客户程序一样走 `DfOneSession::capture_iq()`；只有进入工厂校准或调试页面时，才调用内部 API。

## 客户获取 IQ 的建议步骤

客户侧建议按照下面的步骤获取 IQ。这个流程对应你列出的 8 个动作，并标明当前实现状态。

| 步骤 | 客户动作 | 当前内部实现 | 状态 |
| --- | --- | --- | --- |
| 1 | 连接设备 | `DfOneHost(endpoint)` + `initialize()` | 已有 |
| 1 | 断开设备 | `shutdown()` | 已有 |
| 2 | 设置工作模式：同步采集模式 | 当前 normal capture 默认就是同步采集路径，`capture_once()` 请求 synchronized IQ | 已有 |
| 2 | 设置工作模式：4 片 AD9361 独立工作模式 | 当前没有独立工作模式的 host API 和板端命令抽象 | 未实现 |
| 3 | 同步模式下设置共同 RX LO | `set_rx_lo_frequency()` 或 `apply_stream_config()` | 已有 |
| 4 | 同步模式下设置共同 RX gain | `set_rx_gain()` 或 `apply_stream_config()` | 已有 |
| 5 | 同步模式下设置共同采样率 | `set_sample_rate()` 或 `apply_stream_config()` | 已有 |
| 6 | 同步模式下获取经过校准的 IQ | `capture_once()` -> `synchronized_iq` | 已有 |
| 7 | 同步模式下获取未经过校准的 IQ | `capture_uncorrected_once()` -> `uncorrected_iq` | 已有 |
| 8 | 选择参考时钟 | `set_ref_clock_source()` 或 `apply_stream_config()` | 已有 |

客户 API 推荐枚举：

```cpp
enum class DfOneWorkMode {
    SynchronizedCapture,
    IndependentAd9361,  // reserved, not implemented yet
};

enum class DfOneReferenceClock {
    Default = 0,
    External = 1,
    Source2 = 2,
    Source3 = 3,
};
```

客户 API 推荐配置类型：

```cpp
struct DfOneEndpoint {
    std::string device_ip;
    std::uint16_t command_port;
    std::uint16_t data_port;
};

struct DfOneCaptureConfig {
    DfOneWorkMode work_mode;
    DfOneReferenceClock reference_clock;
    std::uint32_t sample_rate_hz;
    std::uint64_t rx_lo_hz;
    std::uint32_t rx_gain_db;
};
```

客户公开 API 不应暴露：

- 校准表路径、格式、上传/下载细节。
- `CalibrationEntry`。
- internal/external phase。
- switch phase delta。
- phase counts。
- 相位差计算函数或算法。
- 工厂校准 sweep。
- PlutoSDR 外部补偿验证。
- GUI 状态和绘图分析状态。

## GUI 层职责

主要位置：

- `internal/programs/gui/src/dfone_gui.cpp`
- `internal/programs/gui/src/dfone_gui_common.hpp`
- `internal/programs/gui/src/dfone_gui_utils.cpp`
- `internal/programs/gui/src/dfone_gui_plots.cpp`

GUI 层只负责交互、状态显示和可视化。

职责范围：

- 用 `GuiModel` 保存界面输入状态。
- 用 `GuiRuntime` 保存异步运行状态。
- 启动 worker thread，避免采集或校准时阻塞界面。
- 绘制 ImGui 控件：
  - 连接
  - RF 配置
  - 工厂校准
  - 外部补偿验证
  - IQ 采集
  - 板端 eMMC 校准表上传/下载
  - DOA 窗口
- 把 GUI 输入转换成 host 层结构体。
- 显示状态、错误、进度条、IQ 波形、相位曲线和 DOA 结果。
- 提供实验室调试流程。

GUI 层不应作为客户 API 暴露。`GuiModel`、`GuiRuntime`、`FactoryRxGainEntry`、文件选择状态等都是 GUI 内部实现细节。

## 校准后 IQ 数据路径

后续客户 API 获取校准后 IQ 的推荐路径：

```text
内部工厂/维护阶段:
    DfOneHost::run_calibration_once()
    -> DfOneHost::save_calibration_table()
    -> 上传校准表到板端 active calibration table

客户采集阶段:
    客户配置
    -> dfone::StreamConfig
    -> DfOneHost::apply_stream_config()
    -> DfOneHost::capture_once(CaptureRequest)
    -> DfOneHost::last_capture_snapshot().synchronized_iq
```

客户 API 只需要返回校准后的 IQ payload。当前内部实现中，该数据来自 `CaptureSnapshot::synchronized_iq`。
该数据应由板端 active calibration table 完成补偿；上位机不应在 normal capture 中使用本地校准表做二次查表。

当前 IQ payload 格式：

- 每帧 8 个通道
- 每个通道顺序为 I、Q
- 每个 I/Q 样点是 signed 16-bit little-endian
- 每帧大小为 `8 channels * 2 values * 2 bytes = 32 bytes`
- 帧内顺序：

```text
CH0_I CH0_Q CH1_I CH1_Q ... CH7_I CH7_Q
```

建议后续客户 API 先提供一个原始 payload 形式，避免不必要的拷贝。这里不放 phase counts，也不放校准表信息：

```cpp
struct DfOneIqCapture {
    std::uint32_t sample_rate_hz;
    std::uint64_t rx_lo_hz;
    std::size_t frames;
    std::size_t channel_count;
    std::vector<std::uint8_t> payload_cs16_le;
};
```

如果客户不希望自己解析 byte payload，再额外提供解包辅助类型：

```cpp
struct IqChannelBlock {
    std::vector<std::int16_t> i[dfone::kIqChannelCount];
    std::vector<std::int16_t> q[dfone::kIqChannelCount];
};
```

## 基础 API 形态

基础 API 已通过 `DfOneSession` 提供。这个接口只给设备配置和 IQ，不给校准内部细节：

```cpp
class DfOneSession {
public:
    bool connect(const DfOneEndpoint &endpoint);
    void disconnect();

    bool configure(const DfOneCaptureConfig &config);
    bool set_reference_clock(DfOneReferenceClock source);
    bool set_rx_lo(std::uint64_t rx_lo_hz);
    bool set_rx_gain(std::uint32_t gain_db);
    bool set_sample_rate(std::uint32_t sample_rate_hz);

    bool capture_iq(std::size_t frames, DfOneIqCapture &out);
    bool capture_uncorrected_iq(std::size_t frames, DfOneIqCapture &out);
};
```

基础 API 设计原则：

- 校准后 IQ 必须从基础 API 类型返回，不能从 GUI 状态读取。
- 第一版 API 可以先做阻塞式采集；客户确实需要时再补异步 API。
- 文件输出应是可选项。API 必须支持只返回内存数据，不强制写 `.cs16` 文件。
- 校准后 IQ 采集必须只依赖板端 active calibration table。
- 基础 API 不暴露校准表管理。
- 如果少数客户确实需要维护校准表，应单独提供 factory/service API，不和 IQ capture API 混在一起。
- 基础 API 不暴露相位差计算、phase counts、internal/external IQ 校准流程。
- 不暴露 ImGui、`GuiModel`、`GuiRuntime` 或 GUI worker thread 细节。
- 错误返回需要明确化。当前内部接口多为 `bool`，客户 API 后续建议升级为错误码或结构化状态。

## 当前边界缺口

这些内容目前放在 GUI 或内部 host 层里对实验室工具是可接受的，但发布客户常规 API 时应隐藏：

- 板端 eMMC 校准表 TCP 上传/下载目前在 `internal/programs/gui/src/dfone_gui_utils.cpp`。
  - 这应属于 factory/service API，不属于客户 IQ capture API。
- 工厂校准 sweep 编排目前在 GUI 按钮回调里。
  - 这应属于内部工厂工具，不属于客户 IQ capture API。
- 外部补偿验证混合了 GUI 状态、PlutoSDR shell 命令、host capture 和表文件写入。
  - 这更像实验室调试流程，不建议作为客户 API 暴露。
- GUI 绘图使用的 `dfone::build_iq_analysis()` 是可复用处理函数，但绘图本身必须留在 GUI 层。

## 职责归属表

| 功能区域 | 内部 Host/工厂层 | 客户公开 API | GUI 层 |
| --- | --- | --- |
| TCP 命令/数据协议 | 拥有 | 不暴露 | 不拥有 |
| 设备连接 | 拥有 | 暴露 connect/disconnect | 调用 |
| RF 配置 | 拥有 | 暴露必要采集参数 | 编辑参数并调用 |
| 校准表解析/保存 | 拥有 | 不暴露 | 工厂界面可选择路径 |
| normal capture 使用的校准表 | 只使用板端 active table | 不感知 | 不参与查表 |
| 相位差计算 | 拥有 | 不暴露 | 只显示结果或调试图 |
| 工厂校准 sweep | 拥有或应拥有 | 不暴露 | 当前实验室流程 |
| 校准后 IQ 采集 | 拥有 | 暴露 capture_iq | 调用并显示 |
| IQ byte layout | 拥有 | 需要说明 payload 格式 | 显示派生数据 |
| Plot 绘制 | 不拥有 | 不暴露 | 拥有 |
| UI worker thread | 不拥有 | 不暴露 | 拥有 |

## 推荐下一步重构

基础 API facade 已经新增：

- `public/include/dfone/session.hpp`
- `internal/src/device/session.cpp`

这一层对外只提供稳定的连接、配置和 IQ 采集接口，同时隐藏校准表、相位差算法、GUI 和实验室调试流程。之后 GUI 的 normal capture 也应改为调用同一套 session API，这样客户程序、CLI 和 GUI 的采集行为会保持一致。

后续可以继续做两件事：

- 新增一个只使用 `dfone/session.hpp` 的客户示例程序。
- 将 GUI 的 normal capture 路径逐步改为调用 `DfOneSession`，工厂校准路径继续使用内部 `DfOneHost`。
