# DFONE Host Source Layout

## 顶层目标

上位机工程现在按“客户可交付 API”和“内部实现/工具”分目录组织：

- 客户程序只需要 `public/include` 中的头文件和 `dfone_host` 库。
- 内部 GUI、CLI、工厂校准、调试分析继续使用 `internal` 中的低层能力。
- 现有构建目标名保持不变：`dfone_host`、`dfone_cli`、`dfone_gui`。

## 目录说明

- `public/include/dfone/`
  - 客户可交付头文件。
  - 当前只放基础 API：`session.hpp`。
  - 客户通过 `dfone::DfOneSession` 完成连接、配置、校准后 IQ 获取和未校准 IQ 获取。

- `internal/include/dfone/internal/`
  - 内部头文件，不建议交付给客户。
  - 包含 `DfOneHost`、TCP transport、协议结构、校准表结构、IQ/DOA 处理入口等。

- `internal/src/`
  - 内部实现代码。
  - `device/`：`DfOneHost` 和 `DfOneSession` 实现。
  - `transport/`：控制链路和数据链路封装。
  - `processing/`：IQ 解包、相位估计、DOA 等内部处理。

- `internal/programs/cli/`
  - 内部联调 CLI。
  - 可以直接使用 `dfone/internal/dfone_host.hpp`，不作为客户 API 示例。

- `internal/programs/gui/`
  - 内部 ImGui 上位机。
  - 可以调用内部工厂校准、校准表上传下载、补偿验证和绘图分析能力。

- `tools/`
  - 构建或维护辅助脚本。

## 可交付给客户的内容

建议客户包只包含：

- `public/include/dfone/session.hpp`
- 编译出的 `dfone_host` 库文件
- 必要的使用说明和示例

客户常规 API 不暴露：

- 校准表格式
- 相位差计算
- phase counts
- 工厂校准 sweep
- PlutoSDR 补偿验证
- GUI 绘图和 DOA 调试分析
- `dfone/internal/*`

## 内部使用内容

内部工具包可以包含完整源码：

- `internal/include/dfone/internal/`
- `internal/src/`
- `internal/programs/gui/`
- `internal/programs/cli/`
- `HOST_GUI_API_BOUNDARY.md`

内部 GUI 做普通 IQ 采集时，后续应尽量走 `DfOneSession` 这层基础 API；只有工厂校准、校准表维护、补偿验证和调试绘图需要调用 `DfOneHost` 等内部接口。

## CMake 边界

`dfone_host` 的 include 目录已经按边界区分：

- `PUBLIC`：`public/include`
- `PRIVATE`：`internal/include`

因此用户链接 `dfone_host` 时默认只能看到 `dfone/session.hpp`。`dfone_cli` 和 `dfone_gui` 是内部应用，会额外加入 `internal/include`。

安装规则也只安装：

- `dfone_host`
- `public/include/`

不会安装 `internal/include` 和内部应用源码。

## API 边界说明

- `HOST_GUI_API_BOUNDARY.md`
  - 记录 host 驱动/API 层和 GUI 层的职责边界。
  - 说明后续客户 API 应如何获取校准后的 IQ 数据。
