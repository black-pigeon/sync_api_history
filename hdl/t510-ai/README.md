# T510-AI Hardware Export

这里放 `T510-AI` 构建镜像所需的硬件导出物。

默认文件名必须和 [board.mk](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/board.mk) 一致：

- `x440_100g_full_system_top.xsa`
- `x440_100g_full_system_top.bit`

如果你手上的导出文件名不同，有两种做法：

1. 直接改名放到这个目录
2. 修改 [board.mk](/home/wcc/vm_box/xilinx_image_builder/board/t510-ai/board.mk) 里的 `HW_FILE` 和 `HW_BIT`

这两个文件是第一次完整构建 `T510-AI` 时的必要输入。没有它们，FSBL、设备树和 `BOOT.BIN` 都无法正确生成。
