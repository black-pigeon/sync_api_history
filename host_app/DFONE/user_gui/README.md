# DFONE Public API User Examples

这个目录模拟客户侧程序，只通过公开 API 访问设备。

允许包含：

```cpp
#include "dfone/session.hpp"
```

不允许包含：

```cpp
#include "dfone/internal/..."
```

## 程序

- `dfone_user_cli`
  - 命令行采集示例。
  - 支持获取校准后 IQ 或未校准 IQ。
  - `--output` 是客户程序自己把返回的 payload 写成 `.cs16`，不使用内部保存逻辑。

- `dfone_user_gui`
  - 简单 GUI 示例。
  - 支持连接、配置同步采集参数、获取校准后 IQ、获取未校准 IQ。
  - 解析公开 API 返回的 CS16 payload，绘制 8 通道 I/Q 时域曲线。
  - 在客户程序本地从 IQ payload 计算并绘制通道 `CH1..CH7` 相对 `CH0` 的相位趋势。
  - 绘图交互与内部 `dfone_gui` 保持一致：滚轮缩放、左键拖动平移、双击或 `Reset View` 复位。

## 构建

```bash
cmake -S host_app/DFONE/user_gui -B host_app/DFONE/user_gui/build
cmake --build host_app/DFONE/user_gui/build -j
```

如果只需要命令行示例：

```bash
cmake -S host_app/DFONE/user_gui -B host_app/DFONE/user_gui/build -DDFONE_USER_BUILD_GUI=OFF
cmake --build host_app/DFONE/user_gui/build --target dfone_user_cli -j
```

## CLI 示例

```bash
./host_app/DFONE/user_gui/build/dfone_user_cli capture \
  --device-ip 192.168.7.2 \
  --sample-rate 30720000 \
  --rx-lo 2400000000 \
  --rx-gain 30 \
  --frames 65536 \
  --output iq.cs16
```

未校准 IQ：

```bash
./host_app/DFONE/user_gui/build/dfone_user_cli capture --uncorrected
```
