# ANTSDR E206

## 产品简介 / Introduction

ANTSDR E206 是一款基于 Xilinx Zynq-7000 和 MP2021 射频收发器的紧凑型软件无线电设备，产品配置为 **1R1T**（1 路接收、1 路发射）。

设备采用“射频收发器 + FPGA 可编程逻辑 + ARM 处理系统”的软硬件协同架构。MP2021 负责射频信号变频和模数/数模转换，FPGA 负责 LVDS 数据接口、IQ 数据处理、缓存和 DMA，ARM Linux 负责设备控制、网络通信和固件维护。

E206 的 IQ 数据和控制命令通过千兆以太网与上位机交换，可配合 IQTAXI Host API、GNU Radio 或用户自定义程序使用。设备支持采样率、中心频率、增益等运行参数配置，并提供频谱显示、数据采集和固件在线更新能力。

设备适用于宽带无线通信、频谱监测、信号采集、GNU Radio 实验、嵌入式频谱设备和 OEM 二次开发。

## 主要特性 / Features

- MP2021 宽带射频收发器，1R1T 配置。
- 射频频率覆盖约 70 MHz～6.125 GHz。
- 支持多档基带采样率，最高 122.88 MSPS。
- 支持 LVDS DDR 射频数据接口、FPGA IQ 数据处理和 DMA 采集。
- 千兆以太网数据传输，支持 SD/QSPI 启动及在线固件更新。
- 支持外部 10 MHz 参考和 PPS 输入。

## 系统框图 / Block Diagram

```mermaid
flowchart LR
    RF["1 RX + 1 TX"] <--> MP["MP2021\nRF transceiver"]
    MP <-->|"LVDS DDR IQ"| PL["FPGA\nIQ processing / DMA"]
    PL <--> PS["Zynq-7000 PS\nLinux / control"]
    PS <--> DDR["DDR3"]
    PL <-->|"RGMII"| ETH["Gigabit Ethernet"]
    REF["10 MHz / PPS"] --> PL
    BOOT["SD / QSPI"] --> PS
```

## 产品规格 / Specification

| 项目 | 规格 |
| --- | --- |
| 射频芯片 | MP2021 |
| 射频通道 | 1R1T（1 RX + 1 TX） |
| 射频频率 | 70 MHz～6.125 GHz |
| 基带采样率 | 7.68、15.36、30.72、61.44、122.88 MSPS       |
| 当前配置带宽 | 约 5MHz～100 MHz |
| 参考/同步 | 板载 30.72 MHz VCTCXO；外部 10 MHz、PPS 输入 |

## 产品参数 / Parameters

| 参数项 | 规格 |
| --- | --- |
| RFIC | MP2021<br />频率范围：70MHz~6GHz<br />信号带宽：12 kHz ~100MHz |
| ADC | 12bit 最大采样率122.88MSPS |
| DAC | 12bit 最大采样率122.88MSPS |
| 主控 SoC | Xilinx Zynq-7020（XC7Z020-2CLG400）<br />CPU: Dual-core Arm Cortex-A9<br />FPGA: Zynq-7020 Programmable Logic |
| DDR | 512 MB DDR3 |
| 电源输入 | USB Type-C |
| 网络接口 | 1 × Gigabit Ethernet |
| 存储接口 | 1 x microSD；1 x QSPI Flash |
| 调试接口 | 6 pin JTAG |
| 固件更新 | SD、QSPI、TCP 在线更新 |
| 尺寸 | 待补充 |
| 供电/功耗 | 待补充 |
| 工作温度 | 待补充 |

## 软件与固件支持 / Software Support

- 支持自研IQTAXI固件

- 支持自研IQTAXI C++ Host API

- GNU Radio RX/TX 模块及示例

- Matlab 

- GQRX

- SDR++

- 支持SoapySDR插件

- 支持UHD插件

  
