if {$argc != 1} {
    puts stderr "usage: check_m300_ad9361_baseline.tcl <project.xpr>"
    exit 2
}

set project_path [file normalize [lindex $argv 0]]
open_project $project_path

if {[get_property PART [current_project]] ne "xc7a200tfbg484-2"} {
    error "M300 project part is '[get_property PART [current_project]]', expected xc7a200tfbg484-2"
}
if {[get_property TOP [get_filesets sources_1]] ne "system_top"} {
    error "M300 sources_1 top must be system_top"
}
set bin_file_enabled [get_property STEPS.WRITE_BITSTREAM.ARGS.BIN_FILE [get_runs impl_1]]
if {![string is true -strict $bin_file_enabled]} {
    error "impl_1 must generate system_top.bin (BIN_FILE=true)"
}

set bd_file [lindex [get_files -quiet -all "*design_1.bd"] 0]
if {$bd_file eq ""} {
    error "design_1.bd is missing"
}
open_bd_design $bd_file

set axi_ad9361 [get_bd_cells -quiet axi_ad9361_0]
set xdma [get_bd_cells -quiet xdma_0]
set clk_wiz [get_bd_cells -quiet clk_wiz_0]
set mig [get_bd_cells -quiet mig_7series_0]
if {[llength $axi_ad9361] != 1 || [llength $xdma] != 1 ||
    [llength $clk_wiz] != 1 || [llength $mig] != 1} {
    error "expected axi_ad9361_0, xdma_0, clk_wiz_0 and mig_7series_0 in design_1"
}

set adc_init_delay [get_property CONFIG.ADC_INIT_DELAY $axi_ad9361]
if {$adc_init_delay ne "29"} {
    error "axi_ad9361 ADC_INIT_DELAY is '$adc_init_delay', expected 29"
}

set shared_logic [string tolower \
    [get_property CONFIG.Shared_Logic_Both_7xG2 $xdma]]
if {$shared_logic ne "false"} {
    error "XDMA Shared_Logic_Both_7xG2 is '$shared_logic', expected false"
}
foreach {property expected} [list \
    CONFIG.xdma_rnum_chnl 2 \
    CONFIG.xdma_wnum_chnl 2] {
    set actual [get_property $property $xdma]
    if {$actual ne $expected} {
        error "XDMA $property is '$actual', expected $expected"
    }
}

set clock_reset_enabled [string tolower \
    [get_property CONFIG.USE_RESET $clk_wiz]]
if {$clock_reset_enabled ne "true"} {
    error "Clock Wizard USE_RESET is '$clock_reset_enabled', expected true"
}

set power_cfg_reset [get_bd_ports -quiet power_cfg_reset]
if {[llength $power_cfg_reset] != 1} {
    error "power_cfg_reset input is missing from design_1"
}
if {[get_property CONFIG.POLARITY $power_cfg_reset] ne "ACTIVE_HIGH"} {
    error "power_cfg_reset must be ACTIVE_HIGH"
}
if {[llength [get_bd_ports -quiet ddr3_sys_rst_n]] != 0} {
    error "obsolete direct ddr3_sys_rst_n input is still present"
}

proc require_same_bd_net {description object_names} {
    set expected_net ""
    foreach object_name $object_names {
        if {[string first "/" $object_name] >= 0} {
            set object [get_bd_pins -quiet $object_name]
        } else {
            set object [get_bd_ports -quiet $object_name]
        }
        if {[llength $object] != 1} {
            error "$description: '$object_name' is missing or ambiguous"
        }
        set nets [get_bd_nets -quiet -of_objects $object]
        if {[llength $nets] != 1} {
            error "$description: '$object_name' must have exactly one net"
        }
        set net_name [get_property NAME $nets]
        if {$expected_net eq ""} {
            set expected_net $net_name
        } elseif {$net_name ne $expected_net} {
            error "$description: '$object_name' is on '$net_name', expected '$expected_net'"
        }
    }
}

require_same_bd_net "LP8758/Clock Wizard reset interlock" [list \
    power_cfg_reset clk_wiz_0/reset]
require_same_bd_net "Clock Wizard/MIG reset interlock" [list \
    clk_wiz_0/locked mig_7series_0/aresetn mig_7series_0/sys_rst]
require_same_bd_net "AD9361 delay reference clock" [list \
    clk_wiz_0/clk_out1 axi_ad9361_0/delay_clk]
require_same_bd_net "MIG reference clock" [list \
    clk_wiz_0/clk_out2 mig_7series_0/sys_clk_i]

set clock_fifo [get_files -quiet -all "*clock_convert_fifo.xci"]
if {[llength $clock_fifo] != 0} {
    error "clock_convert_fifo must not be present in the M300 project"
}

set required_fifo_sources [list \
    "*src/async_fifo/async_fifo.v" \
    "*src/async_fifo/fifomem.v" \
    "*src/async_fifo/rptr_empty.v" \
    "*src/async_fifo/sync_r2w.v" \
    "*src/async_fifo/sync_w2r.v" \
    "*src/async_fifo/wptr_full.v"]
foreach pattern $required_fifo_sources {
    if {[llength [get_files -quiet -all $pattern]] != 1} {
        error "required M300 async FIFO source '$pattern' is missing or duplicated"
    }
}

set iq_clock_convert [lindex \
    [get_files -quiet -all "*lib/iq_framework/ad9361_iq_clock_convert.v"] 0]
if {$iq_clock_convert eq ""} {
    error "ad9361_iq_clock_convert.v is missing"
}
set fp [open [get_property NAME $iq_clock_convert] r]
set iq_clock_convert_text [read $fp]
close $fp
if {[regexp -all {async_fifo[[:space:]]*#\(} $iq_clock_convert_text] != 2} {
    error "ad9361_iq_clock_convert.v must instantiate two async_fifo CDCs"
}
if {[string first "clock_convert_fifo" $iq_clock_convert_text] >= 0} {
    error "ad9361_iq_clock_convert.v still references clock_convert_fifo"
}

puts "PASS M300 AD9361 working-baseline check"
puts "  project: $project_path"
puts "  ADC_INIT_DELAY: $adc_init_delay"
puts "  Shared_Logic_Both_7xG2: $shared_logic"
puts "  XDMA channels: 2 H2C, 2 C2H"
puts "  AD9361 IQ CDC: two async_fifo instances"
puts "  Power sequence: LP8758 done -> Clock Wizard -> MIG/AD9361 clocks"
close_project
