# IQ采集系统设计与实现计划

## 1. 目标
构建一个最小可用的 T510-AI IQ 采集系统，分为三层：

- 上位机：通过一个控制端口完成 RFDC/FPGA 控制，通过一个 100G 数据端口接收 ADC IQ 数据
- 下位机：负责解析控制命令，并分别映射到 RFDC 和 FPGA AXI-Lite 控制寄存器
- FPGA：负责 ADC IQ 采样、打包，并通过 100G 以太网发送到上位机

当前阶段先聚焦 RX 采集闭环，TX 数据回放暂不作为主目标。

## 2. 总体架构

### 2.1 控制面
- 传输路径：`Host -> control port -> app_rfdc -> RFDC / axi_center_control`
- 控制端口只保留一个
- 在当前 `DPDK` 运行方式下，主机必须自己处理这个口上的 ARP 学习和 ARP 应答；不能依赖 Linux 内核代答
- 上位机不暴露完整寄存器空间作为主接口，主接口只保留 SDR 语义：
  - 设置/获取 RX 频点
  - 设置/获取 TX 频点
  - 设置/获取 RX 采样率
  - 设置/获取 TX 采样率
  - 设置/获取 RX 增益
  - 设置/获取 TX 增益
  - 设置时间戳
  - 获取当前时间戳
  - 获取上一次 PPS 时间戳
  - 单次采集配置
  - 连续采集开始/停止
  - 当前不再保留原始寄存器 `peek/poke` 作为正式接口

### 2.2 数据面
- 传输路径：`ADC -> t510_ai_iq_capture -> iq_framework_wrapper.user_bus_rx_* -> CHDR packetizer -> 100G -> DPDK`
- 数据口只负责 IQ 数据
- 控制命令不走数据口
- 100G 数据口输出的主载荷为 IQ 数据包，不再以原来的 loopback 测试协议作为主路径
- `max_sample_bytes_per_packet` 由上下位机统一限制为 `8..8192`，默认 `8160`，并按 `8` 字节对齐

### 2.3 FPGA 控制面
- `axi_center_control` 继续作为 PL 控制寄存器入口
- `iq_framework_wrapper` 继续负责：
  - RFDC 侧数据采集接口
  - 时戳相关控制
  - RX 模式控制
  - 采样长度和每包长度控制
- `t510_ai_iq_capture` 负责 T510-AI 自己的 RX IQ 打包
- `chdr_epid_loopback` 负责把 `iq_framework_wrapper.user_bus_rx_*` 输出的数据包再封装为 100G CHDR DATA 包

## 3. 控制语义映射

### 3.1 RFDC 相关
- RX/TX 频点：映射到 RFDC mixer/NCO
- RX/TX 采样率：当前阶段先保留下位机接口，底层继续由已有 LMK + RFDC 初始化链配合
- RX/TX 增益：当前阶段由下位机保存和返回，后续如果板级模拟链支持真实可编程增益，再接入真实硬件

当前频率配置已经对齐 `PG269`：

- 这条链路是直采/直发，所以主机侧 `center_freq` 数值上等于板端 `RFDC IF/NCO frequency`
- 但板端不会直接把这个值原样写入 `MixerSettings.Freq`
- 板端会按 `NCO Frequency Conversion` 规则，根据当前奈奎斯特区自动换算 signed NCO
- 对 `ADC` 下变频：
  - 偶数区正 NCO
  - 奇数区负 NCO
- 对 `DAC` 上变频则相反

### 3.2 FPGA 相关
- 单次采集：
  - `rx_mode = packet`
  - `rx_sample_bytes = 4MB`
  - `max_sample_bytes_per_packet = host 指定包长`
  - 触发 `capture_one_block`
- 连续采集：
  - `rx_mode = stream`
  - 设置 `rx_sample_bytes`
  - 设置 `max_sample_bytes_per_packet`
  - 触发 `stream_start`
- 停止连续采集：
  - 触发 `rx_mode_exit`

## 4. 数据格式约定

### 4.1 IQ 原始数据
- 由 `t510_ai_iq_capture` 生成 64-bit AXI-Stream
- 每个采集包都带一个 2 beat 的内部头：
  - beat0: `magic/version/channel_enable/payload_bytes`
  - beat1: `packet_first_vita_time`
- 头后面是 IQ payload
- 当前 IQ 采样字打包方式：
  - 单通道: 先通过 `custom_rx_cpack/util_cpack2` 把两个连续的 `{q,i}` 32bit 样本压成一个 64bit 输出字
  - 双通道: 每个 64bit 输出字对应同一时刻的双通道 `{ch1_q, ch1_i, ch0_q, ch0_i}`

### 4.2 100G 数据面封装
- FPGA 对每个 `user_bus_rx_*` 数据包外层再包一层 CHDR DATA 包
- CHDR 仅作为 100G 传输容器
- 上位机接收后：
  - 先剥掉外层 CHDR 头
  - 再按 `T51Q` 内部头解析 `channel_enable/sample_bytes/first_vita_time`
  - 最后再把 64-bit packed IQ 字展开成主机可直接处理的 IQ 样本

### 4.3 主机侧样本展开规则
- 双通道：
  - 每个 64-bit 字表示同一时刻的双通道样本
  - 排列为 `{ch1_q, ch1_i, ch0_q, ch0_i}`
- 单通道：
  - 每个 64-bit 字表示两个连续时刻的单通道样本
  - 排列为 `{q1, i1, q0, i0}`
- 当前主机侧已经有离线解析仿真工具，可以直接验证这套展开规则

## 5. 分阶段实现

### 阶段 A：控制面整理
- 补计划文档
- 主机侧提供明确的 SDR 语义接口
- 下位机继续使用现有 control port 协议，但整理成更清晰的 RFDC 控制和 FPGA 控制

### 阶段 B：单次 4MB IQ 采集
- FPGA 打通 `t510_ai_iq_capture -> iq_framework_wrapper.user_bus_rx_* -> 100G CHDR`
- 主机增加 `capture-once` 命令
- 下位机支持单次采集控制

### 阶段 C：连续采集
- 主机增加 `stream-start`、`stream-stop`、`recv-iq`
- FPGA 支持连续流发送
- 下位机支持连续模式配置

### 阶段 D：回归与文档
- 更新 host / board README
- 给出最小使用步骤
- 记录当前限制

## 6. 当前实现约束
- 主机侧 DPDK 在当前开发机上建议使用 `sudo` 运行，原因是 mlx5 DevX/TIS 非 root 路径还不稳定
- 控制端口默认板端地址固定为 `192.168.10.3`
- 当前阶段只把 RX 采集闭环作为主目标
- `DPDK` 接管网卡后，Linux 内核不会替上位机自动回复 ARP；如果 host 不实现 ARP request/reply，板端可能无法学到 `192.168.10.10` 的 MAC，导致控制 ACK 丢失
- 持续 IQ 流量存在时，host 还需要后台持续 RX pump；否则 ARP / 控制响应可能被流量饿死

## 7. 实现记录

### 2026-04-08
- 明确控制端口只保留一个
- 明确数据端口只承载 IQ 数据
- 决定保留当前下位机寄存器协议作为兼容层，但上位机主接口改为 SDR 语义接口
- 收口控制语义，只保留当前 RX 采集闭环使用到的最小集合，移除原始寄存器窗口和未使用的高级语义
- 决定 FPGA 侧不再以 loopback 测试协议作为主数据路径，改为 IQ 采集主路径
- 主机侧已补齐 `rx/tx freq`、`rx/tx gain`、`sample-rate`、`set-time`、`capture-once`、`stream-start`、`stream-stop`、`recv-iq`
- FPGA 侧已把 `iq_framework_wrapper.user_bus_rx_*` 接入 CHDR 发送端点，并分配 `IQ_CAPTURE_DST_EPID = 0x4002`
- FPGA 侧已新增 `t510_ai_iq_capture`，替代旧 SDR 借来的 RX 采集主路径逻辑
- 当前下位机继续复用 `app_rfdc + sdr_ctrl` 这套 control port 实现，负责把控制命令映射到 RFDC 和 `axi_center_control`
- 主机侧已新增 IQ payload 离线解析器，能够把 CHDR 包进一步还原成时间戳和 IQ 样本

### 2026-04-09
- 对照本地 `PG269 RF Data Converter Product Guide` 重新收敛 RFDC 动态改频逻辑
- 板端 `app_rfdc_set_if_frequency()` 已经改成同时设置 `NyquistZone`、`MixerMode` 和有效 signed NCO
- 已确认之前的频谱镜像问题不在主机 `.cs16` 落盘，也不在 FPGA `CHDR/IQ` 组包
- 已确认根因在 RFDC 频率配置没有按 `Nyquist + signed NCO` 规则处理
- 当前已实测 `1850 MHz` 和 `2600 MHz` 中心频率切换正常
- 当前已实测单次 `4MB` 采集在 `packet_bytes=8160` 时连续正常，`8192` 不再作为默认值
- 主机和下位机文档已经同步更新到当前状态，避免再把 `center_freq`、`IF/NCO` 和 signed NCO 语义混淆

### 2026-04-10
- 已定位 `peek/poke` ACK 丢失的主因之一在 host `DPDK` 数据面，而不是板端 control server
- 通过 ILA 确认板端在 ACK 丢失时会先发目的 MAC 为 `ff:ff:ff:ff:ff:ff` 的广播 ARP，请求解析 host `192.168.10.10` 的 MAC
- 已确认原 host `DPDK` 实现只会：
  - 主动发送 ARP request
  - 接收 ARP reply
  - 但不会回复板端发来的 ARP request
- 已为 host `DPDK` 补齐：
  - ARP request -> ARP reply
  - 后台持续 RX pump 线程
- 修复后，`Start Stream` 期间再次执行 `Read Time` / `Apply Controls`，ACK 已恢复正常
- 因此当前协议语义已恢复成最初设计：
  - `poke` 发完等待 ACK
  - `peek` 发完等待 readback 响应
