set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
set proj_path [file normalize [file join $repo_dir fnic_xdma/fnic_xdma_2019_1/fnic_xdma_2019_1.xpr]]

open_project $proj_path
update_compile_order -fileset sources_1
synth_design -rtl -top system_top -part xcku5p-ffvb676-1-i
puts "FNIC_XDMA RTL elaboration completed."
close_project
