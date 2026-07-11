# M300 IQTAXI 软件支持计划

## 目标

M300 软件侧按统一 IQTAXI 设备模型接入。推进顺序先以原生 IQTAXI SDK 为根基，再接 GNU Radio 插件，然后接 UHD 插件，最后完善 SoapySDR 插件。

当前先按 RX-first 推进：真实 RX 已经在 61.44 MSPS 下验证无丢包；TX FPGA 数据通路还在调试，所以插件层先避免宣称完整 TX。

## 当前支持矩阵

| 层级 | 当前状态 | 可用入口 | 下一步 |
| --- | --- | --- | --- |
| 原生 IQTAXI SDK | M300 RX 基本可用，TX streamer 未正式接入 | `Device::makeDevice("M300_XDMA", "/dev/xdma0")` | 实现正式 `m300_tx_streamer` |
| GNU Radio | GRC block 已有 `M300_XDMA` 选项，RX 可走原生 RX streamer | `iqtaxi.rx_source("M300_XDMA", "/dev/xdma0", ...)` | 增加 M300 RX 示例 flowgraph；TX 等底层 streamer |
| UHD | 现有插件绑定 E100/E200/E206 UDP 后端，尚未接 M300 | 暂无正式 M300 UHD 入口 | 先做 M300 RX-only UHD 后端，再补 TX |
| SoapySDR | 已增加 M300 PCIe 发现/创建入口，RX-first | `driver=M300_XDMA,addr=/dev/xdma0` | 补 M300 RX 示例；TX 等底层 streamer |

## 近期开发顺序

1. 原生 IQTAXI：把 M300 RX 的 probe 经验收敛成稳定 API 默认行为，包括 driver ring、默认 packet size、错误提示和状态读取。
2. 原生 IQTAXI：梳理 `src/example`，按设备拆分示例目录，后续 M300 示例统一放在 `src/example/m300`。
3. 原生 IQTAXI：提供 `m300_iqtaxi_rx_example`，示范最终用户 API 风格，只使用公共 `Device` 和 `rx_streamer` 接口。
4. GNU Radio：增加 M300 RX capture 示例，默认参数使用 `/dev/xdma0`、`61.44e6`、`2.4e9`。
5. UHD：拆出一个不依赖 `IqtaxiUdpImpl/local_bus` 的 M300 PCIe 路径，第一阶段只开放 RX。
6. SoapySDR：保证 `SoapySDRUtil --find="driver=M300_XDMA"` 和 RX stream 创建可用；TX 在 `m300_tx_streamer` 完成前明确报错。
7. TX：等 FPGA TX 路径稳定后，再把 `m300_tx_streamer` 接入 GNU Radio、UHD 和 SoapySDR。

## 推荐测试命令

```bash
cd /home/wcc/vm_box/xilinx_image_builder/host_app/e200/MICROPHASE_IQ_TAXI

SoapySDRUtil --find="driver=M300_XDMA"
SoapySDRUtil --probe="driver=M300_XDMA,addr=/dev/xdma0"
```

GNU Radio 侧可先直接在 Python 或 GRC 中使用：

```python
iqtaxi.rx_source("M300_XDMA", "/dev/xdma0", 61.44e6, 2.4e9, 20, 4096)
```

## 注意事项

- M300 使用 PCIe/XDMA，地址参数是 `/dev/xdma0`，不是 E 系列的 IP 地址。
- 当前 TX streamer 仍未正式实现，上层 TX block 或插件如果请求 M300 TX，应当明确报错，避免静默空指针。
- UHD 插件不能简单把 M300 伪装成 E200/E206 UDP 设备，需要独立 PCIe 后端。
