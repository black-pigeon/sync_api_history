# pcie_init.v 设计说明

## 目标

`pcie_init.v` 用于将原来的 `rootport_config.v` 与 `pice_initial.v` 合并为一个统一的 PCIe 初始化模块，完成最小可用的 RC + EP 初始化。

本模块只关注 PCIe 层初始化，不负责后续 NVMe 控制器寄存器初始化。

本版目标包括：

- RC 自身 PCIe capability 扫描
- RC 自身关键能力读取
- EP 类型检查，确认目标为 NVMe SSD
- EP capability 链扫描
- RC / EP 公共 MPS 计算
- EP PCIe capability 配置
- RC PCIe capability 回写
- EP BAR 配置
- RC / EP command 打开

本版明确不包含：

- MSI capability 扫描
- MSI-X capability 扫描
- MSI-X table 写入
- MSI-X enable


## 设计边界

结合 [rc_axis_rx.v](D:/A4_Temp_Code_AI/rtl/self/pcie_axis_if/rc_axis_rx.v:1) 和 [rq_axis_tx.v](D:/A4_Temp_Code_AI/rtl/self/pcie_axis_if/rq_axis_tx.v:1) 来看，这个初始化过程只会用到两条 PCIe AXIS 通道：

- `RQ`：发送配置读写请求
- `RC`：接收 Completion / Completion with Data

因此，`pcie_init.v` 内部建议只实例化两个子模块：

- `axis_rq`
- `axis_rc`

也就是说，初始化阶段不需要：

- `CQ`
- `CC`

因为当前流程里没有 EP 主动发到 FPGA 的 requester request，也没有 FPGA 返回给外部 requester 的 completion。


## 推荐总体结构

`pcie_init.v` 建议包含三部分：

### 1. RC cfg_mgmt 访问控制

用于访问 RC 自身配置空间，完成：

- RC capability 扫描
- RC Device Capability / Device Control / Link Control 读取
- RC Device Control 回写
- RC Command 回写


### 2. `axis_rq` 实例

通过事务级输入驱动 [rq_axis_tx.v](D:/A4_Temp_Code_AI/rtl/self/pcie_axis_if/rq_axis_tx.v:1)，发送 EP 配置请求。

上层不直接手工拼 RQ TLP，而是由 `pcie_init.v` 内部产生：

- `req_valid`
- `req_type`
- `req_addr`
- `req_len_dw`
- `req_tag`
- `req_data`

交给 `axis_rq` 统一打包。


### 3. `axis_rc` 实例

通过 [rc_axis_rx.v](D:/A4_Temp_Code_AI/rtl/self/pcie_axis_if/rc_axis_rx.v:1) 对 RC Completion 做轻量解析，输出：

- `cpl_valid`
- `cpl_tag`
- `cpl_status`
- `cpl_succeed`
- `cpl_data`

`pcie_init.v` 状态机基于这些轻量信号来判断配置读写结果，而不再直接处理原始 `m_axis_rc_tdata/tkeep/tuser`。


## 建议端口

合并后建议 `pcie_init.v` 对上层暴露的端口按下面几组组织。

### 1. 时钟、复位、启动状态

```verilog
input  wire         user_clk,
input  wire         reset,
input  wire         init_start,
output reg          init_done,
output reg          init_busy,
output reg          init_error
```

说明：

- `init_start`：初始化启动脉冲
- `init_done`：整个 RC + EP PCIe 初始化完成脉冲
- `init_busy`：状态机运行中
- `init_error`：初始化异常


### 2. RC cfg_mgmt 接口

```verilog
output wire [9:0]   cfg_mgmt_addr,
output wire [7:0]   cfg_mgmt_function_number,
output reg          cfg_mgmt_write,
output reg  [31:0]  cfg_mgmt_write_data,
output wire [3:0]   cfg_mgmt_byte_enable,
output reg          cfg_mgmt_read,
input  wire [31:0]  cfg_mgmt_read_data,
input  wire         cfg_mgmt_read_write_done,
output wire         cfg_mgmt_debug_access
```

说明：

- 这组端口用于访问 RC 自身配置空间
- `cfg_mgmt_function_number` 固定为 `8'd0`
- `cfg_mgmt_debug_access` 固定为 `1'b0`


### 3. RQ AXIS 原始接口

这是接到 PCIe 硬核 `s_axis_rq` 的接口，同时也是 `axis_rq` 子模块的输出。

```verilog
output wire [255:0] s_axis_rq_tdata,
output wire [61:0]  s_axis_rq_tuser,
output wire         s_axis_rq_tlast,
output wire [7:0]   s_axis_rq_tkeep,
output wire         s_axis_rq_tvalid,
input  wire [3:0]   s_axis_rq_tready
```

说明：

- `pcie_init.v` 内部不直接拼这组信号
- 建议由内部实例化的 `axis_rq` 输出


### 4. RC AXIS 原始接口

这是接自 PCIe 硬核 `m_axis_rc` 的接口，同时也是 `axis_rc` 子模块的输入。

```verilog
input  wire [255:0] m_axis_rc_tdata,
input  wire [7:0]   m_axis_rc_tkeep,
input  wire         m_axis_rc_tlast,
input  wire         m_axis_rc_tvalid,
output wire         m_axis_rc_tready,
input  wire [74:0]  m_axis_rc_tuser
```

说明：

- `m_axis_rc_tready` 建议直接由内部 `axis_rc` 给出
- 当前 `rc_axis_rx.v` 是轻量化 completion parser，适合本初始化流程


### 5. 固定身份与地址信息

建议保留以下上层输入或参数：

```verilog
input  wire [15:0] req_bdf_id,
input  wire [15:0] target_bdf_id,
input  wire [7:0]  req_tag_id
```

建议参数化：

```verilog
parameter [31:0] EP_BAR0_ADDR = 32'h0400_0060;
parameter [31:0] EP_BAR1_ADDR = 32'h0000_0000;
```

说明：

- `req_bdf_id`：RC 侧 requester BDF
- `target_bdf_id`：目标 SSD 的 BDF
- `req_tag_id`：初始化流程统一使用的 request tag
- 如果系统 BAR 地址固定，优先做参数而不是上层动态输入


## 不建议继续暴露的端口

合并后下面这些端口不建议再对上层保留：

- `start_scan_root`
- `scan_root_end`
- `start_set_root`
- `set_root_end`
- `rc_mps`
- `rc_rcb`
- `final_mps`
- `check_class_code_done`
- `check_class_code_error`
- `class_code`
- `revision_id`
- `Cpl_valid`
- `Cpld_valid`
- `Cpld_sof`
- `Cpld_eof`
- `Cpld_keep`
- `Cpld_data`

原因：

- 前一组是拆模块后的中间握手信号
- 后一组是旧版 RC completion 原始解析风格
- 合并后统一内部化即可

如果需要调试，建议只额外保留：

```verilog
output reg [7:0] debug_state
```


## 内部建议实例化关系

### 1. `axis_rq`

建议内部事务接口如下：

```verilog
reg         rq_req_valid;
reg  [2:0]  rq_req_type;
reg  [63:0] rq_req_addr;
reg  [9:0]  rq_req_len_dw;
reg  [7:0]  rq_req_tag;
reg  [31:0] rq_req_data;
```

对应 [rq_axis_tx.v](D:/A4_Temp_Code_AI/rtl/self/pcie_axis_if/rq_axis_tx.v:1) 的输入：

- `req_valid`
- `req_type`
- `req_addr`
- `req_len_dw`
- `req_tag`
- `req_data`

初始化阶段实际只会用到：

- `REQ_CFG_RD`
- `REQ_CFG_WR`

不会用到：

- `REQ_MRD`
- `REQ_MWR`


### 2. `axis_rc`

建议内部直接接收：

```verilog
wire        cpl_valid;
wire [7:0]  cpl_tag;
wire [2:0]  cpl_status;
wire        cpl_succeed;
wire [63:0] cpl_data;
```

初始化状态机应以这 5 个信号为准，不再依赖旧版：

- `Cpl_valid`
- `Cpld_valid`
- `Cpld_keep`
- `Cpld_sof`


## 初始化流程修正

由于现在明确采用 `axis_rq + axis_rc` 的轻量接口，初始化过程也要按“发一个配置请求，等一个 completion 结果”的方式来描述。

整个流程建议如下。

### Step 1: IDLE

等待 `init_start`。


### Step 2: SCAN_RC_CAP

通过 `cfg_mgmt_read` 从 RC 配置空间 `0x34` 开始扫描 capability 链：

- 找到 `Capability ID = 8'h10`
- 保存 `rc_pcie_cap_point`

这一段完全走 `cfg_mgmt_*`，与 `axis_rq/axis_rc` 无关。


### Step 3: RD_RC_PCIE_CAP

读取 RC PCIe capability 关键寄存器：

- `rc_pcie_cap_point + 8'h04`，取 `rc_mps_reg`
- `rc_pcie_cap_point + 8'h08`，保存 `rc_dev_ctrl_reg`
- `rc_pcie_cap_point + 8'h10`，取 `rc_rcb_reg`


### Step 4: EP_RD_CLASS_CODE

通过内部 `axis_rq` 发出一次 `REQ_CFG_RD`：

- `req_addr = 12'h008`
- `req_len_dw = 10'd1`
- `req_tag = req_tag_id`

等待 `axis_rc` 输出：

- `cpl_valid = 1`
- `cpl_succeed = 1`

收到后，从 `cpl_data[31:0]` 解析：

- `revision_id`
- `class_code`

检查：

```verilog
class_code == 24'h020801
```

若不是 NVMe，则进入错误状态。


### Step 5: EP_SCAN_CAP

通过 `axis_rq` 连续发起 `REQ_CFG_RD`，从 EP 配置空间 `0x34` 开始扫描 capability 链。

每次流程都是：

1. 发一个 `REQ_CFG_RD`
2. 等 `cpl_valid && cpl_succeed`
3. 从 `cpl_data[31:0]` 取出：
   - 当前 capability id
   - next capability pointer

目标只保留一个：

- 找到 `Capability ID = 8'h10`
- 保存 `ep_pcie_cap_point`

本版扫描到这里就够了，不再关注 MSI / MSI-X。


### Step 6: EP_EN_CMD

通过 `axis_rq` 发出一次 `REQ_CFG_WR`：

- 地址：`0x04`
- 数据：`32'h0000_0007`

然后等待 `cpl_valid && cpl_succeed`。

这一步是给 EP 打开：

- IO Space Enable
- Memory Space Enable
- Bus Master Enable


### Step 7: EP_RD_MPS

通过 `axis_rq` 发出一次 `REQ_CFG_RD`：

- 地址：`ep_pcie_cap_point + 8'h04`

等待 `cpl_valid && cpl_succeed` 后，从 `cpl_data[31:0]` 读取 EP 支持的 MPS。

然后计算：

```verilog
final_mps_reg = (ep_mps_reg >= rc_mps_reg) ? rc_mps_reg : ep_mps_reg;
```


### Step 8: EP_SET_DEV_CTRL

通过 `axis_rq` 发出一次 `REQ_CFG_WR`：

- 地址：`ep_pcie_cap_point + 8'h08`
- 数据：按原工程 `pice_initial.v` 的写法组织

这一拍的核心目标是：

- 将 EP 的 MPS 设为 `final_mps_reg`

等待 `cpl_valid && cpl_succeed`。


### Step 9: EP_SET_LNK_CTRL

通过 `axis_rq` 发出一次 `REQ_CFG_WR`：

- 地址：`ep_pcie_cap_point + 8'h10`
- 数据中写入 `rc_rcb_reg`

等待 `cpl_valid && cpl_succeed`。

这一步的目标是让 EP 的 RCB 配置与 RC 保持一致。


### Step 10: EP_SET_BAR0

通过 `axis_rq` 发出一次 `REQ_CFG_WR`：

- 地址：`0x10`
- 数据：`EP_BAR0_ADDR`

等待 `cpl_valid && cpl_succeed`。


### Step 11: EP_SET_BAR1

通过 `axis_rq` 发出一次 `REQ_CFG_WR`：

- 地址：`0x14`
- 数据：`EP_BAR1_ADDR`

等待 `cpl_valid && cpl_succeed`。


### Step 12: RC_SET_DEV_CTRL

回到 RC 自身配置空间，通过 `cfg_mgmt_write` 写：

- `rc_pcie_cap_point + 8'h08`

写入数据建议沿用原 `rootport_config.v` 的方式：

```verilog
{rc_dev_ctrl_reg[31:8], final_mps_reg, rc_dev_ctrl_reg[4:0]}
```

即只修改 MPS 位，其余位保持原值。


### Step 13: RC_EN_CMD

通过 `cfg_mgmt_write` 向 RC `0x04` 写：

```verilog
32'h0000_0007
```

打开：

- IO Space Enable
- Memory Space Enable
- Bus Master Enable


### Step 14: DONE

拉高 `init_done`，表示整个 PCIe 初始化结束。


## 推荐状态定义

建议状态机整理为：

```verilog
localparam ST_IDLE            = 5'd0;
localparam ST_SCAN_RC_CAP     = 5'd1;
localparam ST_RD_RC_PCIE_CAP  = 5'd2;
localparam ST_EP_RD_CLASS     = 5'd3;
localparam ST_EP_SCAN_CAP     = 5'd4;
localparam ST_EP_EN_CMD       = 5'd5;
localparam ST_EP_RD_MPS       = 5'd6;
localparam ST_EP_SET_DEV_CTRL = 5'd7;
localparam ST_EP_SET_LNK_CTRL = 5'd8;
localparam ST_EP_SET_BAR0     = 5'd9;
localparam ST_EP_SET_BAR1     = 5'd10;
localparam ST_RC_SET_DEV_CTRL = 5'd11;
localparam ST_RC_EN_CMD       = 5'd12;
localparam ST_DONE            = 5'd13;
localparam ST_ERR             = 5'd14;
```


## 事务划分修正

整个模块内部应明确分成两条事务路径。

### 1. RC 自访问路径

通过 `cfg_mgmt_*` 完成：

- RC capability 扫描
- RC capability 读取
- RC Device Control 回写
- RC Command 回写


### 2. EP 配置访问路径

通过 `axis_rq + axis_rc` 完成：

- EP class code 读取
- EP capability 扫描
- EP Device Cap 读取
- EP Device Control 写入
- EP Link Control 写入
- EP BAR0 / BAR1 写入
- EP Command 写入

注意这里不再写成旧版的：

- `axis_tx_* + Cpld_*`

因为在新的设计边界里，`pcie_init.v` 只应依赖已经封装好的：

- `axis_rq`
- `axis_rc`


## 明确删除的内容

相较于 `pice_initial.v`，本版不仅删除 MSI-X 相关逻辑，也删除旧版 RC completion 原始接口依赖。

明确不再使用：

- `Cpl_valid`
- `Cpld_valid`
- `Cpld_sof`
- `Cpld_eof`
- `Cpld_keep`
- `Cpld_data`
- `msi_cap_point`
- `msix_cap_point`
- `msix_cap_point_off4`
- `msix_cap_point_off8`
- `rd_msix_cnt`
- `msix_table_size`
- `msix_table_offset`
- `msix_pba_offset`
- `msix_table_bir`
- `msix_pba_bir`
- `func_mask`
- `msix_enable`
- `wr_msix_table_flag`
- `wr_msix_table_cnt`
- `wr_msix_data`
- `wr_msix_byte_addr`
- `wr_msg_ctrl_flag`
- `RD_MSIX`
- `SET_MSIX`


## 设计建议

### 1. completion 判定统一用 `cpl_valid + cpl_succeed`

不要再混用旧版：

- `Cpl_valid`
- `Cpld_valid`

新的判断方式统一为：

- `cpl_valid = 1`：收到一条 completion
- `cpl_succeed = 1`：completion status 成功

否则进入 `ST_ERR`。


### 2. `axis_rq` 只作为组包器使用

`pcie_init.v` 自己只负责产生事务级请求：

- 读哪个地址
- 写哪个地址
- 写什么数据

真正的 AXIS RQ 打包工作交给 `axis_rq`。

这样状态机不会和 TLP 字段拼装搅在一起。


### 3. capability 扫描只保留 PCIe capability

初始化最小目标已经很明确，就是完成 RC 与 EP 的基础 PCIe 可用性配置。

所以 capability 链中只关心：

- `ID = 8'h10`

其他 capability 统一跳过。


### 4. 中间握手全部内部化

原来的：

- `scan_root_end`
- `start_set_root`
- `set_root_end`
- `final_mps`

都属于拆分模块时代的桥接信号。  
合并为单一 `pcie_init.v` 后，应通过内部状态推进替代。


## 最终理解

合并后的 `pcie_init.v` 可以理解为一个“仅依赖 RC / RQ 两条 AXIS 配置通道的最小 PCIe 初始化控制器”：

1. 通过 `cfg_mgmt` 读取并配置 RC 自己
2. 通过 `axis_rq` 向 EP 发起配置读写
3. 通过 `axis_rc` 接收并解析 Completion
4. 协调 RC 与 EP 的 MPS / RCB
5. 打开双方 command
6. 配置 EP BAR
7. 为后续 NVMe 控制器初始化创造条件

它完成的是 PCIe 层 bring-up，不包含 MSI-X 初始化，也不包含 NVMe Admin Queue 初始化。

