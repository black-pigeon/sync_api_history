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
module axis_arbit (
    input  wire         pcie_init_done,
    input  wire         nvme_init_done,
    input  wire         admin_done,

    output wire         pcie_axis_sel,
    output wire         nvme_axis_sel,
    output wire         admin_axis_sel,
    output wire         rw_axis_sel,

    output wire [255:0] s_axis_rq_tdata,
    output wire [61:0]  s_axis_rq_tuser,
    output wire         s_axis_rq_tlast,
    output wire [7:0]   s_axis_rq_tkeep,
    output wire         s_axis_rq_tvalid,
    input  wire [3:0]   s_axis_rq_tready,

    input  wire         pcie_s_axis_rq_tlast,
    input  wire [255:0] pcie_s_axis_rq_tdata,
    input  wire [61:0]  pcie_s_axis_rq_tuser,
    input  wire [7:0]   pcie_s_axis_rq_tkeep,
    output wire [3:0]   pcie_s_axis_rq_tready,
    input  wire         pcie_s_axis_rq_tvalid,

    input  wire         nvme_s_axis_rq_tlast,
    input  wire [255:0] nvme_s_axis_rq_tdata,
    input  wire [61:0]  nvme_s_axis_rq_tuser,
    input  wire [7:0]   nvme_s_axis_rq_tkeep,
    output wire [3:0]   nvme_s_axis_rq_tready,
    input  wire         nvme_s_axis_rq_tvalid,

    input  wire         admin_s_axis_rq_tlast,
    input  wire [255:0] admin_s_axis_rq_tdata,
    input  wire [61:0]  admin_s_axis_rq_tuser,
    input  wire [7:0]   admin_s_axis_rq_tkeep,
    output wire [3:0]   admin_s_axis_rq_tready,
    input  wire         admin_s_axis_rq_tvalid,

    input  wire         rw_s_axis_rq_tlast,
    input  wire [255:0] rw_s_axis_rq_tdata,
    input  wire [61:0]  rw_s_axis_rq_tuser,
    input  wire [7:0]   rw_s_axis_rq_tkeep,
    output wire [3:0]   rw_s_axis_rq_tready,
    input  wire         rw_s_axis_rq_tvalid,

    output wire [255:0] s_axis_cc_tdata,
    output wire [32:0]  s_axis_cc_tuser,
    output wire         s_axis_cc_tlast,
    output wire [7:0]   s_axis_cc_tkeep,
    output wire         s_axis_cc_tvalid,
    input  wire [3:0]   s_axis_cc_tready,

    input  wire [255:0] admin_s_axis_cc_tdata,
    input  wire [32:0]  admin_s_axis_cc_tuser,
    input  wire         admin_s_axis_cc_tlast,
    input  wire [7:0]   admin_s_axis_cc_tkeep,
    input  wire         admin_s_axis_cc_tvalid,
    output wire         admin_s_axis_cc_tready,

    input  wire [255:0] rw_s_axis_cc_tdata,
    input  wire [32:0]  rw_s_axis_cc_tuser,
    input  wire         rw_s_axis_cc_tlast,
    input  wire [7:0]   rw_s_axis_cc_tkeep,
    input  wire         rw_s_axis_cc_tvalid,
    output wire         rw_s_axis_cc_tready,

    output wire         m_axis_cq_tready,
    input  wire         admin_m_axis_cq_tready,
    input  wire         rw_m_axis_cq_tready,

    input  wire         m_axis_rc_tvalid,
    output wire         m_axis_rc_tready,
    output wire         pcie_m_axis_rc_tvalid,
    input  wire         pcie_m_axis_rc_tready,
    output wire         nvme_m_axis_rc_tvalid,
    input  wire         nvme_m_axis_rc_tready
);

assign pcie_axis_sel  = !pcie_init_done;
assign nvme_axis_sel  = pcie_init_done && !nvme_init_done;
assign admin_axis_sel = pcie_init_done && nvme_init_done && !admin_done;
assign rw_axis_sel    = pcie_init_done && nvme_init_done && admin_done;

assign s_axis_rq_tdata  = pcie_axis_sel  ? pcie_s_axis_rq_tdata  :
                          nvme_axis_sel  ? nvme_s_axis_rq_tdata  :
                          admin_axis_sel ? admin_s_axis_rq_tdata :
                          rw_axis_sel    ? rw_s_axis_rq_tdata    : 256'd0;
assign s_axis_rq_tuser  = pcie_axis_sel  ? pcie_s_axis_rq_tuser  :
                          nvme_axis_sel  ? nvme_s_axis_rq_tuser  :
                          admin_axis_sel ? admin_s_axis_rq_tuser :
                          rw_axis_sel    ? rw_s_axis_rq_tuser    : 62'd0;
assign s_axis_rq_tlast  = pcie_axis_sel  ? pcie_s_axis_rq_tlast  :
                          nvme_axis_sel  ? nvme_s_axis_rq_tlast  :
                          admin_axis_sel ? admin_s_axis_rq_tlast :
                          rw_axis_sel    ? rw_s_axis_rq_tlast    : 1'b0;
assign s_axis_rq_tkeep  = pcie_axis_sel  ? pcie_s_axis_rq_tkeep  :
                          nvme_axis_sel  ? nvme_s_axis_rq_tkeep  :
                          admin_axis_sel ? admin_s_axis_rq_tkeep :
                          rw_axis_sel    ? rw_s_axis_rq_tkeep    : 8'd0;
assign s_axis_rq_tvalid = pcie_axis_sel  ? pcie_s_axis_rq_tvalid :
                          nvme_axis_sel  ? nvme_s_axis_rq_tvalid :
                          admin_axis_sel ? admin_s_axis_rq_tvalid:
                          rw_axis_sel    ? rw_s_axis_rq_tvalid   : 1'b0;

assign pcie_s_axis_rq_tready  = pcie_axis_sel  ? s_axis_rq_tready : 4'd0;
assign nvme_s_axis_rq_tready  = nvme_axis_sel  ? s_axis_rq_tready : 4'd0;
assign admin_s_axis_rq_tready = admin_axis_sel ? s_axis_rq_tready : 4'd0;
assign rw_s_axis_rq_tready    = rw_axis_sel    ? s_axis_rq_tready : 4'd0;

assign s_axis_cc_tdata  = admin_axis_sel ? admin_s_axis_cc_tdata  :
                          rw_axis_sel    ? rw_s_axis_cc_tdata     : 256'd0;
assign s_axis_cc_tuser  = admin_axis_sel ? admin_s_axis_cc_tuser  :
                          rw_axis_sel    ? rw_s_axis_cc_tuser     : 33'd0;
assign s_axis_cc_tlast  = admin_axis_sel ? admin_s_axis_cc_tlast  :
                          rw_axis_sel    ? rw_s_axis_cc_tlast     : 1'b0;
assign s_axis_cc_tkeep  = admin_axis_sel ? admin_s_axis_cc_tkeep  :
                          rw_axis_sel    ? rw_s_axis_cc_tkeep     : 8'd0;
assign s_axis_cc_tvalid = admin_axis_sel ? admin_s_axis_cc_tvalid :
                          rw_axis_sel    ? rw_s_axis_cc_tvalid    : 1'b0;

assign admin_s_axis_cc_tready = admin_axis_sel ? s_axis_cc_tready[0] : 1'b0;
assign rw_s_axis_cc_tready    = rw_axis_sel    ? s_axis_cc_tready[0] : 1'b0;

assign m_axis_cq_tready = admin_axis_sel ? admin_m_axis_cq_tready :
                          rw_axis_sel    ? rw_m_axis_cq_tready    : 1'b1;

assign pcie_m_axis_rc_tvalid = pcie_axis_sel ? m_axis_rc_tvalid : 1'b0;
assign nvme_m_axis_rc_tvalid = nvme_axis_sel ? m_axis_rc_tvalid : 1'b0;
assign m_axis_rc_tready      = pcie_axis_sel ? pcie_m_axis_rc_tready :
                               nvme_axis_sel ? nvme_m_axis_rc_tready : 1'b0;

endmodule