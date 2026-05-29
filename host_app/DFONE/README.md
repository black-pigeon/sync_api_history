# DFONE Host App

这个目录是 `DFONE` 上位机程序的新骨架，当前目标不是一次性把功能写满，而是先把后续开发的边界和分层定稳。

## 当前状态

当前已经建好：

- 独立的 `CMake` 工程
- `public / src / factory / apps` 四类目录边界
- 一个可编译的 `dfone_cli` 入口
- 面向后续开发的高层接口和占位实现
- 功能需求和校准流程记录在 `FUNCTIONAL_PLAN.md`

当前已经接入下位机现有 TCP 控制/数据协议，并实现了 IQ 接收、文件保存、相位差计算、ImGui 界面、校准表文件加载/保存和 IQ 录制。

## 为什么这样分层

结合板侧 `board/dfone/init_ad9361_dfone/main.c` 和 `dfone_manager.c`，DFONE 下位机当前使用控制和数据两条 TCP 链路：

- 控制链路
  - 默认命令口 `49208`
  - 负责 `rx_lo`、`rx_gain`、`sample_rate`、相位补偿、触发采集和控制响应等
- 数据链路
  - 默认数据口 `49209`
  - 负责普通 IQ、校准 IQ 和 record IQ payload 传输；板端在没有 data socket 时可回退到 command socket 发送部分 IQ 数据

所以这里先把职责拆成：

- `public/include/dfone`
  - 客户可交付 API，目前入口是 `dfone/session.hpp` 和 `dfone/maintenance.hpp`
- `src`
  - 客户公开库实现、普通采集 TCP transport，以及可公开的网口/固件维护 TCP 客户端
- `factory`
  - 内部工厂 host、校准、IQ/DOA processing 和测试
- `apps/cli`
  - 内部 CLI 或联调程序
- `apps/calibration_gui`、`apps/factory_gui`、`apps/gui_common`
  - 内部 ImGui 上位机

## 第一阶段开发建议

建议按这个顺序往里填：

1. 基于 IP 地址的 TCP 连接。已实现。
2. 采样率、RX 频率、RX 增益、TX 衰减配置。已实现。
3. TX 频率字段。已保留；当前下位机 RX LO 命令会同时设置活动 TX LO。
4. 内部模式和外部模式下的 8 通道 IQ 获取。已实现。
5. 通道 `1..7` 相对于通道 `0` 的相位差计算。已实现。
6. 建立 `采样率-频率-相位差` 校准表。已实现内存表和文件加载/保存。
7. 正常工作模式按当前采样率和频率查表，下发相位差，再获取补偿后的同步 IQ。已实现精确匹配查表。
8. 接入 ImGui，做连接、配置、校准、采集和显示界面。已实现初版。

客户侧建议使用的 API：

- `dfone::DfOneSession::connect`
- `dfone::DfOneSession::disconnect`
- `dfone::DfOneSession::configure`
- `dfone::DfOneSession::set_reference_clock`
- `dfone::DfOneSession::set_rx_lo`
- `dfone::DfOneSession::set_rx_gain`
- `dfone::DfOneSession::set_sample_rate`
- `dfone::DfOneSession::capture_iq`
- `dfone::DfOneSession::capture_uncorrected_iq`
- `dfone::DfOneMaintenance::get_board_id`
- `dfone::DfOneMaintenance::get_network_config`
- `dfone::DfOneMaintenance::set_network_config`
- `dfone::DfOneMaintenance::update_firmware`

客户侧 API 的快速使用说明见 `API_USAGE.md`，完整接口手册见
`PUBLIC_API_MANUAL.md`。

内部 GUI、工厂校准、授权加密和调试工具可以继续使用 `dfone/internal/*` 下的低层接口。

## 功能目标摘要

DFONE 上位机最终需要支持两种模式：

- 校准模式：先取开关 `0` 的 8 通道 IQ，计算各通道相对通道 `0` 的相位差；再取开关 `1` 的 8 通道 IQ，计算同样的相位差；最后计算两侧相位差的差值，并写入校准表。
- 正常工作模式：根据当前采样率和频率查校准表，取出开关相位差，下发到 SDR，然后获取经过内部校准和补偿后的同步 IQ。

GUI 显示目标：

- 校准模式下绘制内部/外部两组 8 通道 IQ，并在图下方绘制每个通道相对通道 `0` 的相位差。
- 正常模式下绘制同步后的 8 通道 IQ，并在图下方绘制每个通道相对通道 `0` 的相位差。

## IQ 录制流程

IQ 录制用于长时间、大长度地把 FPGA 侧打包后的 IQ 数据通过 record DMA 和 TCP
发送到上位机文件。当前实现先走“FPGA -> record DMA -> PS DDR buffer -> TCP ->
Host 文件”的直通链路；后续如果 FPGA 内部加入 NVMe/SSD 控制器，SSD 是否存在仍由
FPGA 寄存器上报，上位机不通过 Linux `/dev/sda`、`/dev/sdb` 判断。

```mermaid
flowchart TD
    A["用户在 GUI/CLI 选择录制参数"] --> B["选择通道数\n1 / 2 / 4"]
    B --> C["转换为 channel_mask\n1ch=0x1\n2ch=0x3\n4ch=0xF"]
    C --> D["读取 FPGA SSD 状态\nCUSTOM_GET_RECORD_STORAGE_HAS_SSD"]
    D --> E{"FPGA 上报 SSD 存在?"}
    E -- "否" --> F["最大录制长度 1024 MB"]
    E -- "是" --> G["最大录制长度 1024 * 1024 MB"]
    F --> H["校验 record length\n非 0 且 4 MB 整数倍"]
    G --> H
    H --> I["Host 下发通道掩码\nCUSTOM_SET_RECORD_ENABLE_CHAN"]
    I --> J["Host 下发开始录制\nCUSTOM_SET_RECORD_START_MB\n参数单位: MB"]

    J --> K["板端 main.c 校验参数"]
    K --> L["写 center_control 寄存器\nrecord_enable_chan\nrecord_byte_len\nrecord_start"]
    L --> M["FPGA sample_record\n按通道使能打包 IQ\n生成 AXI-Stream"]
    M --> N["record DMA S2MM\n/dev/my-axi-dma-driver_10\n每次突发 4 MB"]
    N --> O["PS mmap DMA buffer"]
    O --> P["板端封装 PACKET_TYPE_RECORD_IQ"]
    P --> Q["TCP data port 49209\n分包发送到 Host"]
    Q --> R["StreamClient::read_record_packets"]
    R --> S["Host 按期望字节数写入 .cs16 文件"]
```

关键限制和约定：

- 录制通道当前只支持 `0x1`、`0x3`、`0xF` 三种掩码，对应单通道、双通道和 4 通道。
- 上位机界面用 MB 配置录制长度，下位机再转换为 64 bit 字节长度写入 FPGA。
- 录制长度必须是 `4 MB` 的整数倍；record DMA 每个突发块大小固定为 `4 MB`。
- 无 FPGA SSD 时最大 `1 GB`；有 FPGA SSD 时最大 `1 TB`。
- IQ 数据包类型为 `PACKET_TYPE_RECORD_IQ`，Host 收满 `record_length_mb * 1024 * 1024`
  字节后结束写文件。

## DOA 功能实现路径

DOA 估计基于正常工作模式获取的补偿后同步 IQ，即 GUI 中 `Normal Sync Capture`
产生的 `synchronized_iq`。上位机先把 8 通道 IQ 解包为 `IqAnalysis::i/q`，再把
这些复数采样送入 DOA 处理模块。

第一版按线性阵列 `ULA` 实现 Conventional beamforming：

1. 使用当前 RX LO 作为中心频率，结合用户输入的阵元间距计算 `d / lambda`。
2. 对 8 通道补偿后 IQ 做可选去 DC 和通道 RMS 归一化。
3. 在 `-90 deg .. +90 deg` 范围内按步进扫描角度。
4. 对每个角度构造 steering vector，并计算该方向的平均波束功率。
5. 将谱归一化为 dB，寻找局部峰值并在 GUI 中显示角度谱和峰值表。

第一版的边界：

- 只支持一维 ULA 角度估计。
- 只实现 Conventional beamforming，不引入新的线性代数依赖。
- 当阵元间距超过半波长时，GUI 会提示可能存在空间混叠。
- 后续可在同一处理模块内扩展 MVDR/Capon；MUSIC 建议引入 Eigen 后再实现。

### DOA 天线间距设计

ULA 阵列相邻阵元间距建议满足半波长规则：

```text
d <= lambda / 2 = c / (2 * f)
```

其中 `d` 是相邻阵元相位中心间距，`f` 是当前或目标最高工作频率，
`c = 299792458 m/s`。如果 `d > lambda / 2`，DOA 角度谱会出现 grating lobes，
也就是多个方向产生相近峰值，造成方向歧义。

常用频点的半波长间距：

| 频率 | 半波长间距 |
| --- | ---: |
| 70 MHz | 2.14 m |
| 433 MHz | 346 mm |
| 900 MHz | 167 mm |
| 1 GHz | 150 mm |
| 2.4 GHz | 62.5 mm |
| 5.8 GHz | 25.8 mm |
| 6 GHz | 25.0 mm |

GUI 中 `Element Spacing m` 应填写相邻天线相位中心之间的距离，而不是 SMA
连接器中心距或 PCB 上的机械距离。对于 8 通道 ULA，总孔径为：

```text
L = (N - 1) * d = 7d
```

间距设计的取舍：

- 间距越大，总孔径越大，角度分辨率越好。
- 间距超过半波长，会产生空间混叠和假峰。
- 间距越小，宽频段适应性更好，但低频下孔径偏小，角度分辨率会下降。

建议配置：

- 如果主要在 `2.4 GHz` 附近做 DOA，可使用 `d = 62.5 mm`，GUI 填 `0.0625`。
- 如果主要在 `5.8 GHz` 或 `6 GHz` 附近做 DOA，可使用 `d = 25 mm`，GUI 填 `0.025`。
- 如果希望覆盖很宽频段，例如 `70 MHz .. 6 GHz`，不建议用一个固定间距 ULA
  覆盖全部频段；更现实的做法是准备多个阵列，或做可切换子阵列。

实际安装时需要保证：

- 8 个天线尽量排成直线，通道物理顺序与 `CH0..CH7` 一致。
- 天线极化方向一致。
- 线缆、连接器、射频前端的相位差尽量一致。
- 最好用已知角度的远场信号源做 DOA 专用校准，按频点补偿阵列误差。

完整流程见 `FUNCTIONAL_PLAN.md`。

## 编译

```bash
cd host_app/DFONE
cmake -S . -B build
cmake --build build -j
```

构建完成后会得到：

- `build/dfone_cli`
- `build/dfone_gui`

## 运行示例

```bash
./build/dfone_cli status
./build/dfone_cli calibrate-once --output cal_iq.cs16 --samples 65536
./build/dfone_cli capture-once --output iq_once.cs16 --samples 65536
./build/dfone_gui
```

`calibrate-once` 会保存内部/外部两份 IQ 文件，并打印 `internal_phase`、`external_phase` 和 `switch_phase_delta`。`capture-once` 会按当前配置触发下位机同步采集并保存 IQ。当前下位机采集长度固定为 `4MiB`，所以 `--samples` 只控制上位机保存文件时截取多少帧。
默认设备 IP 是 `192.168.7.2`。

GUI 中的 `Calibration Table` 字段用于指定校准表文件。点击 `Calibration Mode Capture` 后，当前频点的校准结果会写入内存表并自动保存到该文件；点击 `Normal Sync Capture` 前会加载该表，并按 `sample_rate_hz + rx_lo_hz` 精确匹配后下发 `switch_phase_delta[7]`。

校准表文件为文本格式：

```text
# DFONE calibration table v2
# tx_cal_source 0 zc
# sample_rate_hz rx_lo_hz switch_phase_delta[7]
30720000 2400000000 ...
```

## 板端 eMMC 校准表

当板子已经使用持久化 eMMC rootfs 启动后，推荐把正式校准表保存在板端：

```text
/etc/dfone/calibration/dfone_calibration_table.txt
```

GUI 的 `Board eMMC Calibration Table` 区域提供：

- `Local Table File`：选择本地校准表文件，作为上传源或下载目标。
- `Use Factory Result`：把左侧工厂校准输出表填入 `Local Table File`。
- `Use Refined Output`：把左侧补偿验证输出表填入 `Local Table File`。
- `Download Active to Local`：从板端 eMMC 正式表下载到当前本地表路径。
- `Upload Selected as Active`：把当前本地表文件上传为板端正式表。

工厂校准表会按 `TX Cal Source` 自动分成两类文件，例如
`dfone_calibration_zc_70MHz_6000MHz_step1MHz.txt` 和
`dfone_calibration_tone_70MHz_6000MHz_step1MHz.txt`。

上传和下载使用 `init_ad9361_dfone` 进程内部的校准表 TCP 服务线程，不依赖现有
控制链路，也不使用 `scp/ssh`。默认连接目标是：

```text
<Device IP>:49310
```

板端服务实现在：

```text
board/dfone/init_ad9361_dfone/dfone_cal_table_service.c
```

板端会在启动时加载 `/etc/dfone/calibration/dfone_calibration_table.txt`，并在
`Sample Rate` 或 `RX LO` 更新后按当前 `sample_rate_hz + rx_lo_hz` 查表，把匹配
到的 `switch_phase_delta[7]` 写入 FPGA switch phase 寄存器。GUI 的 normal IQ、
continuous IQ 和 DOA 捕获不再从本地 Applied 表下发相位，避免覆盖板端查表结果。

覆盖板端已有表之前，板端服务会先保存一份到：

```text
/etc/dfone/calibration/backup/
```

板端写入采用 `*.tmp` 临时文件，传输完成后在板端原子替换目标路径并执行 `sync`，
避免传输中断时破坏当前正式表。
