if {$argc < 1} {
  puts "usage: export_m300_artifacts.tcl <project.xpr> ?rebuild? ?artifact_dir? ?cfgmem_interface? ?cfgmem_size_mb? ?cfgmem_load_offset?"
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
set artifact_dir [file join $root_dir "artifacts" "m300"]
if {$argc >= 3 && [lindex $argv 2] ne ""} {
  set artifact_dir [file normalize [lindex $argv 2]]
}
set cfgmem_interface "SPIx4"
if {$argc >= 4 && [lindex $argv 3] ne ""} {
  set cfgmem_interface [lindex $argv 3]
}
set cfgmem_size_mb "32"
if {$argc >= 5 && [lindex $argv 4] ne ""} {
  set cfgmem_size_mb [lindex $argv 4]
}
set cfgmem_load_offset "0x0"
if {$argc >= 6 && [lindex $argv 5] ne ""} {
  set cfgmem_load_offset [lindex $argv 5]
}

proc m300_run_git {root_dir args} {
  set cmd [linsert $args 0 git -C $root_dir]
  if {[catch {exec {*}$cmd} result]} {
    return "unknown"
  }
  return [string trim $result]
}

proc m300_select_impl_run {} {
  foreach run_name [list impl_2 impl_1] {
    set run [get_runs -quiet $run_name]
    if {[llength $run] > 0} {
      return [lindex $run 0]
    }
  }

  foreach run [get_runs -quiet] {
    set run_name [get_property NAME $run]
    if {[regexp {^impl_[0-9]+$} $run_name]} {
      return $run
    }
  }

  puts stderr "no top-level implementation run found"
  exit 1
}

proc m300_find_bitstream {impl_run top_name} {
  set impl_dir [file normalize [get_property DIRECTORY $impl_run]]
  set preferred [file join $impl_dir "${top_name}.bit"]
  if {[file exists $preferred]} {
    return $preferred
  }

  set candidates [lsort [glob -nocomplain -directory $impl_dir *.bit]]
  if {[llength $candidates] > 0} {
    return [lindex $candidates 0]
  }

  return ""
}

proc m300_find_bitstream_on_disk {project_file top_name} {
  set project_dir [file dirname [file normalize $project_file]]
  set project_name [file rootname [file tail $project_file]]
  set runs_dir [file join $project_dir "${project_name}.runs"]

  foreach run_name [list impl_2 impl_1] {
    set preferred [file join $runs_dir $run_name "${top_name}.bit"]
    if {[file exists $preferred]} {
      return [file normalize $preferred]
    }
  }

  set candidates [lsort [glob -nocomplain [file join $runs_dir "impl_*" "*.bit"]]]
  if {[llength $candidates] > 0} {
    return [file normalize [lindex $candidates 0]]
  }

  return ""
}

if {![file exists $project_file]} {
  puts stderr "missing Vivado project: $project_file"
  exit 1
}

set top_name "system_top"
set impl_name "filesystem"
set impl_dir ""
set project_opened 0
if {[catch {open_project $project_file} open_error]} {
  puts "WARNING: could not open Vivado project:"
  puts "  $open_error"
  if {$rebuild} {
    puts stderr "--rebuild requires a project that Vivado can open"
    exit 1
  }
  set bit_file [m300_find_bitstream_on_disk $project_file $top_name]
  if {$bit_file ne ""} {
    set impl_dir [file dirname $bit_file]
    set impl_name [file tail $impl_dir]
    puts "Using existing bitstream without opening project: $bit_file"
  } else {
    puts stderr "no bitstream found next to unopened project"
    exit 1
  }
} else {
  set project_opened 1
  set top_name [get_property top [get_filesets sources_1]]
  if {$top_name eq ""} {
    set top_name "system_top"
  }

  set impl_run [m300_select_impl_run]
  set impl_name [get_property NAME $impl_run]
  set bit_file [m300_find_bitstream $impl_run $top_name]

  if {$rebuild || $bit_file eq ""} {
    if {$rebuild} {
      puts "Rebuilding $impl_name before export..."
      reset_run $impl_run
    } else {
      puts "No existing bitstream found; launching $impl_name..."
    }
    launch_runs $impl_run -to_step write_bitstream -jobs 8
    wait_on_run $impl_run
    if {[get_property PROGRESS $impl_run] != "100%"} {
      puts stderr "$impl_name did not finish"
      exit 1
    }
    set bit_file [m300_find_bitstream $impl_run $top_name]
  } else {
    puts "Using existing $impl_name bitstream. Pass --rebuild to regenerate it."
  }

  set impl_dir [file normalize [get_property DIRECTORY $impl_run]]
}

if {$bit_file eq "" || ![file exists $bit_file]} {
  puts stderr "no bitstream found"
  exit 1
}

file mkdir $artifact_dir
set artifact_base "m300_golden"
set out_bit [file join $artifact_dir "${artifact_base}.bit"]
set out_bin [file join $artifact_dir "${artifact_base}.bin"]
file copy -force $bit_file $out_bit

write_cfgmem -force \
  -format bin \
  -interface $cfgmem_interface \
  -size $cfgmem_size_mb \
  -loadbit "up $cfgmem_load_offset $out_bit" \
  $out_bin

foreach ltx [glob -nocomplain -directory $impl_dir *.ltx] {
  file copy -force $ltx [file join $artifact_dir [file tail $ltx]]
}

set manifest [file join $artifact_dir "MANIFEST.txt"]
set repo_root [file normalize [file join $root_dir ".." ".."]]
set git_commit [m300_run_git $repo_root rev-parse HEAD]
set git_branch [m300_run_git $repo_root rev-parse --abbrev-ref HEAD]
set git_status [m300_run_git $repo_root status --short]
if {$git_status eq ""} {
  set git_dirty 0
} elseif {$git_status eq "unknown"} {
  set git_dirty "unknown"
} else {
  set git_dirty 1
}

set fp [open $manifest w]
puts $fp "format=m300-artifacts-v1"
puts $fp "project_file=$project_file"
puts $fp "vivado_version=[version -short]"
puts $fp "top=$top_name"
puts $fp "impl_run=$impl_name"
puts $fp "source_bitstream=$bit_file"
puts $fp "bitstream=$out_bit"
puts $fp "bin=$out_bin"
puts $fp "cfgmem_interface=$cfgmem_interface"
puts $fp "cfgmem_size_mb=$cfgmem_size_mb"
puts $fp "cfgmem_load_offset=$cfgmem_load_offset"
puts $fp "git_branch=$git_branch"
puts $fp "git_commit=$git_commit"
puts $fp "git_dirty=$git_dirty"
puts $fp "generated_at=[clock format [clock seconds] -format {%Y-%m-%dT%H:%M:%S%z}]"
close $fp

puts "M300 artifacts:"
puts "  $out_bit"
puts "  $out_bin"
puts "  $manifest"
