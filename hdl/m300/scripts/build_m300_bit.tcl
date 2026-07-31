set script_dir [file dirname [file normalize [info script]]]
set root_dir [file normalize [file join $script_dir ..]]
set proj_name "m300_golden"
set proj_dir  [file normalize [file join $root_dir "vivado" "project" $proj_name]]
set proj_path [file normalize [file join $proj_dir "${proj_name}.xpr"]]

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

    error "no top-level implementation run found"
}

if {$argc >= 1 && [lindex $argv 0] ne ""} {
    set proj_name [lindex $argv 0]
}
if {$argc >= 2 && [lindex $argv 1] ne ""} {
    set proj_dir [file normalize [lindex $argv 1]]
}
set output_bit ""
if {$argc >= 3 && [lindex $argv 2] ne ""} {
    set output_bit [file normalize [lindex $argv 2]]
}
set proj_path [file normalize [file join $proj_dir "${proj_name}.xpr"]]

open_project $proj_path
update_compile_order -fileset sources_1
set impl_run [m300_select_impl_run]
set impl_name [get_property NAME $impl_run]
set synth_rebuilt 0

set synth_status [get_property STATUS [get_runs synth_1]]
set synth_needs_refresh [get_property NEEDS_REFRESH [get_runs synth_1]]
if {[get_property PROGRESS [get_runs synth_1]] ne "100%" ||
    $synth_needs_refresh ||
    ![string match "*Complete*" $synth_status]} {
    reset_run synth_1
    launch_runs synth_1 -jobs 4
    wait_on_run synth_1
    set synth_rebuilt 1
}

set impl_status [get_property STATUS $impl_run]
set impl_needs_refresh [get_property NEEDS_REFRESH $impl_run]
if {$synth_rebuilt || [get_property PROGRESS $impl_run] ne "100%" ||
    $impl_needs_refresh ||
    ![string match "*Complete*" $impl_status]} {
    reset_run $impl_run
    launch_runs $impl_run -to_step write_bitstream -jobs 4
    wait_on_run $impl_run
}

if {[get_property PROGRESS $impl_run] != "100%"} {
    error "$impl_name did not finish"
}

set generated_bit [file normalize [file join [get_property DIRECTORY $impl_run] system_top.bit]]
if {$output_bit ne ""} {
    file mkdir [file dirname $output_bit]
    file copy -force $generated_bit $output_bit
}

puts "M300 Vivado 2019.1 bitstream generated:"
puts $generated_bit
if {$output_bit ne ""} {
    puts "M300 bitstream copied to:"
    puts $output_bit
}
