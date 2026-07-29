# IQTAXI 示例目录

示例程序按设备和用途分目录组织：

| 目录 | 内容 |
| --- | --- |
| `e100/` | E100 控制、收发、录制、回放和 GUI 示例 |
| `e200/` | E200 IQ 收发、双通道 RX、录制和回放示例 |
| `e206/` | E206 IQ 收发和录制示例 |
| `m300/` | M300 PCIe/XDMA、AD9361、RX/TX probe 示例 |
| `tools/` | 跨设备工具，例如固件更新 GUI |
| `third_party/` | 示例 GUI 使用的第三方源码 |

构建出来的可执行文件名保持不变，例如：

```bash
cmake --build build --target m300_rx_iq_probe m300_tx_iq_probe
```

M300 当前原生 IQTAXI 主线是 RX-first：

- `m300_iqtaxi_rx_example` 展示最终交付 API 风格，只使用公共 `Device` 和 `rx_streamer` 接口。
- RX 通过 `M300_XDMA` 和 `/dev/xdma0_c2h_1` 接入。
- 控制面通过 `/dev/xdma0_h2c_0` 和 `/dev/xdma0_c2h_0` 接入。
- TX probe 可用于 FPGA bring-up，但正式 `m300_tx_streamer` 还未接入统一 IQTAXI API。

M300 在线更新 Update 镜像：

```bash
sudo ./build/src/example/m300_flash_update \
  --bin /path/to/m300_update.bin --base /dev/xdma0 --yes
```

工具只接受 256-byte 对齐、WBSTAR 为 0 的 Update BIN，固定擦写 Flash
`0x00A00000` 以上区域。默认更新完成后从地址 0 重启 Golden，再由 Golden
跳转 Update；调试时可加 `--no-reboot`。
