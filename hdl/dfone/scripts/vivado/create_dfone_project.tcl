set script_dir [file normalize [file dirname [info script]]]
set root_dir   [file normalize [file join $script_dir ".." ".."]]
set proj_name  "dfone"
set proj_dir   [file normalize [file join $root_dir "vivado" "project" $proj_name]]
set part_name  "xczu5ev-sfvc784-2-i"

create_project $proj_name $proj_dir -part $part_name -force
set_property target_language Verilog [current_project]
set_property simulator_language Mixed [current_project]

set_property ip_repo_paths [list \
  [file join $root_dir "lib" "library"] \
] [current_project]
update_ip_catalog

add_files -fileset sources_1 -norecurse [list \
  [file join $root_dir "lib" "ad9361_clock_convert.v"] \
  [file join $root_dir "lib" "ad_iobuf.v"] \
  [file join $root_dir "lib" "center_control_1.0" "center_control_v1_0_S00_AXI.v"] \
  [file join $root_dir "lib" "internal_cal_src.v"] \
  [file join $root_dir "lib" "multi_channel_phase_compensation.v"] \
  [file join $root_dir "lib" "phase_compensation.v"] \
  [file join $root_dir "lib" "pingpong_fifo.v"] \
  [file join $root_dir "lib" "pingpong_fifo_wrapper.v"] \
  [file join $root_dir "lib" "sys_rst_gen.v"] \
  [file join $root_dir "lib" "system_top.v"] \
  [file join $root_dir "lib" "center_control_1.0" "center_control_v1_0.v"] \
]

add_files -fileset sources_1 -norecurse [list \
  [file join $root_dir "lib" "coes" "src_block_i.coe"] \
  [file join $root_dir "lib" "coes" "src_block_q.coe"] \
  [file join $root_dir "lib" "coes" "phase_lut_cos.coe"] \
  [file join $root_dir "lib" "coes" "phase_lut_sin.coe"] \
]

add_files -fileset sources_1 [glob -nocomplain [file join $root_dir "lib" "ip" "*" "*.xci"]]
add_files -fileset constrs_1 -norecurse [file join $root_dir "xdc" "pinmap.xdc"]

source [file join $script_dir create_dfone_bd.tcl]
if {[llength [info commands create_dfone_bd]]} {
  create_dfone_bd dfone_ps_bd
}
set bd_obj [get_files -all "*dfone_ps_bd.bd"]
generate_target all $bd_obj
make_wrapper -files $bd_obj -top -import

set_property top system_top [get_filesets sources_1]
update_compile_order -fileset sources_1
catch {set_property AUTO_INCREMENTAL_CHECKPOINT 0 [get_runs synth_1]}

puts ""
puts "DFONE Vivado project created:"
puts "  $proj_dir/$proj_name.xpr"
puts ""
puts "To build and export artifacts from Vivado Tcl:"
puts "  launch_runs impl_1 -to_step write_bitstream -jobs 16"
puts "  wait_on_run impl_1"
puts "  file mkdir [file join $root_dir artifacts dfone]"
puts "  write_hw_platform -fixed -include_bit -force -file [file join $root_dir artifacts dfone dfone_system_top.xsa]"
puts "  file copy -force [file join $proj_dir ${proj_name}.runs impl_1 system_top.bit] [file join $root_dir artifacts dfone dfone_system_top.bit]"
