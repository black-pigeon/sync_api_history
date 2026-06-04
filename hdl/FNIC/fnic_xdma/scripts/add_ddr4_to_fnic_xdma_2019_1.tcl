set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
set proj_path [file normalize [file join $repo_dir fnic_xdma/fnic_xdma_2019_1/fnic_xdma_2019_1.xpr]]

source [file join $script_dir ddr4_bd_helpers_2019_1.tcl]

open_project $proj_path

set ddr_xdc [file join $repo_dir fnic_xdma/xdc/ddr4_pin.xdc]
if {[llength [get_files -quiet $ddr_xdc]] == 0} {
    add_files -fileset constrs_1 -norecurse $ddr_xdc
}

open_bd_design [file join [file dirname $proj_path] fnic_xdma_2019_1.srcs/sources_1/bd/design_1/design_1.bd]
fnic_add_ddr4_to_current_bd

validate_bd_design
save_bd_design

set bd_file [get_files [file join [file dirname $proj_path] fnic_xdma_2019_1.srcs/sources_1/bd/design_1/design_1.bd]]
generate_target all $bd_file
make_wrapper -files $bd_file -top -import -force

update_compile_order -fileset sources_1
update_compile_order -fileset sim_1

puts "DDR4 added to FNIC_XDMA design_1 block design."
