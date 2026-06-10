`timescale 1ns / 1ps

module cmd_transaction_mult_wr #
(
    parameter          [15:0] RC_BDF_ID          = 16'h0000,
    parameter          [15:0] EP_BDF_ID          = 16'h0100,
    parameter integer         QDEPTH             = 64,
    parameter integer         QUEUE_SIZE         = 64,
    parameter          [15:0] SQID               = 16'd1,
    parameter          [15:0] CQID               = 16'd1,
    parameter          [63:0] PRP_LIST_BASE      = 64'h0000_0001_8000_0000,
    parameter integer         PRP_LIST_STRIDE    = 4096,
    parameter integer         PAGE_SHIFT         = 12,
    parameter                 PRP_LIST_ENABLE    = 1'b1
)
(
    input  wire         clk,
    input  wire         rst_n,

    input  wire         enable,

    input  wire         cmd_valid,
    output wire         cmd_ready,
    input  wire [7:0]   cmd_opcode,
    input  wire [63:0]  cmd_slba,
    input  wire [15:0]  cmd_nlb,
    input  wire [63:0]  cmd_prp1,
    input  wire [63:0]  cmd_prp2,
    input  wire [31:0]  cmd_bytes,
    input  wire         cmd_last,

    input  wire [31:0]  nsid,
    input  wire [63:0]  sq_base_addr,
    input  wire [63:0]  cq_base_addr,
    input  wire [63:0]  sq_tail_db_addr,
    input  wire [63:0]  cq_head_db_addr,

    output reg          all_done,
    output reg          cmd_accept,
    output reg  [7:0]   cmd_accept_cid,
    output reg          cpl_valid,
    output reg          cpl_error,
    output reg  [15:0]  cpl_sq_head,
    output reg  [15:0]  cpl_status,
    output reg  [15:0]  cpl_cid,

    output reg          prp_tx_req_valid,
    output reg  [63:0]  prp_tx_req_addr,
    output reg  [9:0]   prp_tx_req_len_dw,
    input  wire         prp_tx_valid,
    input  wire [255:0] prp_tx_data,
    output wire         prp_tx_ready,

    output wire [255:0] s_axis_rq_tdata,
    output wire [61:0]  s_axis_rq_tuser,
    output wire         s_axis_rq_tlast,
    output wire [7:0]   s_axis_rq_tkeep,
    output wire         s_axis_rq_tvalid,
    input  wire [3:0]   s_axis_rq_tready,

    input  wire [255:0] m_axis_cq_tdata,
    input  wire         m_axis_cq_tlast,
    input  wire         m_axis_cq_tvalid,
    input  wire [87:0]  m_axis_cq_tuser,
    input  wire [7:0]   m_axis_cq_tkeep,
    output wire         m_axis_cq_tready,

    output wire [255:0] s_axis_cc_tdata,
    output wire [7:0]   s_axis_cc_tkeep,
    output wire         s_axis_cc_tlast,
    output wire         s_axis_cc_tvalid,
    output wire [32:0]  s_axis_cc_tuser,
    input  wire         s_axis_cc_tready

);

localparam [2:0] REQ_MWR = 3'd3;

localparam [2:0] RQ_IDLE        = 3'd0;
localparam [2:0] RQ_PRP_LIST    = 3'd1;
localparam [2:0] RQ_SQ_DB       = 3'd2;
localparam [2:0] RQ_CQ_DB       = 3'd3;

localparam [2:0] CC_IDLE        = 3'd0;
localparam [2:0] CC_SQ_LO       = 3'd1;
localparam [2:0] CC_SQ_HI       = 3'd2;
localparam [2:0] CC_PRP_WAIT    = 3'd3;
localparam [2:0] CC_PRP_SEND    = 3'd4;

localparam [7:0]  QDEPTH_U8      = QDEPTH;
localparam [15:0] QDEPTH_U16     = QDEPTH;
localparam [15:0] QUEUE_SIZE_U16 = QUEUE_SIZE;
localparam integer MRD_FIFO_DEPTH = 256;
localparam integer MRD_FIFO_AW    = 8;
localparam [MRD_FIFO_AW:0] MRD_FIFO_DEPTH_COUNT = MRD_FIFO_DEPTH[MRD_FIFO_AW:0];
localparam integer MWR_FIFO_DEPTH = 64;
localparam integer MWR_FIFO_AW    = 6;
localparam [MWR_FIFO_AW:0] MWR_FIFO_DEPTH_COUNT = MWR_FIFO_DEPTH[MWR_FIFO_AW:0];

integer i;

reg  [7:0]   alloc_ptr_reg;
reg  [15:0]  active_count_reg;
reg  [15:0]  sq_tail_reg;
reg  [15:0]  cq_head_reg;

reg          ctx_valid       [0:QDEPTH-1];
reg          ctx_submitted   [0:QDEPTH-1];
reg          ctx_last        [0:QDEPTH-1];
reg  [63:0]  ctx_sq_addr     [0:QDEPTH-1];
reg  [15:0]  ctx_sq_slot     [0:QDEPTH-1];
reg  [15:0]  ctx_sq_tail_db   [0:QDEPTH-1];
reg  [63:0]  ctx_prp1        [0:QDEPTH-1];
reg  [63:0]  ctx_prp2        [0:QDEPTH-1];
reg  [31:0]  ctx_bytes       [0:QDEPTH-1];
reg  [511:0] ctx_sq_entry    [0:QDEPTH-1];
reg          ctx_prp_list    [0:QDEPTH-1];
reg  [15:0]  ctx_prp_total   [0:QDEPTH-1];
reg  [15:0]  ctx_prp_sent    [0:QDEPTH-1];

reg          sq_slot_valid   [0:QUEUE_SIZE-1];
reg  [7:0]   sq_slot_cid     [0:QUEUE_SIZE-1];

reg  [2:0]   rq_state_reg;
reg  [7:0]   rq_scan_reg;
reg  [7:0]   rq_cid_reg;
reg          rq_req_valid_reg;
reg  [2:0]   rq_req_type_reg;
reg  [63:0]  rq_req_addr_reg;
reg  [9:0]   rq_req_len_dw_reg;
reg  [7:0]   rq_req_tag_reg;
reg  [63:0]  rq_req_data_reg;
reg          rq_issue_started_reg;

reg          cq_db_pending_reg;
reg  [7:0]   cq_db_tag_reg;
reg  [31:0]  cq_db_data_reg;

reg  [2:0]   cc_state_reg;
reg  [7:0]   cc_req_tag_reg;
reg  [7:0]   cc_req_cid_reg;
reg  [63:0]  cc_req_addr_reg;
reg  [9:0]   cc_req_len_dw_reg;
reg  [9:0]   cc_tx_rem_dw_reg;
reg          cc_cpld_valid_reg;
reg  [7:0]   cc_cpld_tag_reg;
reg  [9:0]   cc_cpld_len_dw_reg;
reg  [255:0] cc_cpld_data_reg;

wire         alloc_slot_free_w;
wire         rq_done_w;
wire         rq_can_start_w;

wire         raw_cq_mrd_valid;
wire [63:0]  raw_cq_mrd_addr;
wire [9:0]   raw_cq_mrd_len_dw;
wire [7:0]   raw_cq_mrd_tag;
wire         raw_cq_mwr_valid;
wire [63:0]  raw_cq_mwr_addr;
wire [9:0]   raw_cq_mwr_len_dw;
wire [255:0] raw_cq_mwr_data;
wire [31:0]  raw_cq_mwr_keep;
wire         raw_cq_mwr_last;

wire         cq_mrd_valid;
wire [63:0]  cq_mrd_addr;
wire [9:0]   cq_mrd_len_dw;
wire [7:0]   cq_mrd_tag;
wire         cq_mwr_valid;
wire [63:0]  cq_mwr_addr;
wire [9:0]   cq_mwr_len_dw;
wire [255:0] cq_mwr_data;
wire [31:0]  cq_mwr_keep;
wire         cq_mwr_last;

wire [63:0]  accept_prp2_w;
wire [63:0]  accept_sq_addr_w;
wire [15:0]  accept_prp_total_w;
wire         accept_need_prp_list_w;
wire [15:0]  sq_tail_next_w;
wire [63:0]  cq_mrd_sq_offset_w;
wire [15:0]  cq_mrd_sq_slot_w;
wire         cq_mrd_sq_in_range_w;
wire         cq_mrd_sq_hit_w;
wire [7:0]   cq_mrd_sq_cid_w;
wire         mrd_fifo_pop_w;
wire         mrd_fifo_push_w;
wire         mwr_fifo_pop_w;
wire         mwr_fifo_push_w;

reg  [63:0]  mrd_fifo_addr [0:MRD_FIFO_DEPTH-1];
reg  [9:0]   mrd_fifo_len_dw [0:MRD_FIFO_DEPTH-1];
reg  [7:0]   mrd_fifo_tag [0:MRD_FIFO_DEPTH-1];
reg  [MRD_FIFO_AW-1:0] mrd_fifo_wr_ptr;
reg  [MRD_FIFO_AW-1:0] mrd_fifo_rd_ptr;
reg  [MRD_FIFO_AW:0]   mrd_fifo_count;

reg  [63:0]  mwr_fifo_addr [0:MWR_FIFO_DEPTH-1];
reg  [9:0]   mwr_fifo_len_dw [0:MWR_FIFO_DEPTH-1];
reg  [255:0] mwr_fifo_data [0:MWR_FIFO_DEPTH-1];
reg  [31:0]  mwr_fifo_keep [0:MWR_FIFO_DEPTH-1];
reg          mwr_fifo_last [0:MWR_FIFO_DEPTH-1];
reg  [MWR_FIFO_AW-1:0] mwr_fifo_wr_ptr;
reg  [MWR_FIFO_AW-1:0] mwr_fifo_rd_ptr;
reg  [MWR_FIFO_AW:0]   mwr_fifo_count;

assign alloc_slot_free_w     = !ctx_valid[alloc_ptr_reg];
assign cmd_ready             = enable && alloc_slot_free_w && (active_count_reg < QDEPTH_U16);
assign rq_done_w             = s_axis_rq_tvalid && s_axis_rq_tready[0];
assign rq_can_start_w        = s_axis_rq_tready[0] && !s_axis_rq_tvalid && !rq_issue_started_reg;
assign prp_tx_ready          = (cc_state_reg == CC_PRP_WAIT) || (cc_state_reg == CC_PRP_SEND);
assign cq_mrd_valid          = (mrd_fifo_count != {MRD_FIFO_AW+1{1'b0}});
assign cq_mrd_addr           = mrd_fifo_addr[mrd_fifo_rd_ptr];
assign cq_mrd_len_dw         = mrd_fifo_len_dw[mrd_fifo_rd_ptr];
assign cq_mrd_tag            = mrd_fifo_tag[mrd_fifo_rd_ptr];
assign mrd_fifo_pop_w        = enable && (cc_state_reg == CC_IDLE) && cq_mrd_valid;
assign mrd_fifo_push_w       = raw_cq_mrd_valid &&
                               ((mrd_fifo_count != MRD_FIFO_DEPTH_COUNT) || mrd_fifo_pop_w);
assign cq_mwr_valid          = (mwr_fifo_count != {MWR_FIFO_AW+1{1'b0}});
assign cq_mwr_addr           = mwr_fifo_addr[mwr_fifo_rd_ptr];
assign cq_mwr_len_dw         = mwr_fifo_len_dw[mwr_fifo_rd_ptr];
assign cq_mwr_data           = mwr_fifo_data[mwr_fifo_rd_ptr];
assign cq_mwr_keep           = mwr_fifo_keep[mwr_fifo_rd_ptr];
assign cq_mwr_last           = mwr_fifo_last[mwr_fifo_rd_ptr];
assign mwr_fifo_pop_w        = enable && cq_mwr_valid;
assign mwr_fifo_push_w       = raw_cq_mwr_valid &&
                               ((mwr_fifo_count != MWR_FIFO_DEPTH_COUNT) || mwr_fifo_pop_w);
assign accept_prp_total_w    = prp_list_entries(cmd_bytes);
assign accept_need_prp_list_w = PRP_LIST_ENABLE && (accept_prp_total_w != 16'd0);
assign accept_prp2_w         = accept_need_prp_list_w ? prp_list_addr(alloc_ptr_reg) : cmd_prp2;
assign accept_sq_addr_w      = sq_base_addr + ({48'd0, sq_tail_reg} << 6);
assign sq_tail_next_w        = (sq_tail_reg == (QUEUE_SIZE_U16 - 16'd1)) ? 16'd0 :
                               (sq_tail_reg + 16'd1);
assign cq_mrd_sq_offset_w    = cq_mrd_addr - sq_base_addr;
assign cq_mrd_sq_slot_w      = cq_mrd_sq_offset_w[21:6];
assign cq_mrd_sq_in_range_w  = (cq_mrd_addr >= sq_base_addr) &&
                               (cq_mrd_addr < (sq_base_addr + ({48'd0, QUEUE_SIZE_U16} << 6))) &&
                               (cq_mrd_sq_offset_w[5:0] == 6'd0);
assign cq_mrd_sq_cid_w       = sq_slot_cid[cq_mrd_sq_slot_w];
assign cq_mrd_sq_hit_w       = cq_mrd_sq_in_range_w && sq_slot_valid[cq_mrd_sq_slot_w] &&
                               ctx_valid[cq_mrd_sq_cid_w];

axis_rq #(
    .REQUESTER_ID       (RC_BDF_ID),
    .COMPLETER_ID       (EP_BDF_ID)
) u_axis_rq (
    .clk                (clk),
    .rst_n              (rst_n),
    .s_axis_rq_tdata    (s_axis_rq_tdata),
    .s_axis_rq_tuser    (s_axis_rq_tuser),
    .s_axis_rq_tlast    (s_axis_rq_tlast),
    .s_axis_rq_tkeep    (s_axis_rq_tkeep),
    .s_axis_rq_tvalid   (s_axis_rq_tvalid),
    .s_axis_rq_tready   (s_axis_rq_tready),
    .req_valid          (rq_req_valid_reg),
    .req_type           (rq_req_type_reg),
    .req_addr           (rq_req_addr_reg),
    .req_len_dw         (rq_req_len_dw_reg),
    .req_tag            (rq_req_tag_reg),
    .req_data           (rq_req_data_reg)
);

axis_cq u_axis_cq (
    .clk                (clk),
    .rst_n              (rst_n),
    .m_axis_cq_tdata    (m_axis_cq_tdata),
    .m_axis_cq_tlast    (m_axis_cq_tlast),
    .m_axis_cq_tvalid   (m_axis_cq_tvalid),
    .m_axis_cq_tuser    (m_axis_cq_tuser),
    .m_axis_cq_tkeep    (m_axis_cq_tkeep),
    .m_axis_cq_tready   (m_axis_cq_tready),
    .cq_mrd_valid       (raw_cq_mrd_valid),
    .cq_mrd_addr        (raw_cq_mrd_addr),
    .cq_mrd_len_dw      (raw_cq_mrd_len_dw),
    .cq_mrd_tag         (raw_cq_mrd_tag),
    .cq_mwr_valid       (raw_cq_mwr_valid),
    .cq_mwr_addr        (raw_cq_mwr_addr),
    .cq_mwr_len_dw      (raw_cq_mwr_len_dw),
    .cq_mwr_data        (raw_cq_mwr_data),
    .cq_mwr_keep        (raw_cq_mwr_keep),
    .cq_mwr_last        (raw_cq_mwr_last)
);

axis_cc #(
    .REQUESTER_ID       (EP_BDF_ID),
    .COMPLETER_ID       (RC_BDF_ID)
) u_axis_cc (
    .clk                (clk),
    .rst_n              (rst_n),
    .s_axis_cc_tdata    (s_axis_cc_tdata),
    .s_axis_cc_tkeep    (s_axis_cc_tkeep),
    .s_axis_cc_tlast    (s_axis_cc_tlast),
    .s_axis_cc_tvalid   (s_axis_cc_tvalid),
    .s_axis_cc_tuser    (s_axis_cc_tuser),
    .s_axis_cc_tready   (s_axis_cc_tready),
    .cpld_valid         (cc_cpld_valid_reg),
    .cpld_tag           (cc_cpld_tag_reg),
    .cpld_len_dw        (cc_cpld_len_dw_reg),
    .cpld_data          (cc_cpld_data_reg)
);

function [511:0] build_sq_entry;
    input [7:0]  opcode;
    input [7:0]  cid;
    input [31:0] nsid_i;
    input [63:0] prp1_i;
    input [63:0] prp2_i;
    input [63:0] slba_i;
    input [15:0] nlb_i;
    begin
        build_sq_entry            = 512'd0;
        build_sq_entry[7:0]       = opcode;
        build_sq_entry[31:16]     = {8'd0, cid};
        build_sq_entry[63:32]     = nsid_i;
        build_sq_entry[255:192]   = prp1_i;
        build_sq_entry[319:256]   = prp2_i;
        build_sq_entry[351:320]   = slba_i[31:0];
        build_sq_entry[383:352]   = slba_i[63:32];
        build_sq_entry[399:384]   = nlb_i;
    end
endfunction

function [15:0] prp_list_entries;
    input [31:0] bytes_i;
    reg   [31:0] page_count;
    reg   [31:0] page_mask;
    begin
        page_mask = (32'd1 << PAGE_SHIFT) - 32'd1;
        page_count = (bytes_i + page_mask) >> PAGE_SHIFT;
        if (page_count > 32'd2) begin
            prp_list_entries = page_count[15:0] - 16'd1;
        end
        else begin
            prp_list_entries = 16'd0;
        end
    end
endfunction

function [63:0] prp_list_addr;
    input [7:0] cid_i;
    begin
        prp_list_addr = PRP_LIST_BASE + ({56'd0, cid_i} * PRP_LIST_STRIDE);
    end
endfunction

function [63:0] prp_list_entry_addr;
    input [7:0]  cid_i;
    input [15:0] entry_i;
    begin
        prp_list_entry_addr = prp_list_addr(cid_i) + ({48'd0, entry_i} << 3);
    end
endfunction

function [63:0] prp_page_addr;
    input [63:0] prp1_i;
    input [15:0] entry_i;
    begin
        prp_page_addr = prp1_i + ({48'd0, entry_i} << PAGE_SHIFT) + (64'd1 << PAGE_SHIFT);
    end
endfunction

function is_cq_addr;
    input [63:0] addr_i;
    begin
        is_cq_addr = (addr_i >= cq_base_addr) &&
                     (addr_i < (cq_base_addr + ({48'd0, QUEUE_SIZE_U16} << 4)));
    end
endfunction

always @(posedge clk) begin
    if (!rst_n) begin
        alloc_ptr_reg       <= 8'd0;
        active_count_reg    <= 16'd0;
        sq_tail_reg         <= 16'd0;
        cq_head_reg         <= 16'd0;
        rq_state_reg        <= RQ_IDLE;
        rq_scan_reg         <= 8'd0;
        rq_cid_reg          <= 8'd0;
        rq_req_valid_reg    <= 1'b0;
        rq_req_type_reg     <= REQ_MWR;
        rq_req_addr_reg     <= 64'd0;
        rq_req_len_dw_reg   <= 10'd1;
        rq_req_tag_reg      <= 8'd0;
        rq_req_data_reg     <= 64'd0;
        rq_issue_started_reg <= 1'b0;
        cq_db_pending_reg   <= 1'b0;
        cq_db_tag_reg       <= 8'd0;
        cq_db_data_reg      <= 32'd0;
        cc_state_reg        <= CC_IDLE;
        cc_req_tag_reg      <= 8'd0;
        cc_req_cid_reg      <= 8'd0;
        cc_req_addr_reg     <= 64'd0;
        cc_req_len_dw_reg   <= 10'd0;
        cc_tx_rem_dw_reg    <= 10'd0;
        cc_cpld_valid_reg   <= 1'b0;
        cc_cpld_tag_reg     <= 8'd0;
        cc_cpld_len_dw_reg  <= 10'd0;
        cc_cpld_data_reg    <= 256'd0;
        all_done            <= 1'b0;
        cmd_accept          <= 1'b0;
        cmd_accept_cid      <= 8'd0;
        cpl_valid           <= 1'b0;
        cpl_error           <= 1'b0;
        cpl_sq_head         <= 16'd0;
        cpl_status          <= 16'd0;
        cpl_cid             <= 16'd0;
        prp_tx_req_valid    <= 1'b0;
        prp_tx_req_addr     <= 64'd0;
        prp_tx_req_len_dw   <= 10'd0;
        mrd_fifo_wr_ptr     <= {MRD_FIFO_AW{1'b0}};
        mrd_fifo_rd_ptr     <= {MRD_FIFO_AW{1'b0}};
        mrd_fifo_count      <= {MRD_FIFO_AW+1{1'b0}};
        mwr_fifo_wr_ptr     <= {MWR_FIFO_AW{1'b0}};
        mwr_fifo_rd_ptr     <= {MWR_FIFO_AW{1'b0}};
        mwr_fifo_count      <= {MWR_FIFO_AW+1{1'b0}};

        for (i = 0; i < QDEPTH; i = i + 1) begin
            ctx_valid[i]     <= 1'b0;
            ctx_submitted[i] <= 1'b0;
            ctx_last[i]      <= 1'b0;
            ctx_sq_addr[i]   <= 64'd0;
            ctx_sq_slot[i]   <= 16'd0;
            ctx_sq_tail_db[i] <= 16'd0;
            ctx_prp1[i]      <= 64'd0;
            ctx_prp2[i]      <= 64'd0;
            ctx_bytes[i]     <= 32'd0;
            ctx_sq_entry[i]  <= 512'd0;
            ctx_prp_list[i]  <= 1'b0;
            ctx_prp_total[i] <= 16'd0;
            ctx_prp_sent[i]  <= 16'd0;
        end

        for (i = 0; i < QUEUE_SIZE; i = i + 1) begin
            sq_slot_valid[i] <= 1'b0;
            sq_slot_cid[i]   <= 8'd0;
        end
    end
    else begin
        rq_req_valid_reg  <= 1'b0;
        cc_cpld_valid_reg <= 1'b0;
        cmd_accept        <= 1'b0;
        cpl_valid         <= 1'b0;
        prp_tx_req_valid  <= 1'b0;
        all_done          <= enable && (active_count_reg == 16'd0) && !cmd_valid;

        if (mrd_fifo_pop_w && !mrd_fifo_push_w) begin
            mrd_fifo_rd_ptr <= mrd_fifo_rd_ptr + {{MRD_FIFO_AW-1{1'b0}}, 1'b1};
            mrd_fifo_count  <= mrd_fifo_count - {{MRD_FIFO_AW{1'b0}}, 1'b1};
        end
        else if (!mrd_fifo_pop_w && mrd_fifo_push_w) begin
            mrd_fifo_addr[mrd_fifo_wr_ptr]   <= raw_cq_mrd_addr;
            mrd_fifo_len_dw[mrd_fifo_wr_ptr] <= raw_cq_mrd_len_dw;
            mrd_fifo_tag[mrd_fifo_wr_ptr]    <= raw_cq_mrd_tag;
            mrd_fifo_wr_ptr                  <= mrd_fifo_wr_ptr + {{MRD_FIFO_AW-1{1'b0}}, 1'b1};
            mrd_fifo_count                   <= mrd_fifo_count + {{MRD_FIFO_AW{1'b0}}, 1'b1};
        end
        else if (mrd_fifo_pop_w && mrd_fifo_push_w) begin
            mrd_fifo_addr[mrd_fifo_wr_ptr]   <= raw_cq_mrd_addr;
            mrd_fifo_len_dw[mrd_fifo_wr_ptr] <= raw_cq_mrd_len_dw;
            mrd_fifo_tag[mrd_fifo_wr_ptr]    <= raw_cq_mrd_tag;
            mrd_fifo_wr_ptr                  <= mrd_fifo_wr_ptr + {{MRD_FIFO_AW-1{1'b0}}, 1'b1};
            mrd_fifo_rd_ptr                  <= mrd_fifo_rd_ptr + {{MRD_FIFO_AW-1{1'b0}}, 1'b1};
        end

        if (raw_cq_mrd_valid && !mrd_fifo_push_w) begin
            cpl_valid <= 1'b1;
            cpl_error <= 1'b1;
        end

        if (mwr_fifo_pop_w && !mwr_fifo_push_w) begin
            mwr_fifo_rd_ptr <= mwr_fifo_rd_ptr + {{MWR_FIFO_AW-1{1'b0}}, 1'b1};
            mwr_fifo_count  <= mwr_fifo_count - {{MWR_FIFO_AW{1'b0}}, 1'b1};
        end
        else if (!mwr_fifo_pop_w && mwr_fifo_push_w) begin
            mwr_fifo_addr[mwr_fifo_wr_ptr]   <= raw_cq_mwr_addr;
            mwr_fifo_len_dw[mwr_fifo_wr_ptr] <= raw_cq_mwr_len_dw;
            mwr_fifo_data[mwr_fifo_wr_ptr]   <= raw_cq_mwr_data;
            mwr_fifo_keep[mwr_fifo_wr_ptr]   <= raw_cq_mwr_keep;
            mwr_fifo_last[mwr_fifo_wr_ptr]   <= raw_cq_mwr_last;
            mwr_fifo_wr_ptr                  <= mwr_fifo_wr_ptr + {{MWR_FIFO_AW-1{1'b0}}, 1'b1};
            mwr_fifo_count                   <= mwr_fifo_count + {{MWR_FIFO_AW{1'b0}}, 1'b1};
        end
        else if (mwr_fifo_pop_w && mwr_fifo_push_w) begin
            mwr_fifo_addr[mwr_fifo_wr_ptr]   <= raw_cq_mwr_addr;
            mwr_fifo_len_dw[mwr_fifo_wr_ptr] <= raw_cq_mwr_len_dw;
            mwr_fifo_data[mwr_fifo_wr_ptr]   <= raw_cq_mwr_data;
            mwr_fifo_keep[mwr_fifo_wr_ptr]   <= raw_cq_mwr_keep;
            mwr_fifo_last[mwr_fifo_wr_ptr]   <= raw_cq_mwr_last;
            mwr_fifo_wr_ptr                  <= mwr_fifo_wr_ptr + {{MWR_FIFO_AW-1{1'b0}}, 1'b1};
            mwr_fifo_rd_ptr                  <= mwr_fifo_rd_ptr + {{MWR_FIFO_AW-1{1'b0}}, 1'b1};
        end

        if (raw_cq_mwr_valid && !mwr_fifo_push_w) begin
            cpl_valid <= 1'b1;
            cpl_error <= 1'b1;
        end

        if (!enable) begin
            alloc_ptr_reg       <= 8'd0;
            active_count_reg    <= 16'd0;
            sq_tail_reg         <= 16'd0;
            cq_head_reg         <= 16'd0;
            rq_state_reg        <= RQ_IDLE;
            rq_issue_started_reg <= 1'b0;
            cq_db_pending_reg   <= 1'b0;
            cc_state_reg        <= CC_IDLE;
            cc_tx_rem_dw_reg    <= 10'd0;
            mrd_fifo_wr_ptr     <= {MRD_FIFO_AW{1'b0}};
            mrd_fifo_rd_ptr     <= {MRD_FIFO_AW{1'b0}};
            mrd_fifo_count      <= {MRD_FIFO_AW+1{1'b0}};
            mwr_fifo_wr_ptr     <= {MWR_FIFO_AW{1'b0}};
            mwr_fifo_rd_ptr     <= {MWR_FIFO_AW{1'b0}};
            mwr_fifo_count      <= {MWR_FIFO_AW+1{1'b0}};
            for (i = 0; i < QDEPTH; i = i + 1) begin
                ctx_valid[i]     <= 1'b0;
                ctx_submitted[i] <= 1'b0;
                ctx_prp_sent[i]  <= 16'd0;
            end
            for (i = 0; i < QUEUE_SIZE; i = i + 1) begin
                sq_slot_valid[i] <= 1'b0;
            end
        end
        else begin
            if (cmd_valid && cmd_ready) begin
                ctx_valid[alloc_ptr_reg]     <= 1'b1;
                ctx_submitted[alloc_ptr_reg] <= 1'b0;
                ctx_last[alloc_ptr_reg]      <= cmd_last;
                ctx_sq_addr[alloc_ptr_reg]   <= accept_sq_addr_w;
                ctx_sq_slot[alloc_ptr_reg]   <= sq_tail_reg;
                ctx_sq_tail_db[alloc_ptr_reg] <= sq_tail_next_w;
                ctx_prp1[alloc_ptr_reg]      <= cmd_prp1;
                ctx_prp2[alloc_ptr_reg]      <= accept_prp2_w;
                ctx_bytes[alloc_ptr_reg]     <= cmd_bytes;
                ctx_sq_entry[alloc_ptr_reg]  <= build_sq_entry(cmd_opcode, alloc_ptr_reg, nsid,
                                                               cmd_prp1, accept_prp2_w,
                                                               cmd_slba, cmd_nlb);
                ctx_prp_list[alloc_ptr_reg]  <= accept_need_prp_list_w;
                ctx_prp_total[alloc_ptr_reg] <= accept_prp_total_w;
                ctx_prp_sent[alloc_ptr_reg]  <= 16'd0;

                cmd_accept                   <= 1'b1;
                cmd_accept_cid               <= alloc_ptr_reg;
                sq_slot_valid[sq_tail_reg]   <= 1'b1;
                sq_slot_cid[sq_tail_reg]     <= alloc_ptr_reg;
                active_count_reg             <= active_count_reg + 16'd1;
                sq_tail_reg                  <= sq_tail_next_w;
                alloc_ptr_reg                <= (alloc_ptr_reg == (QDEPTH_U8 - 8'd1)) ? 8'd0 :
                                                (alloc_ptr_reg + 8'd1);
            end

            case (rq_state_reg)
                RQ_IDLE: begin
                    rq_issue_started_reg <= 1'b0;
                    rq_cid_reg <= rq_scan_reg;

                    if (cq_db_pending_reg) begin
                        rq_state_reg <= RQ_CQ_DB;
                    end
                    else if (ctx_valid[rq_scan_reg] && !ctx_submitted[rq_scan_reg]) begin
                        rq_state_reg <= (ctx_prp_list[rq_scan_reg] &&
                                         (ctx_prp_sent[rq_scan_reg] < ctx_prp_total[rq_scan_reg])) ?
                                        RQ_PRP_LIST : RQ_SQ_DB;
                    end
                    else begin
                        rq_scan_reg <= (rq_scan_reg == (QDEPTH_U8 - 8'd1)) ? 8'd0 :
                                       (rq_scan_reg + 8'd1);
                    end
                end

                RQ_PRP_LIST: begin
                    if (rq_can_start_w) begin
                        rq_req_valid_reg     <= 1'b1;
                        rq_req_type_reg      <= REQ_MWR;
                        rq_req_addr_reg      <= prp_list_entry_addr(rq_cid_reg, ctx_prp_sent[rq_cid_reg]);
                        rq_req_len_dw_reg    <= 10'd2;
                        rq_req_tag_reg       <= rq_cid_reg;
                        rq_req_data_reg      <= prp_page_addr(ctx_prp1[rq_cid_reg],
                                                              ctx_prp_sent[rq_cid_reg]);
                        rq_issue_started_reg <= 1'b1;
                    end
                    else if (rq_done_w) begin
                        rq_issue_started_reg <= 1'b0;
                        ctx_prp_sent[rq_cid_reg] <= ctx_prp_sent[rq_cid_reg] + 16'd1;
                        if ((ctx_prp_sent[rq_cid_reg] + 16'd1) >= ctx_prp_total[rq_cid_reg]) begin
                            rq_state_reg <= RQ_SQ_DB;
                        end
                    end
                end

                RQ_SQ_DB: begin
                    if (rq_can_start_w) begin
                        rq_req_valid_reg     <= 1'b1;
                        rq_req_type_reg      <= REQ_MWR;
                        rq_req_addr_reg      <= sq_tail_db_addr;
                        rq_req_len_dw_reg    <= 10'd1;
                        rq_req_tag_reg       <= rq_cid_reg;
                        rq_req_data_reg      <= {32'd0, ctx_sq_tail_db[rq_cid_reg]};
                        rq_issue_started_reg <= 1'b1;
                    end
                    else if (rq_done_w) begin
                        rq_issue_started_reg <= 1'b0;
                        ctx_submitted[rq_cid_reg] <= 1'b1;
                        rq_scan_reg <= (rq_cid_reg == (QDEPTH_U8 - 8'd1)) ? 8'd0 :
                                       (rq_cid_reg + 8'd1);
                        rq_state_reg <= RQ_IDLE;
                    end
                end

                RQ_CQ_DB: begin
                    if (rq_can_start_w) begin
                        rq_req_valid_reg     <= 1'b1;
                        rq_req_type_reg      <= REQ_MWR;
                        rq_req_addr_reg      <= cq_head_db_addr;
                        rq_req_len_dw_reg    <= 10'd1;
                        rq_req_tag_reg       <= cq_db_tag_reg;
                        rq_req_data_reg      <= {32'd0, cq_db_data_reg};
                        rq_issue_started_reg <= 1'b1;
                    end
                    else if (rq_done_w) begin
                        rq_issue_started_reg <= 1'b0;
                        cq_db_pending_reg    <= 1'b0;
                        rq_state_reg         <= RQ_IDLE;
                    end
                end

                default: begin
                    rq_state_reg <= RQ_IDLE;
                end
            endcase

            case (cc_state_reg)
                CC_IDLE: begin
                    if (cq_mrd_valid) begin
                        cc_req_cid_reg    <= cq_mrd_sq_cid_w;
                        cc_req_tag_reg    <= cq_mrd_tag;
                        cc_req_addr_reg   <= cq_mrd_addr;
                        cc_req_len_dw_reg <= cq_mrd_len_dw;

                        if (cq_mrd_sq_hit_w) begin
                            cc_state_reg <= CC_SQ_LO;
                        end
                        else begin
                            prp_tx_req_valid  <= 1'b1;
                            prp_tx_req_addr   <= cq_mrd_addr;
                            prp_tx_req_len_dw <= cq_mrd_len_dw;
                            cc_tx_rem_dw_reg  <= cq_mrd_len_dw;
                            cc_state_reg      <= CC_PRP_WAIT;
                        end
                    end
                end

                CC_SQ_LO: begin
                    cc_cpld_valid_reg  <= 1'b1;
                    cc_cpld_tag_reg    <= cc_req_tag_reg;
                    cc_cpld_len_dw_reg <= 10'd16;
                    cc_cpld_data_reg   <= ctx_sq_entry[cc_req_cid_reg][255:0];
                    cc_state_reg       <= CC_SQ_HI;
                end

                CC_SQ_HI: begin
                    cc_cpld_valid_reg  <= 1'b1;
                    cc_cpld_tag_reg    <= cc_req_tag_reg;
                    cc_cpld_len_dw_reg <= 10'd16;
                    cc_cpld_data_reg   <= ctx_sq_entry[cc_req_cid_reg][511:256];
                    cc_state_reg       <= CC_IDLE;
                end

                CC_PRP_WAIT: begin
                    prp_tx_req_valid  <= 1'b1;
                    prp_tx_req_addr   <= cc_req_addr_reg;
                    prp_tx_req_len_dw <= cc_req_len_dw_reg;
                    if (prp_tx_valid) begin
                        cc_cpld_valid_reg  <= 1'b1;
                        cc_cpld_tag_reg    <= cc_req_tag_reg;
                        cc_cpld_len_dw_reg <= cc_req_len_dw_reg;
                        cc_cpld_data_reg   <= prp_tx_data;

                        if (cc_tx_rem_dw_reg <= 10'd8) begin
                            cc_tx_rem_dw_reg <= 10'd0;
                            cc_state_reg     <= CC_IDLE;
                        end
                        else begin
                            cc_tx_rem_dw_reg <= cc_tx_rem_dw_reg - 10'd8;
                            cc_state_reg     <= CC_PRP_SEND;
                        end
                    end
                end

                CC_PRP_SEND: begin
                    if (prp_tx_valid) begin
                        cc_cpld_valid_reg  <= 1'b1;
                        cc_cpld_tag_reg    <= cc_req_tag_reg;
                        cc_cpld_len_dw_reg <= cc_tx_rem_dw_reg;
                        cc_cpld_data_reg   <= prp_tx_data;

                        if (cc_tx_rem_dw_reg <= 10'd8) begin
                            cc_tx_rem_dw_reg <= 10'd0;
                            cc_state_reg     <= CC_IDLE;
                        end
                        else begin
                            cc_tx_rem_dw_reg <= cc_tx_rem_dw_reg - 10'd8;
                        end
                    end
                end

                default: begin
                    cc_state_reg <= CC_IDLE;
                end
            endcase

            if (cq_mwr_valid) begin
                if (is_cq_addr(cq_mwr_addr)) begin
                    if (cq_mwr_last) begin
                        cpl_valid   <= 1'b1;
                        cpl_sq_head <= cq_mwr_data[79:64];
                        cpl_cid     <= cq_mwr_data[111:96];
                        cpl_status  <= {1'b0, cq_mwr_data[127:113]};
                        cpl_error   <= (cq_mwr_data[127:113] != 15'd0) ||
                                       !ctx_valid[cq_mwr_data[103:96]];

                        if (ctx_valid[cq_mwr_data[103:96]]) begin
                            sq_slot_valid[ctx_sq_slot[cq_mwr_data[103:96]]] <= 1'b0;
                            ctx_valid[cq_mwr_data[103:96]]     <= 1'b0;
                            ctx_submitted[cq_mwr_data[103:96]] <= 1'b0;
                            active_count_reg <= (cmd_valid && cmd_ready) ? active_count_reg :
                                                (active_count_reg - 16'd1);
                        end

                        cq_head_reg <= (cq_head_reg == (QUEUE_SIZE_U16 - 16'd1)) ? 16'd0 :
                                       (cq_head_reg + 16'd1);
                        cq_db_pending_reg <= 1'b1;
                        cq_db_tag_reg     <= cq_mwr_data[103:96];
                        cq_db_data_reg    <= {16'd0,
                                              ((cq_head_reg == (QUEUE_SIZE_U16 - 16'd1)) ?
                                               16'd0 : (cq_head_reg + 16'd1))};
                    end
                end
                else begin
                    if (cq_mwr_last) begin
                        cpl_valid <= 1'b1;
                        cpl_error <= 1'b1;
                    end
                end
            end
        end
    end
end

endmodule
