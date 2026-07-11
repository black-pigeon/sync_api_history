# M300 coarse bring-up clock constraints.
#
# The current baseline crosses between AD9361 sample clock and XDMA/PCIe
# through explicit async FIFOs in system_top.

create_clock -name m300_ad9361_rx_clk -period 4.069 [get_ports rx_clk_in_p]
create_clock -name m300_clk_40m -period 25.000 [get_ports clk_40m_main]
create_clock -name m300_pcie_ref_clk -period 10.000 [get_ports {pcie_ref_clk_p[0]}]

set m300_pcie_user_clks [get_clocks -quiet {m300_pcie_ref_clk txoutclk_x0y0 clk_125mhz_x0y0 clk_125mhz_mux_x0y0 clk_250mhz_x0y0 clk_250mhz_mux_x0y0 mmcm_fb userclk1 userclk2 mcap_clk}]
set m300_ad9361_if_clks [get_clocks -quiet -filter {NAME == m300_ad9361_rx_clk}]
set m300_radio_sample_clks [get_clocks -quiet -filter {NAME =~ *radio_clk* || NAME =~ *sdr_clk* || NAME =~ *gen_div4_radio_clk*}]
set m300_debug_clks [get_clocks -quiet -filter {NAME =~ *dbg_hub* || NAME =~ *INTERNAL_TCK*}]

set_clock_groups -quiet -asynchronous \
    -group [get_clocks -quiet -of_objects [get_ports clk_50m]] \
    -group [get_clocks -quiet m300_clk_40m] \
    -group $m300_pcie_user_clks \
    -group $m300_ad9361_if_clks \
    -group $m300_radio_sample_clks \
    -group $m300_debug_clks

# Bring-up CDC policy:
#   - PCIe/XDMA userclk2, AD9361 interface clock, and the divided radio sample
#     clock exchange streaming data through explicit 2-clock FIFOs.
#   - 40 MHz control/status traffic is configuration paced and is not a timed
#     datapath into the PCIe or radio fabric.
# Treat these clock islands as asynchronous so timing closure focuses on the
# real single-clock datapaths, especially the 245.76 MHz AD9361 interface.
# After the M300 IQ path is stable, the remaining direct multi-bit control CDCs
# in iq_framework_wrapper.v should be replaced by handshake/snapshot CDC logic
# and these coarse groups can be narrowed if needed.

# The ADI up_xfer control blocks use device-clocked control bits as async
# clears for local transfer registers. These are reset-style recovery/removal
# paths inside the AD9361 IP, not datapath timing paths.
set_false_path -quiet \
    -to [get_pins -quiet -hierarchical -filter {NAME =~ *axi_ad9361_0/inst/*/d_data_cntrl_int_reg*/CLR}]

# M300 stream CDC helper cuts. The coarse clock groups above already remove the
# inter-domain timing paths; keep these narrower first-stage cuts for builds or
# experiments where the coarse grouping is temporarily reduced.
set_false_path -quiet \
    -to [get_pins -quiet -hierarchical -filter {NAME =~ */synchronizer_false_path/stages[0].value_reg[*]/D}]

set_false_path -quiet \
    -to [get_pins -quiet -hierarchical -filter {NAME =~ */sync_w2r/rq1_wptr_reg[*]/D}]

set_false_path -quiet \
    -to [get_pins -quiet -hierarchical -filter {NAME =~ */sync_r2w/wq1_rptr_reg[*]/D}]

set_false_path -quiet \
    -to [get_pins -quiet -hierarchical -filter {REF_PIN_NAME =~ PRE || REF_PIN_NAME =~ CLR}]
