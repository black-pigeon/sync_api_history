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

## eMMC 烧录和持久化 rootfs

板上同时插 SD 并带 eMMC 时，常见枚举是：

```text
/dev/mmcblk0       eMMC user area
/dev/mmcblk0boot0  eMMC boot0 special area
/dev/mmcblk0boot1  eMMC boot1 special area
/dev/mmcblk0rpmb   eMMC RPMB special area
/dev/mmcblk1       SD card
/dev/mmcblk1p1     SD FAT boot partition
```

这里有两个容易混淆的“boot 分区”：

```text
/dev/mmcblk0boot0  eMMC 芯片内部的硬件 boot area，BootROM 常从这里取 BOOT.BIN
/dev/mmcblk0p1     eMMC user area 里的 FAT32 分区，U-Boot 从这里取 Image/uEnv/dtb/bitstream
```

当前 DFONE 推荐的稳定布局是：

```text
/dev/mmcblk0boot0  raw BOOT.BIN，可选；用于 eMMC 启动模式下 BootROM 第一阶段启动
/dev/mmcblk0p1     FAT32 BOOT，放 BOOT.BIN/Image/devicetree.dtb/uEnv.txt/dfone_system_top.bit
/dev/mmcblk0p2     ext4 rootfs，Linux 挂载为 /
```

持久化是否生效，关键不在于是否从 eMMC 启动，而在于 Linux 的 `/` 是否来自
`/dev/mmcblk0p2`。如果启动参数仍是 `root=/dev/ram0`，系统实际运行在
`uramdisk.image.gz` 解压出的内存文件系统中，重启后新建文件会丢失。

### 生成 eMMC 持久化安装包

如果希望掉电后保存系统状态，不要使用 `root=/dev/ram0` 的
`uramdisk.image.gz` 作为根文件系统。DFONE 现在支持生成持久化 eMMC 安装包：

```sh
make emmc-package BOARD=dfone
```

输出目录：

```text
build/dfone/emmc/
```

其中包含：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv-emmc.txt
rootfs.ext4
prepare-emmc-persistent-rootfs
```

其中 `uEnv-emmc.txt` 是写入 eMMC `/dev/mmcblk0p1` 后改名为 `uEnv.txt`
的持久化启动配置，关键内容是：

```text
root=/dev/mmcblk0p2 rootfstype=ext4 rw rootwait
```

之前使用过 `root=LABEL=rootfs`，但当前内核启动时可能卡在
`Waiting for root device LABEL=rootfs...`。DFONE 的 eMMC 布局固定为
`/dev/mmcblk0p2`，因此默认使用固定设备名。

不要把 `uEnv-emmc.txt` 直接覆盖 SD 卡的 `uEnv.txt`。SD 卡仍建议保留
ramdisk 启动配置，用作救援和安装环境。

### 从 SD 安装到 eMMC

把 `build/dfone/emmc/` 中的文件拷到 SD FAT 分区根目录。SD 卡根目录至少应有：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
uEnv-emmc.txt
rootfs.ext4
prepare-emmc-persistent-rootfs
```

从 SD ramdisk 启动板子，先确认设备枚举，避免写错盘：

```sh
for d in /sys/block/mmcblk*; do echo "$d: $(cat $d/device/type 2>/dev/null)"; done
lsblk -f
mount | grep mmc
```

如果确认 `/dev/mmcblk0` 是 eMMC、`/dev/mmcblk1p1` 是 SD FAT 分区，执行：

```sh
prepare-emmc-persistent-rootfs --yes --install-boot0
```

## PlutoSDR 风格固件更新包

PlutoSDR 的固件更新思路可以用于 DFONE，但不能直接照搬它写 MTD 分区的脚本。
PlutoSDR 的 `.frm` 主要是“固件 payload + md5 尾巴”，USB mass-storage 弹出时由
板端脚本校验并写入 Flash。DFONE 当前有两类启动介质：

```text
eMMC: /dev/mmcblk0boot0 + /dev/mmcblk0p1 + /dev/mmcblk0p2
QSPI: raw BOOT.BIN at 0x00000000, image.ub at 0x01000000
```

因此 DFONE 的包格式保留 PlutoSDR 的“复制/上传一个 `.frm` 后板端安装”的使用体验，
但 payload 改成带 manifest 的 tar 包，板端用 `dfone-firmware-update` 按目标介质写入。

### 生成更新包

生成 eMMC 更新包：

```bash
make BOARD=dfone dfone-emmc-frm
```

输出：

```text
build/dfone/firmware/dfone-emmc.frm
```

生成 QSPI 更新包：

```bash
make BOARD=dfone FSBL_BOOT_PROFILE=qspi BOOT_BIN_INCLUDE_BITSTREAM=y dfone-qspi-frm
```

输出：

```text
build/dfone/firmware/dfone-qspi.frm
```

QSPI 包要求使用内嵌 PL bitstream 的 QSPI 版 `BOOT.BIN`。

### 通过网络更新

板子启动后，把 `.frm` 传到板端：

```bash
scp build/dfone/firmware/dfone-emmc.frm root@<board-ip>:/tmp/
```

在板端执行：

```sh
dfone-firmware-update --file /tmp/dfone-emmc.frm --yes --reboot
```

如果只更新 QSPI：

```sh
dfone-firmware-update --file /tmp/dfone-qspi.frm --yes --mode qspi --reboot
```

### 通过 USB/U 盘更新

当前已经具备板端安装器。最简单的 USB/U 盘流程是把 `.frm` 放到可挂载介质，
然后在板端执行：

```sh
mount /dev/sda1 /mnt
dfone-firmware-update --file /mnt/dfone-emmc.frm --yes --reboot
```

要做到 PlutoSDR 那种“电脑上出现一个 USB 盘，复制 `.frm` 后弹出自动刷”的体验，
还需要再加 USB configfs mass-storage gadget：

1. 启动时创建一个 FAT 镜像，例如 `/opt/dfone-update.img`。
2. 通过 configfs 暴露 `mass_storage.0/lun.0/file`。
3. 后台 daemon 轮询 lun file 是否被 host eject 清空。
4. eject 后挂载镜像，查找 `dfone-*.frm`，调用 `dfone-firmware-update`。

这个入口层可以复用同一个 `.frm` 和 `dfone-firmware-update`，不需要再写一套刷机逻辑。

### DFU 更新

DFU 也可以做，但它更接近 bootloader 级功能，需要 U-Boot 配置 DFU alt settings，
例如把 `BOOT.BIN`、`image.ub`、eMMC 分区或 QSPI offset 暴露为 DFU target。
DFONE 当前更推荐先使用网络或 USB 文件方式，因为它在 Linux 下完成校验和写入，
失败时仍可从 SD 卡救援。等 eMMC/QSPI 更新包流程稳定后，再把 U-Boot DFU 作为
救援/工厂模式加入更稳妥。

如果当前 SD ramdisk 里还没有把脚本安装到 `/usr/sbin`，会提示
`prepare-emmc-persistent-rootfs: not found`。这时把 SD FAT 分区里的脚本复制到
`/tmp` 后运行，不要直接用 `sh /mnt/sd/prepare-emmc-persistent-rootfs ...`，否则旧版脚本会在重新挂载
`/mnt/sd` 时遇到 `Device or resource busy`：

```sh
mkdir -p /mnt/sd
mount /dev/mmcblk1p1 /mnt/sd
cp /mnt/sd/prepare-emmc-persistent-rootfs /tmp/
cd /
sh /tmp/prepare-emmc-persistent-rootfs --yes --install-boot0
```

推荐默认带 `--install-boot0`，因为当前板子 eMMC 启动模式常见是 BootROM 从
`/dev/mmcblk0boot0` 加载 `BOOT.BIN`。这个命令会执行：

```text
1. 在 /dev/mmcblk0 上创建两分区布局
2. 格式化 /dev/mmcblk0p1 为 FAT32，卷标 BOOT
3. 把 rootfs.ext4 写入 /dev/mmcblk0p2，并尽量 resize 到分区大小
4. 把 Image/devicetree.dtb/bitstream/uEnv.txt 写入 /dev/mmcblk0p1
5. 把 BOOT.BIN raw 写入 /dev/mmcblk0boot0
6. 执行 mmc bootpart enable 1 1 /dev/mmcblk0，使 eMMC 从 boot0 启动
```

如果你确认板子的 BootROM 可以直接从 eMMC user area 的 FAT 分区启动，也可以不安装
boot0：

```sh
prepare-emmc-persistent-rootfs --yes
mmc bootpart enable 7 1 /dev/mmcblk0
```

这里 `7` 表示 eMMC user area。若改成 user area 后无法启动，回到 SD 救援系统后重新执行：

```sh
prepare-emmc-persistent-rootfs --yes --skip-partition --install-boot0
```

### 启动和持久化验证

安装完成后，把启动模式拨到 eMMC 并复位。启动后执行：

```sh
cat /proc/cmdline
findmnt -no SOURCE,FSTYPE,OPTIONS /
lsblk -f
```

预期结果应包含：

```text
root=/dev/mmcblk0p2
/ 来自 /dev/mmcblk0p2
文件系统类型为 ext4
```

再做掉电/重启保存测试：

```sh
date > /etc/dfone-persistent-test.txt
sync
reboot
```

重启后确认：

```sh
cat /etc/dfone-persistent-test.txt
```

如果文件消失，优先检查：

```text
cat /proc/cmdline        是否仍是 root=/dev/ram0
findmnt /                / 是否来自 ramdisk/rootfs/tmpfs
/dev/mmcblk0p1/uEnv.txt  是否误用了 SD/ramdisk 版 uEnv.txt
```

从 SD 救援系统查看 eMMC 的 `uEnv.txt`：

```sh
mkdir -p /mnt/emmc_boot
mount /dev/mmcblk0p1 /mnt/emmc_boot
cat /mnt/emmc_boot/uEnv.txt
umount /mnt/emmc_boot
```

持久化版本应使用 `root=/dev/mmcblk0p2`，不应加载 `uramdisk.image.gz`。

### eMMC 启动时避免 SD 卡抢启动

旧版 U-Boot 默认按 `mmc 0`、`mmc 1` 顺序查找 `uEnv.txt`。在当前硬件上，
插着 SD 卡时 `mmc 0` 常是 SD，`mmc 1` 是 eMMC；如果 SD 卡上保留了 ramdisk 版
`uEnv.txt`，就会从 eMMC 的 `BOOT.BIN` 启动后，又加载 SD 上的
`root=/dev/ram0` 配置。

本工程已把 U-Boot 默认启动命令改为：

```text
modeboot=emmcboot 时优先扫描 mmc 1 再扫描 mmc 0
其他启动模式下仍优先扫描 mmc 0
```

因此从 SD 启动时不受影响：启动模式为 `sdboot`，U-Boot 仍优先读取 SD 卡
`mmc 0:1` 上的普通 `uEnv.txt`。`root=/dev/mmcblk0p2` 只写在 eMMC 持久化安装包的
`uEnv-emmc.txt` 中，不会覆盖 SD 卡救援启动配置。

这个修复在重新构建并重新烧写 eMMC `BOOT.BIN` 后生效：

```sh
make emmc-package BOARD=dfone
```

把新的 `build/dfone/emmc/` 文件复制到 SD FAT 分区后，从 SD 救援系统执行：

```sh
cd /
mkdir -p /mnt/sd
mount /dev/mmcblk1p1 /mnt/sd 2>/dev/null || true
cp /mnt/sd/prepare-emmc-persistent-rootfs /tmp/
sh /tmp/prepare-emmc-persistent-rootfs --yes --skip-partition --install-boot0
```

如果暂时不能重烧 `BOOT.BIN`，临时规避方法是拔掉 SD 卡，或者把 SD 卡上的
ramdisk 版 `uEnv.txt` 改名：

```sh
mount /dev/mmcblk1p1 /mnt/sd 2>/dev/null || true
mv /mnt/sd/uEnv.txt /mnt/sd/uEnv-sd-ramdisk.txt
sync
```

### 只烧 eMMC ramdisk 启动文件

如果只是想让板子从 eMMC 启动，但不需要持久化 rootfs，可以使用旧的
`prepare-emmc-boot` 流程。它会把普通 SD/ramdisk 启动文件放到
`/dev/mmcblk0p1`：

```sh
prepare-emmc-boot --yes --install-boot0
```

这种方式的根文件系统仍然是：

```text
root=/dev/ram0
uramdisk.image.gz
```

因此它不保存运行期修改。需要保存校准表、日志、配置时，不要使用这个流程，
应使用上一节的 `prepare-emmc-persistent-rootfs`。

### 手动安装持久化 rootfs

如果安装脚本不可用，可以手动执行。以下命令会重分区并清空 eMMC，执行前必须确认
`/dev/mmcblk0` 是 eMMC：

```sh
fdisk /dev/mmcblk0
```

在 `fdisk` 中输入：

```text
o
n
p
1

+256M
t
c
n
p
2


w
```

格式化并写入：

```sh
mkfs.vfat -F 32 -n BOOT /dev/mmcblk0p1

mkdir -p /mnt/sd /mnt/emmc_boot
mount /dev/mmcblk1p1 /mnt/sd

dd if=/mnt/sd/rootfs.ext4 of=/dev/mmcblk0p2 bs=4M conv=fsync
sync
if command -v e2fsck >/dev/null 2>&1 && command -v resize2fs >/dev/null 2>&1; then
  e2fsck -f -y /dev/mmcblk0p2
  resize2fs /dev/mmcblk0p2
  e2fsck -f -y /dev/mmcblk0p2
fi

mount /dev/mmcblk0p1 /mnt/emmc_boot
cp -av /mnt/sd/BOOT.BIN \
  /mnt/sd/Image \
  /mnt/sd/devicetree.dtb \
  /mnt/sd/dfone_system_top.bit \
  /mnt/emmc_boot/
cp -av /mnt/sd/uEnv-emmc.txt /mnt/emmc_boot/uEnv.txt
```

如果需要从 `mmcblk0boot0` 启动：

```sh
echo 0 > /sys/block/mmcblk0boot0/force_ro
dd if=/mnt/sd/BOOT.BIN of=/dev/mmcblk0boot0 bs=512 conv=fsync
sync
echo 1 > /sys/block/mmcblk0boot0/force_ro
mmc bootpart enable 1 1 /dev/mmcblk0
```

最后同步并卸载：

```sh
sync
umount /mnt/emmc_boot
umount /mnt/sd
```

### 故障检查

如果仍不能启动，先确认失败阶段：

```text
1. 串口完全没有 FSBL/U-Boot 输出：BootROM 没有找到或无法加载 eMMC boot image。
2. 有 FSBL 输出但没有 U-Boot：BOOT.BIN 内容或 FSBL 配置不对。
3. 进入 U-Boot 但 Linux 没启动：U-Boot 没读到 /dev/mmcblk0p1 上的 FAT 文件。
4. Linux 能启动但文件不保存：根文件系统仍是 root=/dev/ram0 或未挂载 /dev/mmcblk0p2。
```

从 SD 启动进入 U-Boot 后，可以检查 U-Boot 是否能读 eMMC user area：

```sh
mmc list
mmc dev 0
mmc info
fatls mmc 0:1
fatload mmc 0:1 0x10000000 uEnv.txt
```

从 Linux 检查 eMMC 硬件启动分区：

```sh
mmc extcsd read /dev/mmcblk0 | grep PARTITION_CONFIG
```

常见设置：

```text
BOOT_PARTITION_ENABLE=1  使用 /dev/mmcblk0boot0
BOOT_PARTITION_ENABLE=2  使用 /dev/mmcblk0boot1
BOOT_PARTITION_ENABLE=7  使用 eMMC user area
```

切回 boot0：

```sh
mmc bootpart enable 1 1 /dev/mmcblk0
```

切到 user area：

```sh
mmc bootpart enable 7 1 /dev/mmcblk0
```

如果缺少工具：

```text
mkfs.vfat/mkdosfs 缺失：需要 dosfstools
mmc 缺失：需要 mmc-utils；只有安装 boot0 或切换 eMMC 启动分区时需要
e2fsck/resize2fs 缺失：rootfs 仍可写入，但不会自动扩展到完整分区
```

详细设计和回退说明见：

```text
board/dfone/EMMC_PERSISTENT_ROOTFS_PLAN.md
```
