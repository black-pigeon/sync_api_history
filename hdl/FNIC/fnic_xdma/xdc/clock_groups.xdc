# FNIC coarse bring-up clock groups.
#
# The data path currently crosses between Aurora, DDR UI, XDMA/PCIe and debug
# domains through explicit CDC logic such as async FIFOs and reset
# synchronizers.  Without a top-level clock relationship cut, Vivado times
# those independent domains against each other and reports many false
# violations.

# The Aurora GT ref clock and board init clock were reported as no-clock roots
# in the current routed timing report, so define simple top-level clocks for
# bring-up visibility.
create_clock -name fnic_aurora_ref_clk -period 6.206 [get_ports aurora_ref_clk_p]
create_clock -name fnic_sys_clk -period 10.000 [get_ports sys_clk]

set_clock_groups -asynchronous \
    -group [get_clocks -quiet -filter {NAME == c0_sys_clk_p || NAME =~ mmcm_clkout* || NAME =~ pll_clk*}] \
    -group [get_clocks -quiet -filter {NAME =~ *xdma_0* || NAME == mcap_clk}] \
    -group [get_clocks -quiet -filter {NAME =~ *aurora_64b66b* || NAME == fnic_aurora_ref_clk || NAME =~ *txoutclk_out* || NAME =~ *rxoutclk_out* || NAME =~ GTYE4_CHANNEL_TXOUTCLKPCS* || NAME =~ gt_qpll*}] \
    -group [get_clocks -quiet fnic_sys_clk] \
    -group [get_clocks -quiet -filter {NAME =~ *dbg_hub* || NAME =~ *INTERNAL_TCK*}]
