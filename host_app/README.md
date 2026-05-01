# Host 100G 测试程序

这个目录现在有两套上位机测试程序。当前板子已经替换成新的 `sink/source` 测试 bit 文件，推荐优先使用 `udp_fpga_test_dpdk`：

- `udp_fpga_test`
  - 普通 Linux socket 版
  - 保留给简单协议联调
  - 不再是当前主推荐路径
- `udp_fpga_test_dpdk`
  - 单口 DPDK 版
  - 适合在你的 100GbE 网卡上做 `TX-only` / `RX-only` 测试

另外，`host_app/DFONE/` 现在已经建了一个独立的 DFONE 上位机工程骨架：

- 单独的 `CMake` 工程
- 按 `protocol / transport / device / example` 分层
- 当前主要用于后续 DFONE 控制口和 IQ 数据链路开发

当前 FPGA 端点支持：

1. `sink`
   - 主机发测试流
   - FPGA 接收后直接丢弃
   - 用来测主机 TX / FPGA RX
2. `source`
   - 主机先发 `advertise`
   - 主机再发 `start` 控制包
   - FPGA 开始主动持续发送测试流
   - 主机发 `stop` 控制包后停止
   - 用来测 FPGA TX / 主机 RX

固定测试参数：

- FPGA sink EPID：`0x4000`
- FPGA source 控制 EPID：`0x4001`
- FPGA 回包目标 EPID：`0x1234`
- 网络侧 CHDR 宽度：`512-bit`

## 文件说明

- `udp_fpga_test.c`
  - 普通 socket 版本
- `udp_fpga_test_dpdk.c`
  - DPDK 版本，当前按“单 PCIe 网口、单 RX/TX queue、单远端 FPGA”实现
  - 当前主用模式是 `--mode sink` / `--mode source`
- `Makefile`
  - 如果本机已安装 `libdpdk` 开发包，会同时编译两个程序

## 编译

```bash
cd host
make
```

编译完成后通常会得到：

- `udp_fpga_test`
- `udp_fpga_test_dpdk`

## 普通版用法

这版仍然保留旧 CHDR loop 的基础能力，但当前板子已切到新的 `sink/source` bit 文件，所以一般不再作为主测试程序：

功能回环：

```bash
./udp_fpga_test --remote-ip 192.168.10.3 --remote-port 49200
```

连续收发带宽测试：

```bash
./udp_fpga_test \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 1024 \
  --bench
```

这版主要适合：

- 协议正确性验证
- ILA 联调
- 回环逻辑验证

## DPDK 版用法

### 1. 环境准备

你的机器当前已经验证过：

- 100G 网卡是 Mellanox ConnectX-5 Ex
- 驱动是 `mlx5_core`
- `dpdk-testpmd` 可以成功启动

对这类 Mellanox 网卡，通常不需要把网卡绑到 `vfio-pci`，保留 `mlx5_core` 即可。

建议安装的软件包：

```bash
sudo apt install dpdk dpdk-dev libibverbs-dev rdma-core ibverbs-providers ethtool
```

### 2. 内核启动参数

建议在 `/etc/default/grub` 里给内核加上：

```bash
intel_iommu=on iommu=pt hugepages=1024
```

例如：

```bash
GRUB_CMDLINE_LINUX_DEFAULT="quiet splash intel_iommu=on iommu=pt hugepages=1024"
```

然后：

```bash
sudo update-grub
sudo reboot
```

### 3. Hugepages 临时配置

如果只是先临时测试，也可以不改 grub，直接运行：

```bash
sudo sysctl -w vm.nr_hugepages=512
```

检查：

```bash
grep -H . /sys/kernel/mm/hugepages/hugepages-2048kB/{nr_hugepages,free_hugepages}
cat /proc/meminfo | rg Huge
mount | rg hugetlbfs
```

### 3.1 /dev/hugepages 权限持久化

如果你希望普通用户每次开机都能直接运行 DPDK 程序，只配 `hugepages=1024` 还不够，还需要把 `/dev/hugepages` 挂载成当前用户可写。

仓库里已经提供了脚本：

[`setup_hugetlbfs_permissions.sh`](/home/wcc/vm_box/xilinx_image_builder/t510_ai/host/scripts/setup_hugetlbfs_permissions.sh)

执行一次：

```bash
cd /home/wcc/vm_box/xilinx_image_builder
sudo ./t510_ai/host/scripts/setup_hugetlbfs_permissions.sh wcc
```

这个脚本会：

- 创建 `/etc/systemd/system/dev-hugepages.mount.d/override.conf`
- 创建 `/etc/tmpfiles.d/hugepages.conf`
- 把 `dev-hugepages.mount` 固定成 `uid=wcc,gid=wcc,mode=0770,pagesize=2M`
- 同时用 `systemd-tmpfiles` 在每次开机后再次把 `/dev/hugepages` 调整成 `wcc:wcc 0770`
- 重新加载 systemd，并尽量重启当前的 `dev-hugepages.mount`

这样以后每次开机，`/dev/hugepages` 都会保持对 `wcc` 可写。

检查命令：

```bash
stat -c '%a %U %G %n' /dev/hugepages
```

期望看到：

```text
770 wcc wcc /dev/hugepages
```

### 4. 100G 网口基础配置

假设你当前使用的 100G 口是 `eth3`，本机 IP 设为 `192.168.10.1/24`：

```bash
sudo ip addr flush dev eth3
sudo ip addr add 192.168.10.1/24 dev eth3
sudo ip link set eth3 mtu 9000
sudo ip link set eth3 up
```

检查链路：

```bash
ethtool eth3 | rg "Speed:|Link detected:"
```

你希望看到：

- `Speed: 100000Mb/s`
- `Link detected: yes`

### 5. DPDK 基础验证

在这台机器上，下面这条命令已经验证通过：

```bash
sudo dpdk-testpmd \
  -l 1-2 \
  -n 4 \
  -a 0000:01:00.0 \
  -- \
  --total-num-mbufs=8192 \
  --rxd=1024 \
  --txd=1024 \
  --port-topology=chained \
  --forward-mode=io
```

这说明：

- DPDK 能识别这张 100G 网卡
- `mlx5` 路径可用
- mbuf / 队列参数当前可工作

如果只想验证“主机/NIC 单向发包能力”，可以再用 `testpmd` 做一个纯二层对照测试：

```bash
sudo dpdk-testpmd \
  -l 1-3 \
  -n 4 \
  -a 0000:01:00.0 \
  --mbuf-size=9728 \
  -- \
  -i \
  --total-num-mbufs=8192 \
  --max-pkt-len=9000 \
  --rxd=2048 \
  --txd=2048 \
  --txq=1 \
  --rxq=1 \
  --burst=64 \
  --forward-mode=txonly
```

进入 `testpmd>` 后执行：

```text
set eth-peer 0 <当前 FPGA MAC>
set fwd txonly
set txpkts 8960
start
show port stats all
stop
quit
```

这个测试不走 CHDR 协议，只用于对照主机/NIC 的纯发包能力。

## DPDK 版推荐用法

当前最常用的是 `sink` 和 `source` 两个模式。

当前板卡信息示例：

- FPGA IP：`192.168.10.3`
- FPGA UDP 端口：`49200`

说明：

- 当前 100G 口的 FPGA MAC 不是固定值，可能会随机变化
- `udp_fpga_test_dpdk` 默认会先尝试 ARP 学习，所以通常不需要手动写 `--remote-mac`
- 只有当 FPGA 端不回 ARP 时，才需要显式填写当前 MAC
- 如果要用 `testpmd txonly`，`set eth-peer 0 ...` 也必须填写当前实际 FPGA MAC

### 1. Sink 功能测试

主机发送固定数量的数据包，FPGA 只接收不回包：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode sink \
  --local-ip 192.168.10.1 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --count 100
```

### 2. Sink 带宽测试

主机持续发送，FPGA 只做 sink：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode sink \
  --local-ip 192.168.10.1 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 8000 \
  --tx-burst 128 \
  --bench
```

### 3. Source 功能测试

主机先发 `advertise` 和 `start`，然后接收固定数量的数据包，最后发 `stop`：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode source \
  --local-ip 192.168.10.1 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 1024 \
  --count 100
```

### 4. Source 带宽测试

主机启动 FPGA source，持续接收 5 秒，再发 `stop`：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode source \
  --local-ip 192.168.10.1 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 8000 \
  --rx-burst 128 \
  --bench
```

如果 FPGA 端不回 ARP，可以在上面的命令后补：

```bash
--remote-mac <当前 FPGA MAC>
```

默认情况下，程序会关闭 UDP checksum 来降低主机 TX 开销。如果你想恢复标准 UDP checksum，可以额外加：

```bash
--udp-checksum
```

### 5. 验证顺序建议

推荐直接按下面顺序验证：

1. `sink` 功能模式
2. `source` 功能模式
3. `sink` 带宽模式
4. `source` 带宽模式
5. 如需对照主机/NIC 极限，再跑上面的 `testpmd txonly`

`loop` 模式仍然保留在程序里，但当前新 bit 文件默认不依赖它。

## DPDK 版主要参数

- `--mode`
  - `sink`：主机只发，FPGA 只收
  - `source`：主机发控制包，FPGA 主动发流
  - `loop`：仅保留兼容旧 bit 文件
- `--pci-addr`
  - DPDK 网卡 PCI 地址，默认 `0000:01:00.0`
- `--corelist`
  - DPDK EAL corelist，默认 `1-2`
- `--mem-channels`
  - DPDK EAL 内存通道数，默认 `4`
- `--local-ip`
  - 本机 100G 口 IP
- `--remote-ip`
  - FPGA IP
- `--remote-mac`
  - FPGA MAC，可选；不填则程序先发 ARP 学习
- `--remote-port`
  - FPGA UDP 端口
- `--local-port`
  - 本地回包接收 UDP 端口
- `--payload-size`
  - 测试负载字节数
  - 在 `source` 模式下，它会写入 `start` 控制包，指定 FPGA 主动发出的测试负载大小
- `--count`
  - `sink` 功能模式下表示发送次数
  - `source` 功能模式下表示期望接收次数
  - `--bench` 下也可用于限制总包数
- `--bench`
  - 连续收发带宽测试模式
- `--duration-ms`
  - 带宽测试持续时间
- `--report-ms`
  - 统计打印周期
- `--timeout-ms`
  - 停止发送后的等待回包超时
- `--mtu`
  - 网卡 MTU，默认 `9000`
- `--num-mbufs`
  - DPDK mbuf pool 数量，默认 `16384`
- `--rxd`
  - RX descriptor 数量，默认 `2048`
- `--txd`
  - TX descriptor 数量，默认 `2048`
- `--rx-burst`
  - RX burst 大小，默认 `128`
- `--tx-burst`
  - TX burst 大小，默认 `128`
- `--full-verify`
  - bench 模式下也做完整 payload 校验
  - 默认 bench 只做头部和序号校验，以降低主机侧 CPU 开销
- `--udp-checksum`
  - 发送 UDP checksum
  - 默认关闭，以提升 TX-only 性能

## 输出说明

普通版输出类似：

- 已发送 `advertise`
- 已发送 `data`
- 收到回包
- 最后打印 `success=x/y`

DPDK 版带宽测试输出类似：

- `[bench-dpdk-tx] ...`
- `[bench-dpdk-rx] ...`
- `sink` 最后打印总 `tx` 包数和字节数
- `source` 最后打印总 `rx` 包数、字节数、丢包、乱序和坏包统计

## 注意

- 当前 DPDK 版程序是“最小可用版”，目标是验证你当前自定义 FPGA `sink/source` 链路，而不是完整复刻 UHD transport
- 当前实现按“单 PCIe 网口、单 queue、单远端 FPGA”编写
- 如果 FPGA 端不回 ARP，记得显式填写 `--remote-mac`
- 如果顶层把 `NET_CHDR_W` 改成别的值，这两个 host 程序都要同步修改
- `source` 模式里，第一个 `advertise` 包本来就不会返回，它只是用于学习主机返回地址
