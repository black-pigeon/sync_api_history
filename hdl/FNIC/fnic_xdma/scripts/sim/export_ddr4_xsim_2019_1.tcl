set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../../..]]
set proj_path [file normalize [file join $repo_dir fnic_xdma/fnic_xdma_2019_1/fnic_xdma_2019_1.xpr]]
set out_dir [file normalize [file join $repo_dir fnic_xdma/sim/ddr_fifo/xilinx_ddr4_xsim]]

open_project $proj_path
file mkdir $out_dir

set bd_file [get_files -quiet */bd/design_1/design_1.bd]
if {[llength $bd_file] == 0} {
    error "Could not find parent design_1.bd for DDR4 IP"
}

# The DDR4 IP is a nested sub-design inside design_1.bd. Vivado 2019.1 only
# allows simulation targets for this IP to be generated through the parent BD.
generate_target simulation $bd_file
export_simulation \
    -of_objects $bd_file \
    -simulator xsim \
    -directory $out_dir \
    -force

puts "design_1 xsim scripts, including DDR4 IP sources, exported to: $out_dir"
