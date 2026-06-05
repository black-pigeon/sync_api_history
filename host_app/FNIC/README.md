# FNIC host 侧小工具

本目录放 FNIC 上位机侧的轻量调试工具。

## 编译

```sh
make -C host_app/FNIC
```

生成：

| 工具 | 用途 |
| --- | --- |
| `fnic_rx` | 从 XDMA C2H 数据通道读取 `0x5503` RX DATA 包 |
| `fnic_mailbox_ctrl` | 通过 XDMA h2c0/c2h0 发送 CTRL 并读取 RESP |
| `fnic_tx` | 通过 XDMA H2C1 写入 `0x5504` TX IQ 包，送到 T510 DAC |

## `fnic_mailbox_ctrl`

`fnic_mailbox_ctrl` 使用 FNIC XDMA 控制协议：

```text
Host -> FNIC: /dev/xdma0_h2c_0, magic_type = 0x5501
FNIC -> Host: /dev/xdma0_c2h_0, magic_type = 0x5502
```

每条控制命令固定 32 bytes。默认目标是 `target=0x10`，也就是计划中的 `SDR_GLOBAL/T510` 透传路径：

```text
Host
  -> XDMA h2c0
  -> FNIC
  -> Aurora
  -> T510 PL mailbox
  -> T510 PS mailbox server
  -> T510 PL
  -> Aurora
  -> FNIC
  -> XDMA c2h0
  -> Host
```

默认设备节点：

```text
CTRL H2C: /dev/xdma0_h2c_0
RESP C2H: /dev/xdma0_c2h_0
```

## 典型验证流程

先确认 XDMA 设备节点存在：

```sh
ls -l /dev/xdma0_h2c_0 /dev/xdma0_c2h_0
```

先做 FNIC 本地控制面自检，`target=0x00` 不需要走 Aurora/T510：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl get-version --target 0x00
sudo host_app/FNIC/fnic_mailbox_ctrl read-reg 0x00010000 --target 0x00
```

如果这一步能返回 `magic=0x5502` 且 `status=0x0000(OK)`，说明 Host、XDMA h2c0/c2h0、FNIC control parser/resp builder 至少是通的。

再做 T510 mailbox 全链路 PING：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl ping --target 0x10 --sid 0x01 --seq 1 -v
```

正常情况下，返回应包含：

```text
resp magic=0x5502 ... cmd=0x7f01 status=0x0000(OK) value0=0x12345678 value1=0x504f4e47
```

其中 `0x504f4e47` 是 ASCII `"PONG"`。

读取 T510 PS mailbox server 版本：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl get-version --target 0x10
```

读写寄存器命令：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl read-reg 0x0031 --target 0x10
sudo host_app/FNIC/fnic_mailbox_ctrl write-reg 0x0031 1850000000 --target 0x10
```

RX 频率专用命令：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl get-rx-freq --target 0x10
sudo host_app/FNIC/fnic_mailbox_ctrl set-rx-freq 1850000000 --target 0x10
```

TX 频率专用命令：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl get-tx-freq --target 0x10
sudo host_app/FNIC/fnic_mailbox_ctrl set-tx-freq 1850000000 --target 0x10
```

## `fnic_tx`

`fnic_tx` 用于验证 Host -> FNIC -> Aurora -> T510 DAC 的 TX IQ 数据通路：

```text
Host
  -> XDMA h2c1, magic_type = 0x5504
  -> FNIC H2C1 TX bridge
  -> Aurora, magic_type = 0x5604
  -> T510 TX IQ player
  -> RFDC DAC ch0
```

默认设备节点：

```text
TX IQ H2C: /dev/xdma0_h2c_1
```

发送一个内部生成的复数正弦 tone：

```sh
sudo host_app/FNIC/fnic_tx -m tone -F 100000 -R 1000000 -a 12000 -p 8192 -B 64 -n 10000 -v
```

发送 ramp/zero 测试数据：

```sh
sudo host_app/FNIC/fnic_tx -m ramp -p 8192 -B 64 -n 10000 -v
sudo host_app/FNIC/fnic_tx -m zero -p 8192 -B 64 -n 10000 -v
```

从 raw `cs16` 文件发送，文件格式为小端 `int16 I, int16 Q` 交织：

```sh
sudo host_app/FNIC/fnic_tx -i tx_iq.cs16 -L -p 8192 -B 64 -n 0 -v
```

注意：

- `-p packet_bytes` 包含 16-byte header/timestamp，必须是 32-byte 对齐。
- `-B batch_packets` 是每次 `write()` 合并的完整包数量，增大它可以明显降低 syscall 开销。
- `zero/ramp/tone` 模式会先生成一段 `batch_packets` 大小的固定 IQ payload，发送循环中只更新每包的 `seq/timestamp` 头部，然后重复发送这段数据；这样更适合压测 H2C1、Aurora 和 T510 DAC 通路本身。
- `-n 0` 表示一直发送，直到 Ctrl-C。
- 当前硬件侧会根据 T510 DAC FIFO 水位通过 `0x5605` 反向流控暂停 FNIC H2C1，因此上位机可以连续写；如果写速率超过链路/硬件可承受能力，`write()` 会被内核/驱动背压。
- 如果 ILA 上 `tx_dac_fifo_rd_occupancy` 经常到 0 且 `tx_dac_underflow_count` 增加，说明平均供给速率低于 DAC 消耗速率；先尝试增大 `-B`，再根据 DAC 实际采样率降低 Host 发送样点率或改用更高效的 DMA 发送方式。

## 当前硬件实测状态

当前 FNIC bitstream 已加入 `target=0x10..0x13` 到 T510/Aurora 的控制桥：

```text
Host XDMA h2c0/c2h0
  <-> FNIC 0x5501/0x5502 control bridge
  <-> Aurora 0x5601/0x5602
  <-> T510 PL mailbox
  <-> T510 PS mailbox server
```

已完成以下实测。

PING：

```sh
./fnic_mailbox_ctrl ping --target 0x10 --sid 0x01 --seq 1 -v
```

关键响应：

```text
cmd=0x7f01 status=0x0000(OK)
value0=0x12345678
value1=0x504f4e47
```

`0x504f4e47` 是 ASCII `"PONG"`，说明 Host -> XDMA -> FNIC -> Aurora -> T510 PL -> T510 PS -> Aurora -> FNIC -> XDMA -> Host 的控制闭环有效。

GET_VERSION：

```sh
./fnic_mailbox_ctrl get-version --target 0x10 --sid 0x01 --seq 2 -v
```

关键响应：

```text
cmd=0x0001 status=0x0000(OK)
value0=0x00010000
value1=0x20260604
```

GET_RX_FREQ 初始值：

```sh
./fnic_mailbox_ctrl get-rx-freq --target 0x10 --sid 0x01 --seq 3 -v
```

关键响应：

```text
cmd=0x0101 status=0x0000(OK)
value0=0x59682f00
value64=0x0000000059682f00
```

`0x59682f00 = 1500000000 Hz`。

SET_RX_FREQ 到 1850 MHz：

```sh
./fnic_mailbox_ctrl set-rx-freq 1850000000 --target 0x10 --sid 0x01 --seq 4 -v
```

关键响应：

```text
cmd=0x0100 status=0x0000(OK)
value0=0x6e44c280
value64=0x000000006e44c280
```

再次 GET_RX_FREQ：

```sh
./fnic_mailbox_ctrl get-rx-freq --target 0x10 --sid 0x01 --seq 5 -v
```

关键响应：

```text
cmd=0x0101 status=0x0000(OK)
value0=0x6e44c280
value64=0x000000006e44c280
```

`0x6e44c280 = 1850000000 Hz`，说明 T510 PS 侧频率状态已经被更新并可从 Host 侧读回。

## 常用选项

| 选项 | 说明 |
| --- | --- |
| `--target <n>` | 目标模块，默认 `0x10` |
| `--sid <n>` | 逻辑端点，默认 `0x01` |
| `--seq <n>` | 16-bit 命令序号，默认 `1` |
| `--timeout-ms <n>` | 等待响应超时，默认 `3000` |
| `--h2c <dev>` | 指定 CTRL H2C 设备 |
| `--c2h <dev>` | 指定 RESP C2H 设备 |
| `--base <prefix>` | 例如 `/dev/xdma0`，自动展开到 h2c0/c2h0 |
| `-v` | 打印原始 32-byte CTRL/RESP |

原始命令模式用于临时验证新 opcode：

```sh
sudo host_app/FNIC/fnic_mailbox_ctrl raw <cmd16> [arg0] [arg1] [arg2] [flags] --target 0x10
```

## 故障定位

如果 `target=0x00` 自检失败，优先检查：

- XDMA 驱动是否加载。
- `/dev/xdma0_h2c_0` 和 `/dev/xdma0_c2h_0` 是否对应 CTRL/RESP 通道。
- FNIC bitstream 中 control parser 和 response builder 是否接到了 XDMA stream。

如果 `target=0x00` 正常，但 `target=0x10` 返回 `status=0x0004(BAD_SID)`，说明当前 FNIC 只处理了本地 `0x00..0x03` target，尚未把 `0x10..0x13` 转发到 Aurora。

如果 `target=0x10` 超时，优先检查：

- FNIC 到 T510 的 Aurora 链路是否 up。
- FNIC 是否已经实现 `0x5501 -> 0x5601` 和 `0x5602 -> 0x5502` 的控制桥。
- T510 侧 PS 程序是否已启动：

```sh
t510-fnic-rfdc --skip-lmk-init --no-dump --mailbox-server
```

- T510 mailbox AXI-Lite 基地址是否正确，可在 T510 PS 上读：

```sh
devmem 0xA000007c 32
```

期望值：

```text
0x544d424f
```
