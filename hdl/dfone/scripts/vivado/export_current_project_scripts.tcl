if {$argc < 4} {
  puts "usage: export_current_project_scripts.tcl <project.xpr> <out_dir> <apply:0|1> <hdl_dir>"
  exit 2
}

set project_file [file normalize [lindex $argv 0]]
set out_dir      [file normalize [lindex $argv 1]]
set apply        [lindex $argv 2]
set hdl_dir      [file normalize [lindex $argv 3]]

if {![file exists $project_file]} {
  puts stderr "missing Vivado project: $project_file"
  exit 1
}

file mkdir $out_dir
open_project $project_file

set bd_files [get_files -quiet -filter {FILE_TYPE == "Block Designs"}]
if {[llength $bd_files] != 1} {
  puts stderr "expected exactly one block design, found [llength $bd_files]: $bd_files"
  exit 1
}

set bd_file [lindex $bd_files 0]
open_bd_design $bd_file
set bd_name [get_property NAME [current_bd_design]]

set generated_bd_tcl [file join $out_dir "create_${bd_name}.tcl"]
write_bd_tcl -force $generated_bd_tcl

set report_file [file join $out_dir "PROJECT_STATE.txt"]
set fp [open $report_file w]
puts $fp "project_file=$project_file"
puts $fp "project_name=[get_property NAME [current_project]]"
puts $fp "project_part=[get_property PART [current_project]]"
puts $fp "top=[get_property top [get_filesets sources_1]]"
puts $fp "block_design=$bd_file"
puts $fp "generated_bd_tcl=$generated_bd_tcl"
puts $fp ""
puts $fp "source_files:"
foreach f [lsort [get_files -quiet -of_objects [get_filesets sources_1]]] {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "constraint_files:"
foreach f [lsort [get_files -quiet -of_objects [get_filesets constrs_1]]] {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "ip_files:"
foreach f [lsort [get_files -quiet -filter {FILE_TYPE == "IP"}]] {
  puts $fp "  $f"
}
close $fp

puts "Generated:"
puts "  $generated_bd_tcl"
puts "  $report_file"

if {$apply eq "1"} {
  set target [file join $hdl_dir "scripts" "vivado" "create_dfone_bd.tcl"]
  if {[file exists $target]} {
    set backup "${target}.bak"
    file copy -force $target $backup
    puts "Backup:"
    puts "  $backup"
  }
  file copy -force $generated_bd_tcl $target
  puts "Applied:"
  puts "  $target"
} else {
  puts ""
  puts "Review the generated Tcl first. To replace create_dfone_bd.tcl, rerun with --apply."
}
