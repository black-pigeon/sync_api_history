if {$argc < 1} {
  puts "usage: export_e200_iqtaxi_artifacts.tcl <project.xpr> ?rebuild?"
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
set artifact_dir [file join $root_dir "artifacts" "e200_iqtaxi"]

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
    puts "Re-synthesizing sources and rebuilding impl_1 before export..."
    # Resetting only impl_1 silently reuses an old synth_1 checkpoint and can
    # produce a fresh-looking bitstream that does not contain recent RTL edits.
    reset_run synth_1
    set_property strategy Performance_ExplorePostRoutePhysOpt [get_runs impl_1]
    launch_runs synth_1 -jobs 16
    wait_on_run synth_1
    if {[get_property PROGRESS [get_runs synth_1]] ne "100%"} {
      puts stderr "synth_1 did not complete successfully"
      exit 1
    }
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
set out_bit [file join $artifact_dir "e200_iqtaxi.bit"]
set out_bin [file join $artifact_dir "e200_iqtaxi.bin"]
set out_xsa [file join $artifact_dir "e200_iqtaxi.xsa"]
file copy -force $bit_file $out_bit

# Linux' Zynq FPGA Manager consumes a byte-swapped raw .bin file rather than
# the Xilinx-headered .bit file used by U-Boot.  Export both from the same
# implementation so runtime tests cannot accidentally load stale logic.
set bitstream_bif [file join $artifact_dir ".e200_iqtaxi_bitstream.bif"]
set bif_fp [open $bitstream_bif w]
puts $bif_fp "all:"
puts $bif_fp "{"
puts $bif_fp "  $out_bit"
puts $bif_fp "}"
close $bif_fp
if {[catch {
  exec bootgen -arch zynq -image $bitstream_bif -process_bitstream bin -w on
} bootgen_error]} {
  file delete -force $bitstream_bif
  puts stderr "failed to create FPGA Manager .bin: $bootgen_error"
  exit 1
}
file delete -force $bitstream_bif
set bootgen_bin "${out_bit}.bin"
if {![file exists $bootgen_bin]} {
  puts stderr "bootgen did not create expected FPGA Manager image: $bootgen_bin"
  exit 1
}
file rename -force $bootgen_bin $out_bin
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
puts $fp "fpga_manager_bitstream=$out_bin"
puts $fp "xsa=$out_xsa"
puts $fp "generated_at=[clock format [clock seconds] -format {%Y-%m-%dT%H:%M:%S%z}]"
close $fp

puts "E200 IQTaxi artifacts:"
puts "  $out_bit"
puts "  $out_bin"
puts "  $out_xsa"
puts "  $manifest"
