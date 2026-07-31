# Restore the generated M300 project to the settings used by the known-good
# /home/wcc/vm_box/iqtaxi_e200/m300 implementation.  Source this file from the
# Tcl console of an already-open M300 Vivado project.  It intentionally does
# not launch synthesis or implementation.

set m300_bd_file [lindex [get_files -quiet -all "*design_1.bd"] 0]
if {$m300_bd_file eq ""} {
    error "design_1.bd is missing from the current project"
}

open_bd_design $m300_bd_file

set m300_xdma [get_bd_cells -quiet xdma_0]
set m300_ad9361 [get_bd_cells -quiet axi_ad9361_0]
set m300_mig [get_bd_cells -quiet mig_7series_0]
if {[llength $m300_xdma] != 1 || [llength $m300_ad9361] != 1 ||
    [llength $m300_mig] != 1} {
    error "design_1 must contain xdma_0, axi_ad9361_0 and mig_7series_0"
}

# These values are deliberately kept identical to create_fnic_xdma_bd.tcl and
# to the M300 project whose bitstream is known to work on the board.
set_property CONFIG.Shared_Logic_Both_7xG2 false $m300_xdma
set_property CONFIG.ADC_INIT_DELAY 29 $m300_ad9361
set_property CONFIG.XML_INPUT_FILE mig_a.prj $m300_mig

validate_bd_design
save_bd_design
generate_target all $m300_bd_file
update_compile_order -fileset sources_1

# Never allow a checkpoint made with the old XDMA port set to be reused.
set m300_synth_run [get_runs -quiet synth_1]
if {[llength $m300_synth_run] == 1} {
    reset_run $m300_synth_run
}

puts "PASS restored M300 working baseline"
puts "  XDMA Shared_Logic_Both_7xG2: [get_property CONFIG.Shared_Logic_Both_7xG2 $m300_xdma]"
puts "  AD9361 ADC_INIT_DELAY: [get_property CONFIG.ADC_INIT_DELAY $m300_ad9361]"
puts "  MIG XML_INPUT_FILE: [get_property CONFIG.XML_INPUT_FILE $m300_mig]"
puts "  Synthesis and implementation were not launched."
