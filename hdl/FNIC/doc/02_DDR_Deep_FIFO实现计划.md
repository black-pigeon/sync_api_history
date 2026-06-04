# 02 DDR Deep FIFO 实现计划

版本：v0.6 draft

本文档记录 FNIC 数据面曾经尝试的 DDR Deep FIFO 方案：在 `FNIC_XDMA` 工程中引入外部 DDR4，作为 Aurora RX 到 XDMA C2H 之间的深度弹性 FIFO，用来吸收 HOST/XDMA 读侧调度抖动，降低高负载下的整帧丢包概率。

状态说明：截至 2026-05-25，DDR FIFO 路线已从当前主 RX path 中摘除，主线恢复为片上 4096-beat BRAM FIFO，并通过 Aurora 反向流控帧启停 T510_FNIC 的 RXIQ/test source 数据流。DDR4 IP / DDR 物理管脚暂时仍保留在 block design 中，但 DDR FIFO RTL、DDR FIFO 状态寄存器和 HOST smoke 中的 DDR 状态打印已经从主工程路径移除。本文件后续作为 DDR 方案设计与 bring-up 记录保留，不再代表当前主线实现。

当前背景：

1. `01_FNIC_SDR_基础数据传输.md` 中的 Aurora RX 到 XDMA C2H 基础链路已经打通。
2. 当前 RX bridge 使用片上 FIFO，深度已调整到 4096 beats。
3. 32 KiB 测试包、`PACKET_GAP_CYCLES=4096` 时，HOST 实测约 `8 Gbit/s`，但存在 `aurora_drops/overflows/seq_jumps`。
4. 纯 XDMA 测试曾达到约 `35 Gbit/s`，说明 PCIe/XDMA 本体能力不是唯一瓶颈。
5. 当前掉包更像是连续 Aurora source、XDMA C2H/HOST read 抖动、片上 FIFO 深度不足共同导致。

## 0. 当前进展快照

更新时间：2026-05-25

DDR FIFO 方案已完成核心 RTL、行为仿真、顶层接入和首轮实机 bring-up，曾在 32 KiB 包、`PACKET_GAP_CYCLES=4096` 下完成 40000 包零丢包实测，吞吐约 `8.9 Gbit/s`。但长跑或 timeout 后仍会出现 raw FIFO/DDR FIFO 状态残留、AXI 写侧长时间 stall 和恢复困难。2026-05-25 当前开发重心已切回 BRAM FIFO RX path，并新增 Aurora 流控机制对 T510_FNIC 发送端做帧边界 pause/resume；DDR FIFO 相关主路径代码和 `0x0004_0000..0x0004_0fff` 状态寄存器已从主工程清理。

### 0.1 已完成

RTL：

- [x] 2026-05-25 已将当前主线恢复为 BRAM FIFO RX path：`Aurora 0x5603 -> fnic_aurora_rx_to_xdma_bridge_256 -> XDMA C2H 0x5503`。
- [x] 2026-05-25 已从 `system_top.v` 移除 `RX_USE_DDR_FIFO` 参数、DDR FIFO mux 和 `fnic_rx_ddr_deep_fifo_bridge_256` 实例。
- [x] 2026-05-25 已从 `fnic_protocol_core_256/fnic_ctrl_regs` 移除 DDR FIFO 状态输入和 `0x0004_0000..0x0004_0fff` DDR 状态寄存器。
- [x] 2026-05-25 已从 `fnic_xdma_smoke` 移除 DDR 状态读取/打印，保留 Aurora/XDMA/FIFO 状态输出。
- [x] 2026-05-25 已从 Vivado source list 移除 DDR FIFO 相关 RTL：`fnic_ddr_axis_fifo_256.v`、`fnic_evt_axis_fifo_256.v`、`fnic_evt_deepfifo_256.v`、`fnic_rx_ddr_deep_fifo_bridge_256.v`。
- [x] 新增单时钟 AXIS staging FIFO：`hdl/FNIC/fnic_xdma/hdl/fnic_axis_fifo_256.v`。
- [x] 新增 DDR-backed AXIS FIFO 核心：`hdl/FNIC/fnic_xdma/hdl/fnic_ddr_axis_fifo_256.v`。
- [x] 新增 RX DDR Deep FIFO bridge wrapper：`hdl/FNIC/fnic_xdma/hdl/fnic_rx_ddr_deep_fifo_bridge_256.v`。
- [x] 新增 Xillybus deepfifo 思路的事件 FIFO 验证工程：`hdl/FNIC/fnic_xdma/ddr_fifo_evt`。
- [x] 新增并接入 `fnic_evt_deepfifo_256`，支持 `bypass/no-bypass` 模式。
- [x] 新增并接入 `fnic_evt_axis_fifo_256`，用于 deepfifo 内部 pre FIFO 和 out FIFO。
- [x] `system_top.v` 已新增 `RX_USE_DDR_FIFO` 参数，默认选择 DDR FIFO RX path。
- [x] `system_top.v` 已保留 BRAM FIFO fallback path，便于后续对比测试。
- [x] DDR FIFO AXI master 已接到 block design 导出的 `ddr_axi_*` 端口。
- [x] DDR FIFO counters 已接入 `fnic_ctrl_regs` 的 `0x0004_0000..0x0004_0fff` 状态区。
- [x] DDR FIFO 默认参数为 `FIFO_PTR_WIDTH=22`，即 `2^22` 个 256-bit beat，容量为 `128 MiB`。
- [x] AXI4 DDR 访问首版采用 256-bit data、32-bit address、4-bit ID。
- [x] `fnic_evt_deepfifo_256` 当前 DDR 访问固定为 128-beat burst，即每次 `128 * 32 B = 4096 B`。
- [x] 写侧采用整帧 admission，空间不足时丢整帧并计数。
- [x] 写提交以 AXI `B` response 为准，避免读到尚未提交的数据。
- [x] 读写 burst 都限制不跨 DDR ring end。
- [x] 当前核心采用保守的单 outstanding write/read，便于先保证正确性。
- [x] `bypass/no-bypass` 切换改为帧边界决策，避免中途切换导致帧内乱序。

仿真：

- [x] 新增 AXI RAM 行为模型：`hdl/FNIC/fnic_xdma/sim/ddr_fifo/fnic_axi_ram_256_model.v`。
- [x] 新增基础仿真：`tb_fnic_ddr_axis_fifo_256.v`。
- [x] 新增长时间抖动仿真：`tb_fnic_ddr_axis_fifo_256_long.v`。
- [x] 新增 DDR4 component model 集成尝试 testbench：`tb_fnic_ddr4_model_axis_fifo_256.sv`。
- [x] 修复 AXIS source 在 `tready` 恢复时保持旧 beat 的 testbench race，避免误报 payload mismatch。
- [x] 基础仿真已通过，输出示例：

  ```text
  PASS: frames=5 beats=1473 used_peak=1351 wr_stall=32 rd_stall=0
  ```

- [x] 4 MiB 长时间 AXI jitter 仿真已通过，输出示例：

  ```text
  PASS DDR FIFO long jitter: frames=128 bytes=4194304 beats=131072 used_peak=128507 wr_stall=9161 rd_stall=233 underflow=368
  ```

- [x] FNIC_XDMA 顶层 RTL 展开已通过：

  ```bash
  source /opt/Xilinx/Vivado/2019.1/settings64.sh
  vivado -mode batch -source hdl/FNIC/fnic_xdma/scripts/check_fnic_xdma_rtl_2019_1.tcl
  ```

- [x] `ddr_fifo_evt` 独立 deepFIFO 仿真已通过，输出示例：

  ```text
  PASS: loops=2 bytes_tx=2097152 bytes_rx=2097152 bypass_beats=2048 ddr_wr_beats=63488 ddr_rd_beats=63488 wr_bursts=496 rd_bursts=496 switches=4
  ```

- [x] 主 RX DDR bridge 集成仿真已通过，覆盖：

  ```text
  Aurora 0x5603 -> deframer 0x5503 -> fnic_evt_deepfifo_256 -> XDMA C2H 0x5503
  ```

  输出示例：

  ```text
  PASS: bridge frames=96 beats=12288 ddr_wr_frames=96 ddr_rd_frames=96 used_peak=7582 backpressure=7118 wr_stall=215 rd_stall=0
  ```

  结果：

  ```text
  FNIC_XDMA RTL elaboration completed.
  0 Errors
  ```

DDR4 工程接入：

- [x] FNIC_XDMA block design 已添加 DDR4 IP，并采用兼容 part 配置。
- [x] DDR4 配置采用 AXI user interface，AXI data width 为 256 bit。
- [x] `system_top.v` 已暴露 DDR4 物理管脚和 `ddr_init_calib_complete` 等状态信号。
- [x] 已定位 `ddr4_axi_reset/aux_reset_in` 极性问题：`proc_sys_reset` 的 `aux_reset_in` 为 active-low，接常 0 会导致 `peripheral_aresetn/ddr_axi_aresetn` 一直不释放。
- [x] `ddr4_bd_helpers_2019_1.tcl` 已改为把 `aux_reset_in` 接常 1，把 `mb_debug_sys_rst` 接常 0。
- [x] 已准备 DDR4 相关脚本：
  - `hdl/FNIC/fnic_xdma/scripts/add_ddr4_to_fnic_xdma_2019_1.tcl`
  - `hdl/FNIC/fnic_xdma/scripts/ddr4_bd_helpers_2019_1.tcl`
  - `hdl/FNIC/fnic_xdma/scripts/sim/export_ddr4_xsim_2019_1.tcl`
- [ ] 如后续确认不再需要 DDR4 IP，需要单独清理 block design、DDR4 物理顶层端口、`ddr4_pin.xdc` 和相关 helper 脚本；当前只清理了 DDR FIFO 数据路径和状态面。

### 0.2 仍需完善

RTL 集成：

- [x] 曾在 `system_top.v` 中增加 RX path mode，支持 `BRAM FIFO` 和 `DDR FIFO` 两种路径切换。
- [x] 曾把 `fnic_rx_ddr_deep_fifo_bridge_256` 接入真实 Aurora RX、DDR AXI 和 XDMA C2H 数据路径。
- [x] 曾用 `ddr_init_calib_complete` 对 DDR FIFO `enable/reset` 做基础门控。
- [x] 曾把 DDR FIFO counters 接入 `fnic_ctrl_regs` 的 `0x0004_0000..0x0004_0fff` 状态区。
- [x] 曾更新 `fnic_xdma_smoke`，打印 DDR FIFO 水位、drop、overflow、underflow、AXI stall/error。
- [x] 2026-05-25 已撤回 DDR FIFO 主路径接入，当前 `system_top.v` 固定走 BRAM FIFO RX path。
- [x] 2026-05-25 已移除 DDR FIFO 状态寄存器和 HOST DDR 状态打印。
- [ ] 若后续重启 DDR FIFO 路线，需要重新评估 AXI stall/reset/restart 问题，而不是直接恢复旧路径。

仿真：

- [ ] 增加 near-full ring 条件，验证整帧 drop 和恢复。
- [ ] 注入 bad magic、bad length，验证错误计数和重同步。
- [ ] 增加 reset/restart 仿真，确认旧数据不会残留到下一轮测试。
- [x] 增加 RX path 端到端仿真：

  ```text
  Aurora 0x5603 -> deframer 0x5503 -> DDR FIFO -> xdma_rx_framer -> AXIS sink
  ```

- [ ] 若要做完整 DDR4 component-level 仿真，需要换用支持 Xilinx/Micron DDR4 模型连接方式的仿真器，或尝试更新 Vivado 版本。

实机：

- [ ] 烧录包含 DDR4 IP 的 bitstream，确认 `init_calib_complete=1`。
- [ ] 先跑独立 AXI DDR memory test，确认 DDR 读写 pattern 正确。
- [x] DDR FIFO mode 下已短测验证 `0x5603 -> 0x5503`，HOST 可收到短包。
- [x] DDR FIFO mode 下已完成 40000 个 32 KiB 包零丢包实测。
- [x] 2026-05-25 BRAM FIFO + Aurora 流控路线下，`PACKET_BYTES=65536`、`reads=200000` 实测零丢包、零 overflow、零 seq jump，HOST payload 吞吐约 `21.8 Gbit/s`。
- [ ] DDR FIFO mode 下长跑和异常 timeout 后恢复仍不稳定；当前已暂停该路线，待后续需要时再定位 reset/restart 与 AXI stall。
- [ ] 若未来重启 DDR FIFO 路线，再对比 BRAM FIFO + 流控 和 DDR FIFO 在 `PACKET_BYTES=32768/65536` 下的 `drops/overflows/seq_jumps`。

### 0.3 当前容量

`fnic_ddr_axis_fifo_256` 当前容量由 `FIFO_PTR_WIDTH` 决定：

```text
capacity_bytes = 2^FIFO_PTR_WIDTH * 32
```

| `FIFO_PTR_WIDTH` | 容量 | 32 KiB 包可缓存帧数 |
| --- | --- | --- |
| 20 | 32 MiB | 1024 |
| 21 | 64 MiB | 2048 |
| 22 | 128 MiB | 4096 |
| 23 | 256 MiB | 8192 |
| 24 | 512 MiB | 16384 |
| 25 | 1 GiB | 32768 |

当前默认 `FIFO_PTR_WIDTH=22`，容量为 `128 MiB`。

### 0.4 仿真命令

基础仿真：

```bash
cd /home/wcc/vm_box/xilinx_image_builder/hdl/FNIC/fnic_xdma/sim/ddr_fifo
./run_tb_fnic_ddr_axis_fifo_256.sh
```

4 MiB 长时间抖动仿真：

```bash
cd /home/wcc/vm_box/xilinx_image_builder/hdl/FNIC/fnic_xdma/sim/ddr_fifo
TOTAL_BYTES=4194304 PACKET_BYTES=32768 ./run_tb_fnic_ddr_axis_fifo_256_long.sh
```

### 0.5 Vivado xsim DDR4 模型限制

Vivado 2019.1 自带 DDR4 full component model 已经导出并尝试接入，但当前 xsim 路径存在工具限制：

1. Xilinx/Micron DDR4 memory model 使用 Verilog `tran` primitive 连接双向 DQ/DQS。
2. Vivado 2019.1 xsim elaboration 阶段不接受该模型中的 `tran` 用法。
3. 尝试用 SystemVerilog `alias` 替代时，xsim 2019.1 也报告不支持 net alias simulation。

因此当前推荐验证策略是：

1. 开发期使用 AXI DDR jitter model 验证 FIFO 控制逻辑。
2. 实机使用 ILA 和 HOST counter 验证 DDR4 calibration、AXI 读写和 RX 数据流。
3. 若必须做完整 DDR4 component-level 仿真，使用 Questa/VCS 或更新 Vivado 仿真器。

### 0.6 2026-05-21 实机记录

#### 已确认现象

DDR calibration 和 DDR UI 时钟已经正常：

```text
ddr_init_calib_complete = 1
ddr_ui_clk_sync_rst     = 0
```

早期失效时，Aurora 入口已有数据，但 raw FIFO 写侧无法继续接收：

```text
aurora_rx_tvalid   = 1
raw_fifo_s_tvalid  = 1
raw_fifo_s_tready  = 0
raw_fifo_overflow  = 1
ddr_rst            = 1
ddr_enable         = 0
```

根因之一已定位为 block design 中 `ddr4_axi_reset/aux_reset_in` 接法错误：

1. `proc_sys_reset` 的 `aux_reset_in` 是 active-low。
2. 当前 BD 脚本曾把 `aux_reset_in` 接到常 0。
3. 常 0 会让 `peripheral_aresetn` 一直保持 0。
4. `peripheral_aresetn` 同时驱动 DDR4 IP 的 `c0_ddr4_aresetn` 和顶层 `ddr_axi_aresetn`。
5. 顶层 `ddr_rx_bridge_rst` 因 `!ddr_axi_aresetn` 一直为 1，导致 DDR bridge 读侧不释放。

修复方向：

```text
ddr4_axi_reset/aux_reset_in      -> const1
ddr4_axi_reset/mb_debug_sys_rst  -> const0
ddr4_axi_reset/dcm_locked        -> const1
ddr4_axi_reset/ext_reset_in      -> ddr4_0/c0_ddr4_ui_clk_sync_rst
```

#### 短测跑通记录

命令：

```bash
./src/example/fnic_xdma_smoke --reads 10 --packet-bytes 32768 --read-timeout 3 --bandwidth
```

曾出现一次短测成功：

```text
done: packets=10 bytes=327680 seq_jumps=0 lost_packets=0
bandwidth: elapsed=0.000217872 sec payload=1434.33 MiB/s 12.032 Gbit/s
rx_bridge_delta: aurora_frames=27 aurora_drops=0 aurora_overflows=0 aurora_seq_jumps=0 xdma_frames=10 xdma_backpressure=167047
```

成功时关键状态：

```text
ddr_enabled=1
ddr_init_done=1
dbg_raw_ready=1
dbg_raw_fire=1
dbg_raw_overflow=0
ddr_axi_wr_errors=0
ddr_axi_rd_errors=0
```

该结果说明 DDR reset 释放后，`Aurora -> raw FIFO -> deframer -> DDR FIFO -> XDMA C2H` 路径可以工作。

#### 重复运行后的失败记录

多跑几次后，同一命令又出现 RX timeout：

```text
rx_bridge_start:
aurora_frames=1 aurora_drops=0 aurora_overflows=0
fifo_wr=2043 fifo_rd=0
ddr_enabled=1 ddr_init_done=1
dbg_raw_ready=1 dbg_raw_fire=0
ddr_used=0 ddr_free=4191232
ddr_wr_frames=3 ddr_rd_frames=0
ddr_axi_wr_stalls=104442

rx_bridge_timeout:
aurora_frames=3
aurora_drops=322998268
aurora_overflows=322999292
fifo_wr=4095 fifo_rd=0
dbg_raw_ready=0
ddr_used=0 ddr_free=4191232
ddr_wr_frames=3 ddr_rd_frames=0
ddr_axi_wr_stalls=2522420019
```

当前判断：

1. `ddr_enabled=1` 和 `ddr_init_done=1` 说明 DDR bridge 顶层门控已释放。
2. `ddr_wr_frames` 卡在 3，`ddr_used=0`，说明 DDR FIFO 写提交没有继续前进。
3. `ddr_axi_wr_stalls` 大幅增长，说明 AXI 写侧长期等待 `AWREADY/WREADY/BVALID` 之一。
4. raw FIFO 最终到 `fifo_wr=4095`，随后 Aurora 无 `tready` 可反压，只能溢出并丢帧。
5. 失败时 `ddr_axi_wr_errors=0`，更像是 AXI 写事务没有完成，而不是 BRESP 报错。
6. `dbg_header_ok=0/dbg_magic_5603=0` 不能单独作为错误依据，因为实时 debug 常停在 payload beat；应优先看 `bad_magic/bad_length` counter。

#### 今日收尾结论

今天 DDR FIFO bring-up 已经确认了两件关键事情：

1. DDR4 calibration 和 DDR UI reset 释放已经基本成立，`ddr_init_done=1` 后数据路径曾经短测跑通。
2. 当前重复运行失效不再像是 DDR 容量不足，而更像是 DDR FIFO AXI 写侧状态机或 DDR4 AXI 复位/时钟配置在某次运行后进入长期等待，导致 `ddr_axi_wr_stalls` 持续增长。

下一次不建议直接继续长跑 HOST smoke。优先先加 ILA 观察 AXI 写通道和 `fnic_ddr_axis_fifo_256` 写侧状态，抓到卡住时到底停在 `AW`、`W` 还是 `B` response。

#### 今日遗留问题

当前主要遗留问题从“DDR reset 没释放”变为：

```text
DDR FIFO 写侧 AXI 长时间 stall
  -> DDR FIFO 不继续 commit
  -> raw FIFO 读侧不消耗
  -> raw FIFO 写侧堵满
  -> Aurora RX 溢出/drop
  -> HOST C2H timeout
```

#### 下一轮优先排查

1. 在 ILA 中同时观察 DDR AXI 写通道：
   ```text
   m_axi_awvalid / m_axi_awready / m_axi_awaddr / m_axi_awlen
   m_axi_wvalid  / m_axi_wready  / m_axi_wlast
   m_axi_bvalid  / m_axi_bready  / m_axi_bresp
   ```
2. 把 `fnic_ddr_axis_fifo_256` 内部状态拉到 ILA：
   ```text
   wr_state
   wr_burst_beats_remaining
   wr_ptr
   wr_commit_ptr
   rd_ptr
   used_beats
   pending/committed frame count
   ```
3. 检查 DDR4 AXI reset BD 生成是否已经完全保存并重新生成 output products。
4. 修正 BD 频率不一致问题：
   ```text
   DDR4 TimePeriod=1000ps 时，ui_clk/AXI 应为 250 MHz
   DDR4 TimePeriod=833ps  时，ui_clk/AXI 应为 300 MHz
   ```
   当前脚本执行曾遇到 `ddr4_0/C0_DDR4_S_AXI=300 MHz` 和外部 `ddr_axi/ddr_ui_clk=250 MHz` 不一致，需要统一。
5. 增加 host 侧 clear/restart 流程，确认重复运行前 DDR FIFO 指针和 counters 是否按预期清空。
6. 在仿真中补充“AXI 写通道永久 stall / BVALID 丢失 / reset 后重复 start”场景，避免实机才暴露卡死。

重要边界：

1. DDR Deep FIFO 只能吸收短期抖动，不能解决长期平均输入速率大于长期平均输出速率的问题。
2. 若 T510 Aurora 平均发送速率持续高于 HOST/XDMA 平均接收速率，DDR FIFO 最终仍会写满并丢帧。
3. DDR FIFO 的目标是把“短时间 backpressure 导致片上 FIFO 满”变成“DDR 水位短时上升，随后被 XDMA 读侧慢慢排空”。
4. 引入 DDR 后需要重点观测 `used_level/used_peak/drop/overflow/backpressure`，而不仅是最终吞吐率。

## 1. 阶段目标

本阶段完成以下能力：

1. 在 FNIC RX 数据路径中加入外部 DDR4 ring FIFO。
2. Aurora RX `0x5603` 转换为 XDMA RX `0x5503` 后，先写入 DDR FIFO，再由 XDMA C2H 读出。
3. DDR FIFO 支持 256-bit AXIS 数据流输入和输出。
4. DDR 访问使用 AXI4 memory-mapped 接口，而不是直接绑定 MIG native app 口。
5. 支持跨时钟域：
   - `aurora_user_clk` 到 `ddr_ui_clk`
   - `ddr_ui_clk` 到 `bus_clk`
6. 支持整帧接收策略：DDR 剩余空间不足一整帧时，丢弃整帧，不写半帧。
7. 提供 DDR FIFO 状态寄存器和 counter，支持 HOST 读回。
8. 保留当前片上 FIFO RX path 作为 debug / fallback mode。

本阶段不做：

1. 不把 DDR FIFO 同时用于 TX path，TX 方向后续单独规划。
2. 不实现多 SDR、多 link 的 DDR 分区调度。
3. 不实现 HOST 对 DDR 内容的随机访问 dump。
4. 不实现复杂 QoS 或多 AXI master 仲裁。
5. 不改变现有 `0x5603 -> 0x5503` 协议。

## 2. DDR4 工程参考

已有 DDR4 测试工程：

```text
~/mp_demo/SDR/FNIC/fnic_demo/3_ddr4_test
```

当前观察：

1. 该工程使用 `mig_ddr4`。
2. 顶层 `ddr_ctrl.v` 连接的是 MIG native app interface：
   - `c0_ddr4_app_en`
   - `c0_ddr4_app_cmd`
   - `c0_ddr4_app_addr`
   - `c0_ddr4_app_wdf_data[255:0]`
   - `c0_ddr4_app_rd_data[255:0]`
3. app 口数据宽度是 256 bit，和 FNIC RX beat 宽度匹配。
4. 但本阶段希望使用 AXI interface，便于和现有 XDMA/Corundum 风格模块解耦。

可参考 Corundum 25G 工程中的 DDR AXI 信号命名：

```text
/home/wcc/mp_demo/SDR/FNIC/fnic_demo/6_corrundum/corundum_25g/...
```

其中 `fpga.v` 已预留类似接口：

```verilog
m_axi_ddr_awid
m_axi_ddr_awaddr
m_axi_ddr_awlen
m_axi_ddr_awsize
m_axi_ddr_awburst
m_axi_ddr_awvalid
m_axi_ddr_awready
m_axi_ddr_wdata
m_axi_ddr_wstrb
m_axi_ddr_wlast
m_axi_ddr_wvalid
m_axi_ddr_wready
m_axi_ddr_bvalid
m_axi_ddr_bready
m_axi_ddr_arid
m_axi_ddr_araddr
m_axi_ddr_arlen
m_axi_ddr_arsize
m_axi_ddr_arburst
m_axi_ddr_arvalid
m_axi_ddr_arready
m_axi_ddr_rdata
m_axi_ddr_rlast
m_axi_ddr_rvalid
m_axi_ddr_rready
```

建议 FNIC_XDMA 新增 DDR 模块时也采用这类命名，降低后续借鉴 Corundum 模块的心智成本。

## 3. 目标数据路径

### 3.1 当前 RX path

```text
aurora_user_clk domain

Aurora RX 0x5603
  -> fnic_aurora_rx_to_xdma_bridge_256
  -> RX async FIFO, 4096 beats

bus_clk domain

RX async FIFO
  -> fnic_xdma_rx_framer_256
  -> XDMA C2H /dev/xdma0_c2h_1
```

### 3.2 DDR Deep FIFO RX path

```text
aurora_user_clk domain

Aurora RX 0x5603
  -> frame align / whole-frame admission check
  -> fnic_aurora_rx_deframer_256
     magic 0x5603 -> 0x5503
  -> small async FIFO

ddr_ui_clk domain

small async FIFO
  -> fnic_axis_to_axi_writer_256
  -> AXI4 write burst
  -> DDR4 ring buffer
  -> fnic_axi_to_axis_reader_256

bus_clk domain

small async FIFO
  -> fnic_xdma_rx_framer_256
  -> XDMA C2H /dev/xdma0_c2h_1
```

说明：

1. DDR ring buffer 内保存的是已经转换为 `0x5503` 的 256-bit beat stream。
2. DDR 中不额外保存 descriptor，帧边界仍由第一拍 header 的 `length` 恢复。
3. 对 XDMA C2H 输出侧保持现有 `fnic_xdma_rx_framer_256` 行为。
4. 小 async FIFO 用于时钟域跨越和 AXI burst 平滑，不承担长时间缓存。

## 4. 为什么需要 DDR FIFO

当前 4096-beat FIFO 容量：

```text
4096 beats * 32 bytes/beat = 131072 bytes = 128 KiB
```

如果单帧为 32768 bytes：

```text
32768 bytes / 32 bytes/beat = 1024 beats/frame
```

4096-beat FIFO 理论最多只容纳 4 个 32 KiB 帧。考虑整帧 admission guard、读写指针同步延迟、AXI/FIFO empty/full 保守判断，实际安全缓存帧数更少。

因此当 HOST/XDMA 侧短时间 backpressure，FIFO 水位很容易进入：

```text
free_beats < packet_beats + guard_beats
```

此时 Aurora RX 无 `tready`，FNIC 只能丢弃整帧并计数。

如果改用 128 MiB DDR FIFO：

```text
128 MiB / 32768 bytes = 4096 frames
```

这可以显著吸收 HOST 短时调度抖动。

## 5. 总体架构

建议新增顶层 wrapper：

```verilog
fnic_rx_ddr_deep_fifo_bridge_256
```

模块内部包含：

| 模块 | 说明 |
| --- | --- |
| `fnic_axis_async_fifo_256` | Aurora clock 到 DDR UI clock 的小 FIFO |
| `fnic_ddr_axis_fifo_256` | AXIS 到 AXI DDR ring FIFO 核心 |
| `fnic_axis_async_fifo_256` | DDR UI clock 到 XDMA bus clock 的小 FIFO |
| `fnic_xdma_rx_framer_256` | 生成 XDMA C2H AXIS 包 |

核心 DDR FIFO 模块：

```verilog
fnic_ddr_axis_fifo_256
```

建议职责：

1. 接收 256-bit AXIS beat。
2. 根据首拍 header 的 `length` 计算本帧 beat 数。
3. 在帧开始时检查 DDR ring free space。
4. 空间足够时写入整帧。
5. 空间不足时丢弃整帧。
6. 从 DDR 中按顺序读出 beat，输出 256-bit AXIS。
7. 维护 DDR ring `wr_ptr/rd_ptr/used_beats/free_beats`。
8. 维护 frame、drop、overflow、underflow、AXI error、stall counter。

## 6. DDR AXI 参数建议

首版建议配置：

| 项目 | 建议值 | 说明 |
| --- | --- | --- |
| AXI data width | 256 bit 或 512 bit | 256 bit 最简单，512 bit 更高效但需要 pack/unpack |
| AXI address width | 33 bit | 参考 Corundum `AXI_DDR_ADDR_WIDTH=33` |
| AXI ID width | 4 到 8 bit | 单 master 可固定 ID |
| Burst length | 64 beats 起步 | 256-bit 时 2048 bytes/burst |
| Burst type | INCR | ring 内连续地址 |
| Alignment | 32-byte 对齐 | 和 256-bit beat 对齐 |
| Outstanding writes | 1 到 4 | 首版可 1，后续优化 |
| Outstanding reads | 1 到 4 | 首版可 1，后续优化 |
| DDR FIFO size | 64 MiB 或 128 MiB | 首版 128 MiB 更容易观察 |

若 AXI data width 使用 512 bit：

1. 写侧需要把两个 256-bit beat pack 成一个 512-bit AXI beat。
2. 读侧需要把一个 512-bit AXI beat unpack 成两个 256-bit beat。
3. 如果 packet length 不是 64-byte 对齐，需要额外处理最后半拍。
4. 首版建议先使用 256-bit AXI，跑通后再优化到 512-bit。

## 7. DDR Ring Buffer 设计

### 7.1 地址空间

建议参数：

```verilog
parameter DDR_BASE_ADDR  = 33'h0_0000_0000;
parameter DDR_FIFO_BYTES = 32'd134217728; // 128 MiB
parameter AXIS_DATA_WIDTH = 256;
parameter BEAT_BYTES = 32;
```

派生：

```text
FIFO_BEATS = DDR_FIFO_BYTES / BEAT_BYTES
```

地址计算：

```text
axi_addr = DDR_BASE_ADDR + beat_ptr * BEAT_BYTES
```

`wr_ptr` 和 `rd_ptr` 以 beat 为单位递增，达到 `FIFO_BEATS-1` 后 wrap 到 0。

### 7.2 指针和水位

首版在 `ddr_ui_clk` 域维护：

```verilog
reg [PTR_WIDTH-1:0] wr_ptr;
reg [PTR_WIDTH-1:0] rd_ptr;
reg [PTR_WIDTH:0]   used_beats;
```

更新规则：

```text
write_commit_beats: 成功写入 DDR 并收到 B response 后增加 used_beats
read_commit_beats : 成功从 DDR 输出到下游后减少 used_beats
```

注意：

1. 为了避免读出尚未真正写入 DDR 的数据，建议以 B response 作为写入提交点。
2. 若为了降低延迟，也可在 W channel 接受后提前提交，但必须确保 AXI slave 不会乱序失败。
3. 首版保守使用 B response commit。

### 7.3 整帧 admission

在每帧第一拍：

```text
packet_beats = ceil(length / 32)
required_beats = packet_beats + guard_beats
```

如果：

```text
free_beats >= required_beats
```

则接收整帧。

否则：

1. 不写入 DDR。
2. 丢弃该帧后续 beat。
3. `drop_frame_count++`
4. `overflow_count++`

### 7.4 Wrap 处理

AXI burst 不能跨越 DDR ring end。写侧和读侧都需要把 burst 限制为：

```text
burst_beats <= min(MAX_BURST_BEATS,
                   contiguous_beats_to_ring_end,
                   available_input_beats,
                   free_or_used_beats)
```

首版可简化：

1. 每个 packet 如果会跨 ring end，则拆成两段。
2. 每个 AXI burst 最多 64 beats。
3. 永不发跨 ring end 的 burst。

## 8. 模块接口定义

### 8.1 `fnic_ddr_axis_fifo_256`

时钟域：`ddr_ui_clk`

输入 AXIS：

```verilog
input  wire         clk
input  wire         rst
input  wire         enable

input  wire [255:0] s_axis_tdata
input  wire         s_axis_tvalid
output wire         s_axis_tready
```

输出 AXIS：

```verilog
output wire [255:0] m_axis_tdata
output wire         m_axis_tvalid
input  wire         m_axis_tready
```

AXI4 master write：

```verilog
output wire [ID_WIDTH-1:0]    m_axi_awid
output wire [ADDR_WIDTH-1:0]  m_axi_awaddr
output wire [7:0]             m_axi_awlen
output wire [2:0]             m_axi_awsize
output wire [1:0]             m_axi_awburst
output wire                   m_axi_awvalid
input  wire                   m_axi_awready

output wire [255:0]           m_axi_wdata
output wire [31:0]            m_axi_wstrb
output wire                   m_axi_wlast
output wire                   m_axi_wvalid
input  wire                   m_axi_wready

input  wire [ID_WIDTH-1:0]    m_axi_bid
input  wire [1:0]             m_axi_bresp
input  wire                   m_axi_bvalid
output wire                   m_axi_bready
```

AXI4 master read：

```verilog
output wire [ID_WIDTH-1:0]    m_axi_arid
output wire [ADDR_WIDTH-1:0]  m_axi_araddr
output wire [7:0]             m_axi_arlen
output wire [2:0]             m_axi_arsize
output wire [1:0]             m_axi_arburst
output wire                   m_axi_arvalid
input  wire                   m_axi_arready

input  wire [ID_WIDTH-1:0]    m_axi_rid
input  wire [255:0]           m_axi_rdata
input  wire [1:0]             m_axi_rresp
input  wire                   m_axi_rlast
input  wire                   m_axi_rvalid
output wire                   m_axi_rready
```

状态输出：

```verilog
output wire                  ddr_fifo_ready
output wire [31:0]           used_beats
output wire [31:0]           free_beats
output wire [31:0]           used_peak_beats
output wire [31:0]           wr_frame_count
output wire [31:0]           rd_frame_count
output wire [31:0]           drop_frame_count
output wire [31:0]           overflow_count
output wire [31:0]           underflow_count
output wire [31:0]           axi_wr_error_count
output wire [31:0]           axi_rd_error_count
output wire [31:0]           axi_wr_stall_count
output wire [31:0]           axi_rd_stall_count
```

### 8.2 `fnic_rx_ddr_deep_fifo_bridge_256`

该模块作为 RX path 顶层 wrapper，接口尽量贴合当前 `fnic_aurora_rx_to_xdma_bridge_256`：

```verilog
module fnic_rx_ddr_deep_fifo_bridge_256 #(
    parameter DDR_FIFO_BYTES = 32'd134217728
) (
    input  wire         aurora_clk,
    input  wire         aurora_rst,
    input  wire         aurora_enable,
    input  wire         aurora_channel_up,
    input  wire [255:0] aurora_rx_tdata,
    input  wire         aurora_rx_tvalid,

    input  wire         ddr_ui_clk,
    input  wire         ddr_ui_rst,
    input  wire         ddr_init_done,

    input  wire         xdma_clk,
    input  wire         xdma_rst,
    input  wire         xdma_enable,
    output wire [255:0] m_axis_tdata,
    output wire [31:0]  m_axis_tkeep,
    output wire         m_axis_tlast,
    output wire         m_axis_tvalid,
    input  wire         m_axis_tready,

    // AXI DDR master ports...

    // counters...
);
```

## 9. 写侧状态机

建议写侧拆成两个层次。

### 9.1 Frame admission FSM

职责：

1. 从输入 AXIS 读取第一拍。
2. 解析 `magic_type/seq/sid/length`。
3. 检查 `magic_type == 16'h5503`。
4. 检查 `length >= 16`。
5. 计算 `packet_beats`。
6. 检查 DDR ring free space。
7. 接收或丢弃整帧。

状态：

```text
WR_IDLE
WR_ACCEPT_FRAME
WR_DROP_FRAME
```

### 9.2 AXI write burst FSM

职责：

1. 从 write staging FIFO 取 beat。
2. 生成 AXI AW。
3. 连续发送 WDATA。
4. 等待 B response。
5. 提交 `wr_ptr` 和 `used_beats`。

状态：

```text
AXI_WR_IDLE
AXI_WR_AW
AXI_WR_W
AXI_WR_B
```

首版建议：

1. write staging FIFO 深度至少 2048 beats。
2. 这样一个 64-beat burst 的 AXI 写停顿不会立即反压 admission FSM。
3. 如果 staging FIFO 满，按整帧 drop 策略处理。

## 10. 读侧状态机

### 10.1 Read scheduler

职责：

1. 根据 `used_beats` 判断是否可读。
2. 读侧下游 ready 时优先保持输出连续。
3. 避免读空。
4. 支持预读到 read staging FIFO。

建议阈值：

```text
READ_START_LEVEL = 256 beats
READ_STOP_LEVEL  = 64 beats
```

### 10.2 AXI read burst FSM

状态：

```text
AXI_RD_IDLE
AXI_RD_AR
AXI_RD_R
```

职责：

1. 生成 AR burst。
2. 接收 RDATA。
3. 写入 read staging FIFO。
4. RLAST 检查。
5. RRESP 错误计数。

### 10.3 输出 AXIS

从 read staging FIFO 输出：

```verilog
m_axis_tdata
m_axis_tvalid
m_axis_tready
```

不需要产生 `tlast/tkeep`，因为下游 `fnic_xdma_rx_framer_256` 会根据 header length 生成 XDMA C2H `tlast/tkeep`。

## 11. 时钟和复位

时钟域：

| 时钟 | 说明 |
| --- | --- |
| `aurora_user_clk` | Aurora RX 输入 |
| `ddr_ui_clk` | DDR AXI master 和 ring FIFO 指针 |
| `bus_clk` | XDMA C2H 输出 |

复位策略：

1. `ddr_init_done=0` 时 DDR FIFO 不接收数据。
2. `rx_enable=0` 时清空 DDR FIFO 指针和 staging FIFO。
3. `rx_restart=1` 时清空 DDR FIFO 指针和 counter，重新开始。
4. Aurora channel down 时停止接收，并可选择清空 DDR FIFO。
5. 首版建议每次 `stream_enable` 从 0 到 1 都清空 DDR FIFO，避免旧数据残留。

CDC：

1. Aurora 到 DDR 使用成熟 async FIFO。
2. DDR 到 XDMA 使用成熟 async FIFO。
3. Counter 如果从 DDR clock 读到 bus clock，需要同步或在 `fnic_ctrl_regs` 侧采样稳定值。
4. 首版可将 DDR counter 用灰码/双触发同步到 bus clock，或用 bus clock 下的 snapshot pulse 机制。

## 12. 寄存器规划

建议沿用现有地址区间：

```text
0x0002_0000..0x0002_0fff  Aurora link 和 Aurora 数据桥状态
0x0003_0000..0x0003_0fff  XDMA RX/TX 数据桥状态
0x0004_0000..0x0004_0fff  DDR Deep FIFO 状态
```

新增 DDR FIFO 寄存器：

| 地址 | 名称 | 说明 |
| --- | --- | --- |
| `0x0004_0000` | `DDR_FIFO_STATUS` | `init_done/ready/mode/error` |
| `0x0004_0008` | `DDR_FIFO_CONFIG` | FIFO size、burst length |
| `0x0004_0010` | `DDR_FIFO_USED_BEATS` | 当前 used beats |
| `0x0004_0018` | `DDR_FIFO_FREE_BEATS` | 当前 free beats |
| `0x0004_0020` | `DDR_FIFO_USED_PEAK` | 本轮最大 used beats |
| `0x0004_0028` | `DDR_FIFO_WR_FRAMES` | 写入 DDR 的 frame 数 |
| `0x0004_0030` | `DDR_FIFO_RD_FRAMES` | 从 DDR 读出的 frame 数 |
| `0x0004_0038` | `DDR_FIFO_DROP_FRAMES` | DDR 空间不足丢帧 |
| `0x0004_0040` | `DDR_FIFO_OVERFLOWS` | DDR FIFO overflow |
| `0x0004_0048` | `DDR_FIFO_UNDERFLOWS` | 读侧 underflow |
| `0x0004_0050` | `DDR_AXI_WR_BURSTS` | AXI write burst 数 |
| `0x0004_0058` | `DDR_AXI_RD_BURSTS` | AXI read burst 数 |
| `0x0004_0060` | `DDR_AXI_WR_STALLS` | AW/W/B stall 周期 |
| `0x0004_0068` | `DDR_AXI_RD_STALLS` | AR/R stall 周期 |
| `0x0004_0070` | `DDR_AXI_WR_ERRORS` | BRESP 错误 |
| `0x0004_0078` | `DDR_AXI_RD_ERRORS` | RRESP 错误 |

RX path mode 寄存器建议：

| 地址 | 名称 | 说明 |
| --- | --- | --- |
| `0x0001_0030` | `RX_PATH_MODE` | `0=BRAM FIFO`, `1=DDR FIFO` |

首版如果不想动态切换，也可以用 Verilog parameter：

```verilog
parameter RX_USE_DDR_FIFO = 1
```

但长期建议做成寄存器或 bitstream 构建参数。

## 13. HOST 工具改造

`fnic_xdma_smoke` 增加：

```bash
--print-ddr
--rx-path bram|ddr
--expect-zero-drop
```

输出建议：

```text
ddr_fifo_start:
  status=0x...
  used=...
  free=...
  used_peak=...
  wr_frames=...
  rd_frames=...
  drops=...
  overflows=...
  underflows=...

ddr_fifo_end:
  ...

ddr_fifo_delta:
  wr_frames=...
  rd_frames=...
  drops=...
  overflows=...
  axi_wr_stalls=...
  axi_rd_stalls=...
```

带宽测试时重点看：

1. `lost_packets`
2. `aurora_drops`
3. `ddr_fifo_drops`
4. `ddr_used_peak`
5. `xdma_backpressure`
6. `ddr_axi_wr_stalls`
7. `ddr_axi_rd_stalls`

## 14. 仿真计划

### 14.1 AXI memory model

先不接真实 MIG，使用简单 AXI RAM model：

```text
fnic_axi_ram_model
```

能力：

1. 支持 AXI4 write burst。
2. 支持 AXI4 read burst。
3. 支持可配置 AW/W/AR/R ready stall。
4. 支持 RDATA 延迟。
5. 支持 BRESP/RRESP error 注入。

### 14.2 单模块仿真

| Testbench | 覆盖内容 |
| --- | --- |
| `tb_fnic_ddr_axis_fifo_256_basic` | 单帧写入、读出、数据一致 |
| `tb_fnic_ddr_axis_fifo_256_wrap` | ring buffer wrap |
| `tb_fnic_ddr_axis_fifo_256_backpressure` | 输出 backpressure，DDR 水位上升后恢复 |
| `tb_fnic_ddr_axis_fifo_256_overflow` | 空间不足时整帧丢弃 |
| `tb_fnic_ddr_axis_fifo_256_axi_stall` | AXI ready 抖动 |
| `tb_fnic_ddr_axis_fifo_256_axi_error` | BRESP/RRESP 错误计数 |

### 14.3 RX path 端到端仿真

```text
Aurora 0x5603 source
  -> deframer 0x5503
  -> DDR FIFO
  -> xdma_rx_framer
  -> AXIS sink
```

必须覆盖：

1. `length=1040`，最后一拍 `tkeep=32'h0000ffff`。
2. `length=16384`。
3. `length=32768`。
4. 连续 1000 帧无 seq jump。
5. XDMA sink backpressure。
6. DDR FIFO 先累积再排空。
7. reset/restart 清空旧数据。

## 15. 实机开发步骤

### Step 1: DDR AXI bring-up

任务：

- [x] 在 FNIC_XDMA 工程中加入 DDR4 MIG / DDR4 IP。
- [x] 配置 AXI4 user interface。
- [x] 接入 DDR4 pin constraints。
- [x] 导出 `ddr_ui_clk/ddr_ui_rst/init_calib_complete`。
- [ ] 新增 AXI DDR memory test RTL。
- [x] 新增 ILA 观察 DDR calibration/status 信号。
- [ ] 新增 ILA 观察 AXI AW/W/B/AR/R。

验收：

- [ ] `init_calib_complete=1`。
- [ ] AXI 写读递增 pattern 正确。
- [ ] 连续写读 DDR 带宽满足目标。
- [ ] 无 AXI response error。

### Step 2: DDR FIFO 模块仿真

任务：

- [x] 新增 `fnic_ddr_axis_fifo_256.v`。
- [x] 新增 AXI RAM model。
- [x] 新增 basic/backpressure 仿真。
- [x] 新增 MiB 级 AXI jitter 长仿真。
- [x] 验证 `used_beats/free_beats/used_peak`。
- [ ] 增加 dedicated wrap/near-full/overflow 仿真。
- [ ] 增加 bad magic/bad length/reset/restart 仿真。

验收：

- [ ] 数据顺序不乱。
- [ ] ring wrap 正确。
- [ ] backpressure 不丢数据。
- [ ] 空间不足时只丢整帧。

### Step 3: DDR FIFO 接入 RX bridge

任务：

- [x] 新增 `fnic_rx_ddr_deep_fifo_bridge_256.v`。
- [x] 保留当前 `fnic_aurora_rx_to_xdma_bridge_256`。
- [x] 在 `system_top.v` 中增加 RX path mode 或参数。
- [x] 接入 DDR FIFO counter 到 `fnic_ctrl_regs`。
- [ ] 更新 `fnic_xdma_smoke` 打印 DDR counter。

验收：

- [ ] BRAM FIFO mode 仍可工作。
- [ ] DDR FIFO mode 能收到 `0x5503`。
- [ ] HOST `length/seq/sid/timestamp` 正确。
- [ ] payload pattern 正确。

### Step 4: 实机低速验证

测试建议：

```text
PACKET_BYTES=16384
PACKET_GAP_CYCLES=8192
```

验收：

- [ ] 运行 10 分钟无 seq jump。
- [ ] DDR `used_peak` 有波动但不持续上涨。
- [ ] `ddr_drop_frame_cnt=0`。
- [ ] `ddr_overflow_cnt=0`。
- [ ] `axi_wr_error/axi_rd_error=0`。

### Step 5: 实机压力验证

测试矩阵：

| `PACKET_BYTES` | `PACKET_GAP_CYCLES` | 目标 |
| --- | --- | --- |
| 16384 | 8192 | 保守零丢包 |
| 16384 | 4096 | 中高负载 |
| 32768 | 8192 | 大包保守 |
| 32768 | 4096 | 当前问题复现点 |
| 32768 | 2048 | 压力边界 |

每档记录：

1. HOST throughput。
2. HOST `seq_jumps/lost_packets`。
3. Aurora `drops/overflows/seq_jumps`。
4. DDR `used_peak/drop/overflow/underflow`。
5. XDMA `backpressure`。
6. AXI DDR `wr_stall/rd_stall`。

验收：

- [ ] 在原本 4096-beat FIFO 会丢包的配置下，DDR FIFO 能把丢包降到 0。
- [ ] DDR 水位不会单调上涨到满。
- [ ] Aurora link 不掉。
- [ ] XDMA host 侧无 read timeout。

## 16. 性能估算

### 16.1 数据率

32 KiB 包，实测约 8 Gbit/s：

```text
8 Gbit/s = 1 GB/s
```

DDR4 理论带宽通常远高于 1 GB/s，但实际 AXI burst 效率、MIG 配置、时钟和仲裁会影响有效带宽。

### 16.2 FIFO 可吸收时间

128 MiB DDR FIFO 在 8 Gbit/s 输入、输出完全暂停时：

```text
128 MiB / 1 GB/s ~= 134 ms
```

如果只是输入比输出快 0.5 Gbit/s：

```text
128 MiB / 62.5 MB/s ~= 2.1 s
```

因此 DDR FIFO 对短期抖动很有效，但如果平均速率长期不平衡，仍会填满。

## 17. 风险和处理策略

| 风险 | 影响 | 策略 |
| --- | --- | --- |
| DDR MIG AXI 接口集成复杂 | 工程时序和 pin 约束风险 | 先独立 DDR AXI memory test |
| AXI burst 跨 ring end | 数据覆盖或地址错误 | burst 限制不跨 wrap |
| 写提交早于 B response | 读到未提交数据 | 首版按 B response commit |
| 输出 backpressure 导致 read staging FIFO 满 | AXI R channel 卡顿 | 读调度必须看 staging FIFO free space |
| Aurora RX 无 tready | DDR 写侧跟不上时仍会丢帧 | 保留整帧 admission 和 drop counter |
| DDR FIFO 掩盖平均速率不足 | 长测后仍会满 | 记录 `used_peak` 和水位趋势 |
| Reset 后旧数据残留 | HOST 收到旧帧或 seq jump | `stream_enable` 重新启动时清空指针 |
| 512-bit AXI pack/unpack 复杂 | 最后一拍处理出错 | 首版使用 256-bit AXI |
| 时钟域 counter 读回不稳定 | HOST 状态误判 | 使用 snapshot 或 CDC 同步 |

## 18. 推荐第一步

建议先做：

```text
AXI RAM model
  -> fnic_ddr_axis_fifo_256
  -> tb_fnic_ddr_axis_fifo_256_basic
```

原因：

1. 不依赖 Vivado MIG，开发和仿真迭代快。
2. 可以先把 ring pointer、burst、wrap、整帧 drop 逻辑打磨稳定。
3. 后续接真实 DDR 时，问题能聚焦在 MIG/AXI timing，而不是 FIFO 基本逻辑。

第一批交付物：

- [x] `fnic_ddr_axis_fifo_256.v`
- [x] `fnic_axi_ram_256_model.v`
- [x] `tb_fnic_ddr_axis_fifo_256.v`
- [x] `tb_fnic_ddr_axis_fifo_256_long.v`
- [ ] `tb_fnic_ddr_axis_fifo_256_wrap.v`
- [x] DDR FIFO register map 草案

## 19. 后续扩展

DDR RX FIFO 跑通后，可以继续扩展：

1. TX 方向 DDR FIFO：
   ```text
   HOST H2C -> DDR FIFO -> Aurora TX
   ```
2. 多 SID 分区：
   ```text
   SID0 ring, SID1 ring, ...
   ```
3. HOST 可读 DDR debug window，用于抓取异常帧。
4. timed RX/TX buffering。
5. 与 Corundum AXI DDR DMA 模块做更深复用。
