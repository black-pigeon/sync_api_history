# M300 XDMA Host Usage

这份说明只讲上位机怎么用当前仓库里的 M300 XDMA 接口。

## 1. 设备通道

默认把一块 XDMA 设备拆成 4 条逻辑通道：

- `ctrl`  -> `/dev/xdma0_h2c_0`
- `resp`  -> `/dev/xdma0_c2h_0`
- `rx`    -> `/dev/xdma0_c2h_1`
- `tx`    -> `/dev/xdma0_h2c_1`

也可以只给一个 base：

```text
/dev/xdma0
```

程序会自动展开成上面的四条通道。

你也可以显式指定：

```text
ctrl=/dev/xdma0_h2c_0,resp=/dev/xdma0_c2h_0,rx=/dev/xdma0_c2h_1,tx=/dev/xdma0_h2c_1
```

## 2. 初始化

核心类是 `M300XdmaImpl`。

```cpp
auto dev = std::make_shared<M300XdmaImpl>("/dev/xdma0");
if (!dev->isInitialSuccess()) {
    std::cerr << dev->last_error() << "\n";
    return 1;
}
auto ctrl = dev->get_ctrl();
```

初始化时会先做一次 `GET_VERSION` 探测，成功才算设备可用。

## 3. 控制命令

控制面走 32-byte CTRL / RESP。

常用接口在 `m300_xdma_ctrl`：

- `get_version()`
- `write_reg(addr, value)`
- `read_reg(addr)`
- `set_rx_packet_bytes(packet_bytes)`
- `set_rx_sid(sid)`
- `set_timestamp(ts)`
- `start_rx()`
- `stop_rx()`
- `clear_counters()`
- `get_counter(counter_id)`

### 3.1 寄存器读写

```cpp
ctrl->write_reg(0x1000, 0xdeadbeef);
uint32_t v = ctrl->read_reg(0x1000);
```

### 3.2 时间戳

```cpp
ctrl->set_timestamp(123456789ull);
uint64_t ts = ctrl->get_timestamp();
```

### 3.3 RX 控制

```cpp
ctrl->set_rx_packet_bytes(17024);
ctrl->set_rx_sid(0);
ctrl->clear_counters();
ctrl->start_rx();
```

## 4. RX 数据

RX 数据从 `rx` 通道读。

当前 smoke 工具按下面方式收包：

```cpp
auto rx_xport = dev->get_rx_xport();
auto buff = rx_xport->get_recv_buff(1.0);
```

收到后先解析 16-byte header：

- `magic_type`
- `seq`
- `sid`
- `length`
- `timestamp`

然后按 `length` 处理 payload。

如果包长被改了，主机侧也要同步更新 stride：

```text
packet_stride = align_up(packet_bytes, 4096)
```

## 5. Smoke Test

仓库里有现成示例：

```bash
./m300_xdma_smoke --base /dev/xdma0 --reads 8 --packet-bytes 17024 --sid 0
```

常用参数：

- `--base /dev/xdma0`
- `--reads N`
- `--packet-bytes N`
- `--sid N`
- `--start-only`
- `--keep-running`
- `--bandwidth`

### 5.1 只启动 RX

```bash
./m300_xdma_smoke --base /dev/xdma0 --start-only
```

### 5.2 带宽测试

```bash
./m300_xdma_smoke --base /dev/xdma0 --reads 1000 --bandwidth
```

## 6. 典型流程

1. 创建 `M300XdmaImpl`
2. 取 `ctrl`
3. `set_rx_packet_bytes()`
4. `set_rx_sid()`
5. `clear_counters()`
6. `start_rx()`
7. 从 `rx` 通道收包
8. 必要时 `stop_rx()`

## 7. 现在这版的状态

当前代码里：

- `write_reg()` / `read_reg()` 已可用
- `set_timestamp()` / `get_timestamp()` 已可用
- `set_rx_packet_bytes()` / `start_rx()` / `stop_rx()` 已可用
- `set_rx_freq()` / `set_tx_freq()` 目前只是本地状态保存，还没有连到真实 FPGA 寄存器
