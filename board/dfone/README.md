# DFONE

这是 DFONE 的板级镜像说明。当前工程支持 SD、QSPI 和 eMMC 启动准备。

## 构建

常用构建命令：

```bash
make BOARD=dfone sd
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y qspi
```

## DFONE板子上的启动模式
假设开关标有为1，2，3的为高电平。那么启动模式对应：
| | 1 | 2 | 3 |
|----|----|----|----|
|SD | H| L | H |
|EMMC|H | H | L |
|QSPI|L | L | H |

常用输出：

```text
build/dfone/sd/
build/dfone/qspi/
```

## SD 启动文件

SD FAT 分区需要放这些文件：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv.txt
uramdisk.image.gz
```

这些文件由 `make BOARD=dfone sd` 生成到 `build/dfone/sd/`。

## QSPI 烧录

QSPI 启动使用这条命令生成：

```bash
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y qspi
```

如果刚构建过 SD/eMMC 镜像，建议先清掉 BOOT 相关中间产物，避免复用不带
PL bitstream 的 SD/eMMC 版 `BOOT.BIN`：

```bash
rm -f build/dfone/.stamps/sdk-uart1 \
  build/dfone/sdk/fsbl/Release/fsbl.elf \
  build/dfone/sdk/pmufw/Release/pmufw.elf \
  build/dfone/boot.bif \
  build/dfone/BOOT.BIN \
  build/dfone/qspi/BOOT.BIN \
  build/dfone/qspi/image.ub \
  build/dfone/qspi/flash_dfone.bin

make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y qspi
```

生成物：

```text
build/dfone/qspi/BOOT.BIN         QSPI 版启动镜像，内嵌 PL bitstream
build/dfone/qspi/image.ub         Linux FIT 镜像
build/dfone/qspi/flash_dfone.bin  64 MiB 完整 QSPI raw 镜像
build/dfone/qspi/layout.txt       QSPI 分区布局说明
```

当前 QSPI 布局：

```text
0x00000000  BOOT.BIN
0x01000000  image.ub
```

注意不要把 `build/dfone/sd/BOOT.BIN` 当作 QSPI 版 `BOOT.BIN` 烧进去。
SD/eMMC 版 `BOOT.BIN` 默认不内嵌 PL bitstream；QSPI 版
`build/dfone/qspi/BOOT.BIN` 才是给 QSPI 启动使用的。

### 方法 1：分开烧 BOOT.BIN 和 image.ub

先把这两个文件放到 SD FAT 分区：

```text
build/dfone/qspi/BOOT.BIN
build/dfone/qspi/image.ub
```

从 SD 启动进入 U-Boot 命令行，然后执行：

```sh
mmc dev 0
fatload mmc 0:1 0x10000000 BOOT.BIN
sf probe 0 0 0
sf erase 0x0 0x1000000
sf write 0x10000000 0x0 ${filesize}

fatload mmc 0:1 0x10000000 image.ub
sf erase 0x1000000 0x2000000
sf write 0x10000000 0x1000000 ${filesize}
```

如果 SD 在 U-Boot 中不是 `mmc 0`，先用下面命令确认：

```sh
mmc list
mmc dev 0
fatls mmc 0:1
mmc dev 1
fatls mmc 1:1
```

然后把上面的 `mmc 0:1` 改成实际能看到文件的设备号。

### 方法 2：烧完整 flash_dfone.bin

先把完整 raw 镜像放到 SD FAT 分区：

```text
build/dfone/qspi/flash_dfone.bin
```

从 SD 启动进入 U-Boot 命令行，然后执行：

```sh
mmc dev 0
fatload mmc 0:1 0x10000000 flash_dfone.bin
sf probe 0 0 0
sf erase 0x0 0x4000000
sf write 0x10000000 0x0 ${filesize}
```

这种方式会覆盖 QSPI 前 64 MiB 内容。适合第一次完整烧录；如果只更新
`BOOT.BIN` 或 `image.ub`，优先使用方法 1。

烧录完成后，把启动模式拨到 QSPI，复位启动。正常链路是：

```text
BootROM -> QSPI FSBL -> PL bitstream -> U-Boot -> QSPI image.ub -> Linux
```

如果 QSPI 启动失败，先从 SD 回到 U-Boot 检查：

```sh
sf probe 0 0 0
sf read 0x10000000 0x0 0x100
md.b 0x10000000 0x40
sf read 0x10000000 0x1000000 0x100
md.b 0x10000000 0x40
printenv bootcmd
```

## eMMC 启动准备

板上同时插 SD 并带 eMMC 时，常见枚举是：

```text
/dev/mmcblk0       eMMC user area
/dev/mmcblk0boot0  eMMC boot0 special area
/dev/mmcblk0boot1  eMMC boot1 special area
/dev/mmcblk0rpmb   eMMC RPMB special area
/dev/mmcblk1       SD card
/dev/mmcblk1p1     SD FAT boot partition
```

当前推荐先使用 eMMC user area，也就是 `/dev/mmcblk0p1`，不要写
`/dev/mmcblk0boot0`、`/dev/mmcblk0boot1` 或 `/dev/mmcblk0rpmb`。

先确认设备类型：

```sh
for d in /sys/block/mmcblk*; do echo "$d: $(cat $d/device/type 2>/dev/null)"; done
mount | grep mmc
```

### 新镜像中的自动脚本

本工程已在 DFONE rootfs 中加入：

```text
/usr/sbin/prepare-emmc-boot
```

并在 Buildroot 配置中加入 `dosfstools`，因此重新构建并启动新 rootfs 后，可以直接执行：

```sh
prepare-emmc-boot --yes
```

脚本默认执行这些动作：

```text
1. 在 /dev/mmcblk0 上创建一个 FAT32 分区 /dev/mmcblk0p1
2. 格式化 /dev/mmcblk0p1 为 FAT32，卷标 BOOT
3. 从 /dev/mmcblk1p1 拷贝 SD 启动文件到 /dev/mmcblk0p1
```

如果已经手动创建并格式化好了 `/dev/mmcblk0p1`，只想拷贝文件：

```sh
prepare-emmc-boot --yes --skip-format
```

脚本会自动查找 `mkfs.vfat`、`mkfs.fat` 或 `mkdosfs`。当前 Buildroot 的
`dosfstools` 通常安装的是 `/sbin/mkdosfs`。

### eMMC FAT 分区有文件但不能启动

如果从 SD Linux 中能看到：

```sh
mount /dev/mmcblk0p1 /mnt
ls /mnt
```

并且 `/mnt` 里已经有：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv.txt
uramdisk.image.gz
```

这只能说明 Linux/U-Boot 能读 eMMC user area 的 FAT 分区，不能证明 BootROM
会从这个 FAT 分区加载 `BOOT.BIN`。在 eMMC 启动模式下，BootROM 常见做法是
从 eMMC boot partition 启动，也就是 `/dev/mmcblk0boot0` 或
`/dev/mmcblk0boot1`。

本工程的 `prepare-emmc-boot` 支持显式把 SD 版 `BOOT.BIN` 写入 eMMC boot0：

```sh
prepare-emmc-boot --yes --skip-format --install-boot0
```

如果要重新创建 eMMC FAT 分区、拷贝文件，并同时安装 boot0：

```sh
prepare-emmc-boot --yes --install-boot0
```

`--install-boot0` 会执行这些额外动作：

```text
1. 将 /dev/mmcblk0boot0 临时设为可写
2. 把 SD FAT 分区里的 BOOT.BIN raw 写入 /dev/mmcblk0boot0
3. 通过 mmc-utils 执行 mmc bootpart enable 1 1 /dev/mmcblk0
```

这里必须使用 SD/eMMC 版 `BOOT.BIN`，也就是 `build/dfone/sd/BOOT.BIN`。
不要把 QSPI 版 `build/dfone/qspi/BOOT.BIN` 写入 eMMC boot0，因为 QSPI 版内嵌
PL bitstream，尺寸通常更大，也不是 eMMC boot0 的推荐镜像。

如果要手动执行同样的动作：

```sh
mkdir -p /mnt/sd
mount /dev/mmcblk1p1 /mnt/sd

echo 0 > /sys/block/mmcblk0boot0/force_ro
dd if=/mnt/sd/BOOT.BIN of=/dev/mmcblk0boot0 bs=512 conv=fsync
sync
echo 1 > /sys/block/mmcblk0boot0/force_ro

mmc bootpart enable 1 1 /dev/mmcblk0
umount /mnt/sd
```

完成后把启动模式拨到 eMMC 并复位。

如果仍不能启动，需要先确认失败发生在哪一阶段：

```text
1. 串口完全没有 FSBL/U-Boot 输出：BootROM 没有找到或无法加载 eMMC boot image。
2. 有 FSBL 输出但没有 U-Boot：BOOT.BIN 内容或 FSBL 配置不对。
3. 进入 U-Boot 但 Linux 没启动：U-Boot 没读到 /dev/mmcblk0p1 上的 FAT 文件。
```

从 SD 启动进入 U-Boot 后，可以检查 U-Boot 是否能读 eMMC user area：

```sh
mmc list
mmc dev 0
mmc info
fatls mmc 0:1
fatload mmc 0:1 0x10000000 uEnv.txt
```

### 当前旧镜像缺少 FAT 格式化工具

如果板上的旧 rootfs 提示：

```text
mkfs.vfat: not found
```

有两种处理方式：

1. 先确认系统里是否有 `mkdosfs`：`command -v mkdosfs`。如果有，可以使用新版 `prepare-emmc-boot`，或手动用 `mkdosfs -F 32 -n BOOT /dev/mmcblk0p1`。
2. 重新构建 DFONE 镜像并更新 SD 卡，新 rootfs 会包含 `dosfstools` 和 `prepare-emmc-boot`。
3. 在主机 Linux 上先把 eMMC 准备成 FAT32 分区，再回到板子上只拷贝文件。

主机或救援系统中手动准备 eMMC 的命令如下，执行前必须确认 `/dev/mmcblk0`
确实是 eMMC：

```sh
fdisk /dev/mmcblk0
```

在 `fdisk` 里输入：

```text
o
n
p
1


t
c
w
```

然后格式化并拷贝：

```sh
mkfs.vfat -F 32 -n BOOT /dev/mmcblk0p1
# 如果系统只有 mkdosfs，则用：
# mkdosfs -F 32 -n BOOT /dev/mmcblk0p1

mkdir -p /mnt/sd /mnt/emmc
mount /dev/mmcblk1p1 /mnt/sd
mount /dev/mmcblk0p1 /mnt/emmc

cp -av /mnt/sd/BOOT.BIN \
  /mnt/sd/Image \
  /mnt/sd/devicetree.dtb \
  /mnt/sd/dfone_system_top.bit \
  /mnt/sd/uEnv.txt \
  /mnt/sd/uramdisk.image.gz \
  /mnt/emmc/

sync
umount /mnt/emmc
umount /mnt/sd
```

完成后把启动模式拨到 eMMC，复位启动。

如果 U-Boot 停在命令行，先检查：

```sh
mmc list
mmc dev 0
fatls mmc 0:1
mmc dev 1
fatls mmc 1:1
printenv bootcmd
printenv boot_mmc
```
