set script_dir [file normalize [file dirname [info script]]]
set root_dir   [file normalize [file join $script_dir ".." ".."]]
set proj_name  "m300_golden"
set proj_dir   [file normalize [file join $root_dir "vivado" "project" $proj_name]]
set proj_tag   "golden"
set build_stamp ""
set git_sha    ""
set git_status ""
set part_name  "xc7a200tfbg484-2"

if {$argc >= 1 && [lindex $argv 0] ne ""} {
  set proj_name [lindex $argv 0]
}
if {$argc >= 2 && [lindex $argv 1] ne ""} {
  set proj_dir [file normalize [lindex $argv 1]]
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

create_project $proj_name $proj_dir -part $part_name -force
set_property target_language Verilog [current_project]
set_property simulator_language Mixed [current_project]
set_property XPM_LIBRARIES {XPM_FIFO} [current_project]
set_property ip_repo_paths [list [file join $root_dir "lib" "library"]] [current_project]
update_ip_catalog

source [file join $script_dir create_fnic_xdma_sources.tcl]
source [file join $script_dir create_fnic_xdma_bd.tcl]

set bd_obj [get_files -all "*design_1.bd"]
generate_target all $bd_obj
make_wrapper -files $bd_obj -top -import

set_property top system_top [get_filesets sources_1]
update_compile_order -fileset sources_1
update_compile_order -fileset sim_1
catch {set_property AUTO_INCREMENTAL_CHECKPOINT 0 [get_runs synth_1]}
set_property STEPS.WRITE_BITSTREAM.ARGS.BIN_FILE true [get_runs impl_1]

set manifest_file [file join $proj_dir "project_manifest.txt"]
set manifest_fp [open $manifest_file w]
puts $manifest_fp "project_name=$proj_name"
puts $manifest_fp "project_dir=$proj_dir"
puts $manifest_fp "part=$part_name"
puts $manifest_fp "vivado_version=2019.1"
puts $manifest_fp "project_tag=$proj_tag"
puts $manifest_fp "build_stamp=$build_stamp"
puts $manifest_fp "git_sha=$git_sha"
puts $manifest_fp "git_status=$git_status"
close $manifest_fp

puts ""
puts "M300 Vivado project created:"
puts "  $proj_dir/$proj_name.xpr"
if {$proj_tag ne ""} {
  puts "  tag: $proj_tag"
}
puts ""
puts "To synthesize from Vivado Tcl:"
puts "  launch_runs synth_1 -jobs 8"
puts "  wait_on_run synth_1"
