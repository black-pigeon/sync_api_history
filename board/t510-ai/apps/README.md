# T510-AI Internal Apps

这个目录是 `T510-AI` 的内部板级小工具源码目录，不是面向第一次拿板用户的主入口。

新用户先看：
[board/t510-ai/README.md](../README.md)

## 当前状态

镜像里当前只交付一个相关工具：

- `set_eth_params_direct`

它的作用是把 `eth1` 的 IP 地址和 UDP 端口写到 FPGA UOE 寄存器，并支持监控接口 IP 变化后自动同步。

## 交付约定

- 面向客户的镜像里只包含 `set_eth_params_direct` 的预编译二进制
- 不向客户暴露这个工具的源码构建链
- 板上由 `nixge-uoe-sync` 自动调用它，通常不需要用户手工运行

## 与系统的关系

默认参数由板级 rootfs 逻辑管理：

- `eth1` 默认 IP：`192.168.10.3/24`
- 默认 UOE 端口：`49200`
- 配置保存在 `/boot/network/eth1.conf`

板上可以用这些命令查看状态：

```bash
show-network-config eth1
nixge-uoe-sync status
tail -f /var/log/nixge-uoe-sync.log
```

## 源码说明

- `set_eth_params_direct.c`: 直接通过 `/dev/mem` 访问寄存器的版本
- `set_eth_params.c`: 旧的 UIO 版本，当前镜像不再使用
- `test_direct_mmap.c`: 内部调试工具

如果你只是维护镜像交付，通常不需要改这个目录；更常见的是改：

- [post-build.sh](../buildroot/post-build.sh)
- [system-user.dtsi](../linux/system-user.dtsi)
