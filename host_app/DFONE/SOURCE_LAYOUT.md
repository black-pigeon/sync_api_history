# DFONE Host Source Layout

## 顶层目标

上位机工程现在按“客户公开 SDK”“共享通信实现”“内部工厂能力”“内部应用”分目录组织：

- 客户程序只需要 `public/include` 中的头文件和 `dfone_host` 库。
- 公开库的实现放在 `src/`，只包含普通采集需要的通信和 `DfOneSession`。
- 内部 GUI、CLI、工厂校准、调试分析继续使用 `factory/` 和 `apps/`。
- 客户库目标名保持不变：`dfone_host`；内部工具额外链接 `dfone_factory_host`。

## 目录说明

- `public/include/dfone/`
  - 客户可交付头文件。
  - 当前包含 `session.hpp` 和 `maintenance.hpp`。
  - 客户通过 `dfone::DfOneSession` 完成连接、配置、校准后 IQ 获取和未校准 IQ 获取。
  - 客户通过 `dfone::DfOneMaintenance` 完成网口 IP/MAC 配置和 eMMC/QSPI 固件更新。

- `src/public/`
  - 客户公开库的 facade 实现。
  - 当前包含 `DfOneSession` 和 `DfOneMaintenance` 的实现。

- `src/transport/`
  - 公开库和工厂库共用的 TCP control/data 通信实现。
  - 只把公开采集需要的命令编译进 `dfone_host`；工厂命令通过 `DFONE_FACTORY_HOST` 编译进 `dfone_factory_host`。

- `src/common/include/dfone/internal/`
  - 通信层私有头文件。
  - 这是 `dfone_host` 的 private include，不作为客户 API 头文件安装。

- `factory/include/dfone/internal/`
  - 内部工厂头文件，不交付给客户。
  - 包含 `DfOneHost`、IQ/DOA processing 等内部入口。

- `factory/src/`
  - 内部工厂实现。
  - 包含 `DfOneHost`、工厂校准、校准表读写、IQ 解包、相位估计、DOA 等。

- `factory/tests/`
  - 内部测试。

- `apps/cli/`
  - 内部联调 CLI。
  - 可以直接使用 `dfone/internal/dfone_host.hpp`，不作为客户 API 示例。

- `apps/calibration_gui/`
  - 内部校准/采集 ImGui 上位机入口。

- `apps/factory_gui/`
  - 内部维护 ImGui 程序入口。
  - 包含硬件授权、固件更新和网络配置页面；授权只在内部构建中编译。

- `apps/gui_common/`
  - 内部 GUI 共用控件、绘图和维护工具函数。

- `tools/`
  - 构建或维护辅助脚本。

## 可交付给客户的内容

建议客户包只包含：

- `public/include/dfone/session.hpp`
- `public/include/dfone/maintenance.hpp`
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
- `dfone_factory_host`
- `factory/*`
- `apps/*`

客户维护 API 可以暴露：

- `/data/dfone/network/eth0.conf` 网口配置读写
- eMMC/QSPI `.frm` 固件更新和进度回调

这些维护入口不包含硬件授权签名、工厂密钥、校准表上传下载或工厂校准流程。

## 内部使用内容

内部工具包可以包含完整源码和额外构建目标：

- `src/common/include/dfone/internal/`
- `factory/include/dfone/internal/`
- `src/common/include/dfone/internal/`
- `src/`
- `factory/`
- `apps/`
- `dfone_factory_host`
- `HOST_GUI_API_BOUNDARY.md`

内部 GUI 做普通 IQ 采集时，后续应尽量走 `DfOneSession` 这层基础 API；只有工厂校准、校准表维护、补偿验证和调试绘图需要调用 `DfOneHost` 等内部接口。

## CMake 边界

`dfone_host` 的 include 目录和编译内容已经按边界区分：

- `PUBLIC`：`public/include`
- `PRIVATE`：`src/common/include` 中的最小 transport/session 依赖

因此用户链接 `dfone_host` 时默认只能看到 `dfone/session.hpp` 和 `dfone/maintenance.hpp`，静态库不包含 `DfOneHost`、工厂校准、授权或校准表维护符号。`dfone_cli`、`dfone_gui` 和 `dfone_factory_gui` 是内部应用，会额外链接 `dfone_factory_host` 并加入 `src/common/include`、`factory/include`。

安装规则也只安装：

- `dfone_host`
- `public/include/`

不会安装 `src/common/include`、`factory/` 和内部应用源码。

当前核心目标：

- `dfone_host`
  - 客户公开静态库。
  - 包含 `DfOneSession`、`DfOneMaintenance`、公开采集所需的 TCP control/data transport。
  - 不包含 `DfOneHost`、`run_calibration_once()`、校准表读写、DOA/phase processing 或硬件授权代码。
- `dfone_factory_host`
  - 内部静态库。
  - 包含 `DfOneHost`、工厂校准、IQ/DOA processing 和完整内部控制命令。

## API 边界说明

- `HOST_GUI_API_BOUNDARY.md`
  - 记录 host 驱动/API 层和 GUI 层的职责边界。
  - 说明后续客户 API 应如何获取校准后的 IQ 数据。
