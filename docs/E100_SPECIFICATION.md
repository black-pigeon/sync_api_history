# ANTSDR E100

## 产品简介 / Introduction

ANTSDR E100 是一款基于安路科技 DR1 SoC FPGA 和 MP2021 射频收发器构建的国产化软件无线电设备，产品配置为 **1R1T**（1 路接收、1 路发射）。

设备采用“射频收发器 + FPGA 可编程逻辑 + Arm 处理系统”的软硬件协同架构。MP2021 负责射频信号变频和模数/数模转换，DR1 的 FPGA 可编程逻辑负责 LVDS 数据接口、IQ 数据处理、缓存和 DMA，双核 Arm Linux 处理系统负责设备控制、网络通信和固件维护。

E100 的 IQ 数据和控制命令通过千兆以太网与上位机交换，可配合 IQTAXI Host API、GNU Radio 或用户自定义程序使用。设备支持采样率、中心频率、增益等运行参数配置，并提供实时 IQ 数据传输、连续录制与回放以及固件在线更新能力。

设备适用于无线通信实验、频谱监测、信号采集与回放、算法验证、教学科研、国产化 SDR 平台验证和 OEM 二次开发。

## 主要特性 / Features

- 国产 MP2021 宽带射频收发器，1R1T 配置。
- 射频频率覆盖 70 MHz～6 GHz，最大射频带宽 100 MHz。
- 支持多档基带采样率，最高 122.88 MSPS。
- 安路 DR1M90 SoC FPGA，集成双核 64 位 Arm Cortex-A35 处理器和 FPGA 可编程逻辑。
- 支持 LVDS DDR 射频数据接口、FPGA IQ 数据处理、缓存和 DMA 采集。
- 千兆以太网实时 IQ 数据传输，支持连续 IQ 数据录制与回放。
- 支持 microSD、QSPI 启动及 TCP 在线固件更新。
- 支持外部 10 MHz 参考和 PPS 输入。

## 系统框图 / Block Diagram

```mermaid
flowchart LR
    RF["1 RX + 1 TX"] <--> MP["MP2021\nRF transceiver"]
    MP <-->|"LVDS DDR IQ"| PL["DR1 FPGA\nIQ processing / buffer / DMA"]
    PL <--> PS["DR1 Arm PS\nLinux / control"]
    PS <--> DDR["DDR3"]
    PL <-->|"RGMII"| ETH["Gigabit Ethernet"]
    REF["10 MHz / PPS"] --> PL
    BOOT["microSD / QSPI"] --> PS
```

## 产品规格 / Specification

| 项目 | 规格 |
| --- | --- |
| 射频芯片 | MP2021 |
| 射频通道 | 1R1T（1 RX + 1 TX） |
| 射频频率 | 70 MHz～6 GHz |
| 基带采样率 | 7.68、15.36、30.72、61.44、122.88 MSPS |
| 射频带宽 | 最高 100 MHz |
| 参考/同步 | 板载 30.72 MHz 参考时钟；外部 10 MHz、PPS 输入 |

## 产品参数 / Parameters

| 参数项 | 规格 |
| --- | --- |
| RFIC | MP2021<br />频率范围：70 MHz～6 GHz<br />信号带宽：12 kHz～100 MHz |
| ADC | 12 bit，最大采样率 122.88 MSPS |
| DAC | 12 bit，最大采样率 122.88 MSPS |
| 主控 SoC | 安路 DR1M90（DR1M90GEG400-2）<br />CPU：双核 64 位 Arm Cortex-A35<br />FPGA：约 95K 等效逻辑单元 |
| DDR | 512 MB DDR3（当前 Linux 设备树映射 256 MB） |
| 电源输入 | 待补充 |
| 网络接口 | 1 × Gigabit Ethernet |
| 存储接口 | 1 × microSD；1 × 32 MiB QSPI Flash |
| 调试接口 | 待补充 |
| 固件更新 | microSD、QSPI、TCP 在线更新 |
| 尺寸 | 待补充 |
| 供电/功耗 | 待补充 |
| 工作温度 | 待补充 |

## 软件与固件支持 / Software Support

- 支持自研 IQTAXI 固件。
- 支持自研 IQTAXI C++ Host API。
- 支持实时 IQ 数据传输及连续录制与回放。
- 提供 GNU Radio RX/TX 模块及示例。
- 支持 MATLAB、SDR++、SDRAngel 等软件接入。
- 支持 SoapySDR 插件。
- 支持 UHD 插件。
