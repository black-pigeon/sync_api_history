# DPDK 小白入门说明

这份文档面向零基础使用者，目标不是一次讲完所有 DPDK 细节，而是让你能：

- 知道 DPDK 到底在做什么
- 看懂一份最基本的 DPDK 收发程序
- 在这台 100G 机器上把程序跑起来
- 结合当前工程里的 `udp_fpga_test_dpdk` 理解 TX/RX 流程

如果你只记一句话，可以先记这个：

- 普通 socket 程序是“让内核帮你收发包”
- DPDK 程序是“你自己直接和网卡队列打交道”

---

## 1. 先建立整体认识

你可以先把一份 DPDK 程序理解成 3 个阶段：

1. 把 DPDK 环境和网卡准备好
2. 发送时，自己造包并交给网卡
3. 接收时，自己从网卡拿包并解析

所以 DPDK 程序最核心的事情，其实不是“算法”，而是：

- 内存怎么准备
- 网卡队列怎么配置
- 包怎么批量收发

---

## 2. DPDK 为什么比普通 socket 更适合 100G

普通 `sendto()/recvfrom()` 的路径里，内核会参与很多事情：

- 协议栈处理
- socket 缓冲区
- 系统调用切换
- 中断和调度

DPDK 追求的是另一种路线：

- 用户态直接轮询网卡队列
- 一次按 burst 批量收包/发包
- 尽量减少系统调用和上下文切换

所以 DPDK 更适合：

- 10G/25G/40G/100G 高带宽测试
- 高频率小包 PPS 测试
- 接近线速的 UDP/以太网收发

---

## 3. 你需要先知道的 6 个词

### 3.1 EAL

`EAL` 是 DPDK 的运行环境层。

你可以把它理解成：

- DPDK 的地基
- 负责初始化 CPU core、hugepages、PCI 设备、内存模型

程序里最关键的入口通常是：

```c
rte_eal_init(argc, argv);
```

没有这一步，后面几乎所有 DPDK API 都没法正常工作。

### 3.2 mbuf

`rte_mbuf` 是 DPDK 最核心的数据对象。

你可以把它理解成一个“装网络包的盒子”：

- 盒子前面有元数据
- 盒子后面是实际的数据区

发送时：

- 从池子里拿一个空盒子
- 往里面填包
- 交给网卡

接收时：

- 网卡把包放进盒子
- 程序拿到盒子后解析
- 用完再把盒子还回池子

### 3.3 mempool

`mempool` 就是很多个 `mbuf` 组成的池子。

如果：

- `mbuf` 数量不够
- 单个 `mbuf` 数据区太小

高速场景下就很容易失败。

### 3.4 queue

网卡不是只靠一个入口工作，它有队列：

- `RX queue`：收包队列
- `TX queue`：发包队列

程序通常要先配置这些队列，然后才能收发。

### 3.5 burst

`burst` 就是“一次批量处理多少个包”。

例如：

- `rte_eth_rx_burst()`：一次拿一批包
- `rte_eth_tx_burst()`：一次发一批包

这也是 DPDK 高性能的关键之一。

### 3.6 descriptor

`descriptor` 可以简单理解成 NIC ring 里的槽位深度。

常见参数：

- `rxd`
- `txd`

如果队列太浅，高速下容易出现：

- 丢包
- 回收不及时
- 吞吐上不去

---

## 4. DPDK 程序的最小流程

几乎所有 DPDK 收发程序都绕不开下面这 6 步：

1. 初始化 EAL
2. 创建 mempool
3. 配置 port
4. 配置 RX/TX queue
5. 启动网卡
6. 进入收发循环

把它写成最粗略的伪代码，大概就是这样：

```c
int main(int argc, char **argv)
{
    rte_eal_init(argc, argv);

    pool = rte_pktmbuf_pool_create(...);

    rte_eth_dev_configure(port_id, rxq_num, txq_num, ...);
    rte_eth_rx_queue_setup(port_id, 0, ...);
    rte_eth_tx_queue_setup(port_id, 0, ...);

    rte_eth_dev_start(port_id);

    while (running) {
        // TX: 申请 mbuf，填包，rte_eth_tx_burst()
        // RX: rte_eth_rx_burst()，解析，释放 mbuf
    }
}
```

只要你先理解这 6 步，后面看任何 DPDK 程序都会轻松很多。

---

## 5. 发送流程到底是什么

先只看发送。最核心的思路是：

1. 申请一个 mbuf
2. 把完整网络包填进去
3. 调 `rte_eth_tx_burst()` 发出去

注意这里的“完整网络包”通常不是只写 payload，而是把整个帧都准备好：

- Ethernet header
- IPv4 header
- UDP header
- 你的业务 payload

所以 DPDK 发包不是“发一个字符串”，而是：

- 发一块已经按照协议拼好的内存

你可以把发送流程想成：

```text
mempool -> mbuf -> 填包 -> tx_burst -> NIC -> 网线
```

---

## 6. 接收流程到底是什么

接收流程的核心是：

1. 调 `rte_eth_rx_burst()` 一次拿一批包
2. 遍历这些 mbuf
3. 解析每个包
4. 用完后 `rte_pktmbuf_free()`

可以把它想成：

```text
网线 -> NIC -> rx_burst -> mbuf -> 解析 -> free
```

要特别记住一点：

- `rte_eth_rx_burst()` 不是拿一个包
- 它是“一次拿一批”

这就是为什么 `burst` 大小会明显影响性能。

---

## 7. 为什么 hugepages 很重要

你不需要先深入内核原理，但要知道：

- DPDK 需要适合 DMA 的大块内存
- hugepages 能降低页管理开销
- 很多 DPDK 程序没有 hugepages 根本起不来

所以 hugepages 不是“可有可无的小优化”，而是 DPDK 环境的一部分。

---

## 8. 这台机器当前的环境

当前机器已知情况：

- 100G NIC：Mellanox ConnectX-5 Ex
- DPDK PMD 路线：`mlx5`
- PCI 地址：`0000:01:00.0`
- 主机 IP 示例：`192.168.10.10`
- FPGA IP 示例：`192.168.10.3`
- FPGA UDP 端口示例：`49200`

这类 Mellanox 网卡通常：

- 不需要先绑 `vfio-pci`
- 保留内核驱动 `mlx5_core`
- 通过 `mlx5 PMD + rdma-core/libibverbs` 使用

建议安装：

```bash
sudo apt install dpdk dpdk-dev libibverbs-dev rdma-core ibverbs-providers ethtool
```

---

## 9. 系统环境怎么准备

### 9.1 Hugepages

临时配置：

```bash
sudo sysctl -w vm.nr_hugepages=1024
```

检查：

```bash
grep -H . /sys/kernel/mm/hugepages/hugepages-2048kB/{nr_hugepages,free_hugepages}
cat /proc/meminfo | rg Huge
mount | rg hugetlbfs
```

如果要长期使用，建议写进 grub：

```bash
intel_iommu=on iommu=pt hugepages=1024
```

然后：

```bash
sudo update-grub
sudo reboot
```

### 9.2 100G 网口基础配置

假设 100G 网口是 `eth3`：

```bash
sudo ip addr flush dev eth3
sudo ip addr add 192.168.10.10/24 dev eth3
sudo ip link set eth3 mtu 9000
sudo ip link set eth3 up
```

检查：

```bash
ethtool eth3 | rg "Speed:|Link detected:"
ip addr show dev eth3
```

期望看到：

- `Speed: 100000Mb/s`
- `Link detected: yes`
- MTU 为 `9000`

---

## 10. 先用 testpmd 做 DPDK 基础验证

`dpdk-testpmd` 是 DPDK 自带的标准验证工具。

它适合回答：

- 这张网卡能不能被 DPDK 正常接管
- mbuf/queue 参数能不能工作
- 主机/NIC 的原始收发能力大概在哪

它不适合回答：

- 你的 CHDR 协议逻辑是否正确

因为 `testpmd` 只是在原始以太网帧层面工作，不理解 CHDR。

### 10.1 最小启动验证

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

这条命令主要用来验证：

- DPDK 能识别网卡
- 基础参数可用

### 10.2 交互式 txonly

如果想看主机/NIC 的纯发包能力，可以用：

```bash
sudo dpdk-testpmd \
  -l 1-3 \
  -n 4 \
  -a 0000:01:00.0 \
  -- \
  -i \
  --mbuf-size=9728 \
  --total-num-mbufs=8192 \
  --max-pkt-len=9000 \
  --rxd=2048 \
  --txd=2048 \
  --txq=1 \
  --rxq=1 \
  --burst=64 \
  --forward-mode=txonly
```

进入 `testpmd>` 后输入：

```text
set eth-peer 0 <当前 FPGA MAC>
set fwd txonly
set txpkts 8960
start
show port stats all
stop
quit
```

要点：

- `-i`：进入交互模式
- `set eth-peer`：指定 FPGA 当前 MAC
- `set txpkts 8960`：发 jumbo 包
- `--mbuf-size=9728`：否则 8960B 包装不下

### 10.3 一个容易犯的错误

`--mbuf-size=9728` 必须写在 `--` 后面。

因为：

- `--` 前面是 EAL 参数
- `--` 后面才是 `testpmd` 自己的参数

如果放错位置，就会报：

```text
dpdk-testpmd: unrecognized option '--mbuf-size=9728'
```

### 10.4 怎么看 testpmd 结果

`show port stats all` 里重点看：

- `TX-packets`
- `TX-errors`
- `RX-packets`
- `Tx-pps`
- `Tx-bps`
- `Rx-pps`
- `Rx-bps`

如果 `TX-dropped` 很多，优先怀疑：

- burst 太小
- queue 太浅
- mbuf 不够
- 单核线程打满了

---

## 11. 当前工程里的 DPDK 程序是什么

当前工程的主 DPDK 测试程序是：

- [udp_fpga_test_dpdk.c](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c)

它和 `testpmd` 的区别很重要：

- `testpmd`：测 NIC/主机原始能力
- `udp_fpga_test_dpdk`：真正构造当前 FPGA 需要的包

也就是说：

- 要测“这张网卡能跑多快”，先看 `testpmd`
- 要测“当前 FPGA sink/source 逻辑”，看 `udp_fpga_test_dpdk`

---

## 12. 把当前程序映射成 DPDK 收发流程

你可以把 [udp_fpga_test_dpdk.c](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c) 理解成下面这个流程：

1. 解析命令行参数
2. 初始化 EAL
3. 创建 mempool
4. 配置 port 和 queue
5. 启动网卡
6. 根据模式进入主循环

当前主要模式有两个：

### 12.1 sink 模式

流程是：

1. 主机构造测试包
2. 主机通过 `rte_eth_tx_burst()` 发给 FPGA
3. FPGA 收到后直接丢弃

这个模式主要测：

- 主机 TX
- FPGA RX

### 12.2 source 模式

流程是：

1. 主机先发 `advertise`
2. 主机再发 `start` 控制包
3. FPGA 开始主动发流
4. 主机循环 `rte_eth_rx_burst()` 接收
5. 主机统计序号、带宽、丢包
6. 测试结束时主机发 `stop`

这个模式主要测：

- FPGA TX
- 主机 RX

---

## 13. 零基础看代码，先看哪几部分

第一次看 [udp_fpga_test_dpdk.c](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c)，不要试图一口气看懂全部。

按这个顺序看：

1. DPDK 初始化部分
2. mempool 创建部分
3. port / queue 配置部分
4. 发送路径
5. 接收路径

你第一次只需要搞清楚：

- 程序怎么启动 DPDK
- 怎么拿到 mbuf
- 怎么把包发出去
- 怎么把包收回来

---

## 14. 按函数一步一步看当前程序

如果你是第一次看 DPDK 代码，最好的方法不是从第一行看到最后一行，而是按程序真正运行的顺序看。

在这个工程里，最值得先看的 6 个函数是：

1. [main](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1797)
2. [dpdk_init](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L950)
3. [build_udp_frame_template](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1039)
4. [tx_single_packet](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1167)
5. [packet_matches_rx](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1257)
6. [handle_rx_burst_for_bench](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1496)

你可以先把整个程序主线记成：

```text
main
  -> dpdk_init
  -> run_sink_test / run_source_test
  -> alloc mbuf / tx_burst / rx_burst
  -> dpdk_close
```

### 14.1 main：程序入口

[main](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1797) 做的事情不复杂，核心只有这些：

- `parse_args(...)`
- `print_config(...)`
- `dpdk_init(...)`
- 根据模式进入：
  - `run_sink_test(...)`
  - `run_source_test(...)`
  - `run_bench_test(...)`
  - `run_loop_test(...)`
- 最后 `dpdk_close(...)`

也就是说，`main()` 不负责真正收发包，它只负责：

- 解析参数
- 初始化环境
- 选择运行模式

### 14.2 dpdk_init：把 DPDK 和网卡准备好

[dpdk_init](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L950) 是最关键的初始化函数。

它按顺序做了这些事：

1. 组织 EAL 参数
2. 调 `rte_eal_init(...)`
3. 找到目标 port
4. 配置 port
5. 创建 `mbuf pool`
6. 配置 RX queue
7. 配置 TX queue
8. 启动网卡
9. 读取本机 MAC 和实际 MTU

这里最值得你先理解的 4 个 API 是：

- `rte_eal_init(...)`
- `rte_pktmbuf_pool_create(...)`
- `rte_eth_rx_queue_setup(...)`
- `rte_eth_tx_queue_setup(...)`

如果把它翻译成大白话：

- EAL：先把 DPDK 运行环境搭起来
- mempool：先准备很多个装包的盒子
- RX/TX queue：给网卡准备收包工位和发包工位
- start：让网卡开始工作

### 14.3 build_udp_frame_template：先把完整帧拼出来

[build_udp_frame_template](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1039) 做的是“构包”。

它会在内存里依次填写：

- Ethernet header
- IPv4 header
- UDP header
- 你的 payload

这里是理解 DPDK 发送最关键的一步。

因为 DPDK 发包不是：

- “把 payload 丢给内核”

而是：

- “程序自己拼出完整以太网帧，再交给网卡”

### 14.4 alloc_frame_mbuf / alloc_udp_mbuf：把帧放进 mbuf

发送前还要把包放进 `mbuf`。

这里你会看到两个常用函数：

- [alloc_frame_mbuf](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1082)
- [alloc_udp_mbuf](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1105)

它们的工作流程是：

1. `rte_pktmbuf_alloc(...)` 从池子里拿一个 mbuf
2. `rte_pktmbuf_append(...)` 申请这次包要用的数据区
3. 把 frame 数据拷进去

所以这一步本质上是：

- 从“mbuf 仓库”里拿一个盒子
- 把你刚拼好的网络包放进去

### 14.5 tx_single_packet：真正把包交给网卡

真正发包的关键动作在 [tx_single_packet](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1167)：

```c
rte_eth_tx_burst(ctx->port_id, 0, pkts, 1)
```

这句的意思就是：

- 把一个或一批 `mbuf` 交给 port 0 的 TX queue 发送

所以 DPDK 发送主线可以记成：

```text
构包 -> 申请 mbuf -> 填进 mbuf -> tx_burst
```

### 14.6 packet_matches_rx：收包后的第一层过滤

[packet_matches_rx](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1257) 不负责业务协议解析，它只做最基础的筛选：

- 长度够不够
- 是不是 IPv4
- 是不是 UDP
- 目标 IP 是不是本机 IP
- 目标端口是不是本机端口

只有命中这些条件，它才返回：

- `payload`
- `payload_len`

所以你可以把这个函数理解成：

- “这个包是不是我想要处理的包”

### 14.7 handle_rx_burst_for_bench：批量收包并做统计

[handle_rx_burst_for_bench](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1496) 是接收路径里最值得先看的函数。

它的关键动作是：

```c
rte_eth_rx_burst(ctx->port_id, 0, rx_pkts, cfg->rx_burst)
```

这句话的意思是：

- 从 RX queue 一次取一批包出来

然后它会对每个包做：

1. `packet_matches_rx(...)` 过滤
2. `handle_rx_payload(...)` 解析 CHDR/test payload
3. 更新统计
4. `rte_pktmbuf_free(...)` 释放 mbuf

这一步要记住两个重点：

- DPDK 接收通常是“批量拿包”，不是一次一个
- 包处理完以后一定要释放 mbuf，不然内存池会耗尽

### 14.8 sink/source 两种模式怎么串起来

[run_sink_test](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1628) 的主线是：

- 先准备好发送模板
- 循环申请 mbuf
- 用 `rte_eth_tx_burst()` 批量发
- 只统计 TX

它主要测的是：

- 主机 TX
- FPGA RX

[run_source_test](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c#L1720) 的主线是：

- 主机先发 `advertise`
- 主机再发 `start`
- FPGA 开始主动持续发流
- 主机循环 `rte_eth_rx_burst()` 接收
- 结束时主机发 `stop`

它主要测的是：

- FPGA TX
- 主机 RX

所以你前面看到：

- `source` 可以接近 100G
- `sink` 低一些

本质上就是这两个模式测的路径不一样。

---

## 15. 当前程序的发送路径总结

发送路径最重要的理解只有一句：

- 程序不是“调用 UDP socket 发包”
- 程序是在“自己拼完整以太网帧，然后交给网卡”

所以代码里你会看到几类函数：

- 构造 CHDR payload
- 构造 Ethernet/IP/UDP 头
- 分配 mbuf
- 把完整 frame 放进 mbuf
- 调 `rte_eth_tx_burst()`

只要抓住这个主线，就不容易迷路。

---

## 16. 当前程序的接收路径总结

接收路径也只抓主线：

- `rte_eth_rx_burst()` 拿到一批包
- 逐个解析 Ethernet/IP/UDP/CHDR
- 做统计
- 释放 mbuf

这里最值得重点观察的是：

- 为什么是 `burst` 而不是一个一个收
- 为什么包处理完一定要 `free`

---

## 17. 你现在能做的 3 个最有效练习

### 17.1 练习 1：给自己写中文注释

在 [udp_fpga_test_dpdk.c](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c) 里找到：

- 初始化入口
- 发包入口
- 收包入口

然后自己给它们各写一句中文解释。

### 17.2 练习 2：画一张流程图

手画一张最简单的流程图：

```text
mempool -> mbuf -> tx_burst -> NIC
NIC -> rx_burst -> mbuf -> parse -> free
```

这张图画出来以后，你对 DPDK 的感觉会一下子清楚很多。

### 17.3 练习 3：解释你现在测到的现象

比如你现在已经看到：

- `source` 模式接近 100G
- `sink` 模式低于 `source`

你可以尝试自己解释：

- 为什么 RX 和 TX 不一定一样快
- 为什么 burst 会影响性能
- 为什么关掉 UDP checksum 会让 TX 更快

如果你能解释这些现象，就已经不是“完全不会 DPDK”了。

---

## 18. 先学会改，再学会自己写

对零基础来说，最稳的路线不是直接从零写一个大程序，而是：

1. 先会跑
2. 再会读
3. 再会改
4. 最后再自己写

建议你按这个顺序练：

1. 先跑通现有命令
2. 改一个简单参数
   - `payload-size`
   - `rx-burst`
   - `tx-burst`
3. 再改一个小功能
   - 比如默认 IP
   - 默认端口
   - 默认是否开 checksum
4. 最后再尝试自己写一个“最小发包程序”

这样不会一下子把自己卡住。

---

## 19. 当前工程里的推荐验证命令

### 19.1 sink：主机发，FPGA 收并丢弃

功能测试：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode sink \
  --local-ip 192.168.10.10 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --count 100
```

带宽测试：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode sink \
  --local-ip 192.168.10.10 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 8000 \
  --tx-burst 128 \
  --bench
```

### 19.2 source：FPGA 发，主机收

功能测试：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode source \
  --local-ip 192.168.10.10 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 1024 \
  --count 100
```

带宽测试：

```bash
sudo ./udp_fpga_test_dpdk \
  --mode source \
  --local-ip 192.168.10.10 \
  --remote-ip 192.168.10.3 \
  --remote-port 49200 \
  --payload-size 8000 \
  --rx-burst 128 \
  --bench
```

---

## 20. 当前测试结果应该怎么理解

在你这个工程里：

- `source` 接近 100G，通常说明 FPGA TX 和主机 RX 已经很强
- `sink` 明显低于 100G，通常说明主机 TX 还没完全打满

所以：

- `source` 高，不等于 `sink` 一定也高
- RX 和 TX 很可能是不对称的

这在单队列、单核 DPDK 程序里很常见。

---

## 21. 常见问题

### 21.1 为什么不固定写 `--remote-mac`

因为当前 100G 口的 FPGA MAC 不是固定值，可能随机变化。  
所以程序默认先走 ARP 学习。

只有 FPGA 不回 ARP 时，才需要手动指定：

```bash
--remote-mac <当前 FPGA MAC>
```

### 21.2 为什么 source 会出现 `lost`

`lost` 是按序号统计出来的“主机没接住”的包，不等于 FPGA 没发。  
当 FPGA 发得很快而主机 RX 跟不上时，就会出现 `lost`。

### 21.3 为什么 sink 比 source 慢

这通常不是 FPGA 先有问题，而是：

- 主机 TX 更吃 CPU
- 每包构包、拷贝、checksum 更容易拖慢发送

### 21.4 为什么有时候 `testpmd` 启动后没有 `testpmd>` 提示符

因为少了交互参数：

```bash
-i
```

加上以后才会进入交互模式。

---

## 22. 最后给小白的一条建议

你现在最该做的，不是背 DPDK API 手册，而是：

- 一边跑现有程序
- 一边对照这份 README
- 一边看 [udp_fpga_test_dpdk.c](/home/wcc/wcc_demo/T510/t510_ai/host/udp_fpga_test_dpdk.c)

先把“收发流程”看懂，再去学更多高级主题：

- 多队列
- 多核
- RSS
- zero-copy
- extbuf
- NUMA 绑定

只要你能把：

- `EAL -> mempool -> queue -> tx_burst/rx_burst -> free`

这条主线讲清楚，你就已经真正入门 DPDK 了。
