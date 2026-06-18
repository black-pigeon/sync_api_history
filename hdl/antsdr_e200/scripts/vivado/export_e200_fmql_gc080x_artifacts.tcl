if {$argc < 1} {
  puts "usage: export_e200_fmql_gc080x_artifacts.tcl <project.xpr>"
  exit 2
}

set project_file [file normalize [lindex $argv 0]]
set script_dir [file normalize [file dirname [info script]]]
set root_dir [file normalize [file join $script_dir ".." ".."]]
set artifact_dir [file join $root_dir "artifacts" "e200_iqtaxi"]

if {![file exists $project_file]} {
  puts stderr "missing Vivado project: $project_file"
  exit 1
}

open_project $project_file
reset_run impl_1
launch_runs impl_1 -to_step write_bitstream -jobs 16
wait_on_run impl_1

file mkdir $artifact_dir

set bit_candidates [glob -nocomplain -directory [get_property DIRECTORY [get_runs impl_1]] *.bit]
if {[llength $bit_candidates] < 1} {
  puts stderr "no bitstream found in impl_1 run directory"
  exit 1
}
set bit_file [lindex $bit_candidates 0]
set out_bit [file join $artifact_dir "e200_iqtaxi.bit"]
set out_xsa [file join $artifact_dir "e200_iqtaxi.xsa"]
file copy -force $bit_file $out_bit
write_hw_platform -fixed -include_bit -force -file $out_xsa

set ltx_candidates [glob -nocomplain -directory [get_property DIRECTORY [get_runs impl_1]] *.ltx]
foreach ltx $ltx_candidates {
  file copy -force $ltx [file join $artifact_dir [file tail $ltx]]
}

set manifest [file join $artifact_dir "MANIFEST.txt"]
set fp [open $manifest w]
puts $fp "format=e200-iqtaxi-fpga-artifacts-v1"
puts $fp "project_file=$project_file"
puts $fp "vivado_version=[version -short]"
puts $fp "bitstream=$out_bit"
puts $fp "xsa=$out_xsa"
puts $fp "generated_at=[clock format [clock seconds] -format {%Y-%m-%dT%H:%M:%S%z}]"
close $fp

puts "E200 IQTaxi artifacts:"
puts "  $out_bit"
puts "  $out_xsa"
puts "  $manifest"
