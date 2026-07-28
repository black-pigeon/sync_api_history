# DFONE

## 产品简介 / Introduction

DFONE 是一款基于 Xilinx Zynq UltraScale+ MPSoC 和 4 片 AD9361 的多通道同步软件无线电设备。4 片 AD9361 共提供 8 路同步接收通道，FPGA 完成 IQ 对齐、数据打包、DMA 采集和相位补偿。

设备采用多射频芯片同步架构：每片 AD9361 提供 2 路接收数据，FPGA 将 4 个射频芯片的数据统一到公共采样时钟域，形成 8 路同步 IQ 数据。板端 Linux 负责射频参数配置、采集控制、DMA 管理和网络传输。

系统支持原始 IQ 和相位补偿后 IQ 两种数据输出模式。通过内部校准信号源、RF 开关矩阵和校准表，可以对各接收通道进行相位一致性校准；校准后的数据可直接供上位机进行阵列处理、测向和记录分析。

DFONE 支持外接 PCIe/NVMe SSD。FPGA 可将选定通道的高速 IQ 数据直接写入 SSD，减少长时间、大容量采集对 PS DDR 容量和网络带宽的依赖，适合宽带信号连续记录和离线分析。

设备适用于多天线采集、相位一致性测量、测向（DOA）、阵列信号处理、无线监测和实验室自动化。当前设计另提供 1 路内部校准发射通道。

## 主要特性 / Features

- 4 × AD9361，8 路同步 RX。
- 支持 AD9361 多芯片同步（MCS）。
- 支持 8 通道原始 IQ 和相位补偿后 IQ 输出。
- 支持内部校准信号源、RF 开关和校准表。
- 射频频率 70 MHz～6 GHz，最大 RF 带宽 56 MHz。
- 最高 61.44 MSPS/通道，CS16 交织数据输出。
- 千兆以太网控制与 IQ 数据传输。
- 支持外接 PCIe/NVMe SSD，提供 1/2/4 路 IQ 数据直接记录。
- 支持 eMMC、microSD、QSPI 启动和固件更新。

## 系统框图 / Block Diagram

```mermaid
flowchart LR
    RF["8 × RX RF inputs"] --> AD["4 × AD9361\n2 RX per device"]
    CAL["Internal calibration TX"] --> SW["RF switch / calibration"]
    SW --> AD
    AD <-->|"LVDS"| PL["FPGA\nclock alignment / phase compensation\nIQ pack / DMA"]
    PL <--> PS["Zynq UltraScale+ PS\nLinux / RF control"]
    PS <--> DDR["DDR4"]
    PS <-->|"Gigabit Ethernet"| HOST["Host SDK / GUI / CLI"]
    PL -->|"PCIe / NVMe direct record"| SSD["External NVMe SSD"]
    REF["ADF4002 / reference / PPS"] --> PS
```

## 产品规格 / Specification

| 项目 | 规格 |
| --- | --- |
| 射频芯片 | 4 × AD9361 |
| 接收通道 | 8 路同步 RX |
| 校准发射 | 1 路内部校准 TX |
| 射频频率 | 70 MHz～6 GHz（器件能力范围） |
| 最大采样率 | 61.44 MSPS/通道 |
| RF 带宽 | 最大 56 MHz；默认配置 18 MHz |
| 转换器 | 12 bit ADC / 12 bit DAC |
| IQ 数据 | 8 通道 CS16 little-endian 交织 |
| 每帧数据量 | 32 bytes（8 通道 I/Q） |
| 同步方式 | AD9361 MCS、统一采样时钟、FPGA 相位补偿 |
| SSD 记录 | 外接 PCIe/NVMe SSD；支持 1/2/4 路 IQ 选择和大容量连续记录 |

## 产品参数 / Parameters

| 参数项 | 规格 |
| --- | --- |
| 主控 SoC | Xilinx Zynq UltraScale+ XCZU5EV-2SFVC784I |
| CPU | Quad-core Arm Cortex-A53 |
| FPGA | Zynq UltraScale+ Programmable Logic |
| DDR | 2 GB DDR4 |
| 网络接口 | 1 × Gigabit Ethernet，RGMII |
| 存储接口 | eMMC、microSD、QSPI |
| 外接高速存储 | PCIe ×4 / NVMe SSD，FPGA 直连记录 |
| 射频控制 | 5 片选 SPI：4 × AD9361 + 1 × ADF4002 |
| 其他接口 | USB、UART、I²C、GPS/PPS、外部参考时钟 |
| 尺寸 | 待补充 |
| 供电/功耗 | 待补充 |
| 工作温度 | 待补充 |

## 软件与固件支持 / Software Support

- Buildroot Linux、U-Boot、ATF、PMUFW、FPGA bitstream。
- `init_ad9361_dfone` 板端射频、同步、DMA 和校准服务。
- DFONE C++ Public Host SDK。
- CLI、GUI 和 IQ 录制工具。
- MATLAB MEX 接口。
- 原始 IQ/补偿后 IQ 采集。
- 外接 NVMe SSD 检测、通道选择和长时间 IQ 录制。
- eMMC/QSPI `.frm` 固件更新。
- 板卡 ID、网络配置和硬件授权管理。

## 工程依据

- [DFONE FPGA 架构说明](../hdl/dfone/FPGA_ARCHITECTURE.md)
- [DFONE HDL 工程说明](../hdl/dfone/README.md)
- [DFONE 板端软件架构](../board/dfone/init_ad9361_dfone/BOARD_SOFTWARE_ARCHITECTURE.md)
- [DFONE Public API 手册](../host_app/DFONE/PUBLIC_API_MANUAL.md)
