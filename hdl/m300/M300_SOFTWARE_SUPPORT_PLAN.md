# M300 IQTAXI 软件支持计划

## 目标

M300 软件侧按统一 IQTAXI 设备模型接入。原生 IQTAXI SDK、GNU Radio、UHD 和 SoapySDR 均已具备 M300 PCIe/XDMA 入口，后续工作以长时间稳定性和真实射频信号验收为主。

真实 RX 已经在 61.44 MSPS 下验证无丢包。TX 已从 H2C probe 收敛为正式单通道 IQTAXI streamer，当前先验证主机到 FPGA 的持续发送，再进行受控射频输出验证。

## 当前支持矩阵

| 层级 | 当前状态 | 可用入口 | 下一步 |
| --- | --- | --- | --- |
| 原生 IQTAXI SDK | M300 RX 可用，正式单通道 TX streamer 已接入 | `Device::makeDevice("M300_XDMA", "/dev/xdma0")` | 完成 TX 持续流及射频输出验收 |
| GNU Radio | M300 RX Source 和 TX Sink 共用设备 context，零信号全双工已通过 | `iqtaxi.rx_source/tx_sink("M300_XDMA", "/dev/xdma0", ...)` | 完成长时间带信号 RX/TX flowgraph 验收 |
| UHD | M300 发现、属性探测及单通道 RX/TX 已接入，61.44 MSPS 全双工压测通过 | `type=m300,addr=/dev/xdma0` | 完成长时间带信号 RX/TX 验收 |
| SoapySDR | M300 PCIe RX/TX stream 已接入，支持 CS16/CF32 | `driver=M300_XDMA,addr=/dev/xdma0` | 完成 RX/TX rate 持续流验收 |

## 近期开发顺序

1. 原生 IQTAXI：把 M300 RX 的 probe 经验收敛成稳定 API 默认行为，包括 driver ring、默认 packet size、错误提示和状态读取。
2. 原生 IQTAXI：梳理 `src/example`，按设备拆分示例目录，后续 M300 示例统一放在 `src/example/m300`。
3. 原生 IQTAXI：提供 `m300_iqtaxi_rx_example`，示范最终用户 API 风格，只使用公共 `Device` 和 `rx_streamer` 接口。
4. GNU Radio：用 `src/gnuradio/m300_rx_capture.py` 验收 M300 RX，默认参数使用 `/dev/xdma0`、`61.44e6`、`2.4e9`。
5. UHD：继续验证 M300 PCIe 后端的长时间 RX/TX、调谐、增益和带宽控制；当前单通道全双工基础链路已通过。
6. SoapySDR：保证 `SoapySDRUtil --find="driver=M300_XDMA"` 和 RX/TX stream 创建可用，并用 rate test 验证持续流。
7. TX：先用 H2C sink 验证正式 streamer，再进行受控 IQ 射频输出和 underrun 观测；UHD 在独立 PCIe 后端完成后接入。

## 推荐测试命令

```bash
cd /home/wcc/vm_box/xilinx_image_builder/host_app/e200/MICROPHASE_IQ_TAXI

SoapySDRUtil --find="driver=M300_XDMA"
SoapySDRUtil --probe="driver=M300_XDMA,addr=/dev/xdma0"
SoapySDRUtil --args="driver=M300_XDMA,addr=/dev/xdma0" \
    --rate=61.44e6 --direction=RX --format=CS16
```

GNU Radio 侧可先直接在 Python 或 GRC 中使用：

```python
iqtaxi.rx_source("M300_XDMA", "/dev/xdma0", 61.44e6, 2.4e9, 20, 4096)
```

在尚未更新 `/usr/local` 安装时，从当前 build 库启动 GRC：

```bash
host_app/e200/MICROPHASE_IQ_TAXI/src/gnuradio/run_m300_grc.sh
```

UHD 侧可通过脚本加载当前 build 中的模块。未提供命令时默认执行 `uhd_usrp_probe`：

```bash
host_app/e200/MICROPHASE_IQ_TAXI/src/UHD/run_m300_uhd.sh

host_app/e200/MICROPHASE_IQ_TAXI/src/UHD/run_m300_uhd.sh \
    uhd_find_devices --args "type=m300,addr=/dev/xdma0"
```

61.44 MSPS 单通道全双工压测：

```bash
host_app/e200/MICROPHASE_IQ_TAXI/src/UHD/run_m300_uhd.sh \
    /usr/local/lib/uhd/examples/benchmark_rate \
    --args "type=m300,addr=/dev/xdma0" --duration 30 \
    --rx_rate 61.44e6 --tx_rate 61.44e6 \
    --rx_cpu sc16 --rx_otw sc16 --tx_cpu sc16 --tx_otw sc16 \
    --rx_spp 4092 --rx_spb 65472 --tx_spp 4092 --tx_spb 65472 \
    --channels 0
```

也可以直接采集 1 秒 CF32 数据：

```bash
python3 src/gnuradio/m300_rx_capture.py --output /tmp/m300_rx.cf32
# 安装后也可使用：iqtaxi_m300_rx_capture --output /tmp/m300_rx.cf32
```

M300 TX 默认使用 FPGA H2C sink 验证，不产生射频输出：

```bash
LD_LIBRARY_PATH=build/src/core:build/src/driver \
    build/src/example/m300_iqtaxi_tx_example --samples 4096 --sends 64
```

确认射频环境、衰减和中心频率后，添加 `--iq-output` 才会选择 IQ/DAC 路径。

## 注意事项

- M300 使用 PCIe/XDMA，地址参数是 `/dev/xdma0`，不是 E 系列的 IP 地址。
- M300 发现使用 `h2c_0/c2h_0` 专用 nonce 握手；仅存在 XDMA 节点不会被识别为 IQTAXI 设备，详见 `M300_DEVICE_DISCOVERY.md`。
- 新发现协议要求 FPGA bit 和 `xdma.ko` 同时更新，旧 bit/旧驱动会被安全拒绝。
- 当前 M300 TX streamer 为单通道，双通道 buffer 映射和 TX flow-control 状态回读仍待完善。
- UHD 中的 M300 使用独立 PCIe 后端；系统中只能有一个进程持有 `/dev/xdma0_c2h_0` 和 `/dev/xdma0_h2c_0`。
