# E200 RGMII 三速以太网开发计划

## 目标

将 E200 当前固定 1GbE 的 RGMII 以太网链路升级为 10/100/1000 Mbps 三速以太网，结构上尽量接近专业 IP 的分层方式：MAC、RGMII PHY shim、MDIO/PHY 管理、状态寄存器清晰分离。

目标速率：

- 1000 Mbps，RGMII DDR，125 MHz。
- 100 Mbps，RGMII DDR 低速模式，25 MHz。
- 10 Mbps，RGMII DDR 低速模式，2.5 MHz。

优先目标是让现有 CHDR/VITA/CPU 以太网数据路径继续工作，先不大改上层业务流。

## 当前现状

关键文件：

- `antsdr_e200/top/antsdr_e200.v`
- `antsdr_e200/top/e200_rgmii_wrapper.v`
- `antsdr_e200/top/e200_eth_if_core.v`
- `lib/control/gmii2rgmii_wrapper.v`
- `lib/control/util_gmii_to_rgmii.v`
- `lib/simple_gemac/simple_gemac_wrapper.v`
- `lib/simple_gemac/simple_gemac.v`
- `lib/rgmii/rgmii_if_idelay.v`

当前链路大致为：

```text
eth_interface
  -> simple_gemac_wrapper
  -> simple_gemac
  -> GMII
  -> gmii2rgmii_wrapper/util_gmii_to_rgmii
  -> RGMII pins
```

已发现的限制：

- `gmii2rgmii_wrapper.v` 中 `speed_selection` 固定为 `2'b10`，实际只按 1000 Mbps 工作。
- `e200_eth_if_core.v` 中 `phy_status` 和 `link_up` 是固定假状态，不来自真实 PHY。
- `simple_gemac_wrapper.v` 输出的 `GMII_GTX_CLK` 没有接回 RGMII 发送时钟链路。
- `e200_eth_if_core.v` 实例化 `gmii2rgmii_wrapper` 时使用 `.rst(rst)`，但 `rst` 未在该模块声明，应改为明确的复位信号。
- `antsdr_e200.v` 中 `e200_rgmii_wrapper` 的 `.clk200(clk200)` 被注释掉，而三速时钟/IDELAY 相关逻辑需要保留清晰的参考时钟连接。

## 推荐架构

新增一个三速 RGMII PHY shim，放在：

```text
hdl/e200/lib/rgmii/tri_speed_rgmii_phy.v
```

可选新增 PHY 管理模块：

```text
hdl/e200/lib/control/phy_autoneg_ctrl.v
```

推荐分层：

```text
eth_interface / CHDR path
  -> simple_gemac_wrapper
  -> simple_gemac
  -> GMII/MII-like MAC side
  -> tri_speed_rgmii_phy
  -> RGMII pins

MDIO regport
  -> mdio_master
  -> external PHY
  -> link/speed/duplex status
  -> e200_eth_if_core status registers
```

## 模块职责

### `tri_speed_rgmii_phy.v`

职责：

- 接收 MAC 侧 GMII 信号。
- 输出 RGMII TXD/TX_CTL/TXC。
- 接收 RGMII RXD/RX_CTL/RXC。
- 输出 MAC 侧 RX GMII 信号。
- 根据 `speed_mode` 选择 1000/100/10 Mbps 工作模式。
- 输出给 MAC 的 TX/RX 时钟。
- 输出 `link_up`、`duplex_mode`、`speed_mode` 状态。

建议端口：

```verilog
module tri_speed_rgmii_phy (
    input  wire        reset,
    input  wire        clk200,

    input  wire [1:0]  speed_mode,   // 2'b10:1000M, 2'b01:100M, 2'b00:10M
    input  wire        duplex_mode,
    input  wire        link_up,

    output wire        gmii_tx_clk,
    output wire        gmii_rx_clk,
    input  wire [7:0]  gmii_txd,
    input  wire        gmii_tx_en,
    input  wire        gmii_tx_er,
    output wire [7:0]  gmii_rxd,
    output wire        gmii_rx_dv,
    output wire        gmii_rx_er,
    output wire        gmii_crs,
    output wire        gmii_col,

    input  wire        rgmii_rxc,
    input  wire        rgmii_rx_ctl,
    input  wire [3:0]  rgmii_rxd,
    output wire        rgmii_txc,
    output wire        rgmii_tx_ctl,
    output wire [3:0]  rgmii_txd
);
```

注意点：

- 1000M 模式下每个时钟传输 8 bit GMII 数据。
- 100M/10M 模式下需要处理 nibble/byte 的节拍关系，不能只简单切换时钟。
- 发送 TXC 建议由稳定的 125/25/2.5 MHz 时钟选择逻辑产生。
- 接收 RXC 来自 PHY，当前 `rgmii_if_idelay` 可继续用于 RX data/control 延迟。

### `phy_autoneg_ctrl.v`

职责：

- 通过现有 `mdio_master` 或新增内部 MDIO 轮询逻辑读取 PHY 状态。
- 输出 `link_up`、`speed_mode`、`duplex_mode`。
- 支持寄存器配置强制速率，便于调试。

若不希望 FPGA 自动轮询 MDIO，第一阶段可以由软件通过现有 MDIO 寄存器读 PHY，再写 `REG_PHY_CTRL_STATUS` 中的强制速率位。后续再补硬件轮询。

## 寄存器规划

沿用 `e200_eth_if_core.v` 的寄存器：

- `REG_PORT_INFO`
- `REG_MAC_CTRL_STATUS`
- `REG_PHY_CTRL_STATUS`
- `REG_MAC_LED_CTL`
- `REG_ETH_MDIO_BASE`

建议 `REG_PHY_CTRL_STATUS` 位定义：

```text
bit 0      link_up
bit 1      duplex_mode, 1 full, 0 half
bit 3:2    speed_mode, 10=1000M, 01=100M, 00=10M
bit 4      autoneg_complete
bit 5      force_mode_enable
bit 7:6    force_speed_mode
bit 8      force_duplex_mode
bit 31:16  raw PHY/vendor status snapshot
```

建议 `REG_MAC_CTRL_STATUS` 位定义：

```text
bit 0      tx_enable
bit 1      rx_enable
bit 2      mac_reset
bit 3      flush_on_link_down
```

第一阶段可以只实现 `link_up/speed_mode/duplex_mode` 的真实读回，控制位保持兼容。

## 开发阶段

### 阶段 1：整理现有 1G 路径

目标：不引入三速前，先把当前 1G 路径修干净。

任务：

- 修复 `e200_eth_if_core.v` 中 `.rst(rst)` 未声明的问题。
- 恢复 `antsdr_e200.v` 到 `e200_rgmii_wrapper` 的 `.clk200(clk200)` 连接。
- 明确 `gmii_clk`、`GMII_GTX_CLK`、`GMII_RX_CLK` 的来源和方向。
- 将固定 `phy_status` 注释为临时逻辑，准备替换。
- 确认 1000M 下现有收发不回退。

验收：

- Vivado elaborate/synthesis 无隐式线网和未连接关键时钟警告。
- 1G 链路保持可用。

### 阶段 2：新增三速 RGMII PHY shim

目标：新增 `tri_speed_rgmii_phy.v`，替代现有固定 1G 的 `gmii2rgmii_wrapper`。

任务：

- 在 `hdl/e200/lib/rgmii` 下新增 `tri_speed_rgmii_phy.v`。
- 支持 `speed_mode = 2'b10/2'b01/2'b00`。
- 接入 `simple_gemac_wrapper` 的 `GMII_GTX_CLK`。
- 保留现有 `rgmii_if_idelay` 或等价 RX 延迟路径。
- 在 `antsdr_e200.tcl` 中加入新文件。

验收：

- 1000M 模式下功能等价于当前链路。
- 强制 100M/10M 模式下 TXC 频率正确。
- RGMII TX_CTL 和 RX_CTL 解码符合 RGMII 规范。

### 阶段 3：PHY 状态接入

目标：让链路状态来自真实 PHY。

任务：

- 确认 E200 板卡 PHY 型号和速率状态寄存器定义。
- 用 `mdio_master` 读取标准寄存器：
  - Basic Status Register
  - Auto-Negotiation Expansion
  - PHY Specific Status Register
- 输出 `link_up`、`speed_mode`、`duplex_mode`。
- 将 `REG_PHY_CTRL_STATUS` 改为真实状态读回。

验收：

- 拔插网线 `link_up` 变化正确。
- 接 1G/100M/10M 交换机时状态读回正确。
- `axis_packet_flush` 在 link down 时仍能丢包防堵塞。

### 阶段 4：软件/固件协同

目标：让 PS 或上位软件能读取并显示真实链路状态。

任务：

- 确认 `/home/wcc/vm_box/iqtaxi_e200/antsdr_uhd/firmware` 中是否读取 `REG_PHY_CTRL_STATUS`。
- 如果已有读取逻辑，更新 bit 定义。
- 如果没有，添加 link/speed/duplex 打印或调试命令。
- 增加强制速率模式调试入口。

验收：

- 软件可显示 `link: up/down, speed: 10/100/1000, duplex: full/half`。
- 强制速率模式可用于实验室调试。

### 阶段 5：时序和约束收敛

目标：让三速模式在 Vivado 中有清晰约束。

任务：

- 检查 `xdc/e200.xdc` 中 `rgmii_rxc` 目前固定 8 ns 的约束。
- 为 125/25/2.5 MHz 场景建立合理约束策略。
- 对 RGMII TXC 生成时钟加 generated clock 约束。
- 检查 IDELAYCTRL/`clk200` 是否完整。
- 明确异步时钟组：`bus_clk`、`rgmii_rxc`、`gmii_tx_clk`、`clk200`。

验收：

- 1G 模式 timing clean。
- 100M/10M 无明显 false path 缺失和 unconstrained path。
- RGMII IO 时序报告可解释。

## 风险点

- `simple_gemac` 原设计更偏固定 GMII 速率，低速模式可能需要额外 byte/nibble 适配。
- PHY 的 speed/duplex 状态寄存器通常有厂商差异，需要确认 E200 实际 PHY 型号。
- RGMII 100M/10M 的 TXC 生成和数据节拍不能用固定 125M 逻辑糊过去。
- 当前工程里有 Xilinx `gmii_to_rgmii` 注释残留，但未真正接入完整 IP，需要避免半接半留。
- `default_nettype none` 下顶层严格，但部分子模块没有开启，隐式线网问题要单独查。

## 推荐实现顺序

1. 先修复 1G 路径中的明确问题：`rst`、`clk200`、`GMII_GTX_CLK`。
2. 新增 `tri_speed_rgmii_phy.v`，但先只让 1000M 跑通。
3. 加入强制 `speed_mode` 寄存器，不依赖 PHY 自动检测，先验证 100M/10M 波形。
4. 接入真实 MDIO 状态。
5. 完成软件显示和约束收敛。

## 验证清单

仿真：

- RGMII TX DDR 输出：1000M/100M/10M 三种速率。
- RGMII RX DDR 解码：RX_CTL 到 `gmii_rx_dv/gmii_rx_er`。
- link down flush 行为。
- 速率切换时复位和 FIFO 清空。

板级：

- 连接 1G 交换机，ping/UDP/CHDR 数据正常。
- 强制交换机 100M，链路协商和数据正常。
- 强制交换机 10M，链路协商和低速小包正常。
- 拔插网线，`link_up` 和 LED/GPIO 状态正确。
- 长时间 UDP 流测试，确认无明显 FIFO 堵塞。

## 备选路线

如果目标是最大限度接近 Xilinx 商用 IP 行为，可以直接使用 Xilinx Tri-Mode Ethernet MAC 或 AXI Ethernet + GMII-to-RGMII IP。代价是：

- 工程会引入更多 XCI/BD 依赖。
- 现有 `simple_gemac` 和 `eth_interface` 对接需要重新适配 AXI-Stream。
- License/IP 版本兼容性需要确认。

短期建议先做自研 `tri_speed_rgmii_phy`，保持现有 MAC/业务路径不大动；中长期如果要产品化，再评估替换为 Xilinx AXI Ethernet。
