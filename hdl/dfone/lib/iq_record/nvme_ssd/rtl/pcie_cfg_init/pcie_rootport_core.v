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
module pcie_rootport_core(
   // input           wire                                refclk_50m,
    input  wire                         clk_125m       ,

    input  wire                         pcie_sys_clk_p ,
    input  wire                         pcie_sys_clk_n ,
    input  wire                         pcie_sys_rst_n ,

    output wire                         ep_perst_n     ,
    output wire          [   3: 0]      pci_exp_txp    ,
    output wire          [   3: 0]      pci_exp_txn    ,
    input  wire          [   3: 0]      pci_exp_rxp    ,
    input  wire          [   3: 0]      pci_exp_rxn    ,
  	/********************************/
  	//user_interface010
  	/********************************/

  	//clk rst
    output wire                         user_clk_out   ,
    output wire                         user_lnk_up    ,
    output wire                         user_reset_out ,
//user_cq_cc_interface
    output wire          [ 255: 0]      m_axis_cq_tdata,
    output wire          [  87: 0]      m_axis_cq_tuser,
    output wire                         m_axis_cq_tlast,
    output wire          [   7: 0]      m_axis_cq_tkeep,
    output wire                         m_axis_cq_tvalid,
    input  wire                         m_axis_cq_tready,
	
    input  wire          [ 255: 0]      s_axis_cc_tdata,
    input  wire          [  32: 0]      s_axis_cc_tuser,
    input  wire                         s_axis_cc_tlast,
    input  wire          [   7: 0]      s_axis_cc_tkeep,
    input  wire                         s_axis_cc_tvalid,
    output wire          [   3: 0]      s_axis_cc_tready,
//user_rq_rc_interface
    input  wire                         s_axis_rq_tlast,
    input  wire          [ 255: 0]      s_axis_rq_tdata,
    input  wire          [  61: 0]      s_axis_rq_tuser,
    input  wire          [   7: 0]      s_axis_rq_tkeep,
    output wire          [   3: 0]      s_axis_rq_tready,
    input  wire                         s_axis_rq_tvalid,
 
    output wire          [ 255: 0]      m_axis_rc_tdata,
    output wire          [  74: 0]      m_axis_rc_tuser,
    output wire                         m_axis_rc_tlast,
    output wire          [   7: 0]      m_axis_rc_tkeep,
    output wire                         m_axis_rc_tvalid,
    input  wire                         m_axis_rc_tready,

    output wire          [  15: 0]      localID        ,
    output wire                         link_status    ,

    output reg           [   1: 0]      MaxPayloadSize ,
    output reg           [   2: 0]      MaxReadReqSize ,
//configuration port


    input  wire          [   9: 0]      cfg_mgmt_addr  ,
    input  wire          [   7: 0]      cfg_mgmt_function_number,
    input  wire                         cfg_mgmt_write ,
    input  wire          [  31: 0]      cfg_mgmt_write_data,
    input  wire          [   3: 0]      cfg_mgmt_byte_enable,
    input  wire                         cfg_mgmt_read  ,
    output wire          [  31: 0]      cfg_mgmt_read_data,
    output wire                         cfg_mgmt_read_write_done,
    input  wire                         cfg_mgmt_debug_access 
    );


  //----------------------------------------------------------------------------------------------------------------//
  //    System(SYS) Interface                                                                                       //
  //----------------------------------------------------------------------------------------------------------------//

    wire                           sys_clk                ;

    wire                           sys_clk_gt             ;
    wire                           sys_rst_n_c            ;


    wire                           ep_perst_n_int         ;
//wire 			user_reset_out;
   // wire                           user_lnk_up            ;

    wire            [   3: 0]      pcie_tfc_nph_av        ;
    wire            [   3: 0]      pcie_tfc_npd_av        ;
    wire            [   3: 0]      pcie_rq_tag_av         ;


    wire            [   7: 0]      cfg_bus_number         ;
    wire                           pcie_sys_rst_n_in      ;
    wire                           reset                  ;
    reg                            pcie_sys_rst_n_in_r    = 1'b0;
    reg                            pcie_sys_rst_n_in_rr   = 1'b0;





  assign sys_rst_n_c = pcie_sys_rst_n_in_rr;

  IBUFDS_GTE4 refclk_ibuf (.O(sys_clk_gt), .ODIV2(sys_clk), .I(pcie_sys_clk_p), .CEB(1'b0), .IB(pcie_sys_clk_n));


  // wire 	[7:0] 	cfg_bus_number;

        wire                           phy_rdy_out            ;
wire                           cfg_phy_link_down      ;
    wire            [   1: 0]      cfg_phy_link_status    ;
    wire            [   2: 0]      cfg_negotiated_width   ;
    wire            [   1: 0]      cfg_current_speed      ;
    wire            [   1: 0]      cfg_max_payload        ;
    wire            [   2: 0]      cfg_max_read_req       ;


    wire            [  15: 0]      cfg_function_status    ;
    wire            [  11: 0]      cfg_function_power_state  ;
    wire            [ 503: 0]      cfg_vf_status          ;
    wire            [ 755: 0]      cfg_vf_power_state     ;
    wire            [   1: 0]      cfg_link_power_state   ;

  // Error Reporting Interface
    wire                           cfg_err_cor_out        ;
    wire                           cfg_err_nonfatal_out   ;
    wire                           cfg_err_fatal_out      ;

    wire            [   5: 0]      cfg_ltssm_state        ;
    wire            [   3: 0]      cfg_rcb_status         ;
    wire            [   1: 0]      cfg_obff_enable        ;
    wire                           cfg_pl_status_change   ;

  // Management Interface
  // wire                             [9:0]    cfg_mgmt_addr;
  // wire                                       cfg_mgmt_write;
  // wire                             [31:0]    cfg_mgmt_write_data;
  // wire                              [3:0]    cfg_mgmt_byte_enable;
  // wire                                       cfg_mgmt_read;
  // wire                             [31:0]    cfg_mgmt_read_data;
  // wire                                       cfg_mgmt_read_write_done;
    wire                           cfg_mgmt_type1_cfg_reg_access  ;


    wire            [   7: 0]      cfg_fc_ph              ;
    wire            [  11: 0]      cfg_fc_pd              ;
    wire            [   7: 0]      cfg_fc_nph             ;
    wire            [  11: 0]      cfg_fc_npd             ;
    wire            [   7: 0]      cfg_fc_cplh            ;
    wire            [  11: 0]      cfg_fc_cpld            ;
    wire            [   2: 0]      cfg_fc_sel             ;
    wire            [   2: 0]      cfg_per_func_status_control  ;
    wire            [   3: 0]      cfg_per_function_number  ;
    wire                           cfg_per_function_output_request  ;

    wire            [  63: 0]      cfg_dsn                ;
    wire                           cfg_power_state_change_interrupt  ;
    wire                           cfg_power_state_change_ack  ;
    wire                           cfg_err_cor_in         ;
    wire                           cfg_err_uncor_in       ;

    wire            [   3: 0]      cfg_flr_in_process     ;
    wire            [   1: 0]      cfg_flr_done           ;
    wire            [ 251: 0]      cfg_vf_flr_in_process  ;
    wire                           cfg_vf_flr_done        ;
    wire            [   7: 0]      cfg_vf_flr_func_num    ;

    wire                           cfg_link_training_enable  ;

  //----------------------------------------------------------------------------------------------------------------//
  // EP Only                                                                                                        //
  //----------------------------------------------------------------------------------------------------------------//

  // Interrupt Interface Signals
    wire            [   3: 0]      cfg_interrupt_int      ;
    wire            [   1: 0]      cfg_interrupt_pending  ;
    wire                           cfg_interrupt_sent     ;


        wire                           cfg_interrupt_msi_enable  ;
    wire            [   2: 0]      cfg_interrupt_msi_mmenable  ;
wire                           cfg_interrupt_msi_mask_update  ;
    wire            [  31: 0]      cfg_interrupt_msi_data  ;
    wire            [   1: 0]      cfg_interrupt_msi_select  ;
    wire            [  31: 0]      cfg_interrupt_msi_int  ;
    wire            [  31: 0]      cfg_interrupt_msi_pending_status  ;
    wire                           cfg_interrupt_msi_sent  ;
    wire                           cfg_interrupt_msi_fail  ;
    wire            [   2: 0]      cfg_interrupt_msi_attr  ;
    wire                           cfg_interrupt_msi_tph_present  ;
    wire            [   1: 0]      cfg_interrupt_msi_tph_type  ;
    wire            [   7: 0]      cfg_interrupt_msi_tph_st_tag  ;
    wire            [   7: 0]      cfg_interrupt_msi_function_number  ;

  // wire          cfg_interrupt_msi_pending_status_data_enable;

// EP only
    wire                           cfg_hot_reset_out      ;
    wire                           cfg_config_space_enable  ;
    wire                           cfg_req_pm_transition_l23_ready  ;

// RP only
    wire                           cfg_hot_reset_in       ;

    wire            [   7: 0]      cfg_ds_port_number     ;
    wire            [   7: 0]      cfg_ds_bus_number      ;
    wire            [   4: 0]      cfg_ds_device_number   ;



  // always @(posedge user_clk_out) begin
  //     if (cfg_phy_link_down == 0 && phy_rdy_out == 1 && cfg_phy_link_status ==2'b11) begin
  //         link_status <= 1;
  //     end
  //     else begin
  //         link_status <= 0;
  //     end
  // end
    assign     localID              = {cfg_bus_number,5'd0,3'd0};// B D F
        assign     pcie_sys_rst_n_in    = reset;
    assign     ep_perst_n           = ep_perst_n_int;
    assign     link_status          = (cfg_phy_link_down == 0 && phy_rdy_out == 1 && cfg_phy_link_status ==2'b11) ? 1 : 0;



      reset_ctrl inst_reset_ctrl  (
    .clk                          (clk_125m                     ),
    .ext_rst_n                    (pcie_sys_rst_n               ),
    .link_status                  (link_status                  ),
    .reset                        (reset                        ),
    .perst_n                      (ep_perst_n_int               )
        );

      always @(posedge clk_125m ) begin
         
            pcie_sys_rst_n_in_r <= pcie_sys_rst_n_in;
            pcie_sys_rst_n_in_rr <= pcie_sys_rst_n_in_r;
      end


pcie4_uscale_plus_0 pcie4_uscale_plus_0 (
  //---------------------------------------------------------------------------------------//
    //  PCI Express (pci_exp) Interface                                                      //
    //---------------------------------------------------------------------------------------//

    // Tx
    .pci_exp_txn                  (pci_exp_txn                  ),
    .pci_exp_txp                  (pci_exp_txp                  ),

    // Rx
    .pci_exp_rxn                  (pci_exp_rxn                  ),
    .pci_exp_rxp                  (pci_exp_rxp                  ),



   //---------------------------------------------------------------------------------------//
    //  AXI Interface                                                                        //
    //---------------------------------------------------------------------------------------//


    .user_clk                     (user_clk_out                 ),
    .user_reset                   (user_reset_out               ),
    .user_lnk_up                  (user_lnk_up                  ),
    .phy_rdy_out                  (phy_rdy_out                  ),

    .s_axis_rq_tlast              (s_axis_rq_tlast              ),
    .s_axis_rq_tdata              (s_axis_rq_tdata              ),
    .s_axis_rq_tuser              (s_axis_rq_tuser              ),
    .s_axis_rq_tkeep              (s_axis_rq_tkeep              ),
    .s_axis_rq_tready             (s_axis_rq_tready             ),
    .s_axis_rq_tvalid             (s_axis_rq_tvalid             ),

    .m_axis_rc_tdata              (m_axis_rc_tdata              ),
    .m_axis_rc_tuser              (m_axis_rc_tuser              ),
    .m_axis_rc_tlast              (m_axis_rc_tlast              ),
    .m_axis_rc_tkeep              (m_axis_rc_tkeep              ),
    .m_axis_rc_tvalid             (m_axis_rc_tvalid             ),
    .m_axis_rc_tready             (m_axis_rc_tready             ),


    .m_axis_cq_tdata              (m_axis_cq_tdata              ),
    .m_axis_cq_tuser              (m_axis_cq_tuser              ),
    .m_axis_cq_tlast              (m_axis_cq_tlast              ),
    .m_axis_cq_tkeep              (m_axis_cq_tkeep              ),
    .m_axis_cq_tvalid             (m_axis_cq_tvalid             ),
    .m_axis_cq_tready             (m_axis_cq_tready             ),

    .s_axis_cc_tdata              (s_axis_cc_tdata              ),
    .s_axis_cc_tuser              (s_axis_cc_tuser              ),
    .s_axis_cc_tlast              (s_axis_cc_tlast              ),
    .s_axis_cc_tkeep              (s_axis_cc_tkeep              ),
    .s_axis_cc_tvalid             (s_axis_cc_tvalid             ),
    .s_axis_cc_tready             (s_axis_cc_tready             ),

    //---------------------------------------------------------------------------------------//
    //  Configuration (CFG) Interface                                                        //
    //---------------------------------------------------------------------------------------//
    .pcie_tfc_nph_av              (pcie_tfc_nph_av              ),
    .pcie_tfc_npd_av              (pcie_tfc_npd_av              ),

    .pcie_rq_seq_num0             (                             ),
    .pcie_rq_seq_num_vld0         (                             ),
    .pcie_rq_seq_num1             (                             ),
    .pcie_rq_seq_num_vld1         (                             ),
    .pcie_rq_tag0                 (                             ),
    .pcie_rq_tag1                 (                             ),
    .pcie_rq_tag_av               (pcie_rq_tag_av               ),
    .pcie_rq_tag_vld0             (                             ),
    .pcie_rq_tag_vld1             (                             ),

    .pcie_cq_np_req               ({1'b1,1'b1}                  ),
    .pcie_cq_np_req_count         (                             ),
    .cfg_phy_link_down            (cfg_phy_link_down            ),
    .cfg_phy_link_status          (cfg_phy_link_status          ),
    .cfg_negotiated_width         (cfg_negotiated_width         ),
    .cfg_current_speed            (cfg_current_speed            ),
    .cfg_max_payload              (cfg_max_payload              ),
    .cfg_max_read_req             (cfg_max_read_req             ),
    .cfg_function_status          (cfg_function_status          ),
    .cfg_function_power_state     (cfg_function_power_state     ),
    .cfg_vf_status                (cfg_vf_status                ),
    .cfg_vf_power_state           (cfg_vf_power_state           ),
    .cfg_link_power_state         (cfg_link_power_state         ),
    // Error Reporting Interface
    .cfg_err_cor_out              (cfg_err_cor_out              ),
    .cfg_err_nonfatal_out         (cfg_err_nonfatal_out         ),
    .cfg_err_fatal_out            (cfg_err_fatal_out            ),

    .cfg_local_error_out          (                             ),
    .cfg_local_error_valid        (                             ),

    .cfg_ltssm_state              (cfg_ltssm_state              ),
    .cfg_rx_pm_state              (                             ),
    .cfg_tx_pm_state              (                             ),
    .cfg_rcb_status               (cfg_rcb_status               ),

    .cfg_obff_enable              (cfg_obff_enable              ),
    .cfg_pl_status_change         (cfg_pl_status_change         ),

    .cfg_tph_requester_enable     (                             ),
    .cfg_tph_st_mode              (                             ),
    .cfg_vf_tph_requester_enable  (                             ),
    .cfg_vf_tph_st_mode           (                             ),

    // Management Interface
    .cfg_mgmt_addr                (cfg_mgmt_addr                ),
    .cfg_mgmt_write               (cfg_mgmt_write               ),
    .cfg_mgmt_write_data          (cfg_mgmt_write_data          ),
    .cfg_mgmt_byte_enable         (cfg_mgmt_byte_enable         ),
    .cfg_mgmt_read                (cfg_mgmt_read                ),
    .cfg_mgmt_read_data           (cfg_mgmt_read_data           ),
    .cfg_mgmt_read_write_done     (cfg_mgmt_read_write_done     ),
    .cfg_mgmt_debug_access        (cfg_mgmt_debug_access        ),
    .cfg_mgmt_function_number     (cfg_mgmt_function_number     ),




    .cfg_fc_ph                    (cfg_fc_ph                    ),
    .cfg_fc_pd                    (cfg_fc_pd                    ),
    .cfg_fc_nph                   (cfg_fc_nph                   ),
    .cfg_fc_npd                   (cfg_fc_npd                   ),
    .cfg_fc_cplh                  (cfg_fc_cplh                  ),
    .cfg_fc_cpld                  (cfg_fc_cpld                  ),
    .cfg_fc_sel                   (3'b100                       ),

    //-------------------------------------------------------------------------------//
    // EP and RP                                                                     //
    //-------------------------------------------------------------------------------//
    .cfg_bus_number               (cfg_bus_number               ),
    .cfg_dsn                      ({32'h00000001,8'h1,24'h000A35}),
    .cfg_power_state_change_ack   (1'b1                         ),
    .cfg_power_state_change_interrupt(cfg_power_state_change_interrupt),
    .cfg_err_cor_in               (1'b0                         ),
    .cfg_err_uncor_in             (1'b0                         ),

    .cfg_flr_in_process           (cfg_flr_in_process           ),
    .cfg_flr_done                 (4'b0000                      ),
    .cfg_vf_flr_in_process        (cfg_vf_flr_in_process        ),
    .cfg_vf_flr_done              (1'b0                         ),
    .cfg_link_training_enable     (1'b1                         ),
  // EP only
    .cfg_hot_reset_out            (cfg_hot_reset_out            ),
    .cfg_config_space_enable      (1'b0                         ),
    .cfg_req_pm_transition_l23_ready(1'b0                         ),

  // RP only
    .cfg_hot_reset_in             (~sys_rst_n_c                 ),

    .cfg_ds_bus_number            (8'h01                        ),
    .cfg_ds_device_number         (5'h0                         ),
    .cfg_ds_port_number           (8'h0                         ),
    .cfg_vf_flr_func_num          (8'h04                        ),


    //-------------------------------------------------------------------------------//
    // EP Only                                                                       //
    //-------------------------------------------------------------------------------//

    // Interrupt Interface Signals
    .cfg_interrupt_int            (4'd0                         ),
    .cfg_interrupt_pending        (4'd0                         ),
    .cfg_interrupt_sent           (cfg_interrupt_sent           ),

    .cfg_interrupt_msi_enable     (cfg_interrupt_msi_enable     ),
    .cfg_interrupt_msi_mmenable   (cfg_interrupt_msi_mmenable   ),
    .cfg_interrupt_msi_mask_update(cfg_interrupt_msi_mask_update),
    .cfg_interrupt_msi_data       (cfg_interrupt_msi_data       ),
    .cfg_interrupt_msi_select     (2'b00                        ),
    .cfg_interrupt_msi_int        (32'd0                        ),
    .cfg_interrupt_msi_pending_status(32'd0                        ),
    .cfg_interrupt_msi_sent       (cfg_interrupt_msi_sent       ),
    .cfg_interrupt_msi_fail       (cfg_interrupt_msi_fail       ),
    .cfg_interrupt_msi_attr       (3'd0                         ),
    .cfg_interrupt_msi_tph_present(1'd0                         ),
    .cfg_interrupt_msi_tph_type   (2'd0                         ),
    .cfg_interrupt_msi_tph_st_tag (8'd0                         ),
    .cfg_interrupt_msi_pending_status_function_num(2'b0                         ),
    .cfg_interrupt_msi_pending_status_data_enable(1'b0                         ),
    .cfg_interrupt_msi_function_number(8'b0                         ),





    //--------------------------------------------------------------------------------------//
    //  System(SYS) Interface                                                               //
    //--------------------------------------------------------------------------------------//

    .sys_clk                      (sys_clk                      ),
    .sys_clk_gt                   (sys_clk_gt                   ),
    .sys_reset                    (sys_rst_n_c                  ) 

);

//user rst

// always @(posedge clk_125m) begin 
// 	if (pcie_core_urst_cnt[23] == 1'b0) begin
// 		pcie_core_urst_cnt <= pcie_core_urst_cnt + 1'b1;
// 	end

// end

// always @(posedge clk_125m) begin 
// 	pcie_core_urst_n <= pcie_core_urst_cnt[23];
// end

always @(posedge user_clk_out) begin
   
        MaxPayloadSize <= cfg_max_payload;
        MaxReadReqSize <= cfg_max_read_req;
end

//   ila_pcie_core ila_pcie_core (
//     .clk(user_clk_out), // input wire clk


//     .probe0({
//         user_lnk_up,
// phy_rdy_out,
// user_reset_out,
// cfg_phy_link_down         ,
// cfg_phy_link_status       ,
// cfg_negotiated_width      ,
// cfg_current_speed         ,

// cfg_function_status       ,
// cfg_function_power_state  ,
// cfg_link_power_state      ,
// MaxPayloadSize           ,
// MaxReadReqSize          ,
// reset

//     }) // input wire [49:0] probe0
// );
// ila_pcie_100m ila_pcie_100m (
//     .clk(clk_100m), // input wire clk


//     .probe0({


//  MaxPayloadSize,
//   MaxReadReqSize,
//   pcie_core_urst_n,
//         user_lnk_up,
// phy_rdy_out,
// user_reset_out,
// cfg_phy_link_down         ,
// cfg_phy_link_status       ,
// cfg_negotiated_width      ,
// cfg_current_speed         ,
// cfg_max_payload           ,
// cfg_max_read_req          ,
// cfg_function_status       ,
// cfg_function_power_state  ,
// cfg_link_power_state      
//     }) // input wire [49:0] probe0
// );
endmodule
