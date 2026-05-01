# DFONE Source Layout

## 顶层目标

当前工程先收敛为一个“CLI 优先、ImGui 后接入”的主机程序框架。

第一阶段只保留两个构建目标：

- `dfone_host`
  - DFONE 主机侧核心静态库
- `dfone_cli`
  - 联调入口和最小可执行程序

- `dfone_gui`
  - 基于 ImGui 的 DFONE 图形界面

## 目录说明

- `include/dfone/`
  - 公共头文件
  - 对外暴露配置、协议定义和高层接口
- `src/transport/`
  - 下位机 TCP 控制/数据复用通道
- `src/device/`
  - 面向 DFONE 业务能力的封装
- `src/calibration/`
  - 后续放相位差计算、校准表查找、校准表加载和保存
- `src/processing/`
  - 8 通道 IQ 解包、相位估计、频谱等处理逻辑
- `src/example/`
  - 第一阶段 CLI 程序
- `gui/`
  - ImGui 程序入口和界面状态
- `tools/`
  - 构建辅助脚本

## 后续建议扩展

后面功能做实之后，可以按需要继续加：

- `src/protocol/`
  - 协议编解码从头文件演进成独立实现
- `src/storage/`
  - IQ 文件落盘、元数据和回放
- `gui/`
  - ImGui 连接、射频配置、校准、采集和显示界面

## 功能模块规划

- `connection`
  - 通过 IP 地址连接 SDR，维护 TCP 控制/数据复用连接状态
- `radio_config`
  - 采样率、RX 频率、TX 频率、RX 增益、TX 衰减
- `calibration`
  - 内部/外部开关 IQ 获取、相位差计算、校准表生成
- `normal_capture`
  - 查表、下发相位补偿、获取同步 IQ
- `gui`
  - 使用 ImGui 做参数输入、状态显示、校准表管理和 IQ 显示
