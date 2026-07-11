set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
source [file join $script_dir ddr4_bd_helpers_2019_1.tcl]
set proj_root [file normalize [file join $repo_dir fnic_xdma/fnic_xdma_2019_1]]
set proj_name fnic_xdma_2019_1
set proj_tag ""
set build_stamp ""
set git_sha ""
set git_status ""
set part_name xcku5p-ffvb676-1-i

if {$argc >= 1 && [lindex $argv 0] ne ""} {
    set proj_name [lindex $argv 0]
}
if {$argc >= 2 && [lindex $argv 1] ne ""} {
    set proj_root [file normalize [lindex $argv 1]]
}
if {$argc >= 3} {
    set proj_tag [lindex $argv 2]
}
if {$argc >= 4} {
    set build_stamp [lindex $argv 3]
}
if {$argc >= 5} {
    set git_sha [lindex $argv 4]
}
if {$argc >= 6} {
    set git_status [lindex $argv 5]
}

file mkdir $proj_root
create_project -force $proj_name $proj_root -part $part_name
set_property target_language Verilog [current_project]
set_property simulator_language Mixed [current_project]
set_property XPM_LIBRARIES {XPM_FIFO} [current_project]

add_files -norecurse [list \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_reset_ctrl.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_rx_deframer_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_flow_ctrl_rx_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_flow_ctrl_tx_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_tx_arbiter_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_tx_framer_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_rx_frame_check_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_aurora_rx_to_xdma_bridge_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_axis_async_fifo_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_axis_fifo_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_axis_width_adapters.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_ctrl_parser_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_ctrl_regs.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_protocol_core_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_resp_builder_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_rx_framer_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_xdma_rx_framer_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_xdma_tx_deframer_256.v] \
    [file join $repo_dir fnic_xdma/hdl/fnic_xdma_tx_to_aurora_bridge_256.v] \
    [file join $repo_dir fnic_xdma/hdl/m300_c2h_test_source_128.v] \
    [file join $repo_dir fnic_xdma/hdl/m300_h2c_packet_splitter_128.v] \
    [file join $repo_dir fnic_xdma/hdl/system_top.v] \
]
add_files -fileset constrs_1 -norecurse [list \
    [file join $repo_dir fnic_xdma/xdc/pinmap.xdc] \
    [file join $repo_dir fnic_xdma/xdc/ddr4_pin.xdc] \
    [file join $repo_dir fnic_xdma/xdc/clock_groups.xdc] \
]
set_property top system_top [current_fileset]

create_bd_design design_1

create_bd_cell -type ip -vlnv xilinx.com:ip:util_ds_buf:2.1 util_ds_buf
set_property -dict [list CONFIG.C_BUF_TYPE {IBUFDSGTE}] [get_bd_cells util_ds_buf]

create_bd_cell -type ip -vlnv xilinx.com:ip:xdma:4.1 xdma_0
set_property -dict [list \
    CONFIG.functional_mode {DMA} \
    CONFIG.mode_selection {Basic} \
    CONFIG.pl_link_cap_max_link_width {X8} \
    CONFIG.pl_link_cap_max_link_speed {8.0_GT/s} \
    CONFIG.ref_clk_freq {100_MHz} \
    CONFIG.axisten_freq {250} \
    CONFIG.xdma_axi_intf_mm {AXI_Stream} \
    CONFIG.xdma_rnum_chnl {2} \
    CONFIG.xdma_wnum_chnl {2} \
    CONFIG.pf0_device_id {9038} \
    CONFIG.pf0_base_class_menu {Memory_controller} \
    CONFIG.pf0_class_code_base {05} \
    CONFIG.pf0_sub_class_interface_menu {Other_memory_controller} \
    CONFIG.pf0_class_code_sub {80} \
    CONFIG.pf0_class_code_interface {00} \
    CONFIG.pf0_interrupt_pin {NONE} \
    CONFIG.pf0_msi_enabled {true} \
    CONFIG.pf0_msi_cap_multimsgcap {1_vector} \
    CONFIG.pf0_msix_enabled {false} \
] [get_bd_cells xdma_0]

make_bd_intf_pins_external [get_bd_intf_pins xdma_0/M_AXIS_H2C_0]
set_property name ctrl [get_bd_intf_ports M_AXIS_H2C_0_0]
make_bd_intf_pins_external [get_bd_intf_pins xdma_0/S_AXIS_C2H_0]
set_property name resp [get_bd_intf_ports S_AXIS_C2H_0_0]
make_bd_intf_pins_external [get_bd_intf_pins xdma_0/S_AXIS_C2H_1]
set_property name rx [get_bd_intf_ports S_AXIS_C2H_1_0]
make_bd_intf_pins_external [get_bd_intf_pins xdma_0/M_AXIS_H2C_1]
set_property name tx [get_bd_intf_ports M_AXIS_H2C_1_0]
make_bd_intf_pins_external [get_bd_intf_pins xdma_0/pcie_mgt]
set_property name pcie_7x_mgt_rtl_0 [get_bd_intf_ports pcie_mgt_0]

make_bd_intf_pins_external [get_bd_intf_pins util_ds_buf/CLK_IN_D]
set_property name pcie_ref_clk [get_bd_intf_ports CLK_IN_D_0]

make_bd_pins_external [get_bd_pins xdma_0/sys_rst_n]
set_property name pcie_rst_n [get_bd_ports sys_rst_n_0]
make_bd_pins_external [get_bd_pins xdma_0/axi_aclk]
set_property name xdma_bus_clk [get_bd_ports axi_aclk_0]
make_bd_pins_external [get_bd_pins xdma_0/axi_aresetn]
set_property name xdma_bus_rst_n [get_bd_ports axi_aresetn_0]
make_bd_pins_external [get_bd_pins xdma_0/user_lnk_up]
set_property name user_lnk_up [get_bd_ports user_lnk_up_0]

connect_bd_net [get_bd_pins util_ds_buf/IBUF_OUT] [get_bd_pins xdma_0/sys_clk_gt]
connect_bd_net [get_bd_pins util_ds_buf/IBUF_DS_ODIV2] [get_bd_pins xdma_0/sys_clk]

fnic_add_ddr4_to_current_bd

validate_bd_design
save_bd_design
generate_target all [get_files [file join $proj_root $proj_name.srcs/sources_1/bd/design_1/design_1.bd]]
make_wrapper -files [get_files [file join $proj_root $proj_name.srcs/sources_1/bd/design_1/design_1.bd]] -top -import -force

create_ip -name ila -vendor xilinx.com -library ip -version 6.2 -module_name ila_0
set_property -dict [list \
    CONFIG.C_NUM_OF_PROBES {51} \
    CONFIG.C_PROBE0_WIDTH {1} \
    CONFIG.C_PROBE1_WIDTH {1} \
    CONFIG.C_PROBE2_WIDTH {1} \
    CONFIG.C_PROBE3_WIDTH {16} \
    CONFIG.C_PROBE4_WIDTH {128} \
    CONFIG.C_PROBE5_WIDTH {1} \
    CONFIG.C_PROBE6_WIDTH {1} \
    CONFIG.C_PROBE7_WIDTH {16} \
    CONFIG.C_PROBE8_WIDTH {16} \
    CONFIG.C_PROBE9_WIDTH {8} \
    CONFIG.C_PROBE10_WIDTH {64} \
    CONFIG.C_PROBE11_WIDTH {16} \
    CONFIG.C_PROBE12_WIDTH {8} \
    CONFIG.C_PROBE13_WIDTH {8} \
    CONFIG.C_PROBE14_WIDTH {32} \
    CONFIG.C_PROBE15_WIDTH {32} \
    CONFIG.C_PROBE16_WIDTH {32} \
    CONFIG.C_PROBE17_WIDTH {1} \
    CONFIG.C_PROBE18_WIDTH {1} \
    CONFIG.C_PROBE19_WIDTH {1} \
    CONFIG.C_PROBE20_WIDTH {1} \
    CONFIG.C_PROBE21_WIDTH {1} \
    CONFIG.C_PROBE22_WIDTH {1} \
    CONFIG.C_PROBE23_WIDTH {1} \
    CONFIG.C_PROBE24_WIDTH {1} \
    CONFIG.C_PROBE25_WIDTH {1} \
    CONFIG.C_PROBE26_WIDTH {1} \
    CONFIG.C_PROBE27_WIDTH {1} \
    CONFIG.C_PROBE28_WIDTH {1} \
    CONFIG.C_PROBE29_WIDTH {16} \
    CONFIG.C_PROBE30_WIDTH {32} \
    CONFIG.C_PROBE31_WIDTH {1} \
    CONFIG.C_PROBE32_WIDTH {1} \
    CONFIG.C_PROBE33_WIDTH {1} \
    CONFIG.C_PROBE34_WIDTH {1} \
    CONFIG.C_PROBE35_WIDTH {1} \
    CONFIG.C_PROBE36_WIDTH {128} \
    CONFIG.C_PROBE37_WIDTH {1} \
    CONFIG.C_PROBE38_WIDTH {1} \
    CONFIG.C_PROBE39_WIDTH {1} \
    CONFIG.C_PROBE40_WIDTH {1} \
    CONFIG.C_PROBE41_WIDTH {1} \
    CONFIG.C_PROBE42_WIDTH {1} \
    CONFIG.C_PROBE43_WIDTH {1} \
    CONFIG.C_PROBE44_WIDTH {1} \
    CONFIG.C_PROBE45_WIDTH {32} \
    CONFIG.C_PROBE46_WIDTH {32} \
    CONFIG.C_PROBE47_WIDTH {32} \
    CONFIG.C_PROBE48_WIDTH {1} \
    CONFIG.C_PROBE49_WIDTH {1} \
    CONFIG.C_PROBE50_WIDTH {24} \
] [get_ips ila_0]
generate_target all [get_ips ila_0]

create_ip -name ila -vendor xilinx.com -library ip -version 6.2 -module_name ila_1
set_property -dict [list \
    CONFIG.C_NUM_OF_PROBES {1} \
    CONFIG.C_PROBE0_WIDTH {512} \
] [get_ips ila_1]
generate_target all [get_ips ila_1]

update_compile_order -fileset sources_1
update_compile_order -fileset sim_1

set manifest_file [file join $proj_root "project_manifest.txt"]
set manifest_fp [open $manifest_file w]
puts $manifest_fp "project_name=$proj_name"
puts $manifest_fp "project_dir=$proj_root"
puts $manifest_fp "part=$part_name"
puts $manifest_fp "vivado_version=2019.1"
puts $manifest_fp "project_tag=$proj_tag"
puts $manifest_fp "build_stamp=$build_stamp"
puts $manifest_fp "git_sha=$git_sha"
puts $manifest_fp "git_status=$git_status"
puts $manifest_fp "contains_ddr4=1"
close $manifest_fp

launch_runs synth_1 -jobs 4
wait_on_run synth_1
if {[get_property PROGRESS [get_runs synth_1]] != "100%"} {
    error "synth_1 did not finish"
}
puts "FNIC Vivado 2019.1 project generated at $proj_root/$proj_name.xpr"
