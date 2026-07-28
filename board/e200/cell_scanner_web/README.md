# E200 板端基站扫描与 Web 展示开发计划

## 1. 项目目标

在 E200 的 Zynq-7000 嵌入式 Linux 上直接完成下行基站扫描和广播信息解码，浏览器通过
E200 的网络接口查看扫描状态和基站信息，不依赖上位机持续接收 IQ，也不要求显示频谱或
瀑布图。

第一阶段支持的目标能力：

- E200 板内 IQTAXI DMA 采集；
- 5G NR 指定频点的 PSS/SSS、PBCH/MIB 和 SIB1 解码；
- LTE 指定频点的 PSS/SSS、PBCH/MIB 和 SIB1 解码；
- 基站结果、扫描进度、错误和资源占用的结构化输出；
- 浏览器启动/停止扫描并查看小区列表和详细信息；
- 后续扩展频段扫描、Other-SI、SIB4/SIB5 邻区跟随和结果持久化。

本项目不移植桌面 ImGui，不显示实时频谱，不包含发射、UE 接入、NAS、用户面、注入或攻击
功能。只保留下行广播接收所需的 PHY 和 RRC ASN.1 能力。

## 2. 已有基础与复用边界

### 2.1 E200 镜像仓库内组件

- `host_app/e200/embedded_iqtaxi`：板内 IQTAXI 封装，通过
  `/dev/my-axi-dma-driver_10` 接收 PL 输出的 IQTAXI DMA block；
- `board/e200/init_ad9361_e200/e200_v25_server.c`：AD9361 和 IQTAXI 控制服务；
- `host_app/e200/waterfall_web`：现有静态网页、HTTP API 和 WebSocket 服务的参考实现；
- `buildroot-external/package/e200-*`：板端程序加入 E200 rootfs 的 Buildroot 本地包范例；
- E200 Buildroot 已启用 C++17 工具链、pthread、NEON/VFP 和单精度 FFTW。

### 2.2 解码仓库内组件

当前解码代码位于 `/home/wcc/mp_demo/Decode/bsd_scanner`：

- `CellScannerEngine`：采集源和解码后端的单进程协调器；
- `ISampleSource`：采集源抽象，目标是新增 Zynq DMA 实现；
- `ICellDecoderBackend`：LTE/NR 解码后端抽象；
- `ScanScheduler`：候选频点、缓存、失败退避和邻区跟随；
- `portable_decoder/bsd_cellular_backend`：裁剪后的 srsRAN LTE/NR 广播接收后端；
- `DecoderEvent`：MIB、SIB、邻区、进度和错误的结构化事件。

本目录负责 E200 板端应用和适配代码。解码器在验证阶段允许通过可配置源码路径交叉编译，
但发布构建必须使用固定版本、可复现的依赖来源，不能依赖开发机上的绝对路径。

## 3. 目标架构

```text
Browser
  |  HTTP JSON + SSE/WebSocket
  v
e200_cell_scanner_web
  |-- Web/API server
  |-- result store and event publisher
  |-- CellScannerEngine / ScanScheduler
  |-- NR decoder backend
  |-- LTE decoder backend
  `-- ZynqDmaSampleSource
          |  CS16 IQTAXI blocks
          v
    libembedded_iqtaxi
          |
          +-- UDP control -> 127.0.0.1:49208 -> e200_v25_server -> AD9361/PL
          `-- AXI DMA ----> /dev/my-axi-dma-driver_10
```

正常运行时只允许 `e200_cell_scanner_web` 持有内部 IQTAXI DMA 节点。现有
`e200_waterfall_web`、DMA smoke/capture 工具和扫描服务不能同时采集；开发阶段先人工停掉
冲突服务，发布阶段在 init 脚本中实现明确的互斥或运行模式选择。

## 4. 板端运行流程

### 4.1 服务启动

1. 读取默认配置和上一次持久化配置；
2. 启动 HTTP 服务，初始状态为 `idle`；
3. 检查解码后端 ABI、DMA 节点和本地控制服务是否可用；
4. 不自动占用 DMA，等待网页或 API 发出扫描命令；
5. API 始终可返回启动检查结果和失败原因。

### 4.2 一次扫描

1. 根据 RAT、频段和扫描模式生成候选频点；
2. 配置 AD9361 中心频率、采样率、带宽和增益；
3. 等待调谐稳定并清空旧 epoch 数据；
4. DMA 以 1--4 MiB block 接收 CS16 IQ；
5. 校验 IQTAXI header、sequence、timestamp 和 continuity epoch；
6. 按解码阶段将样本送入 MIB 或 SIB 后端；
7. 将 `DecoderEvent` 写入内存结果表并推送给浏览器；
8. 成功小区进入低频刷新队列，失败候选进入指数退避；
9. 处理下一个候选，直至用户停止或达到扫描轮数上限。

### 4.3 停止与异常恢复

1. 设置统一的原子停止标志；
2. 取消或等待当前 DMA block 完成；
3. 停止 IQTAXI RX 并释放 DMA 映射；
4. 保留已经解码的结果和最后错误；
5. 状态转为 `idle` 或 `error`，允许下一次重新扫描；
6. 任何异常退出都必须恢复 FPGA DMA mode，不能影响后续工具使用。

## 5. Web API 第一版

### 5.1 控制接口

| Method | Path | 用途 |
|---|---|---|
| `GET` | `/api/status` | 服务、采集、扫描阶段和资源状态 |
| `GET` | `/api/config` | 当前配置 |
| `POST` | `/api/config` | 修改 RAT、频段、增益和扫描参数 |
| `POST` | `/api/scan/start` | 启动扫描 |
| `POST` | `/api/scan/stop` | 请求安全停止 |
| `GET` | `/api/cells` | 当前小区列表 |
| `GET` | `/api/cells/<key>` | 单个小区 MIB/SIB 详情 |
| `POST` | `/api/cells/clear` | 清除内存结果 |
| `GET` | `/api/metrics` | CPU、RSS、DMA 连续性和阶段耗时 |
| `GET` | `/events` | SSE 事件流；必要时再改为 WebSocket |

优先使用 SSE 推送低频结构化事件。基站信息事件量很小，不需要频谱使用的二进制高帧率
WebSocket。

### 5.2 小区结果最小字段

- `rat`、`band`、`frequency_hz`、`arfcn`；
- `pci`、`cell_key`、首次/最近发现时间；
- `rsrp_dbm`/`snr_db`、`cfo_hz`；
- MIB 字段、系统带宽、SCS、双工模式；
- MCC、MNC、TAC、Cell Identity；
- SIB1/Other-SI 解码状态和原始 JSON；
- 邻区来源、目标 ARFCN/EARFCN 和扫描深度；
- 最近失败原因、重试次数和下一次重试轮次。

内部事件和 HTTP JSON 必须使用稳定字段，不允许通过解析日志文本更新网页。

## 6. 资源约束与设计规则

E200 为双核 Cortex-A9，运行频率约 666 MHz，物理 DDR 为 256 MiB。当前 Linux 启动参数为
`mem=256M cma=128M`，解码进程必须把内存峰值作为硬性验收指标。

当前 portable decoder 会完整缓存 FC32 采集：

- 61.44 MSPS、20 ms 约为 9.375 MiB；
- 61.44 MSPS、100 ms NR SIB 约为 46.875 MiB；
- 61.44 MSPS、420 ms LTE SIB 约为 196.875 MiB。

因此实现必须遵守以下规则：

1. 不移植桌面端两个 200 MiB RAM buffer 的采集模型；
2. DMA block 保持在 1--4 MiB，禁止按完整扫描窗口分配 coherent DMA；
3. CS16 在采集边界按 chunk 转换，避免同时保存 CS16 和完整 FC32 副本；
4. LTE SIB 必须改为按子帧流式解码，不能缓存 420 ms 宽带 FC32；
5. NR 首版优先使用 30.72 MSPS，只有必要时才使用 61.44 MSPS；
6. 一次只运行一个 RAT 解码任务，先不并行运行 LTE 和 NR PHY；
7. 允许“采集后解码”，不要求 Cortex-A9 实时跟上射频数据率；
8. 每个阶段记录 wall time、CPU time、峰值 RSS、DMA 错误和成功率；
9. 是否将 CMA 调整到 32/64 MiB，必须由连续 DMA 压力测试结果决定；
10. 所有大块内存必须有显式上限，内存不足时返回错误而不是触发 OOM。

首版资源验收目标：

- 服务空闲 RSS 小于 20 MiB；
- MIB 扫描峰值 RSS 小于 64 MiB；
- SIB 解码峰值 RSS 小于 96 MiB；
- 停止命令在 2 秒内进入 stopping，并在当前有界 DMA/解码操作结束后释放设备；
- 不出现 kernel OOM、DMA timeout、sequence error 或 timestamp error。

这些是开发目标，不是已经验证的数据；每次实机测试后按测量结果修订。

## 7. 计划目录结构

```text
board/e200/cell_scanner_web/
|-- README.md
|-- CMakeLists.txt
|-- include/e200_cell_scanner/
|-- src/
|   |-- main.cpp
|   |-- zynq_dma_sample_source.cpp
|   |-- scanner_service.cpp
|   |-- result_store.cpp
|   `-- http_server.cpp
|-- web/
|   |-- index.html
|   |-- app.js
|   `-- styles.css
|-- tests/
|-- configs/
`-- tools/
```

Buildroot 描述文件按仓库现有惯例放在：

```text
buildroot-external/package/e200-cell-scanner-web/
```

## 8. 分阶段开发步骤

### 阶段 0：设计基线

- [x] 建立本目录；
- [x] 写明目标架构、数据流、资源约束和开发阶段；
- [ ] 确认首个实机目标频点和用于回归的 NR/LTE IQ 文件；
- [ ] 记录当前 E200 的 `/proc/cpuinfo`、`/proc/meminfo`、CMA 和 DMA 连续性基线。

验收：团队对组件边界、首版范围和每一步的测试方法无歧义。

### 阶段 1：ARM32 离线解码基准

- [x] 为裁剪后的 `bsd_cellular_backend` 增加 E200 Buildroot 交叉编译配置；
- [x] 只编译接收 PHY、LTE/NR RRC ASN.1、FFTW 和线程依赖；
- [x] 增加基于 Embedded IQTAXI 的单次 20 ms MIB 板端命令行验证程序；
- [ ] 交叉编译 `CellScannerEngine`、`ScanScheduler` 和离线 IQ 测试程序；
- [ ] 在 E200 上分别运行 NR MIB、NR SIB1、LTE MIB 和 LTE SIB1 golden vector；
- [ ] 记录每项测试的结果、耗时和峰值 RSS；
- [ ] 审核 ARM32、NEON、对齐、`std::complex<float>` ABI 和动态库依赖。

验收：至少 NR MIB 和 LTE MIB 的离线 CRC-valid 向量在 E200 上得到与 x86 一致的结构化字段；
若 SIB 因资源不足失败，必须得到明确指标和优化入口，不能仅记录“运行失败”。

#### 阶段 1 当前实现：ARM 后端交叉编译

可复用脚本位于 `tools/build_arm_decoder.sh`。它只配置和编译 portable decoder，不执行
Buildroot 全量构建，也不会在主机上误运行 ARM 测试程序：

```bash
board/e200/cell_scanner_web/tools/build_arm_decoder.sh
```

默认使用以下路径：

- E200 Buildroot SDK：`buildroot-xilinx/output/e200/host`；
- 解码源码：`/home/wcc/mp_demo/Decode/bsd_scanner`；
- 构建目录：`build/e200/cell-scanner-backend`。

路径可通过环境变量覆盖，例如：

```bash
E200_BUILDROOT_HOST=/path/to/e200/host \
BSD_SCANNER_ROOT=/path/to/bsd_scanner \
JOBS=1 \
board/e200/cell_scanner_web/tools/build_arm_decoder.sh
```

脚本固定使用 `BSD_PORTABLE_DECODER_ONLY=ON`、`GCC_ARCH=armv7-a`、hard-float/NEON
工具链，并显式绑定 E200 sysroot 中的 `libfftw3f.so`。当前产物为：

```text
build/e200/cell-scanner-backend/portable_decoder/bsd_cellular_backend.so
build/e200/cell-scanner-backend/portable_decoder/bsd_lte_mib_dll_test
build/e200/cell-scanner-backend/portable_decoder/bsd_nr_mib_dll_test
```

已确认产物为 ARM 32-bit EABI5，ELF attributes 为 ARMv7/VFPv3/NEONv1，测试程序解释器为
`/lib/ld-linux-armhf.so.3`。后端动态依赖
为 `libfftw3f.so.3`、`libstdc++.so.6`、`libm.so.6`、`libgcc_s.so.1` 和 `libc.so.6`，这些库
必须由 E200 rootfs 提供。当前仅完成主机侧交叉编译；由于开发机没有 `qemu-arm`，尚未声称
离线向量在 E200 上通过。上板后应先运行以下命令并记录 wall time、CPU time 和峰值 RSS：

```bash
./bsd_nr_mib_dll_test NR_VECTOR.fc32
./bsd_lte_mib_dll_test LTE_VECTOR.fc32
```

如果采样率不是测试程序默认值，作为第二个参数传入 Hz。CLI 的板端验证通过前，不进入生产版
DMA 采集适配器开发。

#### 阶段 1 板端验证工具：`e200_cell_scanner_cli`

为尽快验证真实 E200 数据链路，新增了一个临时命令行工具。它不是最终的扫描服务，也不实现
频点调度或网页；当前先连续采集若干 DMA block，停 RX 后再选择多个独立的 20 ms 窗口：

```text
EmbeddedIqtaxiDevice
  -> 连续采集 N 个 raw CS16 IQTAXI DMA packet
  -> 停 RX，并校验 header/sequence/timestamp
  -> 从不同 block 选择最多 M 个完整 20 ms 窗口
  -> 按窗口 CS16 little-endian IQ / 32768.0 转 FC32
  -> 每次新建 bsd_cellular_backend ABI v1 后尝试 MIB
  -> 成功立即停止，否则输出所有尝试及 wall/CPU/RSS/阶段耗时
```

构建命令：

```bash
board/e200/cell_scanner_web/tools/build_arm_cli.sh
```

如果后端刚刚已经构建完成，可跳过重复编译：

```bash
SKIP_DECODER_BUILD=1 board/e200/cell_scanner_web/tools/build_arm_cli.sh
```

构建产物：

```text
build/e200/cell-scanner-cli/e200_cell_scanner_cli
build/e200/cell-scanner-cli/embedded_iqtaxi/libembedded_iqtaxi.so.0.1.0
build/e200/cell-scanner-backend/portable_decoder/bsd_cellular_backend.so
```

将 CLI、`bsd_cellular_backend.so` 复制到 E200，并使用镜像中已有的
`libembedded_iqtaxi.so.0` 和 `libfftw3f.so.3`。启动 `e200_v25_server` 后，先停止会占用同一 DMA 节点的 waterfall
服务，再执行例如：

```bash
LD_LIBRARY_PATH=/usr/lib:/tmp/cell-scanner \
  /tmp/cell-scanner/e200_cell_scanner_cli \
  --rat nr --sample-rate-msps 30.72 --freq 2515000000 --gain 45 \
  --capture-blocks 4 --attempts 3 \
  --backend /tmp/cell-scanner/bsd_cellular_backend.so
```

如果频率已经对准 SSB 中心，只做居中 Case C MIB 搜索时可使用 7.68 MSPS。30 kHz SCS 的
SSB 占用 240 个子载波（7.2 MHz），7.68 MSPS 对应 256 点 OFDM，能够完整覆盖 SSB，并可避免
30.72 MSPS 到 7.68 MSPS 的板端重采样：

```bash
LD_LIBRARY_PATH=/usr/lib:/tmp/cell-scanner \
  /tmp/cell-scanner/e200_cell_scanner_cli \
  --rat nr --sample-rate-msps 7.68 --freq 2515000000 --gain 45 \
  --capture-blocks 4 --attempts 3 \
  --backend /tmp/cell-scanner/bsd_cellular_backend.so
```

7.68 MSPS 不适合尚未确定 SSB 频偏的宽搜索，也不用于后续 SIB；这种情况继续用 30.72 MSPS。

LTE MIB 使用 1.92 MSPS：

```bash
LD_LIBRARY_PATH=/usr/lib:/tmp/cell-scanner \
  /tmp/cell-scanner/e200_cell_scanner_cli \
  --rat lte --sample-rate-msps 1.92 --freq 955000000 --gain 45 \
  --capture-blocks 4 --attempts 3 \
  --backend /tmp/cell-scanner/bsd_cellular_backend.so
```

退出码为 `0` 表示收到 MIB 事件且 DMA header/sequence/timestamp 均无错误，`2` 表示采集完成但
解码失败或连续性需要检查，`1` 表示参数、动态库、控制服务或 DMA 打开失败。输出最后一行的
`wall_ms`、`cpu_ms` 和 `peak_rss_kb` 用于阶段 1 测试记录。当前工具只验证 MIB，不请求 SIB1；
它使用单 RX 通道，并且不会把整段 CS16 数据写入文件，因此适合先在 256 MiB 板端验证。
`--capture-blocks` 默认 4、最大 8，`--attempts` 默认 3、最大 16，raw CS16 总缓存硬限制为
32 MiB。自动 DMA packet 大小为：单个 20 ms 窗口能放入 1 MiB 时使用 1 MiB，否则使用
4 MiB；也可用 `--block-bytes` 覆盖。若一个 packet 能放入完整窗口，各次尝试只使用单个
packet 内的样本，因此 packet 之间即使发生 gap 也不会拼接为伪连续窗口。61.44 MSPS 的一个
4 MiB packet 不足 20 ms，只能跨 packet 拼接；当前应优先使用 30.72 MSPS，且连续性错误时
不能接受解码结果。

首次 E200 实机记录（2026-07-23，`e200`，Linux `5.15.0-xilinx-dirty`）：

| RAT / 采样率 / 频点 | DMA 结果 | 解码结果 | wall / CPU | peak RSS |
|---|---|---|---:|---:|
| NR / 61.44 MSPS / 2515 MHz | 2 blocks，header/sequence/timestamp 全 0 错误，输入 RMS -39.59 dBFS | `ERROR: NR PSS/SSS search found no PBCH with a valid CRC` | 5196.113 / 4545.718 ms | 33428 kB |
| LTE / 1.92 MSPS / 955 MHz | 1 block，header/sequence/timestamp 全 0 错误，输入 RMS -35.36 dBFS | `ERROR: LTE PBCH CRC did not pass` | 3638.347 / 1073.152 ms | 14900 kB |

两次测试结束后 waterfall 服务均已恢复。结果说明 E200 DMA、packet 校验、CS16→FC32、动态
库加载和 PHY 调用链路已打通；当前失败点是测试频点窗口未得到有效 PBCH，下一步需要结合
waterfall/上位机确认实际小区频点、SSB 偏移、增益和天线链路。

第二次 E200 多 block 与性能优化记录（2026-07-24）：

| RAT / 采样率 | block / attempt | 单次稳态 MIB CPU | 总 CPU / wall | peak RSS | DMA / 结果 |
|---|---:|---:|---:|---:|---|
| NR / 30.72 MSPS | 4 / 3 | 约 0.87 s（重采样约 0.155 s、SSB/PBCH 约 0.70 s） | 3.389 / 4.067 s | 37748 kB | 连续性 0 错误；低功率，无有效 PBCH |
| NR / 7.68 MSPS / 2515 MHz | 4 / 3 | 约 0.70 s（无重采样） | 2.395 / 3.101 s | 17008 kB | 连续性 0 错误；RMS -56.28 dBFS，无有效 PBCH |
| NR / 7.68 MSPS / 2524.95 MHz | 4 / 1（首窗成功） | 0.718 s | 0.973 / 3.418 s | 16280 kB | `PASS`；PCI 38，PBCH CRC valid，连续性 0 错误 |
| LTE / 1.92 MSPS | 4 / 3 | 约 0.16--0.21 s | 1.207 / 2.398 s | 19912 kB | 连续性 0 错误；RMS -47.54 dBFS，无有效 PBCH |

优化包括：NR MIB 在 7.68 MSPS 上执行完整 SSB 搜索、去掉后端逐 1 ms 重复调用；LTE cell
search 从 12 个 5 ms 帧收敛到实际捕获覆盖的 4 帧，PBCH timeout 从 40 个无线帧收敛到 8
帧；后端事件新增 `resample_ms` 和 `mib_decode_ms`。CLI 的输入功率统计按 16 倍抽样，避免
诊断统计本身占用大量 Cortex-A9 CPU。相较首次记录，NR 单次失败搜索约从 4.55 s 降到
0.70--0.87 s，LTE 单次约从 1.07 s 降到 0.16--0.21 s。2524.95 MHz 实网成功路径得到
`pci=38`、`scs_common_khz=30`、`k_ssb=6`、`coreset0_index=10`、`searchspace0_index=4`，与
上位机已有 PBCH 记录一致，确认 7.68 MSPS NR 路径可通过 CRC。缩短后的 LTE 重试上限仍需
用 CRC-valid golden vector 或已知在线 LTE 小区做正式成功路径回归。

### 阶段 2：Zynq DMA 采集适配器

- [ ] 实现 `ZynqDmaSampleSource : ISampleSource`；
- [ ] 复用 `EmbeddedIqtaxiDevice`，不重复实现控制协议和 DMA ioctl；
- [ ] 解析并校验 IQTAXI header、timestamp、sequence 和 payload 长度；
- [ ] 实现 CS16 到归一化 FC32 的 chunk 转换，启用 NEON 优化前先保证标量结果正确；
- [ ] 把 timestamp discontinuity 映射到 `SampleMetadata.epoch`；
- [ ] 支持安全取消、重复 open/close 和错误后的设备恢复；
- [ ] 增加 fake block、错误 header、sequence gap 和短 block 单元测试。

验收：板端连续采集 10 分钟，无 header/sequence/timestamp 错误；启动、停止、再次启动至少循环
100 次，不需要重启设备。

### 阶段 3：指定频点 NR MIB 闭环

- [ ] 网页/API 配置一个 NR band、SSB 频率和增益；
- [ ] DMA 采集 20 ms 有界窗口；
- [ ] 完成 Case C PSS/SSS、PBCH CRC 和 MIB 解码；
- [ ] 输出 PCI、SFN、SCS、CORESET0/SearchSpace0、SNR 和 CFO；
- [ ] 保存成功/失败计数和阶段耗时；
- [ ] 用同一射频环境对比上位机扫描结果。

验收：已知 n41/n78 小区连续测试至少 20 次，成功率和字段与上位机基线可解释地一致；无 DMA
资源泄漏，峰值 RSS 满足预算。

### 阶段 4：NR SIB1 与结构化结果

- [ ] 根据 MIB 和 SSB raster 推导 Type0 CORESET/SearchSpace0；
- [ ] 以 30.72 MSPS 为优先路径接收 SIB 窗口；
- [ ] 解码 SI-RNTI PDCCH/DCI 1_0、PDSCH、LDPC 和 BCCH-DL-SCH；
- [ ] 输出 SIB1 JSON、PLMN、TAC、Cell Identity 和调度信息；
- [ ] 减少完整窗口复制，评估分 slot/子帧的增量解码；
- [ ] 对失败区分同步、DCI 未命中、PDSCH CRC、ASN.1 和超时。

验收：指定 NR 小区可以在板端独立得到 SIB1；浏览器刷新、断开或重连不影响解码任务。

### 阶段 5：扫描调度与 Web 页面

- [ ] 接入 band plan 和标准 GSCN/ARFCN 候选；
- [ ] 增加能量预筛选、候选去重、缓存和指数退避；
- [ ] 实现本文件第 5 节的 API；
- [ ] 实现无频谱的小区表格、详情页、扫描进度和错误提示；
- [ ] 使用 SSE 推送事件，浏览器重连后从 `/api/cells` 恢复状态；
- [ ] 结果可选写入有大小上限的 JSONL，禁止无限增长日志；
- [ ] 增加 HTTP 输入范围检查和扫描状态机测试。

验收：浏览器可完成配置、启动、观察结果、停止和重新启动；客户端断开不会停止板端扫描；连续
运行 8 小时无 OOM、文件无限增长或 DMA 死锁。

### 阶段 6：LTE MIB/SIB

- [ ] 加入 LTE EARFCN/band 计划和 FDD/TDD；
- [ ] 根据目标带宽选择最低可用采样率；
- [ ] 完成 PSS/SSS、PBCH/MIB；
- [ ] 将 LTE SIB 从完整 420 ms FC32 缓存改为有界的流式子帧处理；
- [ ] 完成 SIB1、SystemInformation 和 SIB5 邻区事件；
- [ ] 将 NR 与 LTE 纳入同一调度器，但 PHY 任务仍串行执行。

验收：至少一个 FDD 和一个 TDD LTE 实网小区完成 MIB/SIB1，内存峰值不随采集时长线性增长。

### 阶段 7：优化、镜像集成与发布

- [ ] 对热点做 `perf`/阶段计时，优先优化 CS16 转换、FFT、相关和 LDPC/Turbo；
- [ ] 确认 NEON 路径被实际编译和执行；
- [ ] 根据实测决定 CMA 大小和进程内存上限；
- [ ] 新增 `e200-cell-scanner-web` Buildroot package 和 init 脚本；
- [ ] 与 `e200-waterfall-web` 建立明确的开机模式和 DMA 互斥；
- [ ] 固定 decoder 依赖版本并完成 license/source-offer 审核；
- [ ] 加入镜像构建、离线向量、板端 smoke 和长稳回归说明。

验收：从干净仓库能生成包含扫描服务的 E200 镜像；升级后无需手工安装依赖；失败后可恢复，
并具有可追溯的版本、指标和日志。

## 9. 每一步的执行规则

每个开发步骤按以下顺序进行，不跨过失败的验收项：

1. 在文档中写明本步输入、输出和资源上限；
2. 先完成主机 fake/offline 测试；
3. 使用 Buildroot 工具链交叉编译；
4. 在 E200 上运行最小 smoke；
5. 记录正确性、耗时、RSS、CPU、DMA continuity 和失败原因；
6. 与上一步或 x86 golden baseline 对比；
7. 只针对测出的瓶颈优化；
8. 回归通过后更新本文件 checkbox 和测试记录，再进入下一步。

禁止用扩大超时掩盖死锁，禁止用无限制内存换取首次解码成功，禁止在没有 golden vector 对比的
情况下修改 PHY 算法。

## 10. 测试记录模板

每次板端里程碑测试在后续测试日志中至少记录：

```text
date:
git revision (image builder):
git revision (decoder):
E200 image/build id:
FPGA manifest:
test RAT/band/frequency:
sample rate / gain / capture duration:
decoder stage:
result and decoded cell key:
wall time / CPU time:
idle RSS / peak RSS:
DMA blocks / sequence errors / timestamp errors / discontinuities:
temperature if available:
comparison baseline:
known issue / next action:
```

## 11. 已知风险

- 双核 Cortex-A9 的解码速度可能远低于实时速率，首版接受较慢的轮询扫描；
- 256 MiB DDR 和 128 MiB CMA 会限制完整 FC32 窗口，LTE SIB 必须流式化；
- portable decoder 当前主要通过离线向量验证，Zynq 实时采集仍需补齐频率、时间戳和
  CORESET0 中心参数；
- DMA 节点是独占资源，频谱服务和扫描服务并行运行会冲突；
- Sni5Gect 当前采用 AGPL-3.0，产品分发和通过网页提供服务前必须完成许可证义务评估；
- 实网 CFO、采样时钟误差、多小区同频和弱信号会使板端结果与理想向量存在明显差异；
- 修改 CMA、采样率或 AD9361 FIR 配置可能影响现有 IQTAXI 功能，必须保留原配置回归。

## 12. 下一步

下一步仍以“阶段 1：ARM32 离线解码基准”的板端验证为主。`e200_cell_scanner_cli` 是一次性
验证工具，可以直接使用 Embedded IQTAXI DMA；它不等同于阶段 2 的
`ZynqDmaSampleSource`，也不提前引入网页或扫描调度。只有完成 CLI 的 MIB 正确性、耗时、峰值
内存和 DMA 连续性记录后，才实现可复用的采集适配器。
