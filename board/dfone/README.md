# DFONE 镜像生成、烧录和更新

本文档只保留 DFONE 当前可用的启动介质流程：

- SD 卡：救援/安装启动，ramdisk rootfs。
- QSPI Flash：`BOOT.BIN + image.ub` raw Flash 镜像。
- eMMC：持久化 ext4 rootfs。
- `.frm` 更新包：板端 Linux 下更新 eMMC 或 QSPI。

## 启动模式

假设拨码开关 1、2、3 中的 `H` 表示高电平，`L` 表示低电平：

| 模式 | 1 | 2 | 3 |
| --- | --- | --- | --- |
| SD | H | L | H |
| eMMC | H | H | L |
| QSPI | L | L | H |

## 常用构建命令

```bash
make BOARD=dfone sd
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y qspi
make BOARD=dfone emmc-package
make BOARD=dfone dfone-emmc-frm
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y dfone-qspi-frm
```

主要输出目录：

```text
build/dfone/sd/
build/dfone/qspi/
build/dfone/emmc/
build/dfone/firmware/
```

## SD 卡启动包

SD 卡用于 ramdisk 启动，也建议作为救援和 eMMC/QSPI 烧录入口。当前工程生成的是
SD FAT 分区启动文件包，不是可直接 `dd` 到整卡的 raw 镜像。

### 生成 SD 启动文件

```bash
make BOARD=dfone sd
```

输出目录：

```text
build/dfone/sd/
```

需要放到 SD FAT 分区根目录的文件：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv.txt
uramdisk.image.gz
```

`uEnv.txt` 是 ramdisk 启动配置，根文件系统为：

```text
root=/dev/ram0
```

ramdisk 启动不会保存运行期修改，适合救援、安装和工厂烧录。

### 写入 SD 卡

在主机上把 SD 卡第一个分区格式化为 FAT32，然后复制文件：

```bash
sudo mkfs.vfat -F 32 -n DFONE_BOOT /dev/sdX1
sudo mount /dev/sdX1 /mnt
sudo cp -av build/dfone/sd/* /mnt/
sync
sudo umount /mnt
```

把 `/dev/sdX1` 替换为实际 SD 分区。写盘前用 `lsblk -f` 确认设备，避免写错盘。

## QSPI Flash 镜像

QSPI 启动镜像由两部分组成：

```text
0x00000000  BOOT.BIN
0x01000000  image.ub
```

`BOOT.BIN` 必须是 QSPI 版，建议内嵌 PL bitstream。不要把 `build/dfone/sd/BOOT.BIN`
当作 QSPI 版烧入。

### 生成 QSPI 镜像

```bash
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y qspi
```

输出：

```text
build/dfone/qspi/BOOT.BIN         QSPI 版 BOOT.BIN，内嵌 PL bitstream
build/dfone/qspi/image.ub         Linux FIT 镜像
build/dfone/qspi/flash_dfone.bin  64 MiB 完整 raw QSPI 镜像
build/dfone/qspi/layout.txt       QSPI 布局说明
```

如果刚构建过 SD/eMMC 镜像，怀疑复用了旧 `BOOT.BIN`，先清理 BOOT 相关产物再构建：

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

### 通过 U-Boot 分区烧录

把下面两个文件复制到 SD FAT 分区根目录：

```text
build/dfone/qspi/BOOT.BIN
build/dfone/qspi/image.ub
```

从 SD 启动进入 U-Boot，确认 SD 设备号：

```sh
mmc list
mmc dev 0
fatls mmc 0:1
mmc dev 1
fatls mmc 1:1
```

假设 SD 是 `mmc 0:1`，烧录：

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

如果 SD 不是 `mmc 0:1`，把命令里的 `mmc 0:1` 改成实际能 `fatls` 到文件的设备号。

### 通过 U-Boot 烧完整 raw 镜像

把 `build/dfone/qspi/flash_dfone.bin` 复制到 SD FAT 分区根目录，然后在 U-Boot 中执行：

```sh
mmc dev 0
fatload mmc 0:1 0x10000000 flash_dfone.bin
sf probe 0 0 0
sf erase 0x0 0x4000000
sf write 0x10000000 0x0 ${filesize}
```

这种方式覆盖 QSPI 前 64 MiB，适合首次完整烧录。只更新 `BOOT.BIN` 或 `image.ub`
时优先使用分区烧录。

### QSPI 启动验证

烧录完成后拨到 QSPI 模式并复位。正常启动链路：

```text
BootROM -> QSPI FSBL -> PL bitstream -> U-Boot -> QSPI image.ub -> Linux
```

如果不能启动，从 SD 回到 U-Boot 检查：

```sh
sf probe 0 0 0
sf read 0x10000000 0x0 0x100
md.b 0x10000000 0x40
sf read 0x10000000 0x1000000 0x100
md.b 0x10000000 0x40
printenv bootcmd
```

## eMMC 持久化镜像

eMMC 推荐布局：

```text
/dev/mmcblk0boot0  raw BOOT.BIN，可选，用于 BootROM 第一阶段启动
/dev/mmcblk0p1     FAT32 BOOT，放 BOOT.BIN/Image/devicetree.dtb/uEnv.txt/dfone_system_top.bit
/dev/mmcblk0p2     ext4 rootfs，Linux 挂载为 /
/dev/mmcblk0p3     ext4 DATA，Linux 挂载为 /data
```

持久化是否生效，关键看 Linux 的 `/` 是否来自 `/dev/mmcblk0p2`。如果仍是
`root=/dev/ram0`，系统运行在内存 ramdisk 中，重启后修改会丢失。

板级校准表不放在 rootfs 里持久保存，而是放在 data 分区：

```text
/data/dfone/calibration/
```

启动时 `S03dfone-data` 会把 `/dev/mmcblk0p3` 挂载到 `/data`，再把
`/data/dfone/calibration` bind mount 到原路径：

```text
/etc/dfone/calibration
```

所以下位机程序和上位机仍然使用 `/etc/dfone/calibration/dfone_calibration_table.txt`，
但后续固件更新重写 rootfs 时不会覆盖每块板自己的校准表。

### 生成 eMMC 安装包

```bash
make BOARD=dfone emmc-package
```

输出目录：

```text
build/dfone/emmc/
```

内容：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv-emmc.txt
rootfs.ext4
prepare-emmc-persistent-rootfs
```

`uEnv-emmc.txt` 会被安装脚本写入 eMMC FAT 分区并改名为 `uEnv.txt`。它使用：

```text
root=/dev/mmcblk0p2 rootfstype=ext4 rw rootwait
```

不要把 `uEnv-emmc.txt` 覆盖到 SD 卡的 `uEnv.txt`；SD 卡应保留 ramdisk 救援启动配置。

### 从 SD 安装到 eMMC

把 `build/dfone/emmc/` 中的文件复制到 SD FAT 分区根目录。然后从 SD ramdisk 启动板子。

先确认设备枚举：

```sh
for d in /sys/block/mmcblk*; do echo "$d: $(cat $d/device/type 2>/dev/null)"; done
lsblk -f
mount | grep mmc
```

常见枚举：

```text
/dev/mmcblk0       eMMC user area
/dev/mmcblk0boot0  eMMC boot0
/dev/mmcblk0boot1  eMMC boot1
/dev/mmcblk1       SD card
/dev/mmcblk1p1     SD FAT partition
```

确认 `/dev/mmcblk0` 是 eMMC、`/dev/mmcblk1p1` 是 SD FAT 分区后执行：

```sh
prepare-emmc-persistent-rootfs --yes --install-boot0
```

如果 SD ramdisk 中还没有安装这个脚本，可以从 SD FAT 分区复制到 `/tmp` 后运行：

```sh
mkdir -p /mnt/sd
mount /dev/mmcblk1p1 /mnt/sd
cp /mnt/sd/prepare-emmc-persistent-rootfs /tmp/
cd /
sh /tmp/prepare-emmc-persistent-rootfs --yes --install-boot0
```

该命令会：

```text
1. 重建 /dev/mmcblk0 分区表
2. 格式化 /dev/mmcblk0p1 为 FAT32，卷标 BOOT
3. 创建 /dev/mmcblk0p2 为 rootfs 分区，默认大小 1024M
4. 创建 /dev/mmcblk0p3 为 DATA 分区，使用 eMMC 剩余空间并格式化为 ext4
5. 如果旧系统已有校准表，迁移到 /dev/mmcblk0p3 的 /dfone/calibration
6. 把 rootfs.ext4 写入 /dev/mmcblk0p2
7. 把 Image/devicetree.dtb/bitstream/uEnv.txt 写入 /dev/mmcblk0p1
8. 把 BOOT.BIN raw 写入 /dev/mmcblk0boot0
9. 执行 mmc bootpart enable 1 1 /dev/mmcblk0，使 eMMC 从 boot0 启动
```

如果 eMMC 已经分好区，只想更新内容：

```sh
prepare-emmc-persistent-rootfs --yes --skip-partition --install-boot0
```

### eMMC 启动验证

安装完成后拨到 eMMC 模式并复位。启动后检查：

```sh
cat /proc/cmdline
findmnt -no SOURCE,FSTYPE,OPTIONS /
findmnt -no SOURCE,FSTYPE,OPTIONS /data
findmnt -no SOURCE,FSTYPE,OPTIONS /etc/dfone/calibration
lsblk -f
```

预期：

```text
root=/dev/mmcblk0p2
/ 挂载自 /dev/mmcblk0p2
/data 挂载自 /dev/mmcblk0p3，FSTYPE 为 ext4
/etc/dfone/calibration bind 到 /data/dfone/calibration
```

持久化测试：

```sh
date > /etc/dfone-persistent-test.txt
sync
reboot
cat /etc/dfone-persistent-test.txt
```

校准表 DATA 分区测试：

```sh
echo "dfone-calibration-preserve-test" > /etc/dfone/calibration/preserve-test.txt
sync
reboot
cat /data/dfone/calibration/preserve-test.txt
cat /etc/dfone/calibration/preserve-test.txt
```

如果文件消失，优先检查：

```sh
cat /proc/cmdline
findmnt /
findmnt /data
findmnt /etc/dfone/calibration
mkdir -p /mnt/emmc_boot
mount /dev/mmcblk0p1 /mnt/emmc_boot
cat /mnt/emmc_boot/uEnv.txt
umount /mnt/emmc_boot
```

eMMC 持久化版本不应使用 `root=/dev/ram0`，也不应加载 `uramdisk.image.gz`。
校准表应位于 `/data/dfone/calibration`，`/etc/dfone/calibration` 应是 bind mount。

### eMMC 启动时插着 SD 卡

当前 U-Boot 配置已经处理启动模式优先级：

```text
modeboot=emmcboot 时优先扫描 mmc 1 再扫描 mmc 0
其他启动模式下仍优先扫描 mmc 0
```

如果使用旧 `BOOT.BIN`，插着 SD 卡时可能会误加载 SD 上的 ramdisk `uEnv.txt`。
解决方法是重新生成并重新安装 eMMC 包，或临时拔掉 SD 卡。

## 后续固件更新包

DFONE 的 `.frm` 是带 manifest 和校验的 tar payload，可在板端 Linux 下用
`dfone-firmware-update` 安装。它不是直接照搬 PlutoSDR 的 MTD 更新脚本，但保留了
“传一个 `.frm` 到板端再安装”的使用方式。

### 生成 eMMC 更新包

如果改过 Buildroot defconfig、rootfs overlay 或 `dfone-firmware-update`，先清掉旧
rootfs/frm，避免继续打入旧脚本或旧 ext4 大小：

```bash
rm -f buildroot-xilinx/output/dfone/images/rootfs.ext2 \
  buildroot-xilinx/output/dfone/images/rootfs.ext4 \
  buildroot-xilinx/output/dfone/images/rootfs.cpio \
  buildroot-xilinx/output/dfone/images/rootfs.cpio.gz \
  buildroot-xilinx/output/dfone/images/rootfs.tar \
  build/dfone/emmc/rootfs.ext4 \
  build/dfone/firmware/dfone-emmc.frm
```

生成 eMMC 安装包和 `.frm`：

```bash
make BOARD=dfone emmc-package
make BOARD=dfone dfone-emmc-frm
```

输出：

```text
build/dfone/firmware/dfone-emmc.frm
```

包内包含：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv-emmc.txt
rootfs.ext4
```

### 生成 QSPI 更新包

QSPI 更新包依赖 QSPI 版 `BOOT.BIN` 和 `image.ub`。如果刚构建过 SD/eMMC 镜像，
建议先清理 QSPI 输出：

```bash
rm -f build/dfone/qspi/BOOT.BIN \
  build/dfone/qspi/image.ub \
  build/dfone/qspi/flash_dfone.bin \
  build/dfone/firmware/dfone-qspi.frm
```

生成 QSPI raw 镜像和 `.frm`：

```bash
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y qspi
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y dfone-qspi-frm
```

输出：

```text
build/dfone/firmware/dfone-qspi.frm
```

包内包含：

```text
BOOT.BIN
image.ub
```

QSPI 更新包必须使用 QSPI 版 `BOOT.BIN`。

### 通过网络更新

eMMC 更新包里的 `rootfs.ext4` 逻辑大小通常比 `.frm` 大很多；例如当前 rootfs
实际内容只有十几 MB，但 Buildroot 会生成固定大小的 ext4 镜像。更新脚本会把
`rootfs.ext4` 从 `.frm` 中流式解压并直接写入 eMMC，不需要额外 1 GiB 临时空间。
更新只会写 `/dev/mmcblk0p1` 和 `/dev/mmcblk0p2`，不会格式化或覆盖
`/dev/mmcblk0p3`，因此 `/data/dfone/calibration` 中的每板校准表会保留。
系统启动后会自动尝试把 rootfs 扩展到 `/dev/mmcblk0p2` 分区大小；DATA 分区不受影响。

当前新版更新脚本默认要求存在 `/dev/mmcblk0p3`。如果旧板仍是两分区 eMMC 布局，
先从 SD 救援系统重新执行一次 `prepare-emmc-persistent-rootfs --yes --install-boot0`
完成三分区迁移；迁移脚本会尽量把旧 `/etc/dfone/calibration` 或旧
`/data/dfone/calibration` 搬到新的 DATA 分区。

两分区旧布局不能只靠 `.frm` 网络更新自动变成三分区，因为在线重写当前 eMMC
分区表风险太高。第一次迁移到 DATA 分区必须从 SD/ramdisk 救援系统执行安装脚本。

无 SD 卡现场更新时，推荐把压缩后的 `.frm` 放到 tmpfs，再运行更新。tmpfs 只需要
容纳 `.frm` 本身和少量临时小文件：

```sh
mkdir -p /mnt/update
mount -t tmpfs -o size=128M tmpfs /mnt/update
```

把更新包传到板端：

```bash
scp build/dfone/firmware/dfone-emmc.frm root@<board-ip>:/mnt/update/
```

如果当前板端系统里的 `dfone-firmware-update` 还是旧版，先把仓库里的新版脚本也传过去，
并直接从 `/mnt/update` 运行：

```bash
scp board/dfone/buildroot/rootfs-overlay/usr/sbin/dfone-firmware-update root@<board-ip>:/mnt/update/
```

```sh
chmod +x /mnt/update/dfone-firmware-update
```

板端安装 eMMC 包：

```sh
DFONE_UPDATE_TMPDIR=/mnt/update \
  /mnt/update/dfone-firmware-update --file /mnt/update/dfone-emmc.frm --yes --reboot
```

如果不想更新 eMMC boot0：

```sh
DFONE_UPDATE_TMPDIR=/mnt/update \
  /mnt/update/dfone-firmware-update --file /mnt/update/dfone-emmc.frm --yes --no-boot0 --reboot
```

从正在运行的 eMMC rootfs 更新自身时必须带 `--reboot`。脚本会在写 rootfs 前尝试
把 `/` 重新挂成只读，然后写入 `/dev/mmcblk0p2` 并立即重启。如果只更新 QSPI：

```sh
scp build/dfone/firmware/dfone-qspi.frm root@<board-ip>:/mnt/update/
DFONE_UPDATE_TMPDIR=/mnt/update \
  /mnt/update/dfone-firmware-update --file /mnt/update/dfone-qspi.frm --yes --mode qspi --reboot
```

### 更新过程常见问题

如果出现下面错误，说明板端正在运行旧版 `dfone-firmware-update`：

```text
tar: invalid option -- 'z'
```

旧脚本使用了 `tar -xzf`，但当前 BusyBox tar 不支持 `-z`。解决方法是把仓库里的
新版脚本传到板端并直接运行 `/mnt/update/dfone-firmware-update`。重新生成 eMMC
镜像后，新 rootfs 里也会包含新版脚本。

如果出现下面错误：

```text
tar: write error: No space left on device
```

通常不是 eMMC 容量不够，而是旧脚本把完整 `rootfs.ext4` 解压到了 `/tmp`。新版脚本
会把 `rootfs.ext4` 从 `.frm` 中流式解压并直接写入 `/dev/mmcblk0p2`，因此只需要
临时目录能放下压缩后的 `.frm` 和少量小文件。推荐现场更新时使用：

```sh
mkdir -p /mnt/update
mount -t tmpfs -o size=128M tmpfs /mnt/update
df -h /mnt/update
```

如果后续 `.frm` 大于 128 MiB，把 `size=128M` 调大到能容纳 `.frm` 的大小。

如果命令看起来停住，先看最后一行输出。若已经打印：

```text
Writing rootfs.ext4 to /dev/mmcblk0p2...
```

此时是在解压并写入 eMMC rootfs 分区，串口上可能暂时没有更多输出，等待写入完成即可。
不要在这个阶段断电。默认不会对 `rootfs.ext4` 做额外整包 SHA256 预校验；如果需要
完整流式校验，可手动加：

```sh
DFONE_VERIFY_ROOTFS_STREAM=1 DFONE_UPDATE_TMPDIR=/mnt/update \
  /mnt/update/dfone-firmware-update --file /mnt/update/dfone-emmc.frm --yes --reboot
```

这个模式会更慢，因为会先完整读一遍 `rootfs.ext4`。

### 通过 U 盘更新

```sh
mkdir -p /mnt/usb
mount /dev/sda1 /mnt/usb
dfone-firmware-update --file /mnt/usb/dfone-emmc.frm --yes --reboot
```

QSPI 包同理：

```sh
dfone-firmware-update --file /mnt/usb/dfone-qspi.frm --yes --mode qspi --reboot
```

## 故障定位速查

启动失败时先按阶段判断：

```text
1. 串口完全没有 FSBL/U-Boot 输出：
   BootROM 没有找到启动镜像，检查启动模式、BOOT.BIN 写入位置和 boot0 设置。

2. 有 FSBL 输出但没有 U-Boot：
   检查 BOOT.BIN 内容、FSBL_BOOT_PROFILE、PMUFW/ATF/U-Boot 打包是否正确。

3. 进入 U-Boot 但 Linux 不启动：
   检查 U-Boot 是否读到 FAT 分区或 QSPI image.ub。

4. Linux 能启动但文件不保存：
   检查是否仍是 root=/dev/ram0，确认 / 是否挂载自 /dev/mmcblk0p2。
```

常用检查命令：

```sh
cat /proc/cmdline
findmnt -no SOURCE,FSTYPE,OPTIONS /
lsblk -f
mmc extcsd read /dev/mmcblk0 | grep PARTITION_CONFIG
```

eMMC boot 分区常见设置：

```text
BOOT_PARTITION_ENABLE=1  使用 /dev/mmcblk0boot0
BOOT_PARTITION_ENABLE=2  使用 /dev/mmcblk0boot1
BOOT_PARTITION_ENABLE=7  使用 eMMC user area
```

切回 boot0：

```sh
mmc bootpart enable 1 1 /dev/mmcblk0
```

缺少工具时：

```text
mkfs.vfat/mkdosfs 缺失：需要 dosfstools
mmc 缺失：需要 mmc-utils
flash_erase 缺失：QSPI Linux 更新需要 mtd-utils
e2fsck/resize2fs 缺失：rootfs 可写入，但不会自动扩展到完整分区
```

eMMC 持久化 rootfs 的背景设计和历史计划见：

```text
board/dfone/EMMC_PERSISTENT_ROOTFS_PLAN.md
```
