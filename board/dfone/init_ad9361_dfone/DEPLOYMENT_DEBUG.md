# init_ad9361 部署与调试替换说明

本文档说明 DFONE 下位机程序 `init_ad9361` 在 rootfs 中的安装位置、开机启动方式，以及调试阶段如何停止、替换和重新启动程序。

## 1. 默认安装位置

`init_ad9361` 不是在 Buildroot 打包 rootfs 时从源码重新编译，而是以预编译二进制的形式安装到目标系统。

主机侧预编译二进制位置：

```text
board/dfone/prebuilt/init_ad9361/init_ad9361
```

目标板 rootfs 中的安装位置：

```text
/usr/sbin/init_ad9361
```

目标板启动脚本：

```text
/etc/init.d/S46init-ad9361
```

运行时相关文件：

```text
/var/run/init_ad9361.pid
/var/log/init_ad9361.log
```

Buildroot 安装规则位于：

```text
buildroot-external/package/dfone-init-ad9361/dfone-init-ad9361.mk
```

其中会把 `board/dfone/prebuilt/init_ad9361/init_ad9361` 安装为目标 rootfs 里的 `/usr/sbin/init_ad9361`，并安装 SysV init 启动脚本 `/etc/init.d/S46init-ad9361`。

## 2. 板端停止、启动和查看状态

在目标板 Linux 中可以使用启动脚本控制程序：

```sh
/etc/init.d/S46init-ad9361 status
/etc/init.d/S46init-ad9361 stop
/etc/init.d/S46init-ad9361 start
/etc/init.d/S46init-ad9361 restart
```

查看运行日志：

```sh
tail -f /var/log/init_ad9361.log
```

如果需要确认进程是否存在：

```sh
pidof init_ad9361
cat /var/run/init_ad9361.pid
```

## 3. 调试阶段直接替换 eMMC 上的二进制

调试阶段如果只是验证新的 `init_ad9361`，不需要每次都重新生成完整固件。可以先把新的二进制拷贝到板端 `/tmp`，再替换 `/usr/sbin/init_ad9361`。

主机侧拷贝到板端：

```sh
scp board/dfone/prebuilt/init_ad9361/init_ad9361 root@<板子IP>:/tmp/init_ad9361
```

板端替换流程：

```sh
/etc/init.d/S46init-ad9361 stop
mount -o remount,rw / 2>/dev/null || true

cp /usr/sbin/init_ad9361 /usr/sbin/init_ad9361.bak
cp /tmp/init_ad9361 /usr/sbin/init_ad9361
chmod 755 /usr/sbin/init_ad9361
sync

/etc/init.d/S46init-ad9361 start
tail -f /var/log/init_ad9361.log
```

如果新程序启动失败，可以恢复旧版本：

```sh
/etc/init.d/S46init-ad9361 stop
cp /usr/sbin/init_ad9361.bak /usr/sbin/init_ad9361
chmod 755 /usr/sbin/init_ad9361
sync
/etc/init.d/S46init-ad9361 start
```

## 4. 从源码重新生成预编译二进制

主机侧可以使用脚本交叉编译下位机程序：

```sh
board/dfone/scripts/build_init_ad9361_binary.sh
```

该脚本默认使用 Buildroot 生成的交叉编译工具链：

```text
buildroot-xilinx/output/dfone/host/share/buildroot/toolchainfile.cmake
```

源码目录：

```text
board/dfone/init_ad9361_dfone
```

默认构建目录：

```text
board/dfone/init_ad9361_dfone/build-mpsoc
```

脚本执行成功后，会更新：

```text
board/dfone/prebuilt/init_ad9361/init_ad9361
board/dfone/prebuilt/init_ad9361/MANIFEST.txt
```

可以检查二进制格式：

```sh
file board/dfone/prebuilt/init_ad9361/init_ad9361
```

正常应为 AArch64 ELF：

```text
ELF 64-bit LSB pie executable, ARM aarch64
```

## 5. 把新二进制打入 rootfs 和固件包

当板端调试确认新程序稳定后，先更新主机侧预编译二进制：

```sh
board/dfone/scripts/build_init_ad9361_binary.sh
```

然后重新构建 rootfs 或固件包。常用命令：

```sh
make BOARD=dfone dfone-emmc-frm
make BOARD=dfone sd dfone-qspi-frm
```

重新生成后的固件包位于：

```text
build/dfone/firmware/dfone-emmc.frm
build/dfone/firmware/dfone-qspi.frm
```

也可以检查目标 rootfs 中的程序是否已经被更新：

```sh
file buildroot-xilinx/output/dfone/target/usr/sbin/init_ad9361
ls -lh buildroot-xilinx/output/dfone/target/usr/sbin/init_ad9361
```

## 6. 注意事项

- 替换 `/usr/sbin/init_ad9361` 前必须先停止服务，否则旧进程仍然在运行。
- 替换后必须执行 `chmod 755 /usr/sbin/init_ad9361`，避免因为权限错误导致开机无法启动。
- eMMC 持久化 rootfs 启动时，直接替换 `/usr/sbin/init_ad9361` 会掉电保存。
- 如果当前系统从 ramdisk rootfs 启动，手动替换只对本次启动有效，掉电后会丢失。
- 正式交付客户前，应通过 `board/dfone/prebuilt/init_ad9361/init_ad9361` 更新预编译二进制，再重新生成 `.frm` 固件包。
