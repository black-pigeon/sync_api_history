if {$argc < 1} {
  puts "usage: export_e200_mp2021_artifacts.tcl <project.xpr> ?rebuild?"
  exit 2
}

set project_file [file normalize [lindex $argv 0]]
set rebuild 0
if {$argc >= 2} {
  set rebuild_arg [string tolower [lindex $argv 1]]
  if {$rebuild_arg in {"1" "true" "yes" "rebuild" "--rebuild"}} {
    set rebuild 1
  }
}
set script_dir [file normalize [file dirname [info script]]]
set root_dir [file normalize [file join $script_dir ".." ".."]]
set artifact_dir [file join $root_dir "artifacts" "e200_mp2021"]

proc run_git {root_dir args} {
  set cmd [linsert $args 0 git -C $root_dir]
  if {[catch {exec {*}$cmd} result]} {
    return "unknown"
  }
  return [string trim $result]
}

if {![file exists $project_file]} {
  puts stderr "missing Vivado project: $project_file"
  exit 1
}

open_project $project_file
set impl_run [get_runs impl_1]
set impl_dir [get_property DIRECTORY $impl_run]
set bit_candidates [glob -nocomplain -directory $impl_dir *.bit]

if {$rebuild || [llength $bit_candidates] < 1} {
  if {$rebuild} {
    puts "Rebuilding impl_1 before export..."
    reset_run impl_1
  } else {
    puts "No existing bitstream found; launching impl_1..."
  }
  launch_runs impl_1 -to_step write_bitstream -jobs 16
  wait_on_run impl_1
  set bit_candidates [glob -nocomplain -directory [get_property DIRECTORY [get_runs impl_1]] *.bit]
} else {
  puts "Using existing impl_1 bitstream. Pass --rebuild to regenerate it."
}

file mkdir $artifact_dir

if {[llength $bit_candidates] < 1} {
  puts stderr "no bitstream found in impl_1 run directory"
  exit 1
}
set bit_file [lindex $bit_candidates 0]
set out_bit [file join $artifact_dir "e200_mp2021.bit"]
set out_xsa [file join $artifact_dir "e200_mp2021.xsa"]
file copy -force $bit_file $out_bit
write_hw_platform -fixed -include_bit -force -file $out_xsa

set ltx_candidates [glob -nocomplain -directory [get_property DIRECTORY [get_runs impl_1]] *.ltx]
foreach ltx $ltx_candidates {
  file copy -force $ltx [file join $artifact_dir [file tail $ltx]]
}

set manifest [file join $artifact_dir "MANIFEST.txt"]
set repo_root [file normalize [file join $root_dir ".." ".."]]
set git_commit [run_git $repo_root rev-parse HEAD]
set git_branch [run_git $repo_root rev-parse --abbrev-ref HEAD]
set git_status [run_git $repo_root status --short]
if {$git_status eq ""} {
  set git_dirty 0
} elseif {$git_status eq "unknown"} {
  set git_dirty "unknown"
} else {
  set git_dirty 1
}
set fp [open $manifest w]
puts $fp "format=e200-mp2021-fpga-artifacts-v1"
puts $fp "project_file=$project_file"
puts $fp "vivado_version=[version -short]"
puts $fp "top=e200_mp2021"
puts $fp "source_bitstream=$bit_file"
puts $fp "bitstream=$out_bit"
puts $fp "xsa=$out_xsa"
puts $fp "git_branch=$git_branch"
puts $fp "git_commit=$git_commit"
puts $fp "git_dirty=$git_dirty"
puts $fp "generated_at=[clock format [clock seconds] -format {%Y-%m-%dT%H:%M:%S%z}]"
close $fp

puts "E200 MP2021 artifacts:"
puts "  $out_bit"
puts "  $out_xsa"
puts "  $manifest"
