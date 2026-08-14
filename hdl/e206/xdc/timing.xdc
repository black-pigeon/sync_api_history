# MP2021 source-synchronous LVDS timing.
#
# rx_clk_in_p is the MP2021 DATA_CLK input.  The maximum supported interface
# clock is 245.76 MHz, so constrain the primary clock at 4.069 ns.
set MP2021_RX_CLK_PERIOD_NS 4.069
set MP2021_RX_CLK_HALF_NS   [expr {$MP2021_RX_CLK_PERIOD_NS / 2.0}]

create_clock -period $MP2021_RX_CLK_PERIOD_NS \
    -name rx_clk \
    -waveform [list 0.000 $MP2021_RX_CLK_HALF_NS] \
    [get_ports rx_clk_in_p]

# The MP2021 RX clock is divided by BUFR in mp2021_lvds_if_rx to form
# radio_clk.  The design moves data between rx_clk/data_clk, radio_clk and
# PS/AXI clocks through CDC FIFOs/synchronizers, so these domains must not be
# closed as direct synchronous timing paths.
set_clock_groups -quiet -asynchronous \
    -group [get_clocks -quiet {clk_fpga_0 clk_fpga_1 clk_fpga_2}] \
    -group [get_clocks -quiet rx_clk] \
    -group [get_clocks -quiet radio_clk]

# The 30.72 MHz VCTCXO drives the reference-disciplining PLLE2_ADV, which
# generates a 153.6 MHz loop clock. That domain is not phase-related to the
# PS-generated clocks; PS control and status cross through synchronizers.
set_clock_groups -quiet -asynchronous \
    -group [get_clocks -quiet -include_generated_clocks gc080x_refclk] \
    -group [get_clocks -quiet {clk_fpga_0 clk_fpga_1 clk_fpga_2}]

# The custom async_fifo instances implement Gray-pointer CDC.  Cut the pointer
# synchronizer crossings only; FIFO-local read/write pointer and memory timing
# remains visible.
set_false_path -quiet \
    -from [get_cells -hier -quiet -filter {NAME =~ "*u_async_fifo_*/rptr_empty/rptr_reg*" && IS_SEQUENTIAL}] \
    -to   [get_cells -hier -quiet -filter {NAME =~ "*u_async_fifo_*/sync_r2w/wq*_rptr_reg*" && IS_SEQUENTIAL}]

set_false_path -quiet \
    -from [get_cells -hier -quiet -filter {NAME =~ "*u_async_fifo_*/wptr_full/wptr_reg*" && IS_SEQUENTIAL}] \
    -to   [get_cells -hier -quiet -filter {NAME =~ "*u_async_fifo_*/sync_w2r/rq*_wptr_reg*" && IS_SEQUENTIAL}]

set_false_path -quiet \
    -to [get_pins -hier -quiet -filter { \
        (NAME =~ "*u_async_fifo_*/*/CLR") || \
        (NAME =~ "*u_async_fifo_*/*/PRE") \
    }]

# MP2021 LVDS input data/frame are source-synchronous DDR signals relative to
# rx_clk_in_p.  The MP2021 internal LVDS phase registers are used for centering,
# so these values model a board/device skew budget rather than a fixed IDELAY.
set MP2021_LVDS_IN_MAX_NS   1.000
set MP2021_LVDS_IN_MIN_NS   0.000
set MP2021_LVDS_IN_PORTS [get_ports -quiet { \
    rx_frame_in_p rx_frame_in_n \
    rx_data_in_p[*] rx_data_in_n[*] \
}]

set_input_delay -clock rx_clk -max $MP2021_LVDS_IN_MAX_NS $MP2021_LVDS_IN_PORTS
set_input_delay -clock rx_clk -min $MP2021_LVDS_IN_MIN_NS $MP2021_LVDS_IN_PORTS
set_input_delay -clock rx_clk -clock_fall -add_delay -max $MP2021_LVDS_IN_MAX_NS $MP2021_LVDS_IN_PORTS
set_input_delay -clock rx_clk -clock_fall -add_delay -min $MP2021_LVDS_IN_MIN_NS $MP2021_LVDS_IN_PORTS

# The FPGA forwards tx_clk_out_p/n to MP2021 with an ODDR.  Constrain outgoing
# DDR frame/data relative to this forwarded clock with a symmetric board/device
# skew budget.  Tighten these values when MP2021 LVDS TX setup/hold numbers are
# available.
create_generated_clock -quiet \
    -name mp2021_tx_clk \
    -divide_by 1 \
    -source [get_pins -hier -quiet -filter {NAME =~ "*/u_mp2021_lvds_if_tx/u_ODDR_clock/C"}] \
    [get_ports tx_clk_out_p]

set MP2021_LVDS_OUT_MAX_NS   1.000
set MP2021_LVDS_OUT_MIN_NS   0.000
set MP2021_LVDS_OUT_PORTS [get_ports -quiet { \
    tx_frame_out_p tx_frame_out_n \
    tx_data_out_p[*] tx_data_out_n[*] \
}]

set_output_delay -clock mp2021_tx_clk -max $MP2021_LVDS_OUT_MAX_NS $MP2021_LVDS_OUT_PORTS
set_output_delay -clock mp2021_tx_clk -min $MP2021_LVDS_OUT_MIN_NS $MP2021_LVDS_OUT_PORTS
set_output_delay -clock mp2021_tx_clk -clock_fall -add_delay -max $MP2021_LVDS_OUT_MAX_NS $MP2021_LVDS_OUT_PORTS
set_output_delay -clock mp2021_tx_clk -clock_fall -add_delay -min $MP2021_LVDS_OUT_MIN_NS $MP2021_LVDS_OUT_PORTS

# Reset distribution is asynchronous control, not ordinary data.  Keep this
# narrow to reset-like nets and FIFO reset pins so datapath timing remains
# visible.
set_false_path -quiet -through [get_nets -hier -quiet -filter { \
    NAME =~ "*eth_rx_rst_n*" || \
    NAME =~ "*eth_rst*" || \
    NAME =~ "*bus_rst*" || \
    NAME =~ "*radio_rst*" || \
    NAME =~ "*tx_rst*" \
}]
