# NVMe IO Read/Write Engine Plan

## 1. Recommended Architecture

采用第一种架构：按 **命令方向** 和 **outstanding 模式** 拆成四个明确模块。

```text
rw_dual_engine
    rd_request_planner
    wr_request_planner

    cmd_transaction_one_rd
    cmd_transaction_one_wr
    cmd_transaction_mult_rd
    cmd_transaction_mult_wr

    rq_arbiter
    cq_dispatcher
    cc_arbiter
```

四个 transaction 模块分别对应：

```text
cmd_transaction_one_rd
    单 CMD 串行 NVMe Read / FPGA 读 SSD

cmd_transaction_one_wr
    单 CMD 串行 NVMe Write / FPGA 写 SSD

cmd_transaction_mult_rd
    多 CMD 并行 NVMe Read / FPGA 读 SSD

cmd_transaction_mult_wr
    多 CMD 并行 NVMe Write / FPGA 写 SSD
```

当前已有的 `cmd_transaction_one.v` 行为等价于：

```text
cmd_transaction_one_rd
```

也就是它可以作为 `cmd_transaction_one_rd.v` 的基础版本。

---

## 2. Why Split Read And Write

NVMe Read 和 NVMe Write 的 SQ/CQ 控制流程相似，但 PRP 数据方向完全不同。

### NVMe Read / FPGA 读 SSD

```text
FPGA 写 SQ tail doorbell
SSD MRd SQ entry
FPGA CC 返回 SQ entry
SSD MWr PRP data
FPGA 接收 PRP data
SSD MWr CQE
FPGA 写 CQ head doorbell
```

Read 数据面核心是：

```verilog
cq_mwr_valid -> prp_rx_valid
```

也就是 SSD 通过 PCIe Memory Write 把数据写回 FPGA/Host buffer。

### NVMe Write / FPGA 写 SSD

```text
FPGA 写 SQ tail doorbell
SSD MRd SQ entry
FPGA CC 返回 SQ entry
SSD MRd PRP data
FPGA 读取本地 TX buffer
FPGA CC 返回 PRP data
SSD MWr CQE
FPGA 写 CQ head doorbell
```

Write 数据面核心是：

```verilog
cq_mrd_valid -> prp_tx_req -> prp_tx_data -> axis_cc
```

也就是 SSD 通过 PCIe Memory Read 读取 FPGA/Host buffer，FPGA 需要用 Completion with Data 返回写入数据。

因此不建议把 Read 和 Write 强行塞进同一个 transaction 状态机。拆分后每个模块的状态机更短，ILA 更清楚，后续仿真和定位问题也更直接。

---

## 3. Module Responsibilities

## 3.1 cmd_transaction_one_rd

单 CMD 串行 Read transaction。

当前 `cmd_transaction_one.v` 已经实现该方向的主要流程：

```text
IDLE
    -> 写 SQ tail doorbell
    -> 等 SSD MRd SQ entry
    -> CC 返回 64B SQ entry
    -> 接收 SSD MWr PRP data
    -> 接收 SSD MWr CQE
    -> 写 CQ head doorbell
    -> DONE
```

主要接口：

```verilog
input               cmd_valid;
output              cmd_ready;
input  [7:0]        cmd_cid;
input  [63:0]       cmd_sq_addr;
input  [63:0]       cmd_prp1_addr;
input  [31:0]       cmd_prp1_len;
input  [511:0]      cmd_context;

output              prp_valid;
output [63:0]       prp_addr;
output [255:0]      prp_data;
output [31:0]       prp_keep;
output              prp_last;
```

后续建议：

```text
1. 将 cmd_transaction_one.v 复制/重命名为 cmd_transaction_one_rd.v
2. 保留原文件或做 wrapper，避免已有工程立即断链
3. 后续补 completion phase tag 检查
```

## 3.2 cmd_transaction_one_wr

单 CMD 串行 Write transaction。

它应复用 one_rd 的控制框架，但 PRP 数据面改成 TX。

目标流程：

```text
IDLE
    -> 写 SQ tail doorbell
    -> 等 SSD MRd SQ entry
    -> CC 返回 64B SQ entry
    -> 等 SSD MRd PRP data
    -> 请求本地 TX buffer
    -> CC 多拍返回 PRP data
    -> 接收 SSD MWr CQE
    -> 写 CQ head doorbell
    -> DONE
```

建议新增 TX PRP 接口：

```verilog
output              prp_tx_req_valid;
output [63:0]       prp_tx_req_addr;
output [9:0]        prp_tx_req_len_dw;
input               prp_tx_valid;
input  [255:0]      prp_tx_data;
output              prp_tx_ready;
```

关键点：

```text
1. SSD MRd SQ entry 和 SSD MRd PRP data 都来自 cq_mrd_valid
2. 需要用地址区分 SQ entry 读取和 PRP data 读取
3. PRP TX 必须支持多拍 burst
4. axis_cc 本身可以发多拍 completion data，transaction 模块需要持续喂 cpld_valid/cpld_data
```

## 3.3 cmd_transaction_mult_rd

多 CMD 并行 Read transaction。

目标：

```text
1. 从 rd_request_planner 接收多条 Read CMD
2. 分配 CID
3. 建立 context table
4. 生成 SQ entry
5. 写 PRP List
6. 写 SQ tail doorbell
7. 响应 SSD MRd SQ entry
8. 接收 SSD MWr PRP data
9. 接收 SSD MWr CQE
10. 释放 CID
11. 写 CQ head doorbell
```

Read 多 outstanding 的数据面：

```verilog
cq_mwr_valid -> prp_rx_valid
```

当前 `cmd_transaction_mult.v` 已包含多 outstanding 的基础骨架。后续建议拆分时：

```text
1. 保留 CID allocator / context table / SQ entry builder
2. 保留 sq_slot -> cid 的地址解码机制
3. 保留 completion parser / CQ head doorbell
4. 移除或裁剪 write-only 的 prp_tx 逻辑
5. 输出 PRP RX 数据流给读数据后端
```

## 3.4 cmd_transaction_mult_wr

多 CMD 并行 Write transaction。

目标：

```text
1. 从 wr_request_planner 接收多条 Write CMD
2. 分配 CID
3. 建立 context table
4. 生成 SQ entry
5. 写 PRP List
6. 写 SQ tail doorbell
7. 响应 SSD MRd SQ entry
8. 响应 SSD MRd PRP data
9. 从本地 TX buffer/FIFO/BRAM/DMA 取数据
10. CC 多拍返回 PRP data
11. 接收 SSD MWr CQE
12. 释放 CID
13. 写 CQ head doorbell
```

Write 多 outstanding 的数据面：

```verilog
cq_mrd_valid -> prp_tx_req -> prp_tx_data -> axis_cc
```

关键点：

```text
1. cq_mrd_valid 需要区分 SQ entry 读取和 PRP data 读取
2. SQ entry 读取用 SQ address decode
3. PRP data 读取用 PRP address range / buffer mapping decode
4. PRP TX 需要支持多拍 burst
5. 多 outstanding 下需要用 tag/context 关联请求
```

当前 `cmd_transaction_mult.v` 已经加入：

```text
1. sq_slot -> cid 直接查表，避免 64 路地址比较
2. PRP TX burst 基础流程
```

后续可作为 `cmd_transaction_mult_wr.v` 的基础版本之一。

---

## 4. request_planner

planner 只负责把一个大请求拆成多条 NVMe CMD，不执行 PCIe/NVMe transaction。

建议分别实现：

```text
rd_request_planner
wr_request_planner
```

统一输出 command descriptor stream：

```verilog
output              cmd_valid;
input               cmd_ready;

output [7:0]        cmd_opcode;
output [63:0]       cmd_slba;
output [15:0]       cmd_nlb;
output [63:0]       cmd_prp1;
output [63:0]       cmd_prp2;
output [31:0]       cmd_bytes;
output              cmd_last;
```

planner 依赖 NVMe Identify 参数：

```verilog
input [15:0]        nvme_mqes;
input [7:0]         nvme_mdts;
input [3:0]         nvme_mpsmin;
input [7:0]         nvme_lbads;
input [63:0]        nvme_nsze;
```

核心计算：

```text
LBA size      = 2 ^ LBADS
Page size     = 2 ^ (12 + MPSMIN)
Max CMD bytes = 2 ^ (12 + MDTS)
NLB           = bytes / LBA size - 1
CMD count     = ceil(total bytes / max_cmd_bytes)
```

第一版可以限制：

```text
1. PRP 地址 4KB 对齐
2. PRP 页面连续
3. 每条 CMD 不跨超过一个 PRP List page
```

---

## 5. rw_dual_engine

顶层负责读写请求调度和模式选择。

建议外部接口：

```verilog
input               rd_start;
input  [63:0]       rd_start_lba;
input  [31:0]       rd_byte_len;
input  [63:0]       rd_buf_base;
output              rd_done;

input               wr_start;
input  [63:0]       wr_start_lba;
input  [31:0]       wr_byte_len;
input  [63:0]       wr_buf_base;
output              wr_done;

input               mode_multi;
```

内部选择：

```text
mode_multi = 0:
    rd_request_planner -> cmd_transaction_one_rd
    wr_request_planner -> cmd_transaction_one_wr

mode_multi = 1:
    rd_request_planner -> cmd_transaction_mult_rd
    wr_request_planner -> cmd_transaction_mult_wr
```

---

## 6. PCIe AXIS Arbitration

如果读写两个队列同时存在，必须在 rw_dual_engine 或更上层加入仲裁/分发。

### RQ Arbiter

多个模块可能同时发 RQ：

```text
cmd_transaction_one_rd / wr
cmd_transaction_mult_rd / wr
```

RQ 用于：

```text
1. SQ tail doorbell MWr
2. CQ head doorbell MWr
3. PRP List MWr
```

### CQ Dispatcher

SSD 发来的 CQ 请求需要分发给正确模块：

```text
MRd SQ entry      -> 对应 rd/wr transaction
MRd PRP data      -> write transaction
MWr PRP data      -> read transaction
MWr CQE           -> 对应 rd/wr transaction
```

建议第一版先用地址范围分发：

```text
SQ ring address range
CQ ring address range
Read PRP buffer range
Write PRP buffer range
```

### CC Arbiter

多个模块可能同时返回 CC：

```text
1. SQ entry completion
2. Write PRP data completion
```

需要仲裁后连接到 PCIe `s_axis_cc_*`。

---

## 7. Suggested File Evolution

当前目录建议演进为：

```text
io_wr_rd/
    rw_dual_engine.v
    rd_request_planner.v
    wr_request_planner.v

    cmd_transaction_one_rd.v
    cmd_transaction_one_wr.v
    cmd_transaction_mult_rd.v
    cmd_transaction_mult_wr.v

    rq_arbiter.v
    cq_dispatcher.v
    cc_arbiter.v
```

迁移步骤：

```text
1. 复制当前 cmd_transaction_one.v 为 cmd_transaction_one_rd.v
2. 新建 cmd_transaction_one_wr.v
3. 将当前 cmd_transaction_mult.v 拆成 cmd_transaction_mult_rd.v 和 cmd_transaction_mult_wr.v
4. 保留旧文件作为过渡 wrapper 或临时验证入口
5. 补齐 rd/wr planner
6. 补 rw_dual_engine 仲裁和分发
```

---

## 8. Current Status

当前状态：

```text
cmd_transaction_one.v
    已实现单 CMD 串行 NVMe Read / FPGA 读 SSD 基础流程

cmd_transaction_mult.v
    已实现多 outstanding 基础骨架
    已加入 sq_slot -> cid 地址解码
    已加入 PRP TX burst 基础流程

tb_cmd_transaction_mult.v
    已覆盖 SQ 地址解码和 PRP TX burst
```

下一步建议：

```text
1. 先复制 cmd_transaction_one.v 为 cmd_transaction_one_rd.v
2. 编写 cmd_transaction_one_wr.v
3. 再拆分 cmd_transaction_mult_rd.v / cmd_transaction_mult_wr.v
```
/////记录

lbaf0_lbads ,+9
selected_lbads ,9
mdts,7
namespace_count,1
active_namespace_id,1
namespace_size,2000409264
formatted_lba_size,
lbads,9
lba_size_bytes,512
