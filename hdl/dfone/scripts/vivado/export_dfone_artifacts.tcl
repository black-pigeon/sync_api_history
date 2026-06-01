if {$argc < 1 || $argc > 2} {
  puts "usage: export_dfone_artifacts.tcl <project.xpr> ?<artifact_dir>?"
  exit 2
}

set project_file [file normalize [lindex $argv 0]]
if {$argc >= 2} {
  set artifact_dir [file normalize [lindex $argv 1]]
} else {
  set artifact_dir ""
}

if {![file exists $project_file]} {
  puts stderr "missing Vivado project: $project_file"
  exit 1
}

open_project $project_file

set proj_dir [get_property DIRECTORY [current_project]]
set top_name [get_property top [get_filesets sources_1]]
if {$top_name eq ""} {
  set top_name "system_top"
}

set impl_run [get_runs -quiet impl_1]
if {[llength $impl_run] == 0} {
  puts stderr "missing implementation run impl_1"
  exit 1
}

set bit_file [file join $proj_dir "[get_property NAME [current_project]].runs" impl_1 "${top_name}.bit"]
if {![file exists $bit_file]} {
  puts stderr "missing bitstream: $bit_file"
  puts stderr "run implementation/write_bitstream before exporting artifacts"
  exit 1
}

if {$artifact_dir eq ""} {
  set script_dir [file dirname [file normalize [info script]]]
  set artifact_dir [file normalize [file join $script_dir ".." ".." "artifacts" "dfone"]]
}
file mkdir $artifact_dir

set out_bit [file join $artifact_dir "dfone_system_top.bit"]
set out_xsa [file join $artifact_dir "dfone_system_top.xsa"]

write_hw_platform -fixed -include_bit -force -file $out_xsa
file copy -force $bit_file $out_bit

foreach candidate [list \
    [file join [file dirname $bit_file] "${top_name}.ltx"] \
    [file join [file dirname $bit_file] "debug_nets.ltx"]] {
  if {[file exists $candidate]} {
    file copy -force $candidate [file join $artifact_dir [file tail $candidate]]
  }
}

set manifest [file join $artifact_dir "MANIFEST.txt"]
set fp [open $manifest w]
puts $fp "format=dfone-fpga-artifacts-v1"
puts $fp "project=$project_file"
puts $fp "top=$top_name"
puts $fp "bit=[file tail $out_bit]"
puts $fp "xsa=[file tail $out_xsa]"
puts $fp "exported_at=[clock format [clock seconds] -format {%Y-%m-%dT%H:%M:%S%z}]"
close $fp

puts "DFONE FPGA artifacts exported:"
puts "  $out_bit"
puts "  $out_xsa"
puts "  $manifest"
