# Restore the original M300 LP8758 -> clock -> DDR/AD9361 startup order in an
# already-open M300 Vivado project.  This script updates and validates the BD,
# regenerates its wrapper, and resets synth_1.  It does not launch synthesis or
# implementation.

set m300_bd_file [lindex [get_files -quiet -all "*design_1.bd"] 0]
if {$m300_bd_file eq ""} {
    error "design_1.bd is missing from the current project"
}

open_bd_design $m300_bd_file

set m300_clk_wiz [get_bd_cells -quiet clk_wiz_0]
set m300_mig [get_bd_cells -quiet mig_7series_0]
set m300_ad9361 [get_bd_cells -quiet axi_ad9361_0]
if {[llength $m300_clk_wiz] != 1 || [llength $m300_mig] != 1 ||
    [llength $m300_ad9361] != 1} {
    error "design_1 must contain clk_wiz_0, mig_7series_0 and axi_ad9361_0"
}

# Expose two independent 200 MHz outputs.  They have the same frequency, but
# keeping the AD9361 IDELAY and MIG consumers on separate Clock Wizard outputs
# matches the current known-good M300 BD topology.
set_property -dict [list \
    CONFIG.CLKOUT1_REQUESTED_OUT_FREQ {200.000} \
    CONFIG.CLKOUT2_REQUESTED_OUT_FREQ {200.000} \
    CONFIG.CLKOUT2_USED {true} \
    CONFIG.NUM_OUT_CLKS {2} \
    CONFIG.RESET_TYPE {ACTIVE_HIGH} \
    CONFIG.USE_RESET {true} \
] $m300_clk_wiz

# Remove the former direct PMIC-done -> MIG reset net and any stale clock/reset
# nets.  Only the named clock/reset pins are touched.
set m300_rewire_objects [list \
    [get_bd_pins clk_wiz_0/reset] \
    [get_bd_pins clk_wiz_0/locked] \
    [get_bd_pins clk_wiz_0/clk_out1] \
    [get_bd_pins clk_wiz_0/clk_out2] \
    [get_bd_pins mig_7series_0/aresetn] \
    [get_bd_pins mig_7series_0/sys_rst] \
    [get_bd_pins mig_7series_0/sys_clk_i] \
    [get_bd_pins axi_ad9361_0/delay_clk]]

set m300_old_reset_port [get_bd_ports -quiet ddr3_sys_rst_n]
if {[llength $m300_old_reset_port] == 1} {
    lappend m300_rewire_objects $m300_old_reset_port
}
set m300_power_reset_port [get_bd_ports -quiet power_cfg_reset]
if {[llength $m300_power_reset_port] == 1} {
    lappend m300_rewire_objects $m300_power_reset_port
}

set m300_stale_nets {}
foreach m300_obj $m300_rewire_objects {
    foreach m300_net [get_bd_nets -quiet -of_objects $m300_obj] {
        lappend m300_stale_nets $m300_net
    }
}
foreach m300_net [lsort -unique $m300_stale_nets] {
    delete_bd_objs $m300_net
}

if {[llength $m300_old_reset_port] == 1} {
    delete_bd_objs $m300_old_reset_port
}
if {[llength $m300_power_reset_port] == 0} {
    set m300_power_reset_port \
        [create_bd_port -dir I -type rst power_cfg_reset]
}
set_property CONFIG.POLARITY ACTIVE_HIGH $m300_power_reset_port

connect_bd_net -net power_cfg_reset_0_1 \
    $m300_power_reset_port [get_bd_pins clk_wiz_0/reset]
connect_bd_net -net clk_wiz_0_clk_out1 \
    [get_bd_pins clk_wiz_0/clk_out1] \
    [get_bd_pins axi_ad9361_0/delay_clk]
connect_bd_net -net clk_wiz_0_clk_out2 \
    [get_bd_pins clk_wiz_0/clk_out2] \
    [get_bd_pins mig_7series_0/sys_clk_i]
connect_bd_net -net clk_wiz_0_locked \
    [get_bd_pins clk_wiz_0/locked] \
    [get_bd_pins mig_7series_0/aresetn] \
    [get_bd_pins mig_7series_0/sys_rst]

validate_bd_design
save_bd_design
generate_target all $m300_bd_file
make_wrapper -files $m300_bd_file -top
update_compile_order -fileset sources_1

set m300_synth_run [get_runs -quiet synth_1]
if {[llength $m300_synth_run] == 1} {
    reset_run $m300_synth_run
}

puts "PASS applied original M300 power sequence"
puts "  LP8758 done -> release Clock Wizard reset"
puts "  Clock Wizard locked -> release MIG reset"
puts "  clk_out1 -> AD9361 delay_clk; clk_out2 -> MIG sys_clk_i"
puts "  Synthesis and implementation were not launched."
