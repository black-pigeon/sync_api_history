# FNIC XDMA Basic Bring-up

本文档对应当前最小 FNIC XDMA 工程。这个版本只做基础闭环：

```text
HOST CTRL -> XDMA H2C0 -> FNIC 32-byte CTRL parser
FNIC RESP -> XDMA C2H0 -> HOST RESP
FNIC RX test pattern -> XDMA C2H1 -> HOST RX
```

当前还没有接 Aurora 和 SDR。

## 1. FPGA 工程

工程位置：

```bash
fnic_xdma/fnic_xdma/fnic_xdma.xpr
```

顶层：

```text
fnic_xdma/hdl/system_top.v
```

新增基础模块：

```text
fnic_xdma/hdl/fnic_ctrl_parser_256.v
fnic_xdma/hdl/fnic_ctrl_regs.v
fnic_xdma/hdl/fnic_resp_builder_256.v
fnic_xdma/hdl/fnic_protocol_core_256.v
fnic_xdma/hdl/fnic_rx_framer_256.v
```

XDMA 通道约定：

| 逻辑流 | Linux 节点 |
| --- | --- |
| CTRL | `/dev/xdma0_h2c_0` |
| RESP | `/dev/xdma0_c2h_0` |
| RX test data | `/dev/xdma0_c2h_1` |
| TX | `/dev/xdma0_h2c_1`，当前先忽略 |

## 2. 当前支持的本地寄存器

所有控制命令使用 32-byte CTRL/RESP。寄存器读写走：

```text
WRITE_REG cmd_id=0x0002, arg0=addr32, arg1=value[31:0], arg2=value[63:32]
READ_REG  cmd_id=0x0003, arg0=addr32
```

FNIC 本地寄存器：

| 地址 | 名称 | 说明 |
| --- | --- | --- |
| `0x00010000` | `FNIC_REG_VERSION` | read only |
| `0x00010008` | `FNIC_REG_BUILD_ID` | read only |
| `0x00010010` | `FNIC_REG_TIMESTAMP` | read/write 64 |
| `0x00010018` | `FNIC_REG_RX_PACKET_BYTES` | read/write |
| `0x00010020` | `FNIC_REG_TX_PACKET_BYTES` | read/write，当前未接 TX |
| `0x00010028` | `FNIC_REG_STREAM_ENABLE` | bit0 控制 RX test data |
| `0x00020000` | `FNIC_REG_AURORA_STATUS` | 当前返回 0 |
| `0x00030000` | `FNIC_REG_XDMA_STATUS` | 当前返回 0 |

## 3. Host smoke

构建：

```bash
cmake -S host/MICROPHASE_IQ_TAXI -B /tmp/fnic_host_build
cmake --build /tmp/fnic_host_build --target fnic_xdma_smoke -j2
```

基础测试：

```bash
sudo /tmp/fnic_host_build/src/example/fnic_xdma_smoke --base /dev/xdma0 --reads 8 --packet-bytes 17024
```

只启动 RX test data：

```bash
sudo /tmp/fnic_host_build/src/example/fnic_xdma_smoke --base /dev/xdma0 --start-only
```

带宽测试：

```bash
sudo /tmp/fnic_host_build/src/example/fnic_xdma_smoke --base /dev/xdma0 --reads 1000 --bandwidth
```

## 4. 预期结果

`fnic_xdma_smoke` 启动后应先读到版本信息，例如：

```text
get_version value0=0x10000 value1=0x20260519 ...
```

随后从 `/dev/xdma0_c2h_1` 读到 RX DATA 包：

```text
rx[0] seq=0 sid=0 len=17024
rx[1] seq=1 sid=0 len=17024
```

如果 `len` 不等于 `--packet-bytes`，说明 FPGA 的 RX 包长寄存器没有正确生效，或 host 的 buffer stride 没有同步更新。

