# M300 Golden/Update 双工程与在线 Flash 更新

M300 固定维护两个 Vivado 工程，二者使用同一套 RTL，但永久绑定不同的
MultiBoot 约束，构建时不再通过环境变量切换同一个工程的镜像角色。

| 工程 | 固定约束 | 用途 |
| --- | --- | --- |
| `m300_golden` | `xdc/multiboot_golden.xdc` | 地址 0 的恢复镜像，启动后跳转 Update |
| `m300_update` | `xdc/multiboot_update.xdc` | `0x00A00000` 的业务/在线更新镜像 |

当前布局按 32 MiB 配置 Flash 设计。烧写前必须从 M300 原理图和 Flash
丝印确认器件容量、`B7h` 四字节地址模式以及下述管脚。

| 信号 | XC7A200T 管脚 | 作用 |
| --- | --- | --- |
| `flash_cs_n` | `T19` | FCS_B |
| `flash_miso` | `R22` | DQ1 |
| `flash_mosi` | `P22` | DQ0 |
| CCLK | 专用配置管脚 | 由 `STARTUPE2` 驱动 |

## Flash 布局

| 镜像 | 偏移 | 说明 |
| --- | ---: | --- |
| Golden | `0x00000000` | 恢复和一级启动镜像 |
| Update | `0x00A00000` | 可在线升级的正常运行镜像 |

Golden 约束含 `NEXT_CONFIG_ADDR=0x00A00000`；Update 约束不含该属性。
两个镜像均打开配置失败回退。软件更新完成后向 ICAPE2 请求地址 0，FPGA
先重新加载 Golden，再由 Golden 尝试新写入的 Update；Update 无效时回退
到 Golden。

## 创建与构建工程

创建两个独立工程：

```bash
hdl/m300/scripts/recreate_m300_multiboot_projects.sh
```

生成路径：

```text
hdl/m300/vivado/project/m300_golden/m300_golden.xpr
hdl/m300/vivado/project/m300_update/m300_update.xpr
```

构建两个 bitstream 并合并 BIN/MCS：

```bash
hdl/m300/scripts/build_m300_multiboot_projects.sh
```

默认输出到 `hdl/m300/artifacts/m300/`。脚本直接从 Vivado 实际选中的
implementation run 导出 bitstream，不依赖 `impl_1`/`impl_2` 的固定名字。

如果两个工程已经生成 bitstream，可直接执行：

```bash
hdl/m300/scripts/create_m300_multiboot_image.sh
```

脚本默认读取两个工程 `impl_1/system_top.bit`，生成：

| 文件 | 用途 |
| --- | --- |
| `artifacts/m300/m300_multiboot.mcs` | Vivado Hardware Manager 首次烧录整片 Flash |
| `artifacts/m300/m300_multiboot.bin` | Golden+Update 合并二进制，不用于在线更新 |
| `artifacts/m300/m300_update.bin` | 上位机在线更新文件，写入地址 `0x00A00000` |

也可以显式传入 bitstream 和输出名称：

```bash
hdl/m300/scripts/create_m300_multiboot_image.sh \
  path/to/golden.bit path/to/update.bit path/to/output/m300_multiboot
```

Vivado 2019.1 的 `write_cfgmem -size` 参数在这里按 MiB 使用。默认值为
`32 MiB`，可通过 `M300_CFGMEM_SIZE_MB` 修改。

## 顶层在线更新通路

`system_top.v` 已把 XDMA `h2c_1` 接入 `flash_download`：

```text
flash_update_mode=0: h2c_1 -> 原 IQ/DDR TX 通路
flash_update_mode=1: h2c_1 -> 128-bit Flash FIFO -> 页编程控制器
```

更新数据是原始固件字节，不带 IQ packet header。模块按 `tkeep` 将 128-bit
AXI beat 转换为字节流，每次积累 256 byte 后执行 page program，每完成
4 KiB 等待一次主机 `ACK4`。每次擦写前用 `B7h` 进入四字节地址模式，完成
后用 `E9h` 恢复三字节模式，避免影响随后的 Golden/Update 配置读取。

## 控制寄存器

所有访问使用现有 `CMD_WRITE_REG`/`CMD_READ_REG` 协议。

| 地址 | 名称 | 说明 |
| ---: | --- | --- |
| `0x00010088` | `MULTIBOOT_ADDR` | 256-byte 对齐的 WBSTAR 字节地址 |
| `0x00010090` | `MULTIBOOT_CTRL` | 写 `0x4D424F54` (`MBOT`) 重启 |
| `0x00010098` | `MULTIBOOT_STATUS` | bit0 ICAP busy，bit1 pending |
| `0x000100A0` | `FLASH_MODE` | 写 `0x46555044` (`FUPD`) 进入更新模式，写其他值退出 |
| `0x000100A8` | `FLASH_ERASE_ADDR` | 64 KiB 擦除起始地址 |
| `0x000100B0` | `FLASH_ERASE_COUNT` | 连续擦除块数 |
| `0x000100B8` | `FLASH_PROGRAM_ADDR` | 页编程起始地址 |
| `0x000100C0` | `FLASH_COMMAND` | `ERAS`/`PROG`/`STOP`/`ACK4` |
| `0x000100C8` | `FLASH_STATUS` | bit0 mode，bit1 busy，bit2 erase done，bit3 4K done |
| `0x000100D0` | `FLASH_FIFO_LEVEL` | 当前缓存字节数 |

命令常量：

```text
ERAS = 0x45524153
PROG = 0x50524F47
STOP = 0x53544F50
ACK4 = 0x41434B34
```

推荐更新顺序：

1. 写 `FUPD` 打开更新模式。
2. 配置擦除地址/块数，发 `ERAS`，轮询 `erase done`。
3. 配置程序地址，发 `PROG`，通过 `/dev/xdma*_h2c_1` 发送原始 BIN。
4. 每看到 `4K done` 发一次 `ACK4`；最后发 `STOP` 并等待 busy 清零。
5. 退出更新模式，调用 `multiboot(0)`。

上位机必须把 `m300_update.bin` 的文件偏移 0 写到 Flash
`0x00A00000`，不能发送 `m300_multiboot.bin`。控制命令走
`/dev/xdma0_h2c_0`，原始 BIN 数据走 `/dev/xdma0_h2c_1`。推荐一次发送
不超过 4096 byte；每发送满 4096 byte 后轮询 `FLASH_STATUS.4K_DONE`，再发
`ACK4`，然后发送下一块。

擦除块数按 BIN 文件长度向上取整：

```text
erase_blocks = (update_bin_size + 65535) / 65536
```

发送完最后一块后，先等待 `FLASH_FIFO_LEVEL == 0`，再发 `STOP`；`STOP`
会等待正在进行的最后一次 page program 完成。随后轮询
`FLASH_STATUS.BUSY == 0`，关闭更新模式并调用 `multiboot(0)`。不要直接调用
`multiboot(0x00A00000)`：先加载地址 0 的 Golden，才能保留 Update 配置失败
时的回退路径。

硬件寄存器拒绝 `0x00A00000` 以下的擦写地址，以保护 Golden。当前硬件未
实现 CRC/readback 校验，且发送的 BIN 必须由软件以 `0xFF` 补齐到 256 byte
边界；量产升级程序应在重启前补充镜像长度以及软件侧哈希/签名校验。

## RTL 仿真

```bash
hdl/m300/tb/run_flash_update_tb.sh
```

该脚本检查 AXI 字节顺序/FIFO 边界、擦写状态机、4 KiB 握手、四字节 SPI
地址顺序，并对完整 `flash_download` 层次做编译展开。
