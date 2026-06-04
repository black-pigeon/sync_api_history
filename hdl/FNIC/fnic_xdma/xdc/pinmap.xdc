

set_property IOSTANDARD LVCMOS12 [get_ports pcie_rst_n]
set_property PACKAGE_PIN T19 [get_ports pcie_rst_n]
set_property PULLUP true [get_ports pcie_rst_n]



# set_property IOSTANDARD LVCMOS33 [get_ports pcie_clk_req]
# set_property PACKAGE_PIN G1 [get_ports pcie_clk_req]

set_property IOSTANDARD LVCMOS33 [get_ports pcie_wake]
set_property PACKAGE_PIN D14 [get_ports pcie_wake]


set_property PACKAGE_PIN AB7 [get_ports {pcie_ref_clk_p[0]}]
set_property PACKAGE_PIN AB6 [get_ports {pcie_ref_clk_n[0]}]




set_property PACKAGE_PIN P1 [get_ports {pcie_7x_mgt_rxn[0]}]
set_property PACKAGE_PIN P2 [get_ports {pcie_7x_mgt_rxp[0]}]
set_property PACKAGE_PIN R4 [get_ports {pcie_7x_mgt_txn[0]}]
set_property PACKAGE_PIN R5 [get_ports {pcie_7x_mgt_txp[0]}]

set_property PACKAGE_PIN T1 [get_ports {pcie_7x_mgt_rxn[1]}]
set_property PACKAGE_PIN T2 [get_ports {pcie_7x_mgt_rxp[1]}]
set_property PACKAGE_PIN U4 [get_ports {pcie_7x_mgt_txn[1]}]
set_property PACKAGE_PIN U5 [get_ports {pcie_7x_mgt_txp[1]}]

set_property PACKAGE_PIN V1 [get_ports {pcie_7x_mgt_rxn[2]}]
set_property PACKAGE_PIN V2 [get_ports {pcie_7x_mgt_rxp[2]}]
set_property PACKAGE_PIN W4 [get_ports {pcie_7x_mgt_txn[2]}]
set_property PACKAGE_PIN W5 [get_ports {pcie_7x_mgt_txp[2]}]


set_property PACKAGE_PIN Y1 [get_ports {pcie_7x_mgt_rxn[3]}]
set_property PACKAGE_PIN Y2 [get_ports {pcie_7x_mgt_rxp[3]}]
set_property PACKAGE_PIN AA4 [get_ports {pcie_7x_mgt_txn[3]}]
set_property PACKAGE_PIN AA5 [get_ports {pcie_7x_mgt_txp[3]}]


set_property PACKAGE_PIN AB1 [get_ports {pcie_7x_mgt_rxn[4]}]
set_property PACKAGE_PIN AB2 [get_ports {pcie_7x_mgt_rxp[4]}]
set_property PACKAGE_PIN AC4 [get_ports {pcie_7x_mgt_txn[4]}]
set_property PACKAGE_PIN AC5 [get_ports {pcie_7x_mgt_txp[4]}]

set_property PACKAGE_PIN AD1 [get_ports {pcie_7x_mgt_rxn[5]}]
set_property PACKAGE_PIN AD2 [get_ports {pcie_7x_mgt_rxp[5]}]
set_property PACKAGE_PIN AD6 [get_ports {pcie_7x_mgt_txn[5]}]
set_property PACKAGE_PIN AD7 [get_ports {pcie_7x_mgt_txp[5]}]

set_property PACKAGE_PIN AE3 [get_ports {pcie_7x_mgt_rxn[6]}]
set_property PACKAGE_PIN AE4 [get_ports {pcie_7x_mgt_rxp[6]}]
set_property PACKAGE_PIN AE8 [get_ports {pcie_7x_mgt_txn[6]}]
set_property PACKAGE_PIN AE9 [get_ports {pcie_7x_mgt_txp[6]}]


set_property PACKAGE_PIN AF1 [get_ports {pcie_7x_mgt_rxn[7]}]
set_property PACKAGE_PIN AF2 [get_ports {pcie_7x_mgt_rxp[7]}]
set_property PACKAGE_PIN AF6 [get_ports {pcie_7x_mgt_txn[7]}]
set_property PACKAGE_PIN AF7 [get_ports {pcie_7x_mgt_txp[7]}]


set_property -dict {LOC AB21 IOSTANDARD LVCMOS18} [get_ports sys_clk]
set_property -dict {LOC H7  } [get_ports aurora_ref_clk_p] 
set_property -dict {LOC H6  } [get_ports aurora_ref_clk_n] 

set_property -dict {LOC D2  } [get_ports {aurora_gty_rx_rxp[0]}] 
set_property -dict {LOC D1  } [get_ports {aurora_gty_rx_rxn[0]}] 
set_property -dict {LOC F7  } [get_ports {aurora_gty_tx_txp[0]}] 
set_property -dict {LOC F6  } [get_ports {aurora_gty_tx_txn[0]}] 
set_property -dict {LOC C4  } [get_ports {aurora_gty_rx_rxp[1]}] 
set_property -dict {LOC C3  } [get_ports {aurora_gty_rx_rxn[1]}] 
set_property -dict {LOC E5  } [get_ports {aurora_gty_tx_txp[1]}] 
set_property -dict {LOC E4  } [get_ports {aurora_gty_tx_txn[1]}] 
set_property -dict {LOC B2  } [get_ports {aurora_gty_rx_rxp[2]}] 
set_property -dict {LOC B1  } [get_ports {aurora_gty_rx_rxn[2]}] 
set_property -dict {LOC D7  } [get_ports {aurora_gty_tx_txp[2]}] 
set_property -dict {LOC D6  } [get_ports {aurora_gty_tx_txn[2]}] 
set_property -dict {LOC A4  } [get_ports {aurora_gty_rx_rxp[3]}] 
set_property -dict {LOC A3  } [get_ports {aurora_gty_rx_rxn[3]}] 
set_property -dict {LOC B7  } [get_ports {aurora_gty_tx_txp[3]}] 
set_property -dict {LOC B6  } [get_ports {aurora_gty_tx_txn[3]}] 
set_property -dict {LOC G10   IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp0_modsell]
set_property -dict {LOC G9    IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp0_resetl]
set_property -dict {LOC F10   IOSTANDARD LVCMOS33 PULLUP true} [get_ports qsfp0_modprsl]
set_property -dict {LOC E11   IOSTANDARD LVCMOS33 PULLUP true} [get_ports qsfp0_intl]
set_property -dict {LOC F9    IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 8} [get_ports qsfp0_lpmode]
set_property -dict {LOC D11   IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 12 PULLUP true} [get_ports qsfp0_i2c_sda]
set_property -dict {LOC E10   IOSTANDARD LVCMOS33 SLEW SLOW DRIVE 12 PULLUP true} [get_ports qsfp0_i2c_scl]