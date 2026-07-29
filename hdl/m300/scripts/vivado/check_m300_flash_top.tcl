if {$argc != 1} {
    puts stderr "usage: check_m300_flash_top.tcl <project.xpr>"
    exit 2
}

open_project [file normalize [lindex $argv 0]]
set_property top system_top [get_filesets sources_1]
update_compile_order -fileset sources_1

# Use the normal project synthesis flow so managed/OOC block-design IP is
# resolved exactly as it will be during a bitstream build.  Reset the top run
# so this check never accepts a checkpoint built before the latest RTL edits.
reset_run synth_1
launch_runs synth_1 -jobs 4
wait_on_run synth_1
if {[get_property PROGRESS [get_runs synth_1]] ne "100%"} {
    error "synth_1 did not finish"
}
open_run synth_1

foreach port_name {flash_cs_n flash_miso flash_mosi} {
    if {[llength [get_ports -quiet $port_name]] != 1} {
        error "missing Flash top-level port '$port_name'"
    }
}

set download_cells [get_cells -hier -quiet -filter {REF_NAME == flash_download}]
set startup_cells [get_cells -hier -quiet -filter {REF_NAME == STARTUPE2}]
set icap_cells [get_cells -hier -quiet -filter {REF_NAME == ICAPE2}]

if {[llength $download_cells] != 1} {
    error "expected one flash_download instance, found [llength $download_cells]"
}
if {[llength $startup_cells] != 1} {
    error "expected one STARTUPE2 instance, found [llength $startup_cells]"
}
if {[llength $icap_cells] != 1} {
    error "expected one ICAPE2 instance, found [llength $icap_cells]"
}

puts "PASS M300 Flash top-level RTL check"
puts "  flash_download: $download_cells"
puts "  STARTUPE2: $startup_cells"
puts "  ICAPE2: $icap_cells"
close_project
