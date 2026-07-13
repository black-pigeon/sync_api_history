# M300 PCIe 设备发现协议

## 目标

主机不能仅凭 `/dev/xdmaN_*` 节点判断设备是 M300。发现阶段必须在创建
IQTAXI、UHD、SoapySDR 或 GNU Radio 设备对象之前，使用 XDMA 控制通道完成
一次专用硬件握手。

发现过程不调用通用 `READ_REG`/`WRITE_REG`，也不复用 `peek`/`poke`。

## 通道

- `h2c_0`：32-byte discovery request
- `c2h_0`：32-byte discovery response
- `h2c_1`：TX IQ data，发现阶段不打开
- `c2h_1`：RX IQ data，发现阶段不打开

主机先枚举 `/dev/xdma*_h2c_0`，并检查同一 base 下四个通道节点完整。每个候选
设备独立握手，只有成功响应的设备才会进入设备列表。

## 握手

请求使用现有控制包格式，但命令固定为：

```text
cmd_id    = 0x0004 (DISCOVER)
target    = 0x00   (LOCAL)
flags     = 0xa5
sid       = 0xd3
timestamp = 64-bit nonce
arg0      = nonce[31:0]
arg1      = nonce[63:32]
arg2      = 0x44534356 ("DSCV")
```

FPGA 验证 flags、cookie 和 nonce 副本后返回：

```text
magic_type = 0x5502 (RESP)
cmd_id     = 0x0004
timestamp  = nonce XOR 0x495154584d333030
value0     = 0x49515458 ("IQTX")
value1     = 0x4d333030 ("M300")
value2     = {discovery_protocol[15:0], capabilities[15:0]}
```

主机还会严格校验 response magic、length、sequence、SID、command ID 和 status。

## 身份寄存器

以下只读寄存器用于设备创建后的诊断，不参与发现握手：

| 地址 | 内容 |
| --- | --- |
| `0x00010068` | IQTAXI magic `0x49515458` |
| `0x00010070` | M300 product ID `0x4d333030` |
| `0x00010078` | discovery protocol version |
| `0x00010080` | capability bits |

当前 capability bits：control、RX、TX、AD9361、timestamp。

## 多卡

每张卡使用独立 base path，例如 `/dev/xdma0`、`/dev/xdma1`。主机从 sysfs 获取
对应 PCI BDF，并生成类似 `M300-0000:01:00.0` 的当前系统唯一 serial。

定制 XDMA 驱动的 C2H ring 已改为保存在各卡自己的 `xdma_engine` 中，不能再按
全局 channel number 共享，否则两张卡的 `c2h_1` 会互相覆盖。

## 兼容性

新上位机不会发现旧 bit，也不会使用未包含 bounded discovery read ioctl 的旧
`xdma.ko`。升级时必须同时加载新 bit 和新驱动，然后执行：

```bash
host_app/e200/MICROPHASE_IQ_TAXI/build/src/example/m300_discovery_probe
```
