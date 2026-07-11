set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
set proj_path [file normalize [file join $repo_dir m300/vivado/project/m300/m300.xpr]]

open_project $proj_path
update_compile_order -fileset sources_1
report_ip_status
report_compile_order -fileset sources_1 -used_in synthesis -missing_instance
puts "M300 source and IP status check completed."
close_project
