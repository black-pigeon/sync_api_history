# DFONE eMMC 持久化 Rootfs 开发计划

## 目标

当前 DFONE 镜像从 `uramdisk.image.gz` 启动，Linux rootfs 解压到 RAM：

```text
root=/dev/ram0 rw
```

这种方式掉电后会丢失运行期修改。目标是改成 eMMC 上的 ext4 rootfs：

```text
BOOT.BIN / Image / devicetree.dtb / bitstream / uEnv.txt  从 eMMC BOOT/FAT 分区加载
rootfs                                                    从 eMMC ext4 分区挂载
```

完成后 `/etc`、`/home`、校准表、日志、应用配置等文件可以跨掉电保存。

## 推荐启动布局

优先使用 eMMC user area，不把完整文件系统放进 eMMC boot0/boot1。

```text
/dev/mmcblk0boot0  raw BOOT.BIN，可选，用于 eMMC boot mode 下 BootROM 启动
/dev/mmcblk0p1     FAT32，卷标 BOOT，放 U-Boot 后续加载文件
/dev/mmcblk0p2     ext4，卷标 rootfs，作为 Linux 根文件系统
```

分区建议：

```text
p1: 256 MiB FAT32
p2: 剩余空间 ext4
```

启动链路：

```text
BootROM -> FSBL/PMUFW/ATF/U-Boot -> Image + devicetree.dtb -> /dev/mmcblk0p2 ext4 rootfs
```

## 阶段 1：保留 ramdisk 救援启动，新增 ext4 rootfs 产物

先不要删除现有 `uramdisk.image.gz`，它可以继续作为救援系统。新增 ext4 rootfs 输出即可。

修改 `board/dfone/buildroot/defconfig`，增加：

```text
BR2_TARGET_ROOTFS_EXT2=y
BR2_TARGET_ROOTFS_EXT2_4=y
BR2_TARGET_ROOTFS_EXT2_LABEL="rootfs"
BR2_TARGET_ROOTFS_EXT2_SIZE="1024M"
```

保留现有：

```text
BR2_TARGET_ROOTFS_CPIO=y
BR2_TARGET_ROOTFS_CPIO_GZIP=y
```

构建：

```sh
make rootfs BOARD=dfone
```

预期产物：

```text
buildroot-xilinx/output/dfone/images/rootfs.cpio.gz
buildroot-xilinx/output/dfone/images/rootfs.ext4
```

如果 `rootfs.ext4` 空间不够，把 `BR2_TARGET_ROOTFS_EXT2_SIZE` 提高到 `2048M`。

## 阶段 2：准备 eMMC 持久化启动文件

当前 `build/dfone/sd/` 仍然用于 ramdisk 启动。持久化 rootfs 需要一份新的 `uEnv.txt`。

建议新增一个 eMMC ext4 启动用 `uEnv.txt`：

```text
bootargs=console=ttyPS0,115200 earlycon=cdns,mmio,0xff000000 root=/dev/mmcblk0p2 rootfstype=ext4 rw rootwait clk_ignore_unused
kernel_image=Image
devicetree_image=devicetree.dtb
bitstream_image=dfone_system_top.bit
kernel_load_address=0x02000000
devicetree_load_address=0x10000000
bitstream_load_address=0x30000000
uenvcmd=echo Booting DFONE persistent eMMC rootfs; if fatload mmc ${boot_mmc}:1 ${bitstream_load_address} ${bitstream_image}; then fpga loadb 0 ${bitstream_load_address} ${filesize}; fi; fatload mmc ${boot_mmc}:1 ${kernel_load_address} ${kernel_image}; fatload mmc ${boot_mmc}:1 ${devicetree_load_address} ${devicetree_image}; booti ${kernel_load_address} - ${devicetree_load_address}
```

关键点：

- `root=/dev/mmcblk0p2` 指向固定 eMMC ext4 rootfs 分区。
- `booti` 第二个参数是 `-`，表示不使用 ramdisk。
- `rootwait` 必须保留，否则 eMMC 分区枚举慢时可能找不到 rootfs。

早期计划使用过 label：

```text
root=LABEL=rootfs
```

但当前内核可能卡在 `Waiting for root device LABEL=rootfs...`，所以 DFONE 默认改用
固定设备名。当前硬件上 Linux 下 eMMC 稳定枚举为 `/dev/mmcblk0`。

U-Boot 启动扫描也需要匹配启动模式：

```text
modeboot=emmcboot 时优先扫描 mmc 1 再扫描 mmc 0
其他启动模式下仍优先扫描 mmc 0
```

当前板子上 U-Boot 的 `mmc 0` 通常是 SD，`mmc 1` 通常是 eMMC。这样可以避免
eMMC 启动时插着 SD 卡却误加载 SD 上的 ramdisk 版 `uEnv.txt`；从 SD 启动时仍然
优先加载 SD 卡自己的 `uEnv.txt`。

## 阶段 3：烧录 eMMC

推荐从 SD ramdisk 系统启动后烧录 eMMC。先确认设备枚举：

```sh
for d in /sys/block/mmcblk*; do echo "$d: $(cat $d/device/type 2>/dev/null)"; done
lsblk
mount | grep mmc
```

通常：

```text
/dev/mmcblk0  eMMC
/dev/mmcblk1  SD
```

### 3.1 分区

危险操作，执行前必须确认 `/dev/mmcblk0` 是 eMMC。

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

### 3.2 格式化

```sh
mkfs.vfat -F 32 -n BOOT /dev/mmcblk0p1
mkfs.ext4 -F -L rootfs /dev/mmcblk0p2
```

如果当前 ramdisk 缺少 `mkfs.ext4`，可以先在主机 Linux 或救援系统中完成格式化；后续计划再把 `e2fsprogs` 加入 Buildroot。

### 3.3 写入 rootfs

把主机生成的 `rootfs.ext4` 放到 SD 卡 FAT 分区，或通过网络传到板子，例如放在 `/mnt/sd/rootfs.ext4`。

```sh
mkdir -p /mnt/sd
mount /dev/mmcblk1p1 /mnt/sd

dd if=/mnt/sd/rootfs.ext4 of=/dev/mmcblk0p2 bs=4M conv=fsync
e2fsck -f /dev/mmcblk0p2
resize2fs /dev/mmcblk0p2
sync
```

### 3.4 写入 FAT BOOT 分区

```sh
mkdir -p /mnt/emmc_boot
mount /dev/mmcblk0p1 /mnt/emmc_boot

cp -av /mnt/sd/BOOT.BIN /mnt/emmc_boot/
cp -av /mnt/sd/Image /mnt/emmc_boot/
cp -av /mnt/sd/devicetree.dtb /mnt/emmc_boot/
cp -av /mnt/sd/dfone_system_top.bit /mnt/emmc_boot/
cp -av /mnt/sd/uEnv.txt /mnt/emmc_boot/

sync
umount /mnt/emmc_boot
umount /mnt/sd
```

这里的 `uEnv.txt` 必须是 ext4 rootfs 版本，不再加载 `uramdisk.image.gz`。

### 3.5 可选：安装 BOOT.BIN 到 eMMC boot0

如果板子的 eMMC 启动模式要求 BootROM 从 boot0 加载，需要写入 boot0：

```sh
mount /dev/mmcblk1p1 /mnt/sd

echo 0 > /sys/block/mmcblk0boot0/force_ro
dd if=/mnt/sd/BOOT.BIN of=/dev/mmcblk0boot0 bs=512 conv=fsync
sync
echo 1 > /sys/block/mmcblk0boot0/force_ro

mmc bootpart enable 1 1 /dev/mmcblk0
umount /mnt/sd
```

注意：boot0 只放 `BOOT.BIN`，rootfs 仍然在 `/dev/mmcblk0p2`。

## 阶段 4：首次启动验证

切到 eMMC 启动模式后启动，串口观察：

```sh
cat /proc/cmdline
findmnt /
lsblk -f
df -h /
```

预期：

```text
root=/dev/mmcblk0p2
/ 挂载自 /dev/mmcblk0p2
FSTYPE=ext4
```

持久化验证：

```sh
echo persistent-test-$(date) > /etc/dfone-persistent-test
sync
reboot
cat /etc/dfone-persistent-test
```

如果重启后文件仍在，说明掉电不丢失链路已经成立。

## 阶段 5：自动化构建和烧录工具

当前已固化进仓库。

已新增或修改：

```text
board/dfone/buildroot/defconfig
  输出 rootfs.ext4

Makefile
  增加 ROOTFS_EXT4 变量
  增加 rootfs-ext4 target
  增加 emmc-package target，把 BOOT.BIN/Image/DTB/bit/uEnv.ext4/rootfs.ext4 放到 build/dfone/emmc/

board/dfone/boot/uEnv-emmc-ext4.txt
  持久化 rootfs 启动参数

board/dfone/buildroot/rootfs-overlay/usr/sbin/prepare-emmc-persistent-rootfs
  在板上自动分区、格式化、写 BOOT 分区、写 rootfs.ext4、可选写 boot0
```

建议最终产物：

```text
build/dfone/emmc/BOOT.BIN
build/dfone/emmc/Image
build/dfone/emmc/devicetree.dtb
build/dfone/emmc/dfone_system_top.bit
build/dfone/emmc/uEnv-emmc.txt
build/dfone/emmc/rootfs.ext4
build/dfone/emmc/prepare-emmc-persistent-rootfs
```

实际构建命令：

```sh
make emmc-package BOARD=dfone
```

生成目录：

```text
build/dfone/emmc/
```

把 `build/dfone/emmc/` 中的文件拷到 SD FAT 分区后，板上从 SD ramdisk 启动。
安装包中的 `uEnv-emmc.txt` 只用于写入 eMMC BOOT 分区，不能覆盖 SD 卡用于
ramdisk 启动的 `uEnv.txt`。
新 rootfs 已内置安装脚本，执行：

```sh
prepare-emmc-persistent-rootfs --yes
```

如果 eMMC boot mode 需要从 boot0 启动，则执行：

```sh
prepare-emmc-persistent-rootfs --yes --install-boot0
```

## 阶段 5：校准表保存到 eMMC 持久化系统

当前 eMMC 持久化 rootfs 已经可以掉电保存文件，下一步可以把 DFONE 校准表纳入
板端持久化数据管理。目标是让设备在正常工作模式下优先使用 eMMC rootfs 中保存的
校准表；上位机仍然可以生成、验证、更新这张表。

建议固定板端校准表目录：

```text
/etc/dfone/calibration/
```

建议文件命名：

```text
/etc/dfone/calibration/dfone_calibration_table.txt          当前正式使用表
/etc/dfone/calibration/backup/                              自动备份旧正式表
```

### 目标行为

1. 工厂校准模式：上位机生成完整频段工厂校准表，按 `TX Cal Source`
   分别保存为左侧工厂校准结果路径下的 ZC 或 Tone 本地文件。
2. 补偿验证模式：以上位机选择的本地校准表文件为源表，结合 PlutoSDR
   外部源测到的残差，生成本地 refined 表。
3. 正常工作模式：板端启动后加载 eMMC 上的正式表
   `/etc/dfone/calibration/dfone_calibration_table.txt`，在采样率/RX LO 变化时
   由下位机查表并应用 `switch_phase_delta[7]`。
4. 表更新采用临时文件加原子替换，避免掉电时写坏当前正式表。
5. 每次覆盖正式表前保留一份带时间戳的备份。

### 待完成开发清单

- [x] 在 Buildroot overlay 中创建默认目录 `/etc/dfone/calibration/`。
- [x] 在 rootfs 中放一个占位说明文件，避免空目录在打包时丢失。
- [x] 明确板端默认正式表路径：
  `/etc/dfone/calibration/dfone_calibration_table.txt`。
- [x] 在上位机 GUI 中增加“板端校准表路径”字段，默认使用上述路径。
- [x] 在 `init_ad9361_dfone/dfone_cal_table_service.c` 中增加校准表 TCP 服务线程，避免使用 `scp/ssh` 传输校准表。
- [x] 增加“从板端下载校准表”功能，把 eMMC 正式表拉到上位机选择的本地表文件。
- [x] 增加“上传为板端正式表”功能，把上位机选择的本地表文件通过 TCP 写入 eMMC，写入前自动备份旧表。
- [x] 板端写表流程使用 `*.tmp` 写入、`sync`、再原子替换到正式路径。
- [x] 更新 GUI，去掉 host 端 Load/Save Applied Table 和右侧 Calibration Result Table，明确本地表文件只用于上传/下载和补偿验证。
- [x] 更新 GUI，板端 eMMC 只保留一张 active 校准表；工厂表/refined 表只作为本地文件来源。
- [x] 板端 TCP 服务随 `init_ad9361_dfone` 一起构建，不再新增独立 daemon。
- [x] 板端启动和正式表上传后自动加载 eMMC 正式表。
- [x] 板端在启动、正式表上传、采样率/RX LO 更新时按表应用 `switch_phase_delta[7]`。
- [x] 上位机 normal IQ、continuous IQ、DOA 捕获不再下发本地表相位，避免覆盖板端结果。
- [ ] 增加校准表版本头检查，拒绝空表、格式错误表、频点不匹配表。
- [x] 在 README 中补充用户操作流程：工厂校准、补偿验证、上传正式表、掉电验证。
- [ ] 实机验证：上传正式表后断电重启，确认文件仍在 eMMC 且 Normal Sync Capture 可直接使用。

### 推荐实现顺序

1. 先只做目录和手工流程：在 eMMC 系统中手动创建目录，手动复制校准表，验证掉电保存。
2. 再在 `init_ad9361_dfone` 中加入板端 TCP 服务线程和上位机 GUI 的路径、上传、下载按钮。
3. 再确认 `init_ad9361_dfone` 的启动流程覆盖该服务线程。
4. 最后把正常工作模式的默认表路径切到 eMMC 正式表。

手工验证命令示例：

```sh
mkdir -p /etc/dfone/calibration/backup
cp /mnt/sd/dfone_calibration_table.txt /etc/dfone/calibration/dfone_calibration_table.txt
sync
ls -l /etc/dfone/calibration/
reboot
ls -l /etc/dfone/calibration/
```

如果这一步通过，说明校准表保存到 eMMC 的底层条件已经满足，后续主要是把上位机和
板端程序流程自动化。

## Ubuntu 路线

Ubuntu 不建议作为第一阶段直接切换。更稳的路线是：

1. 先完成 Buildroot ext4 持久化启动。
2. 确认 U-Boot、Kernel、DTB、FPGA、eMMC 分区和 rootfs 挂载都稳定。
3. 再把 `/dev/mmcblk0p2` 的内容替换成 Ubuntu ARM64 rootfs。

Ubuntu 仍然复用本工程的：

```text
BOOT.BIN
Image
devicetree.dtb
dfone_system_top.bit
```

需要额外处理：

- `/lib/modules/$(uname -r)` 要和当前内核匹配。
- `/etc/fstab` 要挂载 `LABEL=rootfs / ext4 defaults 0 1`。
- 串口登录服务要启用 `ttyPS0`。
- 网络配置、SSH、用户密码需要预先设置。
- 板端应用和库依赖需要安装到 Ubuntu rootfs。

## 风险和回退

主要风险：

- 写错 `/dev/mmcblk*` 设备会破坏 SD 或 eMMC 数据。
- 突然断电仍可能丢最后几秒未落盘的数据。
- ext4 rootfs 如果频繁写日志，长期会增加 eMMC 写放大。
- U-Boot 如果没有执行 `uenvcmd`，可能仍然走旧的 ramdisk 路径。

回退方案：

- 保留 SD ramdisk 启动卡。
- 保留 `uramdisk.image.gz` 启动产物。
- eMMC 启动失败时，从 SD 启动后重新挂载和修复 `/dev/mmcblk0p1`、`/dev/mmcblk0p2`。

常用修复命令：

```sh
e2fsck -f /dev/mmcblk0p2
mount /dev/mmcblk0p1 /mnt
cat /mnt/uEnv.txt
```
