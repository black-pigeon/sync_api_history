`timescale 1ns / 1ps
//****************************************VSCODE PLUG-IN**********************************//
//----------------------------------------------------------------------------------------
// IDE :                   VSCODE     
// VSCODE plug-in version: Verilog-Hdl-Format-4.3.20260413
// VSCODE plug-in author : Jiang Percy
//----------------------------------------------------------------------------------------
//****************************************Copyright (c)***********************************//
// Copyright(C)            MicroPhase
// All rights reserved     
// File name:              
// Last modified Date:     2026/05/19 02:21:04
// Last Version:           V1.0
// Descriptions:           
//----------------------------------------------------------------------------------------
// Created by:             Lee
// Created date:           2026/05/19 02:21:04
// mail      :             gegege@microphase.cn
// Version:                V1.0
// TEXT NAME:              nvme_top_rd.v
// PATH:                   D:\A4_Temp_Code_AI\rtl\self\top\nvme_top_rd.v
// Descriptions:           
//----------------------------------------------------------------------------------------
//****************************************************************************************//
module pcie_init #
(
    parameter                      [  15: 0]      RC_BDF_ID                 = 16'h0000             ,//rc
    parameter                      [  15: 0]      EP_BDF_ID                 = 16'h0100             ,//ep
    parameter                      [  31: 0]      EP_BAR0_ADDR              = 32'h6000_0004        ,//{address,Prefetchable,32/64bit,IO/MEM}
    parameter                      [  31: 0]      EP_BAR1_ADDR              = 32'h0000_0000        
)
(
    input  wire                         clk            ,
    input  wire                         rst_n          ,
    input  wire                         init_start     ,
    output reg                          init_done      ,
    output reg                          init_busy      ,
    output reg                          init_error     ,

    output wire          [   9: 0]      cfg_mgmt_addr  ,
    output wire          [   7: 0]      cfg_mgmt_function_number,
    output reg                          cfg_mgmt_write ,
    output reg           [  31: 0]      cfg_mgmt_write_data,
    output wire          [   3: 0]      cfg_mgmt_byte_enable,
    output reg                          cfg_mgmt_read  ,
    input  wire          [  31: 0]      cfg_mgmt_read_data,
    input  wire                         cfg_mgmt_read_write_done,
    output wire                         cfg_mgmt_debug_access,

    output wire          [ 255: 0]      s_axis_rq_tdata,
    output wire          [  61: 0]      s_axis_rq_tuser,
    output wire                         s_axis_rq_tlast,
    output wire          [   7: 0]      s_axis_rq_tkeep,
    output wire                         s_axis_rq_tvalid,
    input  wire          [   3: 0]      s_axis_rq_tready,

    input  wire          [ 255: 0]      m_axis_rc_tdata,
    input  wire          [   7: 0]      m_axis_rc_tkeep,
    input  wire                         m_axis_rc_tlast,
    input  wire                         m_axis_rc_tvalid,
    output wire                         m_axis_rc_tready,
    input  wire          [  74: 0]      m_axis_rc_tuser

);

localparam [4:0] ST_IDLE            = 5'd0;
localparam [4:0] ST_SCAN_RC_CAP     = 5'd1;
localparam [4:0] ST_RD_RC_PCIE_CAP  = 5'd2;
localparam [4:0] ST_EP_RD_CLASS     = 5'd3;
localparam [4:0] ST_EP_SCAN_CAP     = 5'd4;
localparam [4:0] ST_EP_EN_CMD       = 5'd5;
localparam [4:0] ST_EP_RD_MPS       = 5'd6;
localparam [4:0] ST_EP_SET_DEV_CTRL = 5'd7;
localparam [4:0] ST_EP_SET_LNK_CTRL = 5'd8;
localparam [4:0] ST_EP_SET_BAR0     = 5'd9;
localparam [4:0] ST_EP_SET_BAR1     = 5'd10;
localparam [4:0] ST_RC_SET_DEV_CTRL = 5'd11;
localparam [4:0] ST_RC_EN_CMD       = 5'd12;
localparam [4:0] ST_DONE            = 5'd13;
localparam [4:0] ST_ERR             = 5'd14;

localparam [2:0] REQ_CFG_RD = 3'd0;
localparam [2:0] REQ_CFG_WR = 3'd1;

localparam [11:0] CFG_CLASS_CODE_OFFSET     = 12'h008;
localparam [11:0] CFG_CAP_PTR_OFFSET        = 12'h034;
localparam [11:0] CFG_STATUS_CMD_OFFSET     = 12'h004;
localparam [11:0] CFG_BAR0_OFFSET           = 12'h010;
localparam [11:0] CFG_BAR1_OFFSET           = 12'h014;
localparam [7:0]  PCIE_CAP_DEVCAP_OFFSET    = 8'h04;
localparam [7:0]  PCIE_CAP_DEVCTRL_OFFSET   = 8'h08;
localparam [7:0]  PCIE_CAP_LNKCTRL_OFFSET   = 8'h10;
localparam [7:0]  CAP_ID_PCIE               = 8'h10;
localparam [23:0] NVME_CLASS_CODE           = 24'h010802; 


    reg             [   4: 0]      state                  ;
    reg             [  11: 0]      cfg_byte_addr_reg      ;
    reg                            cfg_wait_done_reg      ;
    reg                            rc_scan_first_reg      ;
    reg             [   1: 0]      rc_cap_rd_idx_reg      ;

    reg             [  11: 0]      rc_pcie_cap_point_reg  ;
    reg             [  11: 0]      ep_pcie_cap_point_reg  ;
    reg             [   2: 0]      rc_mps_reg             ;
    reg                            rc_rcb_reg             ;
    reg             [  31: 0]      rc_dev_ctrl_reg        ;
    reg             [   2: 0]      ep_mps_reg             ;
    reg             [   2: 0]      final_mps_reg          ;
    reg             [  23: 0]      class_code_reg         ;
    reg             [   7: 0]      revision_id_reg        ;

    reg             [  11: 0]      ep_cfg_addr_reg        ;
    reg                            ep_scan_first_reg      ;
    reg                            ep_wait_cpl_reg        ;

    reg                            rq_req_valid_reg       ;
    reg             [   2: 0]      rq_req_type_reg        ;
    reg             [  63: 0]      rq_req_addr_reg        ;
    reg             [   9: 0]      rq_req_len_dw_reg      ;
    reg             [   7: 0]      rq_req_tag_reg         ;
    reg             [  63: 0]      rq_req_data_reg        ;

    wire                           cpl_valid              ;
    wire            [   7: 0]      cpl_tag                ;
    wire            [   2: 0]      cpl_status             ;
    wire                           cpl_succeed            ;
    wire            [  63: 0]      cpl_data               ;

    wire                           rc_handshake           ;
    wire                           rc_sof                 ;
    wire                           rc_discontinue         ;
    wire            [  10: 0]      rc_len_dw              ;
    wire                           cpl0_valid             ;
    wire            [   7: 0]      cpl0_tag               ;
    wire            [   2: 0]      cpl0_status            ;
    wire                           cpl0_succeed           ;

    wire                           cpl_any_valid          ;
    wire            [   7: 0]      cpl_any_tag            ;
    wire            [   2: 0]      cpl_any_status         ;
    wire                           cpl_any_succeed        ;

    wire            [  31: 0]      ep_dev_ctrl_data       ;
    wire            [  31: 0]      ep_lnk_ctrl_data       ;
    wire            [  31: 0]      rc_dev_ctrl_data       ;


    wire            [   7: 0]      req_tag_id             ;
    assign     req_tag_id           = 8'd0             ;

    assign     cfg_mgmt_addr        = cfg_byte_addr_reg[11:2];
    assign     cfg_mgmt_function_number= 8'd0             ;
    assign     cfg_mgmt_debug_access= 1'b0             ;
    assign     cfg_mgmt_byte_enable = (state == ST_RC_EN_CMD) ? 4'b0011 : 4'b1111;

    assign     rc_handshake         = m_axis_rc_tvalid && m_axis_rc_tready;
    assign     rc_sof               = m_axis_rc_tuser[32];
    assign     rc_discontinue       = m_axis_rc_tuser[42];
    assign     rc_len_dw            = m_axis_rc_tdata[42:32];

    assign     cpl0_valid           = rc_handshake && rc_sof && !rc_discontinue &&
                                        m_axis_rc_tlast && (rc_len_dw == 11'd0);
    assign     cpl0_tag             = m_axis_rc_tdata[71:64];
    assign     cpl0_status          = m_axis_rc_tdata[45:43];
    assign     cpl0_succeed         = (cpl0_status == 3'b000);

    assign     cpl_any_valid        = cpl_valid | cpl0_valid;
    assign     cpl_any_tag          = cpl_valid ? cpl_tag     : cpl0_tag;
    assign     cpl_any_status       = cpl_valid ? cpl_status  : cpl0_status;
    assign     cpl_any_succeed      = cpl_valid ? cpl_succeed : cpl0_succeed;

    assign     ep_dev_ctrl_data     = {16'd0, 4'b0101, 4'b1000, final_mps_reg, 5'b10000};
    assign     ep_lnk_ctrl_data     = {8'h00, 16'd0, 4'h0, rc_rcb_reg, 3'd0};
    assign     rc_dev_ctrl_data     = {rc_dev_ctrl_reg[31:8], final_mps_reg, rc_dev_ctrl_reg[4:0]};


always @(posedge clk) begin
    if (!rst_n) begin
        state                 <= ST_IDLE;
        cfg_byte_addr_reg     <= CFG_CAP_PTR_OFFSET;
        cfg_wait_done_reg     <= 1'b0;
        rc_scan_first_reg     <= 1'b1;
        rc_cap_rd_idx_reg     <= 2'd0;
        rc_pcie_cap_point_reg <= 12'd0;
        ep_pcie_cap_point_reg <= 12'd0;
        rc_mps_reg            <= 3'd0;
        rc_rcb_reg            <= 1'b0;
        rc_dev_ctrl_reg       <= 32'd0;
        ep_mps_reg            <= 3'd0;
        final_mps_reg         <= 3'd0;
        class_code_reg        <= 24'd0;
        revision_id_reg       <= 8'd0;
        ep_cfg_addr_reg       <= 12'd0;
        ep_scan_first_reg     <= 1'b1;
        ep_wait_cpl_reg       <= 1'b0;
        rq_req_valid_reg      <= 1'b0;
        rq_req_type_reg       <= REQ_CFG_RD;
        rq_req_addr_reg       <= 64'd0;
        rq_req_len_dw_reg     <= 10'd1;
        rq_req_tag_reg        <= 8'd0;
        rq_req_data_reg       <= 64'd0;
        cfg_mgmt_write        <= 1'b0;
        cfg_mgmt_write_data   <= 32'd0;
        cfg_mgmt_read         <= 1'b0;
        init_done             <= 1'b0;
        init_busy             <= 1'b0;
        init_error            <= 1'b0;
    end
    else begin
        rq_req_valid_reg    <= 1'b0;
        cfg_mgmt_write      <= 1'b0;
        cfg_mgmt_read       <= 1'b0;
        init_done           <= 1'b0;
        init_busy           <= (state != ST_IDLE) && (state != ST_DONE) && (state != ST_ERR);

        case (state)
            ST_IDLE: begin
                init_busy             <= 1'b0;
                cfg_wait_done_reg     <= 1'b0;
                ep_wait_cpl_reg       <= 1'b0;
                rc_scan_first_reg     <= 1'b1;
                ep_scan_first_reg     <= 1'b1;
                rc_cap_rd_idx_reg     <= 2'd0;
                cfg_byte_addr_reg     <= CFG_CAP_PTR_OFFSET;

                if (init_start) begin
                    init_error            <= 1'b0;
                    rc_pcie_cap_point_reg <= 12'd0;
                    ep_pcie_cap_point_reg <= 12'd0;
                    rc_mps_reg            <= 3'd0;
                    rc_rcb_reg            <= 1'b0;
                    rc_dev_ctrl_reg       <= 32'd0;
                    ep_mps_reg            <= 3'd0;
                    final_mps_reg         <= 3'd0;
                    class_code_reg        <= 24'd0;
                    revision_id_reg       <= 8'd0;
                    ep_cfg_addr_reg       <= 12'd0;
                    rq_req_tag_reg        <= req_tag_id;
                    state                 <= ST_SCAN_RC_CAP;
                    init_busy             <= 1'b1;
                end
            end

            ST_SCAN_RC_CAP: begin
                if (!cfg_wait_done_reg) begin
                    cfg_mgmt_read     <= 1'b1;
                    cfg_wait_done_reg <= 1'b1;
                end
                else if (cfg_mgmt_read_write_done) begin
                    cfg_wait_done_reg <= 1'b0;

                    if (rc_scan_first_reg) begin
                        rc_scan_first_reg <= 1'b0;

                        if (cfg_mgmt_read_data[7:0] != 8'd0) begin
                            cfg_byte_addr_reg <= {4'd0, cfg_mgmt_read_data[7:0]};
                        end
                        else begin
                            state <= ST_ERR;
                        end
                    end
                    else begin
                        if (cfg_mgmt_read_data[7:0] == CAP_ID_PCIE) begin
                            rc_pcie_cap_point_reg <= cfg_byte_addr_reg;
                            cfg_byte_addr_reg     <= cfg_byte_addr_reg + PCIE_CAP_DEVCAP_OFFSET;
                            rc_cap_rd_idx_reg     <= 2'd0;
                            state                 <= ST_RD_RC_PCIE_CAP;
                        end
                        else if (cfg_mgmt_read_data[15:8] != 8'd0) begin
                            cfg_byte_addr_reg <= {4'd0, cfg_mgmt_read_data[15:8]};
                        end
                        else begin
                            state <= ST_ERR;
                        end
                    end
                end
            end

            ST_RD_RC_PCIE_CAP: begin
                if (!cfg_wait_done_reg) begin
                    cfg_mgmt_read     <= 1'b1;
                    cfg_wait_done_reg <= 1'b1;
                end
                else if (cfg_mgmt_read_write_done) begin
                    cfg_wait_done_reg <= 1'b0;

                    case (rc_cap_rd_idx_reg)
                        2'd0: begin
                            rc_mps_reg        <= cfg_mgmt_read_data[2:0];
                            cfg_byte_addr_reg <= rc_pcie_cap_point_reg + PCIE_CAP_DEVCTRL_OFFSET;
                            rc_cap_rd_idx_reg <= 2'd1;
                        end

                        2'd1: begin
                            rc_dev_ctrl_reg   <= cfg_mgmt_read_data;
                            cfg_byte_addr_reg <= rc_pcie_cap_point_reg + PCIE_CAP_LNKCTRL_OFFSET;
                            rc_cap_rd_idx_reg <= 2'd2;
                        end

                        default: begin
                            rc_rcb_reg        <= cfg_mgmt_read_data[3];
                            ep_wait_cpl_reg   <= 1'b0;
                            state             <= ST_EP_RD_CLASS;
                        end
                    endcase
                end
            end

            ST_EP_RD_CLASS: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_RD;
                        rq_req_addr_reg   <= {52'd0, CFG_CLASS_CODE_OFFSET};
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= 64'd0;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_tag != req_tag_id) || !cpl_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        class_code_reg  <= cpl_data[31:8];
                        revision_id_reg <= cpl_data[7:0];

                        if (cpl_data[31:8] == NVME_CLASS_CODE) begin
                            ep_scan_first_reg <= 1'b1;
                            ep_cfg_addr_reg   <= CFG_CAP_PTR_OFFSET;
                            state             <= ST_EP_SCAN_CAP;
                        end
                        else begin
                            state      <= ST_ERR;
                            init_error <= 1'b1;
                        end
                    end
                end
                else if (cpl0_valid && ((cpl0_tag != req_tag_id) || !cpl0_succeed)) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_EP_SCAN_CAP: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_RD;
                        rq_req_addr_reg   <= {52'd0, ep_cfg_addr_reg};
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= 64'd0;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_tag != req_tag_id) || !cpl_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else if (ep_scan_first_reg) begin
                        ep_scan_first_reg <= 1'b0;

                        if (cpl_data[7:0] != 8'd0) begin
                            ep_cfg_addr_reg <= {4'd0, cpl_data[7:0]};
                        end
                        else begin
                            state      <= ST_ERR;
                            init_error <= 1'b1;
                        end
                    end
                    else begin
                        if (cpl_data[7:0] == CAP_ID_PCIE) begin //end scan capability at PCIE capability
                            ep_pcie_cap_point_reg <= ep_cfg_addr_reg;
                            state                 <= ST_EP_EN_CMD;
                        end
                        else if (cpl_data[15:8] != 8'd0) begin
                            ep_cfg_addr_reg <= {4'd0, cpl_data[15:8]};
                        end
                        else begin
                            state      <= ST_ERR;
                            init_error <= 1'b1;
                        end
                    end
                end
                else if (cpl0_valid && ((cpl0_tag != req_tag_id) || !cpl0_succeed)) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_EP_EN_CMD: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_WR;
                        rq_req_addr_reg   <= {52'd0, CFG_STATUS_CMD_OFFSET};
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= 32'h0000_0007;//{...Bus Master Enable, Memory Space Enable, IO Space Enable}
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_any_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_any_tag != req_tag_id) || !cpl_any_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        state <= ST_EP_RD_MPS;
                    end
                end
            end

            ST_EP_RD_MPS: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_RD;
                        rq_req_addr_reg   <= {52'd0, ep_pcie_cap_point_reg + PCIE_CAP_DEVCAP_OFFSET};//reg 0x74
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= 64'd0;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_tag != req_tag_id) || !cpl_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        ep_mps_reg    <= cpl_data[2:0];
                        final_mps_reg <= (cpl_data[2:0] >= rc_mps_reg) ? rc_mps_reg : cpl_data[2:0];//rc & ep mps judge
                        state         <= ST_EP_SET_DEV_CTRL;
                    end
                end
                else if (cpl0_valid && ((cpl0_tag != req_tag_id) || !cpl0_succeed)) begin
                    state      <= ST_ERR;
                    init_error <= 1'b1;
                end
            end

            ST_EP_SET_DEV_CTRL: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_WR;
                        rq_req_addr_reg   <= {52'd0, ep_pcie_cap_point_reg + PCIE_CAP_DEVCTRL_OFFSET};//reg 0x78
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= ep_dev_ctrl_data;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_any_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_any_tag != req_tag_id) || !cpl_any_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        state <= ST_EP_SET_LNK_CTRL;
                    end
                end
            end

            ST_EP_SET_LNK_CTRL: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_WR;
                        rq_req_addr_reg   <= {52'd0, ep_pcie_cap_point_reg + PCIE_CAP_LNKCTRL_OFFSET};
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= ep_lnk_ctrl_data;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_any_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_any_tag != req_tag_id) || !cpl_any_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        state <= ST_EP_SET_BAR0;
                    end
                end
            end

            ST_EP_SET_BAR0: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_WR;
                        rq_req_addr_reg   <= {52'd0, CFG_BAR0_OFFSET};
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= EP_BAR0_ADDR;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_any_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_any_tag != req_tag_id) || !cpl_any_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        state <= ST_EP_SET_BAR1;
                    end
                end
            end

            ST_EP_SET_BAR1: begin
                if (!ep_wait_cpl_reg) begin
                    if (s_axis_rq_tready[0] && !s_axis_rq_tvalid) begin
                        rq_req_valid_reg  <= 1'b1;
                        rq_req_type_reg   <= REQ_CFG_WR;
                        rq_req_addr_reg   <= {52'd0, CFG_BAR1_OFFSET};
                        rq_req_len_dw_reg <= 10'd1;
                        rq_req_tag_reg    <= req_tag_id;
                        rq_req_data_reg   <= EP_BAR1_ADDR;
                        ep_wait_cpl_reg   <= 1'b1;
                    end
                end
                else if (cpl_any_valid) begin
                    ep_wait_cpl_reg <= 1'b0;

                    if ((cpl_any_tag != req_tag_id) || !cpl_any_succeed) begin
                        state      <= ST_ERR;
                        init_error <= 1'b1;
                    end
                    else begin
                        cfg_byte_addr_reg <= rc_pcie_cap_point_reg + PCIE_CAP_DEVCTRL_OFFSET;
                        cfg_wait_done_reg <= 1'b0;
                        state             <= ST_RC_SET_DEV_CTRL;
                    end
                end
            end

            ST_RC_SET_DEV_CTRL: begin
                if (!cfg_wait_done_reg) begin
                    cfg_mgmt_write      <= 1'b1;
                    cfg_mgmt_write_data <= rc_dev_ctrl_data;
                    cfg_wait_done_reg   <= 1'b1;
                end
                else if (cfg_mgmt_read_write_done) begin
                    cfg_wait_done_reg <= 1'b0;
                    cfg_byte_addr_reg <= CFG_STATUS_CMD_OFFSET;
                    state             <= ST_RC_EN_CMD;
                end
            end

            ST_RC_EN_CMD: begin
                if (!cfg_wait_done_reg) begin
                    cfg_mgmt_write      <= 1'b1;
                    cfg_mgmt_write_data <= 32'h0000_0007;
                    cfg_wait_done_reg   <= 1'b1;
                end
                else if (cfg_mgmt_read_write_done) begin
                    cfg_wait_done_reg <= 1'b0;
                    state             <= ST_DONE;
                end
            end

            ST_DONE: begin
                init_done <= 1'b1;
                init_busy <= 1'b0;
                state     <= ST_IDLE;
            end

            ST_ERR: begin
                init_error <= 1'b1;
                init_busy  <= 1'b0;
                state      <= ST_IDLE;
            end

            default: begin
                state <= ST_IDLE;
            end
        endcase
    end
end
axis_rq #(
    .REQUESTER_ID                  (RC_BDF_ID                  ),
    .COMPLETER_ID                  (EP_BDF_ID                   )
) u_axis_rq (
    .clk                          (clk                          ),
    .rst_n                        (rst_n                        ),
    .s_axis_rq_tdata              (s_axis_rq_tdata              ),
    .s_axis_rq_tuser              (s_axis_rq_tuser              ),
    .s_axis_rq_tlast              (s_axis_rq_tlast              ),
    .s_axis_rq_tkeep              (s_axis_rq_tkeep              ),
    .s_axis_rq_tvalid             (s_axis_rq_tvalid             ),
    .s_axis_rq_tready             (s_axis_rq_tready             ),
    .req_valid                    (rq_req_valid_reg             ),
    .req_type                     (rq_req_type_reg              ),
    .req_addr                     (rq_req_addr_reg              ),
    .req_len_dw                   (rq_req_len_dw_reg            ),
    .req_tag                      (rq_req_tag_reg               ),
    .req_data                     (rq_req_data_reg              ) 
);

axis_rc u_axis_rc (
    .clk                          (clk                          ),
    .rst_n                        (rst_n                        ),
    .m_axis_rc_tdata              (m_axis_rc_tdata              ),
    .m_axis_rc_tkeep              (m_axis_rc_tkeep              ),
    .m_axis_rc_tlast              (m_axis_rc_tlast              ),
    .m_axis_rc_tvalid             (m_axis_rc_tvalid             ),
    .m_axis_rc_tready             (m_axis_rc_tready             ),
    .m_axis_rc_tuser              (m_axis_rc_tuser              ),
    .cpl_valid                    (cpl_valid                    ),
    .cpl_tag                      (cpl_tag                      ),
    .cpl_status                   (cpl_status                   ),
    .cpl_succeed                  (cpl_succeed                  ),
    .cpl_data                     (cpl_data                     ) 
);


endmodule
