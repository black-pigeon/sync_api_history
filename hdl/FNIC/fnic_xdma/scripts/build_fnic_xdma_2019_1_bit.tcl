set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
set proj_name "fnic_xdma_2019_1"
set proj_dir  [file normalize [file join $repo_dir fnic_xdma $proj_name]]
set proj_path [file normalize [file join $proj_dir "${proj_name}.xpr"]]

if {$argc >= 1 && [lindex $argv 0] ne ""} {
    set proj_name [lindex $argv 0]
}
if {$argc >= 2 && [lindex $argv 1] ne ""} {
    set proj_dir [file normalize [lindex $argv 1]]
}
set proj_path [file normalize [file join $proj_dir "${proj_name}.xpr"]]

open_project $proj_path
update_compile_order -fileset sources_1

if {[get_property PROGRESS [get_runs synth_1]] != "100%"} {
    launch_runs synth_1 -jobs 4
    wait_on_run synth_1
}

launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1

if {[get_property PROGRESS [get_runs impl_1]] != "100%"} {
    error "impl_1 did not finish"
}

puts "FNIC Vivado 2019.1 bitstream generated:"
puts [file normalize [file join $proj_dir "${proj_name}.runs/impl_1/system_top.bit"]]
