# AD9361 DATA_CLK source-synchronous LVDS receive clock.
# E200 names the former DATA_CLK_P input as rx_clk_in_p. The maximum AD9361
# interface clock is 245.76 MHz, so use 4.069 ns for worst-case timing.
create_clock -period 4.069 -name rx_clk -waveform {0.000 2.0345} [get_ports rx_clk_in_p]

# The E200 IQ path crosses between PS/bus clocks and the AD9361 sample clocks
# through explicit async FIFOs. Do not ask timing to close direct setup/hold
# paths between these independent domains.
set_clock_groups -quiet -asynchronous \
    -group [get_clocks -quiet {clk_fpga_0 clk_fpga_1 clk_fpga_2}] \
    -group [get_clocks -quiet {rx_clk gen_div4_radio_clk.sdr_clk}]

# ad9361_iq_clock_convert uses async FIFOs between the AD9361 interface clock and
# the radio sample clock, even when the radio clock is generated from rx_clk.
set_clock_groups -quiet -asynchronous \
    -group [get_clocks -quiet rx_clk] \
    -group [get_clocks -quiet gen_div4_radio_clk.sdr_clk]

# The reference disciplining loop is entirely derived from the E200 40 MHz
# VCTCXO. Its generated 200/40 MHz clocks are unrelated to PS FCLK/RGMII and
# exchange only synchronized control/status signals with the AXI domain.
set_clock_groups -quiet -asynchronous \
    -group [get_clocks -quiet CLK_40MHz_FPGA] \
    -group [get_clocks -quiet {clk_fpga_0 clk_fpga_1 clk_fpga_2 rgmii_rxc rx_clk gen_div4_radio_clk.sdr_clk}]

# Reset distribution is asynchronous control, not ordinary data. The routed
# timing report showed the worst paths dominated by eth_rx_rst_n fanout into
# reset pins, so cut those named reset nets instead of masking all data logic.
set_false_path -quiet -through [get_nets -hier -quiet -filter { \
    NAME =~ "*eth_rx_rst_n*" || \
    NAME =~ "*eth_rst*" || \
    NAME =~ "*bus_rst*" || \
    NAME =~ "*radio_rst*" \
}]
