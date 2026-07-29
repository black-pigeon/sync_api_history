if {$argc != 1} {
    puts stderr "usage: check_m300_multiboot.tcl <project.xpr>"
    exit 2
}

set project_path [file normalize [lindex $argv 0]]
open_project $project_path

set multiboot_xdc [get_files -quiet -filter {NAME =~ */xdc/multiboot_*.xdc}]
if {[llength $multiboot_xdc] != 1} {
    error "expected one role-specific multiboot XDC, found [llength $multiboot_xdc]"
}
set multiboot_xdc [file normalize [get_property NAME [lindex $multiboot_xdc 0]]]
set multiboot_rtl [get_files -quiet -filter {NAME =~ */hdl/flash_update/icape2_ctrl.v}]
if {[llength $multiboot_rtl] != 1} {
    error "expected one icape2_ctrl.v, found [llength $multiboot_rtl]"
}
set multiboot_rtl [file normalize [get_property NAME [lindex $multiboot_rtl 0]]]
set part_name [get_property PART [current_project]]
set role [file rootname [file tail $multiboot_xdc]]
set role [string range $role [string length "multiboot_"] end]
if {$role ni {golden update}} {
    error "unexpected MultiBoot role '$role'"
}

# Do the controller check in an in-memory project.  Calling synth_design -top
# directly in m300_golden/m300_update would persistently change sources_1 TOP
# from system_top to multiboot_ctrl.
close_project
create_project -in_memory -part $part_name
read_verilog $multiboot_rtl
synth_design -rtl -top multiboot_ctrl -name rtl_multiboot_check
source $multiboot_xdc

set icap_cells [get_cells -hier -quiet -filter {REF_NAME == ICAPE2}]
if {[llength $icap_cells] != 1} {
    error "expected exactly one ICAPE2 instance, found [llength $icap_cells]"
}

set fallback [get_property BITSTREAM.CONFIG.CONFIGFALLBACK [current_design]]
set reboot [get_property BITSTREAM.CONFIG.NEXT_CONFIG_REBOOT [current_design]]
set next_addr [get_property BITSTREAM.CONFIG.NEXT_CONFIG_ADDR [current_design]]
set startup_clk [get_property BITSTREAM.STARTUP.STARTUPCLK [current_design]]

if {$fallback ne "ENABLE"} {
    error "CONFIGFALLBACK is '$fallback', expected ENABLE"
}
if {$reboot ne "ENABLE"} {
    error "NEXT_CONFIG_REBOOT is '$reboot', expected ENABLE"
}
if {$startup_clk ne "CCLK"} {
    error "STARTUPCLK is '$startup_clk', expected CCLK"
}
if {$role eq "golden"} {
    set next_addr_numeric [regsub -nocase {^[0-9]+'h} $next_addr {0x}]
    if {[expr {$next_addr_numeric != 0x00a00000}]} {
        error "Golden NEXT_CONFIG_ADDR is '$next_addr', expected 0x00a00000"
    }
} elseif {$next_addr ne ""} {
    error "Update NEXT_CONFIG_ADDR must be unset, got '$next_addr'"
}

puts "PASS M300 MultiBoot RTL/XDC check"
puts "  role: $role"
puts "  XDC: $multiboot_xdc"
puts "  ICAPE2: $icap_cells"
puts "  CONFIGFALLBACK: $fallback"
puts "  NEXT_CONFIG_REBOOT: $reboot"
puts "  NEXT_CONFIG_ADDR: $next_addr"
puts "  STARTUPCLK: $startup_clk"
close_project
