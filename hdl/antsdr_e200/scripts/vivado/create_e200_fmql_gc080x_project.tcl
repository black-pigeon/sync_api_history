set script_dir [file normalize [file dirname [info script]]]
set root_dir   [file normalize [file join $script_dir ".." ".."]]
set proj_name  "e200_iqtaxi"
set proj_dir   [file normalize [file join $root_dir "vivado" "project" $proj_name]]
set part_name  "xc7z020clg400-2"

create_project $proj_name $proj_dir -part $part_name -force
set_property target_language Verilog [current_project]
set_property simulator_language Mixed [current_project]

set_property ip_repo_paths [list \
  [file join $root_dir "ip_repo"] \
  [file join $root_dir "src" "library"] \
] [current_project]
update_ip_catalog

source [file join $script_dir create_e200_fmql_gc080x_sources.tcl]

set bd_status [source [file join $script_dir create_e200_fmql_gc080x_bd.tcl]]
if {$bd_status ne "" && $bd_status != 0} {
  puts stderr "block design creation failed with status $bd_status"
  exit 1
}

set bd_obj [get_files -quiet -all "*system.bd"]
if {[llength $bd_obj] != 1} {
  puts stderr "expected one system.bd, found [llength $bd_obj]: $bd_obj"
  exit 1
}

generate_target all $bd_obj
make_wrapper -files $bd_obj -top -import

set_property top e200_iqtaxi [get_filesets sources_1]
update_compile_order -fileset sources_1
catch {set_property AUTO_INCREMENTAL_CHECKPOINT 0 [get_runs synth_1]}

puts ""
puts "E200 IQTaxi Vivado project created:"
puts "  $proj_dir/$proj_name.xpr"
puts ""
puts "To build and export artifacts:"
puts "  hdl/antsdr_e200/scripts/export_e200_fmql_gc080x_artifacts.sh"
