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

module nvme_top (
    input  wire                         clk_50,
    output wire                         led,
    output wire                         perstn,
    output wire                         ssd_en,
    input  wire                         pcie_sys_clk_p,
    input  wire                         pcie_sys_clk_n,
    input  wire                         pcie_sys_rst_n,
    output wire [3:0]                   pci_exp_txp,
    output wire [3:0]                   pci_exp_txn,
    input  wire [3:0]                   pci_exp_rxp,
    input  wire [3:0]                   pci_exp_rxn,

    input  wire                         rd_start,
    input  wire [63:0]                  rd_start_lba,
    input  wire [63:0]                  rd_byte_len,
    input  wire [63:0]                  rd_buf_base,
    output wire                         rd_busy,
    output wire                         rd_done,
    output wire                         rd_error,
    input  wire                         wr_start,
    input  wire [63:0]                  wr_start_lba,
    input  wire [63:0]                  wr_byte_len,
    input  wire [63:0]                  wr_buf_base,
    input  wire                         wr_cmd_data_ready,
    output wire                         wr_busy,
    output wire                         wr_done,
    output wire                         wr_error,
    output wire                         admin_done_reg,
    output wire                         user_clk_out,
    output wire                         user_rst_n_out,
    output wire                         user_lnk_up_out,
    output wire                         user_reset_out,

    input  wire                         tx_axis_tvalid,
    output wire                         tx_axis_tready,
    input  wire [255:0]                 tx_axis_tdata,
    input  wire [31:0]                  tx_axis_tkeep,
    input  wire                         tx_axis_tlast,

    output wire                         rx_axis_tvalid,
    input  wire                         rx_axis_tready,
    output wire [255:0]                 rx_axis_tdata,
    output wire [31:0]                  rx_axis_tkeep,
    output wire                         rx_axis_tlast
);

localparam [15:0] RC_BDF_ID    = 16'h0000;
localparam [15:0] EP_BDF_ID    = 16'h0100;
localparam [31:0] EP_BAR0_ADDR = 32'h6000_0004;
localparam [31:0] EP_BAR1_ADDR = 32'h0000_0000;
localparam [15:0] INIT_WAIT_CYCLES = 16'd5000;
localparam [15:0] IO_QUEUE_SIZE     = 16'd64;

// PCIe core status
wire                                user_clk;
wire                                user_reset;
wire                                user_lnk_up;

// PCIe hard-IP AXIS ports
wire [255:0]                        m_axis_cq_tdata;
wire [87:0]                         m_axis_cq_tuser;
wire                                m_axis_cq_tlast;
wire [7:0]                          m_axis_cq_tkeep;
wire                                m_axis_cq_tvalid;
wire                                m_axis_cq_tready;

wire [255:0]                        s_axis_cc_tdata;
wire [32:0]                         s_axis_cc_tuser;
wire                                s_axis_cc_tlast;
wire [7:0]                          s_axis_cc_tkeep;
wire                                s_axis_cc_tvalid;
wire [3:0]                          s_axis_cc_tready;

wire                                s_axis_rq_tlast;
wire [255:0]                        s_axis_rq_tdata;
wire [61:0]                         s_axis_rq_tuser;
wire [7:0]                          s_axis_rq_tkeep;
wire [3:0]                          s_axis_rq_tready;
wire                                s_axis_rq_tvalid;

wire [255:0]                        m_axis_rc_tdata;
wire [74:0]                         m_axis_rc_tuser;
wire                                m_axis_rc_tlast;
wire [7:0]                          m_axis_rc_tkeep;
wire                                m_axis_rc_tvalid;
wire                                m_axis_rc_tready;

// AXIS clients: PCIe init, NVMe init, admin, and RW engine
wire                                pcie_s_axis_rq_tlast;
wire [255:0]                        pcie_s_axis_rq_tdata;
wire [61:0]                         pcie_s_axis_rq_tuser;
wire [7:0]                          pcie_s_axis_rq_tkeep;
wire [3:0]                          pcie_s_axis_rq_tready;
wire                                pcie_s_axis_rq_tvalid;
wire                                pcie_m_axis_rc_tready;
wire                                pcie_m_axis_rc_tvalid;

wire                                nvme_s_axis_rq_tlast;
wire [255:0]                        nvme_s_axis_rq_tdata;
wire [61:0]                         nvme_s_axis_rq_tuser;
wire [7:0]                          nvme_s_axis_rq_tkeep;
wire [3:0]                          nvme_s_axis_rq_tready;
wire                                nvme_s_axis_rq_tvalid;
wire                                nvme_m_axis_rc_tready;
wire                                nvme_m_axis_rc_tvalid;

wire                                admin_s_axis_rq_tlast;
wire [255:0]                        admin_s_axis_rq_tdata;
wire [61:0]                         admin_s_axis_rq_tuser;
wire [7:0]                          admin_s_axis_rq_tkeep;
wire [3:0]                          admin_s_axis_rq_tready;
wire                                admin_s_axis_rq_tvalid;

wire                                rw_s_axis_rq_tlast;
wire [255:0]                        rw_s_axis_rq_tdata;
wire [61:0]                         rw_s_axis_rq_tuser;
wire [7:0]                          rw_s_axis_rq_tkeep;
wire [3:0]                          rw_s_axis_rq_tready;
wire                                rw_s_axis_rq_tvalid;

wire [255:0]                        admin_s_axis_cc_tdata;
wire [32:0]                         admin_s_axis_cc_tuser;
wire                                admin_s_axis_cc_tlast;
wire [7:0]                          admin_s_axis_cc_tkeep;
wire                                admin_s_axis_cc_tvalid;
wire                                admin_s_axis_cc_tready;

wire [255:0]                        rw_s_axis_cc_tdata;
wire [32:0]                         rw_s_axis_cc_tuser;
wire                                rw_s_axis_cc_tlast;
wire [7:0]                          rw_s_axis_cc_tkeep;
wire                                rw_s_axis_cc_tvalid;
wire                                rw_s_axis_cc_tready;

wire                                admin_m_axis_cq_tready;
wire                                rw_m_axis_cq_tready;

// Admin identify/status outputs
wire                                admin_busy;
wire                                admin_done;
wire                                admin_error;
wire [7:0]                          admin_mdts;
wire [31:0]                         admin_namespace_count;
wire [63:0]                         admin_active_namespace_id;
wire [63:0]                         admin_namespace_size;
wire [7:0]                          admin_formatted_lba_size;
wire [7:0]                          admin_lbads;
wire [31:0]                         admin_lba_size_bytes;
wire [15:0]                         admin_last_cpl_status;

// PCIe config/status
wire [15:0]                         localID;
wire                                link_status;
wire [1:0]                          MaxPayloadSize;
wire [2:0]                          MaxReadReqSize;

wire [9:0]                          cfg_mgmt_addr;
wire [7:0]                          cfg_mgmt_function_number;
wire                                cfg_mgmt_write;
wire [31:0]                         cfg_mgmt_write_data;
wire [3:0]                          cfg_mgmt_byte_enable;
wire                                cfg_mgmt_read;
wire [31:0]                         cfg_mgmt_read_data;
wire                                cfg_mgmt_read_write_done;
wire                                cfg_mgmt_debug_access;

// Init status
wire                                pcie_init_done;
wire                                pcie_init_busy;
wire                                pcie_init_error;

wire                                nvme_init_done;
wire                                nvme_init_busy;
wire                                nvme_init_error;
wire [15:0]                         nvme_mqes;
wire [3:0]                          nvme_mpsmin;

wire                                pcie_init_start_reg;
wire                                pcie_init_done_reg;
wire                                nvme_init_done_reg;
wire                                rst_n;
reg  [2:0]                          user_rst_n_pipe = 3'b000;

// Startup sequencer outputs
wire                                module_nvme_init_start;
wire                                module_admin_start;

// AXIS arbitration selects
wire                                admin_axis_sel;
wire                                pcie_axis_sel;
wire                                nvme_axis_sel;
wire                                rw_axis_sel;

assign ssd_en = 1'b1;

// AXIS arbitration between init/admin/RW clients.
axis_arbit u_axis_arbit (
    .pcie_init_done                    (pcie_init_done_reg        ),
    .nvme_init_done                    (nvme_init_done_reg        ),
    .admin_done                        (admin_done_reg            ),
    .pcie_axis_sel                     (pcie_axis_sel             ),
    .nvme_axis_sel                     (nvme_axis_sel             ),
    .admin_axis_sel                    (admin_axis_sel            ),
    .rw_axis_sel                       (rw_axis_sel               ),
    .s_axis_rq_tdata                   (s_axis_rq_tdata           ),
    .s_axis_rq_tuser                   (s_axis_rq_tuser           ),
    .s_axis_rq_tlast                   (s_axis_rq_tlast           ),
    .s_axis_rq_tkeep                   (s_axis_rq_tkeep           ),
    .s_axis_rq_tvalid                  (s_axis_rq_tvalid          ),
    .s_axis_rq_tready                  (s_axis_rq_tready          ),
    .pcie_s_axis_rq_tlast              (pcie_s_axis_rq_tlast      ),
    .pcie_s_axis_rq_tdata              (pcie_s_axis_rq_tdata      ),
    .pcie_s_axis_rq_tuser              (pcie_s_axis_rq_tuser      ),
    .pcie_s_axis_rq_tkeep              (pcie_s_axis_rq_tkeep      ),
    .pcie_s_axis_rq_tready             (pcie_s_axis_rq_tready     ),
    .pcie_s_axis_rq_tvalid             (pcie_s_axis_rq_tvalid     ),
    .nvme_s_axis_rq_tlast              (nvme_s_axis_rq_tlast      ),
    .nvme_s_axis_rq_tdata              (nvme_s_axis_rq_tdata      ),
    .nvme_s_axis_rq_tuser              (nvme_s_axis_rq_tuser      ),
    .nvme_s_axis_rq_tkeep              (nvme_s_axis_rq_tkeep      ),
    .nvme_s_axis_rq_tready             (nvme_s_axis_rq_tready     ),
    .nvme_s_axis_rq_tvalid             (nvme_s_axis_rq_tvalid     ),
    .admin_s_axis_rq_tlast             (admin_s_axis_rq_tlast     ),
    .admin_s_axis_rq_tdata             (admin_s_axis_rq_tdata     ),
    .admin_s_axis_rq_tuser             (admin_s_axis_rq_tuser     ),
    .admin_s_axis_rq_tkeep             (admin_s_axis_rq_tkeep     ),
    .admin_s_axis_rq_tready            (admin_s_axis_rq_tready    ),
    .admin_s_axis_rq_tvalid            (admin_s_axis_rq_tvalid    ),
    .rw_s_axis_rq_tlast                (rw_s_axis_rq_tlast        ),
    .rw_s_axis_rq_tdata                (rw_s_axis_rq_tdata        ),
    .rw_s_axis_rq_tuser                (rw_s_axis_rq_tuser        ),
    .rw_s_axis_rq_tkeep                (rw_s_axis_rq_tkeep        ),
    .rw_s_axis_rq_tready               (rw_s_axis_rq_tready       ),
    .rw_s_axis_rq_tvalid               (rw_s_axis_rq_tvalid       ),
    .s_axis_cc_tdata                   (s_axis_cc_tdata           ),
    .s_axis_cc_tuser                   (s_axis_cc_tuser           ),
    .s_axis_cc_tlast                   (s_axis_cc_tlast           ),
    .s_axis_cc_tkeep                   (s_axis_cc_tkeep           ),
    .s_axis_cc_tvalid                  (s_axis_cc_tvalid          ),
    .s_axis_cc_tready                  (s_axis_cc_tready          ),
    .admin_s_axis_cc_tdata             (admin_s_axis_cc_tdata     ),
    .admin_s_axis_cc_tuser             (admin_s_axis_cc_tuser     ),
    .admin_s_axis_cc_tlast             (admin_s_axis_cc_tlast     ),
    .admin_s_axis_cc_tkeep             (admin_s_axis_cc_tkeep     ),
    .admin_s_axis_cc_tvalid            (admin_s_axis_cc_tvalid    ),
    .admin_s_axis_cc_tready            (admin_s_axis_cc_tready    ),
    .rw_s_axis_cc_tdata                (rw_s_axis_cc_tdata        ),
    .rw_s_axis_cc_tuser                (rw_s_axis_cc_tuser        ),
    .rw_s_axis_cc_tlast                (rw_s_axis_cc_tlast        ),
    .rw_s_axis_cc_tkeep                (rw_s_axis_cc_tkeep        ),
    .rw_s_axis_cc_tvalid               (rw_s_axis_cc_tvalid       ),
    .rw_s_axis_cc_tready               (rw_s_axis_cc_tready       ),
    .m_axis_cq_tready                  (m_axis_cq_tready          ),
    .admin_m_axis_cq_tready            (admin_m_axis_cq_tready    ),
    .rw_m_axis_cq_tready               (rw_m_axis_cq_tready       ),
    .m_axis_rc_tvalid                  (m_axis_rc_tvalid          ),
    .m_axis_rc_tready                  (m_axis_rc_tready          ),
    .pcie_m_axis_rc_tvalid             (pcie_m_axis_rc_tvalid     ),
    .pcie_m_axis_rc_tready             (pcie_m_axis_rc_tready     ),
    .nvme_m_axis_rc_tvalid             (nvme_m_axis_rc_tvalid     ),
    .nvme_m_axis_rc_tready             (nvme_m_axis_rc_tready     )
);
// PCIe root-port hard-IP wrapper.
pcie_rootport_core u_pcie_rootport_core (
    .clk_125m                   (clk_50),
    .pcie_sys_clk_p             (pcie_sys_clk_p),
    .pcie_sys_clk_n             (pcie_sys_clk_n),
    .pcie_sys_rst_n             (pcie_sys_rst_n),
    .ep_perst_n                 (perstn),
    .pci_exp_txp                (pci_exp_txp),
    .pci_exp_txn                (pci_exp_txn),
    .pci_exp_rxp                (pci_exp_rxp),
    .pci_exp_rxn                (pci_exp_rxn),
    .user_clk_out               (user_clk),
    .user_reset_out             (user_reset),
    .user_lnk_up                (user_lnk_up),
    .m_axis_cq_tdata            (m_axis_cq_tdata),
    .m_axis_cq_tuser            (m_axis_cq_tuser),
    .m_axis_cq_tlast            (m_axis_cq_tlast),
    .m_axis_cq_tkeep            (m_axis_cq_tkeep),
    .m_axis_cq_tvalid           (m_axis_cq_tvalid),
    .m_axis_cq_tready           (m_axis_cq_tready),
    .s_axis_cc_tdata            (s_axis_cc_tdata),
    .s_axis_cc_tuser            (s_axis_cc_tuser),
    .s_axis_cc_tlast            (s_axis_cc_tlast),
    .s_axis_cc_tkeep            (s_axis_cc_tkeep),
    .s_axis_cc_tvalid           (s_axis_cc_tvalid),
    .s_axis_cc_tready           (s_axis_cc_tready),
    .s_axis_rq_tlast            (s_axis_rq_tlast),
    .s_axis_rq_tdata            (s_axis_rq_tdata),
    .s_axis_rq_tuser            (s_axis_rq_tuser),
    .s_axis_rq_tkeep            (s_axis_rq_tkeep),
    .s_axis_rq_tready           (s_axis_rq_tready),
    .s_axis_rq_tvalid           (s_axis_rq_tvalid),
    .m_axis_rc_tdata            (m_axis_rc_tdata),
    .m_axis_rc_tuser            (m_axis_rc_tuser),
    .m_axis_rc_tlast            (m_axis_rc_tlast),
    .m_axis_rc_tkeep            (m_axis_rc_tkeep),
    .m_axis_rc_tvalid           (m_axis_rc_tvalid),
    .m_axis_rc_tready           (m_axis_rc_tready),
    .localID                    (localID),
    .link_status                (link_status),
    .MaxPayloadSize             (MaxPayloadSize),
    .MaxReadReqSize             (MaxReadReqSize),
    .cfg_mgmt_addr              (cfg_mgmt_addr),
    .cfg_mgmt_function_number   (cfg_mgmt_function_number),
    .cfg_mgmt_write             (cfg_mgmt_write),
    .cfg_mgmt_write_data        (cfg_mgmt_write_data),
    .cfg_mgmt_byte_enable       (cfg_mgmt_byte_enable),
    .cfg_mgmt_read              (cfg_mgmt_read),
    .cfg_mgmt_read_data         (cfg_mgmt_read_data),
    .cfg_mgmt_read_write_done   (cfg_mgmt_read_write_done),
    .cfg_mgmt_debug_access      (cfg_mgmt_debug_access)
);

always @(posedge user_clk) begin
    if (pcie_sys_rst_n && !user_reset && user_lnk_up) begin
        user_rst_n_pipe <= {user_rst_n_pipe[1:0], 1'b1};
    end
    else begin
        user_rst_n_pipe <= 3'b000;
    end
end

assign rst_n          = user_rst_n_pipe[2];
assign user_clk_out   = user_clk;
assign user_rst_n_out = rst_n;
assign user_lnk_up_out = user_lnk_up;
assign user_reset_out = user_reset;
// PCIe config-space initialization.
pcie_init #(
    .RC_BDF_ID                  (RC_BDF_ID),
    .EP_BDF_ID                  (EP_BDF_ID),
    .EP_BAR0_ADDR               (EP_BAR0_ADDR),
    .EP_BAR1_ADDR               (EP_BAR1_ADDR)
) u_pcie_init (
    .clk                        (user_clk),
    .rst_n                      (rst_n),
    .init_start                 (pcie_init_start_reg),
    .init_done                  (pcie_init_done),
    .init_busy                  (pcie_init_busy),
    .init_error                 (pcie_init_error),
    .cfg_mgmt_addr              (cfg_mgmt_addr),
    .cfg_mgmt_function_number   (cfg_mgmt_function_number),
    .cfg_mgmt_write             (cfg_mgmt_write),
    .cfg_mgmt_write_data        (cfg_mgmt_write_data),
    .cfg_mgmt_byte_enable       (cfg_mgmt_byte_enable),
    .cfg_mgmt_read              (cfg_mgmt_read),
    .cfg_mgmt_read_data         (cfg_mgmt_read_data),
    .cfg_mgmt_read_write_done   (cfg_mgmt_read_write_done),
    .cfg_mgmt_debug_access      (cfg_mgmt_debug_access),
    .s_axis_rq_tdata            (pcie_s_axis_rq_tdata),
    .s_axis_rq_tuser            (pcie_s_axis_rq_tuser),
    .s_axis_rq_tlast            (pcie_s_axis_rq_tlast),
    .s_axis_rq_tkeep            (pcie_s_axis_rq_tkeep),
    .s_axis_rq_tvalid           (pcie_s_axis_rq_tvalid),
    .s_axis_rq_tready           (pcie_s_axis_rq_tready),
    .m_axis_rc_tdata            (m_axis_rc_tdata),
    .m_axis_rc_tkeep            (m_axis_rc_tkeep),
    .m_axis_rc_tlast            (m_axis_rc_tlast),
    .m_axis_rc_tvalid           (pcie_m_axis_rc_tvalid),
    .m_axis_rc_tready           (pcie_m_axis_rc_tready),
    .m_axis_rc_tuser            (m_axis_rc_tuser)
);



// Startup pulse generation and init-done latches.
module_start #(
    .PCIE_INIT_WAIT_CYCLES              (INIT_WAIT_CYCLES          )
) u_module_start (
    .clk                                (user_clk                  ),
    .rst_n                              (rst_n                     ),
    .led_clk                            (clk_50                    ),
    .led_rst_n                          (pcie_sys_rst_n            ),
    .user_lnk_up                        (user_lnk_up               ),
    .module_pcie_init_done              (pcie_init_done            ),
    .module_nvme_init_done              (nvme_init_done            ),
    .module_admin_init_done             (admin_done                ),
    .module_pcie_init_start             (pcie_init_start_reg       ),
    .module_pcie_init_done_reg          (pcie_init_done_reg        ),
    .module_nvme_init_done_reg          (nvme_init_done_reg        ),
    .module_admin_init_done_reg         (admin_done_reg            ),
    .module_nvme_init_start             (module_nvme_init_start    ),
    .module_admin_start                 (module_admin_start        ),
    .module_iorw_start                  (                          ),
    .led                                (led                       )
);


// NVMe controller initialization.
nvme_init #(
    .RC_BDF_ID                          (RC_BDF_ID                 ),
    .EP_BDF_ID                          (EP_BDF_ID                 ),
    .EP_BAR0_ADDR                       (EP_BAR0_ADDR              ),
    .EP_BAR1_ADDR                       (EP_BAR1_ADDR              )
) u_nvme_init (
    .clk                                (user_clk                  ),
    .rst_n                              (rst_n                     ),
    .init_start                         (module_nvme_init_start    ),
    .init_done                          (nvme_init_done            ),
    .init_busy                          (nvme_init_busy            ),
    .init_error                         (nvme_init_error           ),
    .s_axis_rq_tdata                    (nvme_s_axis_rq_tdata      ),
    .s_axis_rq_tuser                    (nvme_s_axis_rq_tuser      ),
    .s_axis_rq_tlast                    (nvme_s_axis_rq_tlast      ),
    .s_axis_rq_tkeep                    (nvme_s_axis_rq_tkeep      ),
    .s_axis_rq_tvalid                   (nvme_s_axis_rq_tvalid     ),
    .s_axis_rq_tready                   (nvme_s_axis_rq_tready     ),
    .m_axis_rc_tdata                    (m_axis_rc_tdata           ),
    .m_axis_rc_tkeep                    (m_axis_rc_tkeep           ),
    .m_axis_rc_tlast                    (m_axis_rc_tlast           ),
    .m_axis_rc_tvalid                   (nvme_m_axis_rc_tvalid     ),
    .m_axis_rc_tready                   (nvme_m_axis_rc_tready     ),
    .m_axis_rc_tuser                    (m_axis_rc_tuser           ),
    .nvme_mqes                          (nvme_mqes                 ),
    .nvme_mpsmin                        (nvme_mpsmin               )
);


// Admin identify and queue setup commands.
admin_cmds #(
    .RC_BDF_ID(RC_BDF_ID),
    .EP_BDF_ID(EP_BDF_ID)
)u_admin_cmds(
    .clk                                (user_clk                  ),
    .rst_n                              (rst_n                     ),
    .admin_start                        (module_admin_start        ),
    .admin_busy                         (admin_busy                ),
    .admin_done                         (admin_done                ),
    .admin_error                        (admin_error               ),
    .mdts                               (admin_mdts                ),
    .namespace_count                    (admin_namespace_count     ),
    .active_namespace_id                (admin_active_namespace_id ),
    .namespace_size                     (admin_namespace_size      ),
    .formatted_lba_size                 (admin_formatted_lba_size  ),
    .lbads                              (admin_lbads               ),
    .lba_size_bytes                     (admin_lba_size_bytes      ),
    .last_cpl_status                    (admin_last_cpl_status     ),
    .s_axis_rq_tdata                    (admin_s_axis_rq_tdata     ),
    .s_axis_rq_tuser                    (admin_s_axis_rq_tuser     ),
    .s_axis_rq_tlast                    (admin_s_axis_rq_tlast     ),
    .s_axis_rq_tkeep                    (admin_s_axis_rq_tkeep     ),
    .s_axis_rq_tvalid                   (admin_s_axis_rq_tvalid    ),
    .s_axis_rq_tready                   (admin_s_axis_rq_tready    ),
    .m_axis_cq_tdata                    (m_axis_cq_tdata           ),
    .m_axis_cq_tlast                    (m_axis_cq_tlast           ),
    .m_axis_cq_tvalid                   (m_axis_cq_tvalid          ),
    .m_axis_cq_tuser                    (m_axis_cq_tuser           ),
    .m_axis_cq_tkeep                    (m_axis_cq_tkeep           ),
    .m_axis_cq_tready                   (admin_m_axis_cq_tready    ),
    .s_axis_cc_tdata                    (admin_s_axis_cc_tdata     ),
    .s_axis_cc_tkeep                    (admin_s_axis_cc_tkeep     ),
    .s_axis_cc_tlast                    (admin_s_axis_cc_tlast     ),
    .s_axis_cc_tvalid                   (admin_s_axis_cc_tvalid    ),
    .s_axis_cc_tuser                    (admin_s_axis_cc_tuser     ),
    .s_axis_cc_tready                   (admin_s_axis_cc_tready    )
);


 
// RW engine: NVMe read/write command path and host data AXIS.
rw_engine u_rw_engine(
    .clk                                (user_clk                  ),
    .rst_n                              (rst_n                     ),
    .rd_start                           (rd_start                  ),
    .rd_start_lba                       (rd_start_lba             ),
    .rd_byte_len                        (rd_byte_len              ),
    .rd_buf_base                        (rd_buf_base              ),
    .rd_busy                            (rd_busy                   ),
    .rd_done                            (rd_done                   ),
    .rd_error                           (rd_error                  ),
    .wr_start                           (wr_start                  ),
    .wr_start_lba                       (wr_start_lba             ),
    .wr_byte_len                        (wr_byte_len              ),
    .wr_buf_base                        (wr_buf_base              ),
    .wr_cmd_data_ready                  (wr_cmd_data_ready        ),
    .wr_busy                            (wr_busy                   ),
    .wr_done                            (wr_done                   ),
    .wr_error                           (wr_error                  ),
    .mode_multi                         (1'b0                      ),
    .nsid                               (32'd1                     ),
    .nvme_mdts                          (admin_mdts                ),
    .nvme_namespace_size                (admin_namespace_size      ),
    .nvme_lbads                         (admin_lbads               ),
    .nvme_lba_size_bytes                (admin_lba_size_bytes      ),
    .io_queue_size                      (IO_QUEUE_SIZE             ),
    .m_axis_tvalid                      (rx_axis_tvalid            ),
    .m_axis_tready                      (rx_axis_tready            ),
    .m_axis_tdata                       (rx_axis_tdata             ),
    .m_axis_tkeep                       (rx_axis_tkeep             ),
    .m_axis_tlast                       (rx_axis_tlast             ),
    .s_axis_tvalid                      (tx_axis_tvalid            ),
    .s_axis_tready                      (tx_axis_tready            ),
    .s_axis_tdata                       (tx_axis_tdata             ),
    .s_axis_tkeep                       (tx_axis_tkeep             ),
    .s_axis_tlast                       (tx_axis_tlast             ),
    .s_axis_rq_tdata                    (rw_s_axis_rq_tdata        ),
    .s_axis_rq_tuser                    (rw_s_axis_rq_tuser        ),
    .s_axis_rq_tlast                    (rw_s_axis_rq_tlast        ),
    .s_axis_rq_tkeep                    (rw_s_axis_rq_tkeep        ),
    .s_axis_rq_tvalid                   (rw_s_axis_rq_tvalid       ),
    .s_axis_rq_tready                   (rw_s_axis_rq_tready       ),
    .m_axis_cq_tdata                    (m_axis_cq_tdata           ),
    .m_axis_cq_tlast                    (m_axis_cq_tlast           ),
    .m_axis_cq_tvalid                   (m_axis_cq_tvalid          ),
    .m_axis_cq_tuser                    (m_axis_cq_tuser           ),
    .m_axis_cq_tkeep                    (m_axis_cq_tkeep           ),
    .m_axis_cq_tready                   (rw_m_axis_cq_tready       ),
    .s_axis_cc_tdata                    (rw_s_axis_cc_tdata        ),
    .s_axis_cc_tkeep                    (rw_s_axis_cc_tkeep        ),
    .s_axis_cc_tlast                    (rw_s_axis_cc_tlast        ),
    .s_axis_cc_tvalid                   (rw_s_axis_cc_tvalid       ),
    .s_axis_cc_tuser                    (rw_s_axis_cc_tuser        ),
    .s_axis_cc_tready                   (rw_s_axis_cc_tready       )
);

endmodule


