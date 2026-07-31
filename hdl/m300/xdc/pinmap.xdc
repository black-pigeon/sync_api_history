# M300 pin map.
#
# DDR and QSPI flash are intentionally not constrained in this design.

# Board configuration bank settings.
set_property CFGBVS VCCO [current_design]
set_property CONFIG_VOLTAGE 3.3 [current_design]

# Configuration Flash user-access pins.  CCLK is driven through STARTUPE2;
# these three package pins match the proven HXL100 XC7A200T design.
set_property -dict {PACKAGE_PIN T19 IOSTANDARD LVCMOS33} [get_ports flash_cs_n]
set_property -dict {PACKAGE_PIN R22 IOSTANDARD LVCMOS33} [get_ports flash_miso]
set_property -dict {PACKAGE_PIN P22 IOSTANDARD LVCMOS33} [get_ports flash_mosi]

# AD9361 LVDS interface
set_property -dict {PACKAGE_PIN J21 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports rx_clk_in_n]
set_property -dict {PACKAGE_PIN J20 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports rx_clk_in_p]
set_property -dict {PACKAGE_PIN H22 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports rx_frame_in_n]
set_property -dict {PACKAGE_PIN J22 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports rx_frame_in_p]
set_property -dict {PACKAGE_PIN M16 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_n[0]}]
set_property -dict {PACKAGE_PIN M15 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_p[0]}]
set_property -dict {PACKAGE_PIN L18 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_n[1]}]
set_property -dict {PACKAGE_PIN M18 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_p[1]}]
set_property -dict {PACKAGE_PIN M22 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_n[2]}]
set_property -dict {PACKAGE_PIN N22 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_p[2]}]
set_property -dict {PACKAGE_PIN M20 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_n[3]}]
set_property -dict {PACKAGE_PIN N20 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_p[3]}]
set_property -dict {PACKAGE_PIN N19 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_n[4]}]
set_property -dict {PACKAGE_PIN N18 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_p[4]}]
set_property -dict {PACKAGE_PIN L21 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_n[5]}]
set_property -dict {PACKAGE_PIN M21 IOSTANDARD LVDS_25 DIFF_TERM 1} [get_ports {rx_data_in_p[5]}]

set_property -dict {PACKAGE_PIN L20 IOSTANDARD LVDS_25} [get_ports tx_clk_out_n]
set_property -dict {PACKAGE_PIN L19 IOSTANDARD LVDS_25} [get_ports tx_clk_out_p]
set_property -dict {PACKAGE_PIN K22 IOSTANDARD LVDS_25} [get_ports tx_frame_out_n]
set_property -dict {PACKAGE_PIN K21 IOSTANDARD LVDS_25} [get_ports tx_frame_out_p]
set_property -dict {PACKAGE_PIN K19 IOSTANDARD LVDS_25} [get_ports {tx_data_out_n[0]}]
set_property -dict {PACKAGE_PIN K18 IOSTANDARD LVDS_25} [get_ports {tx_data_out_p[0]}]
set_property -dict {PACKAGE_PIN J17 IOSTANDARD LVDS_25} [get_ports {tx_data_out_n[1]}]
set_property -dict {PACKAGE_PIN K17 IOSTANDARD LVDS_25} [get_ports {tx_data_out_p[1]}]
set_property -dict {PACKAGE_PIN H18 IOSTANDARD LVDS_25} [get_ports {tx_data_out_n[2]}]
set_property -dict {PACKAGE_PIN H17 IOSTANDARD LVDS_25} [get_ports {tx_data_out_p[2]}]
set_property -dict {PACKAGE_PIN G18 IOSTANDARD LVDS_25} [get_ports {tx_data_out_n[3]}]
set_property -dict {PACKAGE_PIN G17 IOSTANDARD LVDS_25} [get_ports {tx_data_out_p[3]}]
set_property -dict {PACKAGE_PIN G20 IOSTANDARD LVDS_25} [get_ports {tx_data_out_n[4]}]
set_property -dict {PACKAGE_PIN H20 IOSTANDARD LVDS_25} [get_ports {tx_data_out_p[4]}]
set_property -dict {PACKAGE_PIN H19 IOSTANDARD LVDS_25} [get_ports {tx_data_out_n[5]}]
set_property -dict {PACKAGE_PIN J19 IOSTANDARD LVDS_25} [get_ports {tx_data_out_p[5]}]

# AD9361 control pins
set_property -dict {PACKAGE_PIN F13 IOSTANDARD LVCMOS25} [get_ports {gpio_status[0]}]
set_property -dict {PACKAGE_PIN H13 IOSTANDARD LVCMOS25} [get_ports {gpio_status[1]}]
set_property -dict {PACKAGE_PIN M17 IOSTANDARD LVCMOS25} [get_ports {gpio_status[2]}]
set_property -dict {PACKAGE_PIN G13 IOSTANDARD LVCMOS25} [get_ports {gpio_status[3]}]
set_property -dict {PACKAGE_PIN K16 IOSTANDARD LVCMOS25} [get_ports {gpio_status[4]}]
set_property -dict {PACKAGE_PIN L16 IOSTANDARD LVCMOS25} [get_ports {gpio_status[5]}]
set_property -dict {PACKAGE_PIN L15 IOSTANDARD LVCMOS25} [get_ports {gpio_status[6]}]
set_property -dict {PACKAGE_PIN K14 IOSTANDARD LVCMOS25} [get_ports {gpio_status[7]}]
set_property -dict {PACKAGE_PIN F14 IOSTANDARD LVCMOS25} [get_ports {gpio_ctl[0]}]
set_property -dict {PACKAGE_PIN G15 IOSTANDARD LVCMOS25} [get_ports {gpio_ctl[1]}]
set_property -dict {PACKAGE_PIN G16 IOSTANDARD LVCMOS25} [get_ports {gpio_ctl[2]}]
set_property -dict {PACKAGE_PIN F15 IOSTANDARD LVCMOS25} [get_ports {gpio_ctl[3]}]

set_property -dict {PACKAGE_PIN L13 IOSTANDARD LVCMOS25} [get_ports gpio_en_agc]
set_property -dict {PACKAGE_PIN J16 IOSTANDARD LVCMOS25} [get_ports gpio_sync]
set_property -dict {PACKAGE_PIN H14 IOSTANDARD LVCMOS25} [get_ports gpio_resetb]

set_property -dict {PACKAGE_PIN L14 IOSTANDARD LVCMOS25} [get_ports enable]
set_property -dict {PACKAGE_PIN H15 IOSTANDARD LVCMOS25} [get_ports txnrx]

set_property PACKAGE_PIN M13 [get_ports spi_csn_0]
set_property IOSTANDARD LVCMOS25 [get_ports spi_csn_0]
set_property PULLUP true [get_ports spi_csn_0]
set_property -dict {PACKAGE_PIN J14 IOSTANDARD LVCMOS25} [get_ports spi_clk]
set_property -dict {PACKAGE_PIN J15 IOSTANDARD LVCMOS25} [get_ports spi_mosi]
set_property -dict {PACKAGE_PIN K13 IOSTANDARD LVCMOS25} [get_ports spi_miso]

# Board clocks and I2C/power control
set_property -dict {PACKAGE_PIN H4 IOSTANDARD LVCMOS33} [get_ports clk_50m]
set_property -dict {PACKAGE_PIN D17 IOSTANDARD LVCMOS25} [get_ports clk_40m_main]

set_property -dict {PACKAGE_PIN AA18 IOSTANDARD LVCMOS33} [get_ports iic_scl]
set_property -dict {PACKAGE_PIN AB18 IOSTANDARD LVCMOS33} [get_ports iic_sda]

set_property -dict {PACKAGE_PIN N3 IOSTANDARD LVCMOS33} [get_ports lp_en1]
set_property -dict {PACKAGE_PIN R1 IOSTANDARD LVCMOS33} [get_ports lp_en2]
set_property -dict {PACKAGE_PIN J6 IOSTANDARD LVCMOS33} [get_ports lp_init]
set_property -dict {PACKAGE_PIN N4 IOSTANDARD LVCMOS33} [get_ports lp_nrst]
set_property -dict {PACKAGE_PIN L4 IOSTANDARD LVCMOS33} [get_ports lp8758_scl]
set_property -dict {PACKAGE_PIN L5 IOSTANDARD LVCMOS33} [get_ports lp8758_sda]

set_property IOSTANDARD LVCMOS33 [get_ports pcie_rst_n]
set_property PACKAGE_PIN D2 [get_ports pcie_rst_n]
set_property PULLUP true [get_ports pcie_rst_n]

set_property IOSTANDARD LVCMOS33 [get_ports pcie_clk_req]
set_property PACKAGE_PIN G1 [get_ports pcie_clk_req]

set_property IOSTANDARD LVCMOS33 [get_ports pcie_wake]
set_property PACKAGE_PIN F1 [get_ports pcie_wake]

set_property PACKAGE_PIN F6 [get_ports {pcie_ref_clk_p[0]}]
set_property PACKAGE_PIN E6 [get_ports {pcie_ref_clk_n[0]}]

set_property PACKAGE_PIN A8 [get_ports {pcie_7x_mgt_rxn[0]}]
set_property PACKAGE_PIN B8 [get_ports {pcie_7x_mgt_rxp[0]}]
set_property PACKAGE_PIN A4 [get_ports {pcie_7x_mgt_txn[0]}]
set_property PACKAGE_PIN B4 [get_ports {pcie_7x_mgt_txp[0]}]

set_property PACKAGE_PIN C11 [get_ports {pcie_7x_mgt_rxn[1]}]
set_property PACKAGE_PIN D11 [get_ports {pcie_7x_mgt_rxp[1]}]
set_property PACKAGE_PIN C5  [get_ports {pcie_7x_mgt_txn[1]}]
set_property PACKAGE_PIN D5  [get_ports {pcie_7x_mgt_txp[1]}]

set_property PACKAGE_PIN A10 [get_ports {pcie_7x_mgt_rxn[2]}]
set_property PACKAGE_PIN B10 [get_ports {pcie_7x_mgt_rxp[2]}]
set_property PACKAGE_PIN A6  [get_ports {pcie_7x_mgt_txn[2]}]
set_property PACKAGE_PIN B6  [get_ports {pcie_7x_mgt_txp[2]}]

set_property PACKAGE_PIN C9 [get_ports {pcie_7x_mgt_rxn[3]}]
set_property PACKAGE_PIN D9 [get_ports {pcie_7x_mgt_rxp[3]}]
set_property PACKAGE_PIN C7 [get_ports {pcie_7x_mgt_txn[3]}]
set_property PACKAGE_PIN D7 [get_ports {pcie_7x_mgt_txp[3]}]

set_property BITSTREAM.CONFIG.CONFIGRATE 50 [current_design]
set_property BITSTREAM.CONFIG.SPI_BUSWIDTH 4 [current_design]
set_property BITSTREAM.GENERAL.COMPRESS TRUE [current_design]