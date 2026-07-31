# M300 单镜像 Flash 烧录与回读校验

M300 当前不再使用 Golden/Update MultiBoot 布局。Flash 中只保留一份启动
镜像，固定从地址 `0x00000000` 加载。当前烧录文件为：

```text
hdl/m300/vivado/project/m300_golden/m300_golden.runs/impl_1/system_top.bin
```

`m300_golden` 工程仍沿用原工程名，但其
`xdc/multiboot_golden.xdc` 已移除 `NEXT_CONFIG_ADDR` 和
`NEXT_CONFIG_REBOOT`，因此地址 0 的镜像配置成功后直接运行，不再跳转到
`0x00A00000`。

> 单镜像没有 Golden fallback。擦除或编程期间掉电会破坏唯一启动镜像，
> 只能通过 JTAG/Vivado Hardware Manager 恢复。

## Flash 和访问方式

M300 使用 32 MiB Macronix `MX25L25645GZ2I-08G`。

- FPGA 上电配置使用 `SPIx4`；BIT 的
  `BITSTREAM.CONFIG.SPI_BUSWIDTH=4` 必须与制作配置镜像时的接口一致。
- FPGA 运行后的在线控制器继续使用 HXL 验证过的 `03h/02h/D8h` 命令和
  三字节地址。
- 因此在线擦除、编程和回读被限制在低 16 MiB，即
  `0x00000000`–`0x00FFFFFF`。
- 配置阶段使用 SPIx4 与运行阶段使用单线读写命令并不冲突。

| 信号 | XC7A200T 管脚 | 作用 |
| --- | --- | --- |
| `flash_cs_n` | `T19` | FCS_B |
| `flash_miso` | `R22` | DQ1 |
| `flash_mosi` | `P22` | DQ0 |
| CCLK | 专用配置管脚 | 由 `STARTUPE2` 驱动 |

## 重新生成单镜像工程

只重建 `m300_golden` 单镜像工程：

```bash
hdl/m300/scripts/recreate_m300_single_image_project.sh
```

重建后执行综合、实现并生成 BIT/BIN：

```bash
hdl/m300/scripts/build_m300_single_image.sh
```

在线回读功能修改了 FPGA RTL，因此必须重新实现 `m300_golden` 并生成新的
`system_top.bit`/`system_top.bin`；旧 bitstream 不包含回读寄存器和 C2H
回读通路。

这两个入口不会创建或构建 `m300_update`。如果使用 Vivado Hardware Manager
制作或烧录配置文件，接口选择 `SPIx4`。
当前在线更新工具直接使用 Vivado implementation run 生成的
`system_top.bin`，不需要再合并 Golden/Update MCS。

## 在线擦写和回读通路

进入 `flash_update_mode` 后：

```text
/dev/xdma0_h2c_0  控制寄存器
/dev/xdma0_h2c_1  原始 BIN 编程数据
/dev/xdma0_c2h_1  Flash 原始数据回读包
```

写入数据不带 M300 header。工具把输入文件以 `0xFF` 补齐到 4 KiB，RTL
按 256 byte page program，并在每完成 4 KiB 后与主机握手。

回读固定使用 Flash `03h` 普通读取命令。RTL 每个 C2H 包包含：

- 16-byte M300 header；magic `0x5503`，SID `0xF1`。
- header 的 timestamp 字段保存该包第一个 payload byte 的 Flash 地址。
- 最多 4096 byte 原始 Flash payload。

上位机检查 magic、SID、包序号、包长和 Flash 地址，保存回读文件后，再与
输入 BIN 做逐字节比较。只回读输入文件的原始长度，不把传输用的
`0xFF` padding 写入回读文件。上位机将连续读取拆成最多 4 KiB 的 SPI
事务，每段收完并确认 `READ_DONE` 后再启动下一段，确保整个事务能够装入
FPGA 的 8 KiB 回读 FIFO，避免主机 C2H 短暂停顿造成 overflow。

## 控制寄存器

所有访问使用现有 `CMD_WRITE_REG`/`CMD_READ_REG` 协议。

| 地址 | 名称 | 说明 |
| ---: | --- | --- |
| `0x00010088` | `MULTIBOOT_ADDR` | ICAPE2 重载地址；当前只使用 0 |
| `0x00010090` | `MULTIBOOT_CTRL` | 写 `0x4D424F54` (`MBOT`) 重载 |
| `0x000100A0` | `FLASH_MODE` | 写 `0x46555044` (`FUPD`) 进入更新模式，写 0 退出 |
| `0x000100A8` | `FLASH_ERASE_ADDR` | 64 KiB 擦除起始地址 |
| `0x000100B0` | `FLASH_ERASE_COUNT` | 连续擦除块数 |
| `0x000100B8` | `FLASH_PROGRAM_ADDR` | 页编程起始地址 |
| `0x000100C0` | `FLASH_COMMAND` | `ERAS`/`PROG`/`STOP`/`ACK4`/`READ` |
| `0x000100C8` | `FLASH_STATUS` | bit0 mode，bit1 busy，bit2 erase done，bit3 4K done，bit4 read done，bit5 read overflow |
| `0x000100D0` | `FLASH_FIFO_LEVEL` | 编程缓存字节数 |
| `0x000100D8` | `FLASH_READ_ADDR` | 回读起始地址 |
| `0x000100E0` | `FLASH_READ_BYTES` | 回读原始字节数 |

命令常量：

```text
ERAS = 0x45524153
PROG = 0x50524F47
STOP = 0x53544F50
ACK4 = 0x41434B34
READ = 0x52454144
```

## 上位机烧录命令

在仓库根目录执行：

```bash
host_app/e200/MICROPHASE_IQ_TAXI/build/src/example/m300_flash_update \
  --bin hdl/m300/vivado/project/m300_golden/m300_golden.runs/impl_1/system_top.bin \
  --base /dev/xdma0
```

默认回读文件为：

```text
system_top.bin.readback.bin
```

可以使用 `--readback PATH` 指定保存位置。程序要求输入 `PROGRAM` 后才会
擦除地址 0，依次显示 Erasing、Programming、Reading、Verifying 进度。
逐字节校验通过后，程序才退出 Flash 模式并通过 ICAPE2 重新加载地址 0；
此时 PCIe 会暂时断开。调试时可加 `--no-reboot`，自动化调用可加 `--yes`。

如果 Flash 已经写完，只需要重新回读和校验，不要再次擦除：

```bash
host_app/e200/MICROPHASE_IQ_TAXI/build/src/example/m300_flash_update \
  --verify-only \
  --bin hdl/m300/vivado/project/m300_golden/m300_golden.runs/impl_1/system_top.bin \
  --base /dev/xdma0
```

`--verify-only` 不擦除、不写入，也不会重启 FPGA。

## RTL 仿真

```bash
hdl/m300/tb/run_flash_update_tb.sh
```

测试覆盖 AXI 编程 FIFO、擦写状态机、4 KiB 握手、三字节 SPI 地址顺序，
以及跨 4 KiB 包、末包非 16-byte 对齐和背压条件下的 C2H 回读数据。
