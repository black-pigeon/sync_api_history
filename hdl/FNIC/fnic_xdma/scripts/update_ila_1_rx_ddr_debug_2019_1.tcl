set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
set proj_path [file normalize [file join $repo_dir fnic_xdma/fnic_xdma_2019_1/fnic_xdma_2019_1.xpr]]

if {[llength [info commands get_projects]] == 0} {
    error "This script must be run from Vivado Tcl, not plain tclsh."
}

if {[llength [get_projects -quiet]] == 0} {
    open_project $proj_path
}

if {[llength [get_ips -quiet ila_1]] == 0} {
    create_ip -name ila -vendor xilinx.com -library ip -version 6.2 -module_name ila_1
}

set_property -dict [list \
    CONFIG.C_NUM_OF_PROBES {1} \
    CONFIG.C_PROBE0_WIDTH {512} \
] [get_ips ila_1]

generate_target all [get_ips ila_1]
export_ip_user_files -of_objects [get_ips ila_1] -no_script -sync -force -quiet
update_compile_order -fileset sources_1

puts "Updated ila_1 for FNIC RX DDR debug single probe0[511:0] capture."
