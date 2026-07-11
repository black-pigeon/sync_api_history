set script_dir [file dirname [file normalize [info script]]]
set root_dir [file normalize [file join $script_dir ..]]
set proj_name "m300"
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
set proj_path [file normalize [file join $proj_dir "${proj_name}.xpr"]]

open_project $proj_path
update_compile_order -fileset sources_1
set impl_run [m300_select_impl_run]
set impl_name [get_property NAME $impl_run]

if {[get_property PROGRESS [get_runs synth_1]] != "100%"} {
    launch_runs synth_1 -jobs 4
    wait_on_run synth_1
}

launch_runs $impl_run -to_step write_bitstream -jobs 4
wait_on_run $impl_run

if {[get_property PROGRESS $impl_run] != "100%"} {
    error "$impl_name did not finish"
}

puts "M300 Vivado 2019.1 bitstream generated:"
puts [file normalize [file join [get_property DIRECTORY $impl_run] system_top.bit]]
