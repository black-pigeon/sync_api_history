




set_property -dict {LOC D2  } [get_ports {ch0_gty_rx_rxp[0]}] ;# MGTYRXP0_226 GTYE4_CHANNEL_X0Y8 / GTYE4_COMMON_X0Y2
set_property -dict {LOC D1  } [get_ports {ch0_gty_rx_rxn[0]}] ;# MGTYRXN0_226 GTYE4_CHANNEL_X0Y8 / GTYE4_COMMON_X0Y2
set_property -dict {LOC F7  } [get_ports {ch0_gty_tx_txp[0]}] ;# MGTYTXP0_226 GTYE4_CHANNEL_X0Y8 / GTYE4_COMMON_X0Y2
set_property -dict {LOC F6  } [get_ports {ch0_gty_tx_txn[0]}] ;# MGTYTXN0_226 GTYE4_CHANNEL_X0Y8 / GTYE4_COMMON_X0Y2
set_property -dict {LOC C4  } [get_ports {ch0_gty_rx_rxp[1]}] ;# MGTYRXP1_226 GTYE4_CHANNEL_X0Y9 / GTYE4_COMMON_X0Y2
set_property -dict {LOC C3  } [get_ports {ch0_gty_rx_rxn[1]}] ;# MGTYRXN1_226 GTYE4_CHANNEL_X0Y9 / GTYE4_COMMON_X0Y2
set_property -dict {LOC E5  } [get_ports {ch0_gty_tx_txp[1]}] ;# MGTYTXP1_226 GTYE4_CHANNEL_X0Y9 / GTYE4_COMMON_X0Y2
set_property -dict {LOC E4  } [get_ports {ch0_gty_tx_txn[1]}] ;# MGTYTXN1_226 GTYE4_CHANNEL_X0Y9 / GTYE4_COMMON_X0Y2
set_property -dict {LOC B2  } [get_ports {ch0_gty_rx_rxp[2]}] ;# MGTYRXP2_226 GTYE4_CHANNEL_X0Y10 / GTYE4_COMMON_X0Y2
set_property -dict {LOC B1  } [get_ports {ch0_gty_rx_rxn[2]}] ;# MGTYRXN2_226 GTYE4_CHANNEL_X0Y10 / GTYE4_COMMON_X0Y2
set_property -dict {LOC D7  } [get_ports {ch0_gty_tx_txp[2]}] ;# MGTYTXP2_226 GTYE4_CHANNEL_X0Y10 / GTYE4_COMMON_X0Y2
set_property -dict {LOC D6  } [get_ports {ch0_gty_tx_txn[2]}] ;# MGTYTXN2_226 GTYE4_CHANNEL_X0Y10 / GTYE4_COMMON_X0Y2
set_property -dict {LOC A4  } [get_ports {ch0_gty_rx_rxp[3]}] ;# MGTYRXP3_226 GTYE4_CHANNEL_X0Y11 / GTYE4_COMMON_X0Y2
set_property -dict {LOC A3  } [get_ports {ch0_gty_rx_rxn[3]}] ;# MGTYRXN3_226 GTYE4_CHANNEL_X0Y11 / GTYE4_COMMON_X0Y2
set_property -dict {LOC B7  } [get_ports {ch0_gty_tx_txp[3]}] ;# MGTYTXP3_226 GTYE4_CHANNEL_X0Y11 / GTYE4_COMMON_X0Y2
set_property -dict {LOC B6  } [get_ports {ch0_gty_tx_txn[3]}] ;# MGTYTXN3_226 GTYE4_CHANNEL_X0Y11 / GTYE4_COMMON_X0Y2
set_property -dict {LOC G10   IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp0_modsell]
set_property -dict {LOC G9    IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp0_resetl]
set_property -dict {LOC F10   IOSTANDARD LVCMOS33 PULLUP true} [get_ports qsfp0_modprsl]
set_property -dict {LOC E11   IOSTANDARD LVCMOS33 PULLUP true} [get_ports qsfp0_intl]
set_property -dict {LOC F9    IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp0_lpmode]
set_property -dict {LOC D11   IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 12 PULLUP true} [get_ports qsfp0_i2c_sda]
set_property -dict {LOC E10   IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 12 PULLUP true} [get_ports qsfp0_i2c_scl]

set_false_path -to [get_ports {qsfp0_modsell qsfp0_resetl qsfp0_lpmode}]
set_output_delay 0 [get_ports {qsfp0_modsell qsfp0_resetl qsfp0_lpmode}]
set_false_path -from [get_ports {qsfp0_modprsl qsfp0_intl}]
set_input_delay 0 [get_ports {qsfp0_modprsl qsfp0_intl}]

set_false_path -to [get_ports {qsfp0_i2c_sda qsfp0_i2c_scl}]
set_output_delay 0 [get_ports {qsfp0_i2c_sda qsfp0_i2c_scl}]
set_false_path -from [get_ports {qsfp0_i2c_sda qsfp0_i2c_scl}]
set_input_delay 0 [get_ports {qsfp0_i2c_sda qsfp0_i2c_scl}]

set_property -dict {LOC M2  } [get_ports {ch1_gty_rx_rxp[0]}] ;# MGTYRXP0_227 GTYE4_CHANNEL_X0Y12 / GTYE4_COMMON_X0Y3
set_property -dict {LOC M1  } [get_ports {ch1_gty_rx_rxn[0]}] ;# MGTYRXN0_227 GTYE4_CHANNEL_X0Y12 / GTYE4_COMMON_X0Y3
set_property -dict {LOC N5  } [get_ports {ch1_gty_tx_txp[0]}] ;# MGTYTXP0_227 GTYE4_CHANNEL_X0Y12 / GTYE4_COMMON_X0Y3
set_property -dict {LOC N4  } [get_ports {ch1_gty_tx_txn[0]}] ;# MGTYTXN0_227 GTYE4_CHANNEL_X0Y12 / GTYE4_COMMON_X0Y3
set_property -dict {LOC K2  } [get_ports {ch1_gty_rx_rxp[1]}] ;# MGTYRXP1_227 GTYE4_CHANNEL_X0Y13 / GTYE4_COMMON_X0Y3
set_property -dict {LOC K1  } [get_ports {ch1_gty_rx_rxn[1]}] ;# MGTYRXN1_227 GTYE4_CHANNEL_X0Y13 / GTYE4_COMMON_X0Y3
set_property -dict {LOC L5  } [get_ports {ch1_gty_tx_txp[1]}] ;# MGTYTXP1_227 GTYE4_CHANNEL_X0Y13 / GTYE4_COMMON_X0Y3
set_property -dict {LOC L4  } [get_ports {ch1_gty_tx_txn[1]}] ;# MGTYTXN1_227 GTYE4_CHANNEL_X0Y13 / GTYE4_COMMON_X0Y3
set_property -dict {LOC H2  } [get_ports {ch1_gty_rx_rxp[2]}] ;# MGTYRXP2_227 GTYE4_CHANNEL_X0Y14 / GTYE4_COMMON_X0Y3
set_property -dict {LOC H1  } [get_ports {ch1_gty_rx_rxn[2]}] ;# MGTYRXN2_227 GTYE4_CHANNEL_X0Y14 / GTYE4_COMMON_X0Y3
set_property -dict {LOC J5  } [get_ports {ch1_gty_tx_txp[2]}] ;# MGTYTXP2_227 GTYE4_CHANNEL_X0Y14 / GTYE4_COMMON_X0Y3
set_property -dict {LOC J4  } [get_ports {ch1_gty_tx_txn[2]}] ;# MGTYTXN2_227 GTYE4_CHANNEL_X0Y14 / GTYE4_COMMON_X0Y3
set_property -dict {LOC F2  } [get_ports {ch1_gty_rx_rxp[3]}] ;# MGTYRXP3_227 GTYE4_CHANNEL_X0Y15 / GTYE4_COMMON_X0Y3
set_property -dict {LOC F1  } [get_ports {ch1_gty_rx_rxn[3]}] ;# MGTYRXN3_227 GTYE4_CHANNEL_X0Y15 / GTYE4_COMMON_X0Y3
set_property -dict {LOC G5  } [get_ports {ch1_gty_tx_txp[3]}] ;# MGTYTXP3_227 GTYE4_CHANNEL_X0Y15 / GTYE4_COMMON_X0Y3
set_property -dict {LOC G4  } [get_ports {ch1_gty_tx_txn[3]}] ;# MGTYTXN3_227 GTYE4_CHANNEL_X0Y15 / GTYE4_COMMON_X0Y3
set_property -dict {LOC D9  IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp1_modsell]
set_property -dict {LOC C9  IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp1_resetl]
set_property -dict {LOC B9  IOSTANDARD LVCMOS33 PULLUP true} [get_ports qsfp1_modprsl]
set_property -dict {LOC B10 IOSTANDARD LVCMOS33 PULLUP true} [get_ports qsfp1_intl]
set_property -dict {LOC A9  IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp1_lpmode]
set_property -dict {LOC C11 IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 12 PULLUP true} [get_ports qsfp1_i2c_sda]
set_property -dict {LOC A10 IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 12 PULLUP true} [get_ports qsfp1_i2c_scl]

# 161.1328125 MHz MGT reference clock
set_property -dict {LOC H7  } [get_ports ch0_ref_gty_clk_clk_p] ;# MGTREFCLK0P_227 from X2
set_property -dict {LOC H6  } [get_ports ch0_ref_gty_clk_clk_n] ;# MGTREFCLK0N_227 from X2
create_clock -period 6.206 -name ch0_ref_gty_clk [get_ports ch0_ref_gty_clk_clk_p]

set_property -dict {LOC M7  } [get_ports ch1_ref_gty_clk_clk_p] ;# MGTREFCLK0P_227 from X2
set_property -dict {LOC M6  } [get_ports ch1_ref_gty_clk_clk_n] ;# MGTREFCLK0N_227 from X2
create_clock -period 6.206 -name qsfp_mgt_refclk [get_ports ch1_ref_gty_clk_clk_p]

set_property -dict {LOC AB21 IOSTANDARD LVCMOS18} [get_ports sys_clk]