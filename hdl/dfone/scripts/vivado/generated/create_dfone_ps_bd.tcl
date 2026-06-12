
################################################################
# This is a generated script based on design: dfone_ps_bd
#
# Though there are limitations about the generated script,
# the main purpose of this utility is to make learning
# IP Integrator Tcl commands easier.
################################################################

namespace eval _tcl {
proc get_script_folder {} {
   set script_path [file normalize [info script]]
   set script_folder [file dirname $script_path]
   return $script_folder
}
}
variable script_folder
set script_folder [_tcl::get_script_folder]

################################################################
# Check if script is running in correct Vivado version.
################################################################
set scripts_vivado_version 2022.2
set current_vivado_version [version -short]

if { [string first $scripts_vivado_version $current_vivado_version] == -1 } {
   puts ""
   catch {common::send_gid_msg -ssname BD::TCL -id 2041 -severity "ERROR" "This script was generated using Vivado <$scripts_vivado_version> and is being run in <$current_vivado_version> of Vivado. Please run the script in Vivado <$scripts_vivado_version> then open the design in Vivado <$current_vivado_version>. Upgrade the design by running \"Tools => Report => Report IP Status...\", then run write_bd_tcl to create an updated script."}

   return 1
}

################################################################
# START
################################################################

# To test this script, run the following commands from Vivado Tcl console:
# source dfone_ps_bd_script.tcl

# If there is no project opened, this script will create a
# project, but make sure you do not have an existing project
# <./myproj/project_1.xpr> in the current working folder.

set list_projs [get_projects -quiet]
if { $list_projs eq "" } {
   create_project project_1 myproj -part xczu5ev-sfvc784-2-i
}


# CHANGE DESIGN NAME HERE
variable design_name
set design_name dfone_ps_bd

# If you do not already have an existing IP Integrator design open,
# you can create a design using the following command:
#    create_bd_design $design_name

# Creating design if needed
set errMsg ""
set nRet 0

set cur_design [current_bd_design -quiet]
set list_cells [get_bd_cells -quiet]

if { ${design_name} eq "" } {
   # USE CASES:
   #    1) Design_name not set

   set errMsg "Please set the variable <design_name> to a non-empty value."
   set nRet 1

} elseif { ${cur_design} ne "" && ${list_cells} eq "" } {
   # USE CASES:
   #    2): Current design opened AND is empty AND names same.
   #    3): Current design opened AND is empty AND names diff; design_name NOT in project.
   #    4): Current design opened AND is empty AND names diff; design_name exists in project.

   if { $cur_design ne $design_name } {
      common::send_gid_msg -ssname BD::TCL -id 2001 -severity "INFO" "Changing value of <design_name> from <$design_name> to <$cur_design> since current design is empty."
      set design_name [get_property NAME $cur_design]
   }
   common::send_gid_msg -ssname BD::TCL -id 2002 -severity "INFO" "Constructing design in IPI design <$cur_design>..."

} elseif { ${cur_design} ne "" && $list_cells ne "" && $cur_design eq $design_name } {
   # USE CASES:
   #    5) Current design opened AND has components AND same names.

   set errMsg "Design <$design_name> already exists in your project, please set the variable <design_name> to another value."
   set nRet 1
} elseif { [get_files -quiet ${design_name}.bd] ne "" } {
   # USE CASES: 
   #    6) Current opened design, has components, but diff names, design_name exists in project.
   #    7) No opened design, design_name exists in project.

   set errMsg "Design <$design_name> already exists in your project, please set the variable <design_name> to another value."
   set nRet 2

} else {
   # USE CASES:
   #    8) No opened design, design_name not in project.
   #    9) Current opened design, has components, but diff names, design_name not in project.

   common::send_gid_msg -ssname BD::TCL -id 2003 -severity "INFO" "Currently there is no design <$design_name> in project, so creating one..."

   create_bd_design $design_name

   common::send_gid_msg -ssname BD::TCL -id 2004 -severity "INFO" "Making design <$design_name> as current_bd_design."
   current_bd_design $design_name

}

common::send_gid_msg -ssname BD::TCL -id 2005 -severity "INFO" "Currently the variable <design_name> is equal to \"$design_name\"."

if { $nRet != 0 } {
   catch {common::send_gid_msg -ssname BD::TCL -id 2006 -severity "ERROR" $errMsg}
   return $nRet
}

set bCheckIPsPassed 1
##################################################################
# CHECK IPs
##################################################################
set bCheckIPs 1
if { $bCheckIPs == 1 } {
   set list_check_ips "\ 
analog.com:user:axi_ad9361:1.0\
xilinx.com:ip:axi_dma:7.1\
xilinx.com:ip:smartconnect:1.0\
xilinx.com:ip:zynq_ultra_ps_e:3.4\
xilinx.com:ip:proc_sys_reset:5.0\
xilinx.com:ip:xlconcat:2.1\
xilinx.com:ip:xlconstant:1.1\
"

   set list_ips_missing ""
   common::send_gid_msg -ssname BD::TCL -id 2011 -severity "INFO" "Checking if the following IPs exist in the project's IP catalog: $list_check_ips ."

   foreach ip_vlnv $list_check_ips {
      set ip_obj [get_ipdefs -all $ip_vlnv]
      if { $ip_obj eq "" } {
         lappend list_ips_missing $ip_vlnv
      }
   }

   if { $list_ips_missing ne "" } {
      catch {common::send_gid_msg -ssname BD::TCL -id 2012 -severity "ERROR" "The following IPs are not found in the IP Catalog:\n  $list_ips_missing\n\nResolution: Please add the repository containing the IP(s) to the project." }
      set bCheckIPsPassed 0
   }

}

if { $bCheckIPsPassed != 1 } {
  common::send_gid_msg -ssname BD::TCL -id 2023 -severity "WARNING" "Will not continue with creation of design due to the error(s) above."
  return 3
}

##################################################################
# DESIGN PROCs
##################################################################



# Procedure to create entire design; Provide argument to make
# procedure reusable. If parentCell is "", will use root.
proc create_root_design { parentCell } {

  variable script_folder
  variable design_name

  if { $parentCell eq "" } {
     set parentCell [get_bd_cells /]
  }

  # Get object for parentCell
  set parentObj [get_bd_cells $parentCell]
  if { $parentObj == "" } {
     catch {common::send_gid_msg -ssname BD::TCL -id 2090 -severity "ERROR" "Unable to find parent cell <$parentCell>!"}
     return
  }

  # Make sure parentObj is hier blk
  set parentType [get_property TYPE $parentObj]
  if { $parentType ne "hier" } {
     catch {common::send_gid_msg -ssname BD::TCL -id 2091 -severity "ERROR" "Parent <$parentObj> has TYPE = <$parentType>. Expected to be <hier>."}
     return
  }

  # Save current instance; Restore later
  set oldCurInst [current_bd_instance .]

  # Set parent object as current
  current_bd_instance $parentObj


  # Create interface ports
  set gps_uart [ create_bd_intf_port -mode Master -vlnv xilinx.com:interface:uart_rtl:1.0 gps_uart ]

  set m_sdr_ctrl [ create_bd_intf_port -mode Master -vlnv xilinx.com:interface:aximm_rtl:1.0 m_sdr_ctrl ]
  set_property -dict [ list \
   CONFIG.ADDR_WIDTH {40} \
   CONFIG.DATA_WIDTH {32} \
   CONFIG.FREQ_HZ {99999992} \
   CONFIG.PROTOCOL {AXI4LITE} \
   ] $m_sdr_ctrl

  set multi_chan_rx [ create_bd_intf_port -mode Slave -vlnv xilinx.com:interface:axis_rtl:1.0 multi_chan_rx ]
  set_property -dict [ list \
   CONFIG.HAS_TKEEP {1} \
   CONFIG.HAS_TLAST {1} \
   CONFIG.HAS_TREADY {1} \
   CONFIG.HAS_TSTRB {0} \
   CONFIG.LAYERED_METADATA {undef} \
   CONFIG.TDATA_NUM_BYTES {32} \
   CONFIG.TDEST_WIDTH {0} \
   CONFIG.TID_WIDTH {0} \
   CONFIG.TUSER_WIDTH {0} \
   ] $multi_chan_rx

  set s_axi [ create_bd_intf_port -mode Slave -vlnv xilinx.com:interface:aximm_rtl:1.0 s_axi ]
  set_property -dict [ list \
   CONFIG.ADDR_WIDTH {49} \
   CONFIG.ARUSER_WIDTH {1} \
   CONFIG.AWUSER_WIDTH {1} \
   CONFIG.BUSER_WIDTH {0} \
   CONFIG.DATA_WIDTH {128} \
   CONFIG.HAS_BRESP {1} \
   CONFIG.HAS_BURST {1} \
   CONFIG.HAS_CACHE {1} \
   CONFIG.HAS_LOCK {1} \
   CONFIG.HAS_PROT {1} \
   CONFIG.HAS_QOS {1} \
   CONFIG.HAS_REGION {0} \
   CONFIG.HAS_RRESP {1} \
   CONFIG.HAS_WSTRB {1} \
   CONFIG.ID_WIDTH {6} \
   CONFIG.MAX_BURST_LENGTH {64} \
   CONFIG.NUM_READ_OUTSTANDING {16} \
   CONFIG.NUM_READ_THREADS {1} \
   CONFIG.NUM_WRITE_OUTSTANDING {16} \
   CONFIG.NUM_WRITE_THREADS {1} \
   CONFIG.PROTOCOL {AXI4} \
   CONFIG.READ_WRITE_MODE {READ_WRITE} \
   CONFIG.RUSER_BITS_PER_BYTE {0} \
   CONFIG.RUSER_WIDTH {0} \
   CONFIG.SUPPORTS_NARROW_BURST {0} \
   CONFIG.WUSER_BITS_PER_BYTE {0} \
   CONFIG.WUSER_WIDTH {0} \
   ] $s_axi

  set signle_chan_rx [ create_bd_intf_port -mode Slave -vlnv xilinx.com:interface:axis_rtl:1.0 signle_chan_rx ]
  set_property -dict [ list \
   CONFIG.HAS_TKEEP {1} \
   CONFIG.HAS_TLAST {1} \
   CONFIG.HAS_TREADY {1} \
   CONFIG.HAS_TSTRB {0} \
   CONFIG.LAYERED_METADATA {undef} \
   CONFIG.TDATA_NUM_BYTES {16} \
   CONFIG.TDEST_WIDTH {0} \
   CONFIG.TID_WIDTH {0} \
   CONFIG.TUSER_WIDTH {0} \
   ] $signle_chan_rx


  # Create ports
  set axil_clk [ create_bd_port -dir O -type clk axil_clk ]
  set_property -dict [ list \
   CONFIG.FREQ_HZ {99999992} \
 ] $axil_clk
  set axil_rst_n [ create_bd_port -dir O -from 0 -to 0 -type rst axil_rst_n ]
  set bus_clk [ create_bd_port -dir O -type clk bus_clk ]
  set_property -dict [ list \
   CONFIG.ASSOCIATED_BUSIF {signle_chan_rx:multi_chan_rx:s_axi} \
 ] $bus_clk
  set ch0_ad9361_clk [ create_bd_port -dir O -type clk ch0_ad9361_clk ]
  set ch0_ad9361_rst [ create_bd_port -dir O -type rst ch0_ad9361_rst ]
  set ch0_adc_data_i0 [ create_bd_port -dir O -from 15 -to 0 ch0_adc_data_i0 ]
  set ch0_adc_data_i1 [ create_bd_port -dir O -from 15 -to 0 ch0_adc_data_i1 ]
  set ch0_adc_data_q0 [ create_bd_port -dir O -from 15 -to 0 ch0_adc_data_q0 ]
  set ch0_adc_data_q1 [ create_bd_port -dir O -from 15 -to 0 ch0_adc_data_q1 ]
  set ch0_adc_valid [ create_bd_port -dir O ch0_adc_valid ]
  set ch0_rx_clk_in_n [ create_bd_port -dir I ch0_rx_clk_in_n ]
  set ch0_rx_clk_in_p [ create_bd_port -dir I ch0_rx_clk_in_p ]
  set ch0_rx_data_in_n [ create_bd_port -dir I -from 5 -to 0 ch0_rx_data_in_n ]
  set ch0_rx_data_in_p [ create_bd_port -dir I -from 5 -to 0 ch0_rx_data_in_p ]
  set ch0_rx_frame_in_n [ create_bd_port -dir I ch0_rx_frame_in_n ]
  set ch0_rx_frame_in_p [ create_bd_port -dir I ch0_rx_frame_in_p ]
  set ch1_ad9361_clk [ create_bd_port -dir O -type clk ch1_ad9361_clk ]
  set ch1_adc_data_i0 [ create_bd_port -dir O -from 15 -to 0 ch1_adc_data_i0 ]
  set ch1_adc_data_i1 [ create_bd_port -dir O -from 15 -to 0 ch1_adc_data_i1 ]
  set ch1_adc_data_q0 [ create_bd_port -dir O -from 15 -to 0 ch1_adc_data_q0 ]
  set ch1_adc_data_q1 [ create_bd_port -dir O -from 15 -to 0 ch1_adc_data_q1 ]
  set ch1_adc_valid [ create_bd_port -dir O ch1_adc_valid ]
  set ch1_rx_clk_in_n [ create_bd_port -dir I ch1_rx_clk_in_n ]
  set ch1_rx_clk_in_p [ create_bd_port -dir I ch1_rx_clk_in_p ]
  set ch1_rx_data_in_n [ create_bd_port -dir I -from 5 -to 0 ch1_rx_data_in_n ]
  set ch1_rx_data_in_p [ create_bd_port -dir I -from 5 -to 0 ch1_rx_data_in_p ]
  set ch1_rx_frame_in_n [ create_bd_port -dir I ch1_rx_frame_in_n ]
  set ch1_rx_frame_in_p [ create_bd_port -dir I ch1_rx_frame_in_p ]
  set ch2_ad9361_clk [ create_bd_port -dir O -type clk ch2_ad9361_clk ]
  set ch2_adc_data_i0 [ create_bd_port -dir O -from 15 -to 0 ch2_adc_data_i0 ]
  set ch2_adc_data_i1 [ create_bd_port -dir O -from 15 -to 0 ch2_adc_data_i1 ]
  set ch2_adc_data_q0 [ create_bd_port -dir O -from 15 -to 0 ch2_adc_data_q0 ]
  set ch2_adc_data_q1 [ create_bd_port -dir O -from 15 -to 0 ch2_adc_data_q1 ]
  set ch2_adc_valid [ create_bd_port -dir O ch2_adc_valid ]
  set ch2_dac_data_i0 [ create_bd_port -dir I -from 15 -to 0 ch2_dac_data_i0 ]
  set ch2_dac_data_i1 [ create_bd_port -dir I -from 15 -to 0 ch2_dac_data_i1 ]
  set ch2_dac_data_q0 [ create_bd_port -dir I -from 15 -to 0 ch2_dac_data_q0 ]
  set ch2_dac_data_q1 [ create_bd_port -dir I -from 15 -to 0 ch2_dac_data_q1 ]
  set ch2_dac_valid [ create_bd_port -dir O ch2_dac_valid ]
  set ch2_rx_clk_in_n [ create_bd_port -dir I ch2_rx_clk_in_n ]
  set ch2_rx_clk_in_p [ create_bd_port -dir I ch2_rx_clk_in_p ]
  set ch2_rx_data_in_n [ create_bd_port -dir I -from 5 -to 0 ch2_rx_data_in_n ]
  set ch2_rx_data_in_p [ create_bd_port -dir I -from 5 -to 0 ch2_rx_data_in_p ]
  set ch2_rx_frame_in_n [ create_bd_port -dir I ch2_rx_frame_in_n ]
  set ch2_rx_frame_in_p [ create_bd_port -dir I ch2_rx_frame_in_p ]
  set ch2_tx_clk_out_n [ create_bd_port -dir O ch2_tx_clk_out_n ]
  set ch2_tx_clk_out_p [ create_bd_port -dir O ch2_tx_clk_out_p ]
  set ch2_tx_data_out_n [ create_bd_port -dir O -from 5 -to 0 ch2_tx_data_out_n ]
  set ch2_tx_data_out_p [ create_bd_port -dir O -from 5 -to 0 ch2_tx_data_out_p ]
  set ch2_tx_frame_out_n [ create_bd_port -dir O ch2_tx_frame_out_n ]
  set ch2_tx_frame_out_p [ create_bd_port -dir O ch2_tx_frame_out_p ]
  set ch3_ad9361_clk [ create_bd_port -dir O -type clk ch3_ad9361_clk ]
  set ch3_adc_data_i0 [ create_bd_port -dir O -from 15 -to 0 ch3_adc_data_i0 ]
  set ch3_adc_data_i1 [ create_bd_port -dir O -from 15 -to 0 ch3_adc_data_i1 ]
  set ch3_adc_data_q0 [ create_bd_port -dir O -from 15 -to 0 ch3_adc_data_q0 ]
  set ch3_adc_data_q1 [ create_bd_port -dir O -from 15 -to 0 ch3_adc_data_q1 ]
  set ch3_adc_valid [ create_bd_port -dir O ch3_adc_valid ]
  set ch3_rx_clk_in_n [ create_bd_port -dir I ch3_rx_clk_in_n ]
  set ch3_rx_clk_in_p [ create_bd_port -dir I ch3_rx_clk_in_p ]
  set ch3_rx_data_in_n [ create_bd_port -dir I -from 5 -to 0 ch3_rx_data_in_n ]
  set ch3_rx_data_in_p [ create_bd_port -dir I -from 5 -to 0 ch3_rx_data_in_p ]
  set ch3_rx_frame_in_n [ create_bd_port -dir I ch3_rx_frame_in_n ]
  set ch3_rx_frame_in_p [ create_bd_port -dir I ch3_rx_frame_in_p ]
  set dma1_s2mm_rst_n [ create_bd_port -dir O -type rst dma1_s2mm_rst_n ]
  set gpio_i [ create_bd_port -dir I -from 94 -to 0 gpio_i ]
  set gpio_o [ create_bd_port -dir O -from 94 -to 0 gpio_o ]
  set gpio_t [ create_bd_port -dir O -from 94 -to 0 gpio_t ]
  set s2mm_rst_n [ create_bd_port -dir O -type rst s2mm_rst_n ]
  set spi_csn_0 [ create_bd_port -dir O spi_csn_0 ]
  set spi_csn_1 [ create_bd_port -dir O spi_csn_1 ]
  set spi_csn_2 [ create_bd_port -dir O spi_csn_2 ]
  set spi_miso [ create_bd_port -dir I spi_miso ]
  set spi_mosi [ create_bd_port -dir O spi_mosi ]
  set spi_sclk [ create_bd_port -dir O spi_sclk ]

  # Create instance: axi_ad9361_0, and set properties
  set axi_ad9361_0 [ create_bd_cell -type ip -vlnv analog.com:user:axi_ad9361:1.0 axi_ad9361_0 ]
  set_property -dict [list \
    CONFIG.ADC_INIT_DELAY {11} \
    CONFIG.DELAY_REFCLK_FREQUENCY {300} \
    CONFIG.ID {0} \
    CONFIG.IODELAY_CTRL {1} \
    CONFIG.IO_DELAY_GROUP {dev0_if_delay_group} \
    CONFIG.USE_SSI_CLK {1} \
  ] $axi_ad9361_0


  # Create instance: axi_ad9361_1, and set properties
  set axi_ad9361_1 [ create_bd_cell -type ip -vlnv analog.com:user:axi_ad9361:1.0 axi_ad9361_1 ]
  set_property -dict [list \
    CONFIG.ADC_INIT_DELAY {11} \
    CONFIG.DELAY_REFCLK_FREQUENCY {300} \
    CONFIG.ID {1} \
    CONFIG.IODELAY_CTRL {0} \
    CONFIG.IO_DELAY_GROUP {dev0_if_delay_group} \
    CONFIG.USE_SSI_CLK {1} \
  ] $axi_ad9361_1


  # Create instance: axi_ad9361_2, and set properties
  set axi_ad9361_2 [ create_bd_cell -type ip -vlnv analog.com:user:axi_ad9361:1.0 axi_ad9361_2 ]
  set_property -dict [list \
    CONFIG.ADC_INIT_DELAY {11} \
    CONFIG.DELAY_REFCLK_FREQUENCY {300} \
    CONFIG.ID {2} \
    CONFIG.IODELAY_CTRL {1} \
    CONFIG.IO_DELAY_GROUP {dev1_if_delay_group} \
    CONFIG.USE_SSI_CLK {1} \
  ] $axi_ad9361_2


  # Create instance: axi_ad9361_3, and set properties
  set axi_ad9361_3 [ create_bd_cell -type ip -vlnv analog.com:user:axi_ad9361:1.0 axi_ad9361_3 ]
  set_property -dict [list \
    CONFIG.ADC_INIT_DELAY {11} \
    CONFIG.DELAY_REFCLK_FREQUENCY {300} \
    CONFIG.ID {3} \
    CONFIG.IODELAY_CTRL {0} \
    CONFIG.IO_DELAY_GROUP {dev1_if_delay_group} \
    CONFIG.USE_SSI_CLK {1} \
  ] $axi_ad9361_3


  # Create instance: axi_dma_0, and set properties
  set axi_dma_0 [ create_bd_cell -type ip -vlnv xilinx.com:ip:axi_dma:7.1 axi_dma_0 ]
  set_property -dict [list \
    CONFIG.c_include_s2mm_dre {1} \
    CONFIG.c_include_sg {0} \
    CONFIG.c_m_axi_s2mm_data_width {256} \
    CONFIG.c_s2mm_burst_size {128} \
    CONFIG.c_s_axis_s2mm_tdata_width {256} \
    CONFIG.c_sg_length_width {26} \
  ] $axi_dma_0


  # Create instance: axi_dma_1, and set properties
  set axi_dma_1 [ create_bd_cell -type ip -vlnv xilinx.com:ip:axi_dma:7.1 axi_dma_1 ]
  set_property -dict [list \
    CONFIG.c_include_mm2s_dre {1} \
    CONFIG.c_include_s2mm_dre {1} \
    CONFIG.c_include_sg {0} \
    CONFIG.c_mm2s_burst_size {256} \
    CONFIG.c_s2mm_burst_size {256} \
    CONFIG.c_sg_length_width {26} \
  ] $axi_dma_1


  # Create instance: axi_smc, and set properties
  set axi_smc [ create_bd_cell -type ip -vlnv xilinx.com:ip:smartconnect:1.0 axi_smc ]
  set_property CONFIG.NUM_SI {4} $axi_smc


  # Create instance: ps, and set properties
  set ps [ create_bd_cell -type ip -vlnv xilinx.com:ip:zynq_ultra_ps_e:3.4 ps ]
  set_property -dict [list \
    CONFIG.PSU_BANK_0_IO_STANDARD {LVCMOS18} \
    CONFIG.PSU_BANK_1_IO_STANDARD {LVCMOS18} \
    CONFIG.PSU_BANK_2_IO_STANDARD {LVCMOS18} \
    CONFIG.PSU_DDR_RAM_HIGHADDR {0x7FFFFFFF} \
    CONFIG.PSU_DDR_RAM_HIGHADDR_OFFSET {0x00000002} \
    CONFIG.PSU_DDR_RAM_LOWADDR_OFFSET {0x80000000} \
    CONFIG.PSU_MIO_10_POLARITY {Default} \
    CONFIG.PSU_MIO_11_POLARITY {Default} \
    CONFIG.PSU_MIO_12_POLARITY {Default} \
    CONFIG.PSU_MIO_38_POLARITY {Default} \
    CONFIG.PSU_MIO_39_POLARITY {Default} \
    CONFIG.PSU_MIO_43_POLARITY {Default} \
    CONFIG.PSU_MIO_44_POLARITY {Default} \
    CONFIG.PSU_MIO_64_POLARITY {Default} \
    CONFIG.PSU_MIO_65_POLARITY {Default} \
    CONFIG.PSU_MIO_66_POLARITY {Default} \
    CONFIG.PSU_MIO_67_POLARITY {Default} \
    CONFIG.PSU_MIO_68_POLARITY {Default} \
    CONFIG.PSU_MIO_69_POLARITY {Default} \
    CONFIG.PSU_MIO_6_POLARITY {Default} \
    CONFIG.PSU_MIO_70_POLARITY {Default} \
    CONFIG.PSU_MIO_71_POLARITY {Default} \
    CONFIG.PSU_MIO_72_POLARITY {Default} \
    CONFIG.PSU_MIO_73_POLARITY {Default} \
    CONFIG.PSU_MIO_74_POLARITY {Default} \
    CONFIG.PSU_MIO_75_POLARITY {Default} \
    CONFIG.PSU_MIO_7_POLARITY {Default} \
    CONFIG.PSU_MIO_8_POLARITY {Default} \
    CONFIG.PSU_MIO_9_POLARITY {Default} \
    CONFIG.PSU_MIO_TREE_PERIPHERALS {Quad SPI Flash#Quad SPI Flash#Quad SPI Flash#Quad SPI Flash#Quad SPI Flash#Quad SPI Flash#GPIO0 MIO#GPIO0 MIO#GPIO0 MIO#GPIO0 MIO#GPIO0 MIO#GPIO0 MIO#GPIO0 MIO#SD 0#SD\
0#SD 0#SD 0#SD 0#SD 0#SD 0#SD 0#SD 0#SD 0#SD 0#I2C 1#I2C 1#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#Gem 0#GPIO1 MIO#GPIO1 MIO#UART 1#UART 1#USB0 Reset#GPIO1 MIO#GPIO1 MIO#SD 1#SD\
1#SD 1#SD 1#SD 1#SD 1#SD 1#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#USB 0#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2 MIO#GPIO2\
MIO#GPIO2 MIO#MDIO 0#MDIO 0} \
    CONFIG.PSU_MIO_TREE_SIGNALS {sclk_out#miso_mo1#mo2#mo3#mosi_mi0#n_ss_out#gpio0[6]#gpio0[7]#gpio0[8]#gpio0[9]#gpio0[10]#gpio0[11]#gpio0[12]#sdio0_data_out[0]#sdio0_data_out[1]#sdio0_data_out[2]#sdio0_data_out[3]#sdio0_data_out[4]#sdio0_data_out[5]#sdio0_data_out[6]#sdio0_data_out[7]#sdio0_cmd_out#sdio0_clk_out#sdio0_bus_pow#scl_out#sda_out#rgmii_tx_clk#rgmii_txd[0]#rgmii_txd[1]#rgmii_txd[2]#rgmii_txd[3]#rgmii_tx_ctl#rgmii_rx_clk#rgmii_rxd[0]#rgmii_rxd[1]#rgmii_rxd[2]#rgmii_rxd[3]#rgmii_rx_ctl#gpio1[38]#gpio1[39]#txd#rxd#reset#gpio1[43]#gpio1[44]#sdio1_cd_n#sdio1_data_out[0]#sdio1_data_out[1]#sdio1_data_out[2]#sdio1_data_out[3]#sdio1_cmd_out#sdio1_clk_out#ulpi_clk_in#ulpi_dir#ulpi_tx_data[2]#ulpi_nxt#ulpi_tx_data[0]#ulpi_tx_data[1]#ulpi_stp#ulpi_tx_data[3]#ulpi_tx_data[4]#ulpi_tx_data[5]#ulpi_tx_data[6]#ulpi_tx_data[7]#gpio2[64]#gpio2[65]#gpio2[66]#gpio2[67]#gpio2[68]#gpio2[69]#gpio2[70]#gpio2[71]#gpio2[72]#gpio2[73]#gpio2[74]#gpio2[75]#gem0_mdc#gem0_mdio_out}\
\
    CONFIG.PSU_SD0_INTERNAL_BUS_WIDTH {8} \
    CONFIG.PSU_SD1_INTERNAL_BUS_WIDTH {4} \
    CONFIG.PSU_USB3__DUAL_CLOCK_ENABLE {1} \
    CONFIG.PSU__ACT_DDR_FREQ_MHZ {1200.000000} \
    CONFIG.PSU__AFI0_COHERENCY {0} \
    CONFIG.PSU__CRF_APB__ACPU_CTRL__ACT_FREQMHZ {1316.666626} \
    CONFIG.PSU__CRF_APB__DBG_FPD_CTRL__ACT_FREQMHZ {250.000000} \
    CONFIG.PSU__CRF_APB__DBG_TSTMP_CTRL__ACT_FREQMHZ {250.000000} \
    CONFIG.PSU__CRF_APB__DDR_CTRL__ACT_FREQMHZ {600.000000} \
    CONFIG.PSU__CRF_APB__DDR_CTRL__FREQMHZ {1200} \
    CONFIG.PSU__CRF_APB__DDR_CTRL__SRCSEL {DPLL} \
    CONFIG.PSU__CRF_APB__DPDMA_REF_CTRL__ACT_FREQMHZ {600.000000} \
    CONFIG.PSU__CRF_APB__GDMA_REF_CTRL__ACT_FREQMHZ {600.000000} \
    CONFIG.PSU__CRF_APB__GPU_REF_CTRL__ACT_FREQMHZ {600.000000} \
    CONFIG.PSU__CRF_APB__TOPSW_LSBUS_CTRL__ACT_FREQMHZ {100.000000} \
    CONFIG.PSU__CRF_APB__TOPSW_MAIN_CTRL__ACT_FREQMHZ {525.000000} \
    CONFIG.PSU__CRL_APB__ADMA_REF_CTRL__ACT_FREQMHZ {499.999969} \
    CONFIG.PSU__CRL_APB__AMS_REF_CTRL__ACT_FREQMHZ {50.000000} \
    CONFIG.PSU__CRL_APB__CPU_R5_CTRL__ACT_FREQMHZ {499.999969} \
    CONFIG.PSU__CRL_APB__DBG_LPD_CTRL__ACT_FREQMHZ {250.000000} \
    CONFIG.PSU__CRL_APB__DLL_REF_CTRL__ACT_FREQMHZ {1500.000000} \
    CONFIG.PSU__CRL_APB__GEM0_REF_CTRL__ACT_FREQMHZ {125.000000} \
    CONFIG.PSU__CRL_APB__GEM_TSU_REF_CTRL__ACT_FREQMHZ {250.000000} \
    CONFIG.PSU__CRL_APB__GEM_TSU_REF_CTRL__SRCSEL {IOPLL} \
    CONFIG.PSU__CRL_APB__I2C1_REF_CTRL__ACT_FREQMHZ {100.000000} \
    CONFIG.PSU__CRL_APB__IOU_SWITCH_CTRL__ACT_FREQMHZ {249.999985} \
    CONFIG.PSU__CRL_APB__LPD_LSBUS_CTRL__ACT_FREQMHZ {100.000000} \
    CONFIG.PSU__CRL_APB__LPD_SWITCH_CTRL__ACT_FREQMHZ {499.999969} \
    CONFIG.PSU__CRL_APB__PCAP_CTRL__ACT_FREQMHZ {187.500000} \
    CONFIG.PSU__CRL_APB__PL0_REF_CTRL__ACT_FREQMHZ {99.999992} \
    CONFIG.PSU__CRL_APB__PL0_REF_CTRL__FREQMHZ {100} \
    CONFIG.PSU__CRL_APB__PL1_REF_CTRL__ACT_FREQMHZ {125.000000} \
    CONFIG.PSU__CRL_APB__PL1_REF_CTRL__FREQMHZ {125} \
    CONFIG.PSU__CRL_APB__PL1_REF_CTRL__SRCSEL {IOPLL} \
    CONFIG.PSU__CRL_APB__PL2_REF_CTRL__ACT_FREQMHZ {300.000000} \
    CONFIG.PSU__CRL_APB__PL2_REF_CTRL__FREQMHZ {300} \
    CONFIG.PSU__CRL_APB__PL2_REF_CTRL__SRCSEL {IOPLL} \
    CONFIG.PSU__CRL_APB__QSPI_REF_CTRL__ACT_FREQMHZ {300.000000} \
    CONFIG.PSU__CRL_APB__SDIO0_REF_CTRL__ACT_FREQMHZ {199.999985} \
    CONFIG.PSU__CRL_APB__SDIO1_REF_CTRL__ACT_FREQMHZ {199.999985} \
    CONFIG.PSU__CRL_APB__SPI0_REF_CTRL__ACT_FREQMHZ {199.999985} \
    CONFIG.PSU__CRL_APB__TIMESTAMP_REF_CTRL__ACT_FREQMHZ {33.333332} \
    CONFIG.PSU__CRL_APB__UART0_REF_CTRL__ACT_FREQMHZ {100.000000} \
    CONFIG.PSU__CRL_APB__UART1_REF_CTRL__ACT_FREQMHZ {100.000000} \
    CONFIG.PSU__CRL_APB__USB0_BUS_REF_CTRL__ACT_FREQMHZ {250.000000} \
    CONFIG.PSU__CRL_APB__USB3_DUAL_REF_CTRL__ACT_FREQMHZ {20.000000} \
    CONFIG.PSU__DDRC__BG_ADDR_COUNT {1} \
    CONFIG.PSU__DDRC__BRC_MAPPING {ROW_BANK_COL} \
    CONFIG.PSU__DDRC__BUS_WIDTH {32 Bit} \
    CONFIG.PSU__DDRC__CL {15} \
    CONFIG.PSU__DDRC__CLOCK_STOP_EN {0} \
    CONFIG.PSU__DDRC__COMPONENTS {Components} \
    CONFIG.PSU__DDRC__CWL {12} \
    CONFIG.PSU__DDRC__DDR4_ADDR_MAPPING {0} \
    CONFIG.PSU__DDRC__DDR4_CAL_MODE_ENABLE {0} \
    CONFIG.PSU__DDRC__DDR4_CRC_CONTROL {0} \
    CONFIG.PSU__DDRC__DDR4_T_REF_MODE {0} \
    CONFIG.PSU__DDRC__DDR4_T_REF_RANGE {Normal (0-85)} \
    CONFIG.PSU__DDRC__DEVICE_CAPACITY {8192 MBits} \
    CONFIG.PSU__DDRC__DM_DBI {DM_NO_DBI} \
    CONFIG.PSU__DDRC__DRAM_WIDTH {16 Bits} \
    CONFIG.PSU__DDRC__ECC {Disabled} \
    CONFIG.PSU__DDRC__ENABLE {1} \
    CONFIG.PSU__DDRC__FGRM {1X} \
    CONFIG.PSU__DDRC__LP_ASR {manual normal} \
    CONFIG.PSU__DDRC__MEMORY_TYPE {DDR 4} \
    CONFIG.PSU__DDRC__PARITY_ENABLE {0} \
    CONFIG.PSU__DDRC__PER_BANK_REFRESH {0} \
    CONFIG.PSU__DDRC__PHY_DBI_MODE {0} \
    CONFIG.PSU__DDRC__RANK_ADDR_COUNT {0} \
    CONFIG.PSU__DDRC__ROW_ADDR_COUNT {16} \
    CONFIG.PSU__DDRC__SELF_REF_ABORT {0} \
    CONFIG.PSU__DDRC__SPEED_BIN {DDR4_2400P} \
    CONFIG.PSU__DDRC__STATIC_RD_MODE {0} \
    CONFIG.PSU__DDRC__TRAIN_DATA_EYE {1} \
    CONFIG.PSU__DDRC__TRAIN_READ_GATE {1} \
    CONFIG.PSU__DDRC__TRAIN_WRITE_LEVEL {1} \
    CONFIG.PSU__DDRC__T_FAW {30.0} \
    CONFIG.PSU__DDRC__T_RAS_MIN {32.0} \
    CONFIG.PSU__DDRC__T_RC {44.5} \
    CONFIG.PSU__DDRC__T_RCD {15} \
    CONFIG.PSU__DDRC__T_RP {15} \
    CONFIG.PSU__DDRC__VREF {1} \
    CONFIG.PSU__DDR_HIGH_ADDRESS_GUI_ENABLE {0} \
    CONFIG.PSU__DDR__INTERFACE__FREQMHZ {600.000} \
    CONFIG.PSU__DLL__ISUSED {1} \
    CONFIG.PSU__ENET0__FIFO__ENABLE {0} \
    CONFIG.PSU__ENET0__GRP_MDIO__ENABLE {1} \
    CONFIG.PSU__ENET0__GRP_MDIO__IO {MIO 76 .. 77} \
    CONFIG.PSU__ENET0__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__ENET0__PERIPHERAL__IO {MIO 26 .. 37} \
    CONFIG.PSU__ENET0__PTP__ENABLE {0} \
    CONFIG.PSU__ENET0__TSU__ENABLE {0} \
    CONFIG.PSU__FPGA_PL0_ENABLE {1} \
    CONFIG.PSU__FPGA_PL1_ENABLE {1} \
    CONFIG.PSU__FPGA_PL2_ENABLE {1} \
    CONFIG.PSU__GEM0_COHERENCY {0} \
    CONFIG.PSU__GEM0_ROUTE_THROUGH_FPD {0} \
    CONFIG.PSU__GEM__TSU__ENABLE {0} \
    CONFIG.PSU__GPIO0_MIO__IO {MIO 0 .. 25} \
    CONFIG.PSU__GPIO0_MIO__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__GPIO1_MIO__IO {MIO 26 .. 51} \
    CONFIG.PSU__GPIO1_MIO__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__GPIO2_MIO__IO {MIO 52 .. 77} \
    CONFIG.PSU__GPIO2_MIO__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__GPIO_EMIO_WIDTH {95} \
    CONFIG.PSU__GPIO_EMIO__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__GPIO_EMIO__PERIPHERAL__IO {95} \
    CONFIG.PSU__I2C1__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__I2C1__PERIPHERAL__IO {MIO 24 .. 25} \
    CONFIG.PSU__PL_CLK0_BUF {TRUE} \
    CONFIG.PSU__PL_CLK1_BUF {TRUE} \
    CONFIG.PSU__PL_CLK2_BUF {TRUE} \
    CONFIG.PSU__PROTECTION__MASTERS {USB1:NonSecure;0|USB0:NonSecure;1|S_AXI_LPD:NA;0|S_AXI_HPC1_FPD:NA;0|S_AXI_HPC0_FPD:NA;1|S_AXI_HP3_FPD:NA;0|S_AXI_HP2_FPD:NA;0|S_AXI_HP1_FPD:NA;0|S_AXI_HP0_FPD:NA;1|S_AXI_ACP:NA;0|S_AXI_ACE:NA;0|SD1:NonSecure;1|SD0:NonSecure;1|SATA1:NonSecure;0|SATA0:NonSecure;0|RPU1:Secure;1|RPU0:Secure;1|QSPI:NonSecure;1|PMU:NA;1|PCIe:NonSecure;0|NAND:NonSecure;0|LDMA:NonSecure;1|GPU:NonSecure;1|GEM3:NonSecure;0|GEM2:NonSecure;0|GEM1:NonSecure;0|GEM0:NonSecure;1|FDMA:NonSecure;1|DP:NonSecure;0|DAP:NA;1|Coresight:NA;1|CSU:NA;1|APU:NA;1}\
\
    CONFIG.PSU__PROTECTION__SLAVES {LPD;USB3_1_XHCI;FE300000;FE3FFFFF;0|LPD;USB3_1;FF9E0000;FF9EFFFF;0|LPD;USB3_0_XHCI;FE200000;FE2FFFFF;1|LPD;USB3_0;FF9D0000;FF9DFFFF;1|LPD;UART1;FF010000;FF01FFFF;1|LPD;UART0;FF000000;FF00FFFF;1|LPD;TTC3;FF140000;FF14FFFF;0|LPD;TTC2;FF130000;FF13FFFF;0|LPD;TTC1;FF120000;FF12FFFF;0|LPD;TTC0;FF110000;FF11FFFF;0|FPD;SWDT1;FD4D0000;FD4DFFFF;0|LPD;SWDT0;FF150000;FF15FFFF;0|LPD;SPI1;FF050000;FF05FFFF;0|LPD;SPI0;FF040000;FF04FFFF;1|FPD;SMMU_REG;FD5F0000;FD5FFFFF;1|FPD;SMMU;FD800000;FDFFFFFF;1|FPD;SIOU;FD3D0000;FD3DFFFF;1|FPD;SERDES;FD400000;FD47FFFF;1|LPD;SD1;FF170000;FF17FFFF;1|LPD;SD0;FF160000;FF16FFFF;1|FPD;SATA;FD0C0000;FD0CFFFF;0|LPD;RTC;FFA60000;FFA6FFFF;1|LPD;RSA_CORE;FFCE0000;FFCEFFFF;1|LPD;RPU;FF9A0000;FF9AFFFF;1|LPD;R5_TCM_RAM_GLOBAL;FFE00000;FFE3FFFF;1|LPD;R5_1_Instruction_Cache;FFEC0000;FFECFFFF;1|LPD;R5_1_Data_Cache;FFED0000;FFEDFFFF;1|LPD;R5_1_BTCM_GLOBAL;FFEB0000;FFEBFFFF;1|LPD;R5_1_ATCM_GLOBAL;FFE90000;FFE9FFFF;1|LPD;R5_0_Instruction_Cache;FFE40000;FFE4FFFF;1|LPD;R5_0_Data_Cache;FFE50000;FFE5FFFF;1|LPD;R5_0_BTCM_GLOBAL;FFE20000;FFE2FFFF;1|LPD;R5_0_ATCM_GLOBAL;FFE00000;FFE0FFFF;1|LPD;QSPI_Linear_Address;C0000000;DFFFFFFF;1|LPD;QSPI;FF0F0000;FF0FFFFF;1|LPD;PMU_RAM;FFDC0000;FFDDFFFF;1|LPD;PMU_GLOBAL;FFD80000;FFDBFFFF;1|FPD;PCIE_MAIN;FD0E0000;FD0EFFFF;0|FPD;PCIE_LOW;E0000000;EFFFFFFF;0|FPD;PCIE_HIGH2;8000000000;BFFFFFFFFF;0|FPD;PCIE_HIGH1;600000000;7FFFFFFFF;0|FPD;PCIE_DMA;FD0F0000;FD0FFFFF;0|FPD;PCIE_ATTRIB;FD480000;FD48FFFF;0|LPD;OCM_XMPU_CFG;FFA70000;FFA7FFFF;1|LPD;OCM_SLCR;FF960000;FF96FFFF;1|OCM;OCM;FFFC0000;FFFFFFFF;1|LPD;NAND;FF100000;FF10FFFF;0|LPD;MBISTJTAG;FFCF0000;FFCFFFFF;1|LPD;LPD_XPPU_SINK;FF9C0000;FF9CFFFF;1|LPD;LPD_XPPU;FF980000;FF98FFFF;1|LPD;LPD_SLCR_SECURE;FF4B0000;FF4DFFFF;1|LPD;LPD_SLCR;FF410000;FF4AFFFF;1|LPD;LPD_GPV;FE100000;FE1FFFFF;1|LPD;LPD_DMA_7;FFAF0000;FFAFFFFF;1|LPD;LPD_DMA_6;FFAE0000;FFAEFFFF;1|LPD;LPD_DMA_5;FFAD0000;FFADFFFF;1|LPD;LPD_DMA_4;FFAC0000;FFACFFFF;1|LPD;LPD_DMA_3;FFAB0000;FFABFFFF;1|LPD;LPD_DMA_2;FFAA0000;FFAAFFFF;1|LPD;LPD_DMA_1;FFA90000;FFA9FFFF;1|LPD;LPD_DMA_0;FFA80000;FFA8FFFF;1|LPD;IPI_CTRL;FF380000;FF3FFFFF;1|LPD;IOU_SLCR;FF180000;FF23FFFF;1|LPD;IOU_SECURE_SLCR;FF240000;FF24FFFF;1|LPD;IOU_SCNTRS;FF260000;FF26FFFF;1|LPD;IOU_SCNTR;FF250000;FF25FFFF;1|LPD;IOU_GPV;FE000000;FE0FFFFF;1|LPD;I2C1;FF030000;FF03FFFF;1|LPD;I2C0;FF020000;FF02FFFF;0|FPD;GPU;FD4B0000;FD4BFFFF;1|LPD;GPIO;FF0A0000;FF0AFFFF;1|LPD;GEM3;FF0E0000;FF0EFFFF;0|LPD;GEM2;FF0D0000;FF0DFFFF;0|LPD;GEM1;FF0C0000;FF0CFFFF;0|LPD;GEM0;FF0B0000;FF0BFFFF;1|FPD;FPD_XMPU_SINK;FD4F0000;FD4FFFFF;1|FPD;FPD_XMPU_CFG;FD5D0000;FD5DFFFF;1|FPD;FPD_SLCR_SECURE;FD690000;FD6CFFFF;1|FPD;FPD_SLCR;FD610000;FD68FFFF;1|FPD;FPD_DMA_CH7;FD570000;FD57FFFF;1|FPD;FPD_DMA_CH6;FD560000;FD56FFFF;1|FPD;FPD_DMA_CH5;FD550000;FD55FFFF;1|FPD;FPD_DMA_CH4;FD540000;FD54FFFF;1|FPD;FPD_DMA_CH3;FD530000;FD53FFFF;1|FPD;FPD_DMA_CH2;FD520000;FD52FFFF;1|FPD;FPD_DMA_CH1;FD510000;FD51FFFF;1|FPD;FPD_DMA_CH0;FD500000;FD50FFFF;1|LPD;EFUSE;FFCC0000;FFCCFFFF;1|FPD;Display\
Port;FD4A0000;FD4AFFFF;0|FPD;DPDMA;FD4C0000;FD4CFFFF;0|FPD;DDR_XMPU5_CFG;FD050000;FD05FFFF;1|FPD;DDR_XMPU4_CFG;FD040000;FD04FFFF;1|FPD;DDR_XMPU3_CFG;FD030000;FD03FFFF;1|FPD;DDR_XMPU2_CFG;FD020000;FD02FFFF;1|FPD;DDR_XMPU1_CFG;FD010000;FD01FFFF;1|FPD;DDR_XMPU0_CFG;FD000000;FD00FFFF;1|FPD;DDR_QOS_CTRL;FD090000;FD09FFFF;1|FPD;DDR_PHY;FD080000;FD08FFFF;1|DDR;DDR_LOW;0;7FFFFFFF;1|DDR;DDR_HIGH;800000000;800000000;0|FPD;DDDR_CTRL;FD070000;FD070FFF;1|LPD;Coresight;FE800000;FEFFFFFF;1|LPD;CSU_DMA;FFC80000;FFC9FFFF;1|LPD;CSU;FFCA0000;FFCAFFFF;1|LPD;CRL_APB;FF5E0000;FF85FFFF;1|FPD;CRF_APB;FD1A0000;FD2DFFFF;1|FPD;CCI_REG;FD5E0000;FD5EFFFF;1|LPD;CAN1;FF070000;FF07FFFF;0|LPD;CAN0;FF060000;FF06FFFF;0|FPD;APU;FD5C0000;FD5CFFFF;1|LPD;APM_INTC_IOU;FFA20000;FFA2FFFF;1|LPD;APM_FPD_LPD;FFA30000;FFA3FFFF;1|FPD;APM_5;FD490000;FD49FFFF;1|FPD;APM_0;FD0B0000;FD0BFFFF;1|LPD;APM2;FFA10000;FFA1FFFF;1|LPD;APM1;FFA00000;FFA0FFFF;1|LPD;AMS;FFA50000;FFA5FFFF;1|FPD;AFI_5;FD3B0000;FD3BFFFF;1|FPD;AFI_4;FD3A0000;FD3AFFFF;1|FPD;AFI_3;FD390000;FD39FFFF;1|FPD;AFI_2;FD380000;FD38FFFF;1|FPD;AFI_1;FD370000;FD37FFFF;1|FPD;AFI_0;FD360000;FD36FFFF;1|LPD;AFIFM6;FF9B0000;FF9BFFFF;1|FPD;ACPU_GIC;F9010000;F907FFFF;1}\
\
    CONFIG.PSU__PSS_REF_CLK__FREQMHZ {33.33333333} \
    CONFIG.PSU__QSPI_COHERENCY {0} \
    CONFIG.PSU__QSPI_ROUTE_THROUGH_FPD {0} \
    CONFIG.PSU__QSPI__GRP_FBCLK__ENABLE {0} \
    CONFIG.PSU__QSPI__PERIPHERAL__DATA_MODE {x4} \
    CONFIG.PSU__QSPI__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__QSPI__PERIPHERAL__IO {MIO 0 .. 5} \
    CONFIG.PSU__QSPI__PERIPHERAL__MODE {Single} \
    CONFIG.PSU__SAXIGP0__DATA_WIDTH {128} \
    CONFIG.PSU__SAXIGP2__DATA_WIDTH {128} \
    CONFIG.PSU__SD0_COHERENCY {0} \
    CONFIG.PSU__SD0_ROUTE_THROUGH_FPD {0} \
    CONFIG.PSU__SD0__CLK_200_SDR_OTAP_DLY {0x3} \
    CONFIG.PSU__SD0__CLK_50_DDR_ITAP_DLY {0x12} \
    CONFIG.PSU__SD0__CLK_50_DDR_OTAP_DLY {0x6} \
    CONFIG.PSU__SD0__CLK_50_SDR_ITAP_DLY {0x15} \
    CONFIG.PSU__SD0__CLK_50_SDR_OTAP_DLY {0x6} \
    CONFIG.PSU__SD0__DATA_TRANSFER_MODE {8Bit} \
    CONFIG.PSU__SD0__GRP_POW__ENABLE {1} \
    CONFIG.PSU__SD0__GRP_POW__IO {MIO 23} \
    CONFIG.PSU__SD0__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__SD0__PERIPHERAL__IO {MIO 13 .. 22} \
    CONFIG.PSU__SD0__RESET__ENABLE {1} \
    CONFIG.PSU__SD0__SLOT_TYPE {eMMC} \
    CONFIG.PSU__SD1_COHERENCY {0} \
    CONFIG.PSU__SD1_ROUTE_THROUGH_FPD {0} \
    CONFIG.PSU__SD1__CLK_50_SDR_ITAP_DLY {0x15} \
    CONFIG.PSU__SD1__CLK_50_SDR_OTAP_DLY {0x5} \
    CONFIG.PSU__SD1__DATA_TRANSFER_MODE {4Bit} \
    CONFIG.PSU__SD1__GRP_CD__ENABLE {1} \
    CONFIG.PSU__SD1__GRP_CD__IO {MIO 45} \
    CONFIG.PSU__SD1__GRP_POW__ENABLE {0} \
    CONFIG.PSU__SD1__GRP_WP__ENABLE {0} \
    CONFIG.PSU__SD1__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__SD1__PERIPHERAL__IO {MIO 46 .. 51} \
    CONFIG.PSU__SD1__SLOT_TYPE {SD 2.0} \
    CONFIG.PSU__SPI0__GRP_SS0__IO {EMIO} \
    CONFIG.PSU__SPI0__GRP_SS1__ENABLE {1} \
    CONFIG.PSU__SPI0__GRP_SS1__IO {EMIO} \
    CONFIG.PSU__SPI0__GRP_SS2__ENABLE {1} \
    CONFIG.PSU__SPI0__GRP_SS2__IO {EMIO} \
    CONFIG.PSU__SPI0__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__SPI0__PERIPHERAL__IO {EMIO} \
    CONFIG.PSU__TSU__BUFG_PORT_PAIR {0} \
    CONFIG.PSU__UART0__BAUD_RATE {115200} \
    CONFIG.PSU__UART0__MODEM__ENABLE {0} \
    CONFIG.PSU__UART0__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__UART0__PERIPHERAL__IO {EMIO} \
    CONFIG.PSU__UART1__BAUD_RATE {115200} \
    CONFIG.PSU__UART1__MODEM__ENABLE {0} \
    CONFIG.PSU__UART1__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__UART1__PERIPHERAL__IO {MIO 40 .. 41} \
    CONFIG.PSU__USB0_COHERENCY {0} \
    CONFIG.PSU__USB0__PERIPHERAL__ENABLE {1} \
    CONFIG.PSU__USB0__PERIPHERAL__IO {MIO 52 .. 63} \
    CONFIG.PSU__USB0__RESET__ENABLE {1} \
    CONFIG.PSU__USB0__RESET__IO {MIO 42} \
    CONFIG.PSU__USB1__RESET__ENABLE {0} \
    CONFIG.PSU__USB2_0__EMIO__ENABLE {0} \
    CONFIG.PSU__USB3_0__PERIPHERAL__ENABLE {0} \
    CONFIG.PSU__USB__RESET__MODE {Separate MIO Pin} \
    CONFIG.PSU__USB__RESET__POLARITY {Active Low} \
    CONFIG.PSU__USE__IRQ0 {1} \
    CONFIG.PSU__USE__S_AXI_GP0 {1} \
    CONFIG.PSU__USE__S_AXI_GP2 {1} \
  ] $ps


  # Create instance: ps_axi_periph, and set properties
  set ps_axi_periph [ create_bd_cell -type ip -vlnv xilinx.com:ip:axi_interconnect:2.1 ps_axi_periph ]
  set_property CONFIG.NUM_MI {7} $ps_axi_periph


  # Create instance: rst_ps_249M, and set properties
  set rst_ps_249M [ create_bd_cell -type ip -vlnv xilinx.com:ip:proc_sys_reset:5.0 rst_ps_249M ]

  # Create instance: rst_ps_99M, and set properties
  set rst_ps_99M [ create_bd_cell -type ip -vlnv xilinx.com:ip:proc_sys_reset:5.0 rst_ps_99M ]

  # Create instance: rst_ps_99M1, and set properties
  set rst_ps_99M1 [ create_bd_cell -type ip -vlnv xilinx.com:ip:proc_sys_reset:5.0 rst_ps_99M1 ]

  # Create instance: smartconnect_0, and set properties
  set smartconnect_0 [ create_bd_cell -type ip -vlnv xilinx.com:ip:smartconnect:1.0 smartconnect_0 ]

  # Create instance: xlconcat_0, and set properties
  set xlconcat_0 [ create_bd_cell -type ip -vlnv xilinx.com:ip:xlconcat:2.1 xlconcat_0 ]
  set_property CONFIG.NUM_PORTS {4} $xlconcat_0


  # Create instance: xlconstant_0, and set properties
  set xlconstant_0 [ create_bd_cell -type ip -vlnv xilinx.com:ip:xlconstant:1.1 xlconstant_0 ]
  set_property CONFIG.CONST_VAL {0} $xlconstant_0


  # Create instance: xlconstant_1, and set properties
  set xlconstant_1 [ create_bd_cell -type ip -vlnv xilinx.com:ip:xlconstant:1.1 xlconstant_1 ]
  set_property CONFIG.CONST_VAL {1} $xlconstant_1


  # Create interface connections
  connect_bd_intf_net -intf_net S_AXIS_S2MM_0_1 [get_bd_intf_ports signle_chan_rx] [get_bd_intf_pins axi_dma_1/S_AXIS_S2MM]
  connect_bd_intf_net -intf_net axi_dma_0_M_AXI_MM2S [get_bd_intf_pins axi_dma_0/M_AXI_MM2S] [get_bd_intf_pins axi_smc/S00_AXI]
  connect_bd_intf_net -intf_net axi_dma_0_M_AXI_S2MM [get_bd_intf_pins axi_dma_0/M_AXI_S2MM] [get_bd_intf_pins axi_smc/S01_AXI]
  connect_bd_intf_net -intf_net axi_dma_1_M_AXI_MM2S [get_bd_intf_pins axi_dma_1/M_AXI_MM2S] [get_bd_intf_pins axi_smc/S02_AXI]
  connect_bd_intf_net -intf_net axi_dma_1_M_AXI_S2MM [get_bd_intf_pins axi_dma_1/M_AXI_S2MM] [get_bd_intf_pins axi_smc/S03_AXI]
  connect_bd_intf_net -intf_net axi_smc_M00_AXI [get_bd_intf_pins axi_smc/M00_AXI] [get_bd_intf_pins ps/S_AXI_HPC0_FPD]
  connect_bd_intf_net -intf_net multi_chan_rx_1 [get_bd_intf_ports multi_chan_rx] [get_bd_intf_pins axi_dma_0/S_AXIS_S2MM]
  connect_bd_intf_net -intf_net ps_M_AXI_HPM0_LPD [get_bd_intf_pins ps/M_AXI_HPM0_LPD] [get_bd_intf_pins ps_axi_periph/S00_AXI]
  connect_bd_intf_net -intf_net ps_UART_0 [get_bd_intf_ports gps_uart] [get_bd_intf_pins ps/UART_0]
  connect_bd_intf_net -intf_net ps_axi_periph_M00_AXI [get_bd_intf_pins axi_ad9361_0/s_axi] [get_bd_intf_pins ps_axi_periph/M00_AXI]
  connect_bd_intf_net -intf_net ps_axi_periph_M01_AXI [get_bd_intf_pins axi_ad9361_1/s_axi] [get_bd_intf_pins ps_axi_periph/M01_AXI]
  connect_bd_intf_net -intf_net ps_axi_periph_M02_AXI [get_bd_intf_pins axi_ad9361_2/s_axi] [get_bd_intf_pins ps_axi_periph/M02_AXI]
  connect_bd_intf_net -intf_net ps_axi_periph_M03_AXI [get_bd_intf_pins axi_ad9361_3/s_axi] [get_bd_intf_pins ps_axi_periph/M03_AXI]
  connect_bd_intf_net -intf_net ps_axi_periph_M04_AXI [get_bd_intf_pins axi_dma_0/S_AXI_LITE] [get_bd_intf_pins ps_axi_periph/M04_AXI]
  connect_bd_intf_net -intf_net ps_axi_periph_M05_AXI [get_bd_intf_ports m_sdr_ctrl] [get_bd_intf_pins ps_axi_periph/M05_AXI]
  connect_bd_intf_net -intf_net ps_axi_periph_M06_AXI [get_bd_intf_pins axi_dma_1/S_AXI_LITE] [get_bd_intf_pins ps_axi_periph/M06_AXI]
  connect_bd_intf_net -intf_net s_axi_1 [get_bd_intf_ports s_axi] [get_bd_intf_pins smartconnect_0/S00_AXI]
  connect_bd_intf_net -intf_net smartconnect_0_M00_AXI [get_bd_intf_pins ps/S_AXI_HP0_FPD] [get_bd_intf_pins smartconnect_0/M00_AXI]

  # Create port connections
  connect_bd_net -net axi_ad9361_0_adc_data_i0 [get_bd_ports ch0_adc_data_i0] [get_bd_pins axi_ad9361_0/adc_data_i0]
  connect_bd_net -net axi_ad9361_0_adc_data_i1 [get_bd_ports ch0_adc_data_i1] [get_bd_pins axi_ad9361_0/adc_data_i1]
  connect_bd_net -net axi_ad9361_0_adc_data_q0 [get_bd_ports ch0_adc_data_q0] [get_bd_pins axi_ad9361_0/adc_data_q0]
  connect_bd_net -net axi_ad9361_0_adc_data_q1 [get_bd_ports ch0_adc_data_q1] [get_bd_pins axi_ad9361_0/adc_data_q1]
  connect_bd_net -net axi_ad9361_0_adc_valid_i0 [get_bd_ports ch0_adc_valid] [get_bd_pins axi_ad9361_0/adc_valid_i0]
  connect_bd_net -net axi_ad9361_0_l_clk [get_bd_ports ch0_ad9361_clk] [get_bd_pins axi_ad9361_0/clk] [get_bd_pins axi_ad9361_0/l_clk]
  connect_bd_net -net axi_ad9361_0_rst [get_bd_ports ch0_ad9361_rst] [get_bd_pins axi_ad9361_0/rst]
  connect_bd_net -net axi_ad9361_1_adc_data_i0 [get_bd_ports ch1_adc_data_i0] [get_bd_pins axi_ad9361_1/adc_data_i0]
  connect_bd_net -net axi_ad9361_1_adc_data_i1 [get_bd_ports ch1_adc_data_i1] [get_bd_pins axi_ad9361_1/adc_data_i1]
  connect_bd_net -net axi_ad9361_1_adc_data_q0 [get_bd_ports ch1_adc_data_q0] [get_bd_pins axi_ad9361_1/adc_data_q0]
  connect_bd_net -net axi_ad9361_1_adc_data_q1 [get_bd_ports ch1_adc_data_q1] [get_bd_pins axi_ad9361_1/adc_data_q1]
  connect_bd_net -net axi_ad9361_1_adc_valid_i0 [get_bd_ports ch1_adc_valid] [get_bd_pins axi_ad9361_1/adc_valid_i0]
  connect_bd_net -net axi_ad9361_1_l_clk [get_bd_ports ch1_ad9361_clk] [get_bd_pins axi_ad9361_1/clk] [get_bd_pins axi_ad9361_1/l_clk]
  connect_bd_net -net axi_ad9361_2_adc_data_i0 [get_bd_ports ch2_adc_data_i0] [get_bd_pins axi_ad9361_2/adc_data_i0]
  connect_bd_net -net axi_ad9361_2_adc_data_i1 [get_bd_ports ch2_adc_data_i1] [get_bd_pins axi_ad9361_2/adc_data_i1]
  connect_bd_net -net axi_ad9361_2_adc_data_q0 [get_bd_ports ch2_adc_data_q0] [get_bd_pins axi_ad9361_2/adc_data_q0]
  connect_bd_net -net axi_ad9361_2_adc_data_q1 [get_bd_ports ch2_adc_data_q1] [get_bd_pins axi_ad9361_2/adc_data_q1]
  connect_bd_net -net axi_ad9361_2_adc_valid_i0 [get_bd_ports ch2_adc_valid] [get_bd_pins axi_ad9361_2/adc_valid_i0]
  connect_bd_net -net axi_ad9361_2_dac_valid_i0 [get_bd_ports ch2_dac_valid] [get_bd_pins axi_ad9361_2/dac_valid_i0]
  connect_bd_net -net axi_ad9361_2_l_clk [get_bd_ports ch2_ad9361_clk] [get_bd_pins axi_ad9361_2/clk] [get_bd_pins axi_ad9361_2/l_clk]
  connect_bd_net -net axi_ad9361_2_tx_clk_out_n [get_bd_ports ch2_tx_clk_out_n] [get_bd_pins axi_ad9361_2/tx_clk_out_n]
  connect_bd_net -net axi_ad9361_2_tx_clk_out_p [get_bd_ports ch2_tx_clk_out_p] [get_bd_pins axi_ad9361_2/tx_clk_out_p]
  connect_bd_net -net axi_ad9361_2_tx_data_out_n [get_bd_ports ch2_tx_data_out_n] [get_bd_pins axi_ad9361_2/tx_data_out_n]
  connect_bd_net -net axi_ad9361_2_tx_data_out_p [get_bd_ports ch2_tx_data_out_p] [get_bd_pins axi_ad9361_2/tx_data_out_p]
  connect_bd_net -net axi_ad9361_2_tx_frame_out_n [get_bd_ports ch2_tx_frame_out_n] [get_bd_pins axi_ad9361_2/tx_frame_out_n]
  connect_bd_net -net axi_ad9361_2_tx_frame_out_p [get_bd_ports ch2_tx_frame_out_p] [get_bd_pins axi_ad9361_2/tx_frame_out_p]
  connect_bd_net -net axi_ad9361_3_adc_data_i0 [get_bd_ports ch3_adc_data_i0] [get_bd_pins axi_ad9361_3/adc_data_i0]
  connect_bd_net -net axi_ad9361_3_adc_data_i1 [get_bd_ports ch3_adc_data_i1] [get_bd_pins axi_ad9361_3/adc_data_i1]
  connect_bd_net -net axi_ad9361_3_adc_data_q0 [get_bd_ports ch3_adc_data_q0] [get_bd_pins axi_ad9361_3/adc_data_q0]
  connect_bd_net -net axi_ad9361_3_adc_data_q1 [get_bd_ports ch3_adc_data_q1] [get_bd_pins axi_ad9361_3/adc_data_q1]
  connect_bd_net -net axi_ad9361_3_adc_valid_i0 [get_bd_ports ch3_adc_valid] [get_bd_pins axi_ad9361_3/adc_valid_i0]
  connect_bd_net -net axi_ad9361_3_l_clk [get_bd_ports ch3_ad9361_clk] [get_bd_pins axi_ad9361_3/clk] [get_bd_pins axi_ad9361_3/l_clk]
  connect_bd_net -net axi_dma_0_mm2s_introut [get_bd_pins axi_dma_0/mm2s_introut] [get_bd_pins xlconcat_0/In0]
  connect_bd_net -net axi_dma_0_s2mm_introut [get_bd_pins axi_dma_0/s2mm_introut] [get_bd_pins xlconcat_0/In1]
  connect_bd_net -net axi_dma_0_s2mm_prmry_reset_out_n [get_bd_ports s2mm_rst_n] [get_bd_pins axi_dma_0/s2mm_prmry_reset_out_n]
  connect_bd_net -net axi_dma_1_mm2s_introut [get_bd_pins axi_dma_1/mm2s_introut] [get_bd_pins xlconcat_0/In2]
  connect_bd_net -net axi_dma_1_s2mm_introut [get_bd_pins axi_dma_1/s2mm_introut] [get_bd_pins xlconcat_0/In3]
  connect_bd_net -net axi_dma_1_s2mm_prmry_reset_out_n [get_bd_ports dma1_s2mm_rst_n] [get_bd_pins axi_dma_1/s2mm_prmry_reset_out_n]
  connect_bd_net -net ch0_rx_clk_in_n_1 [get_bd_ports ch0_rx_clk_in_n] [get_bd_pins axi_ad9361_0/rx_clk_in_n]
  connect_bd_net -net ch0_rx_clk_in_p_1 [get_bd_ports ch0_rx_clk_in_p] [get_bd_pins axi_ad9361_0/rx_clk_in_p]
  connect_bd_net -net ch0_rx_data_in_n_1 [get_bd_ports ch0_rx_data_in_n] [get_bd_pins axi_ad9361_0/rx_data_in_n]
  connect_bd_net -net ch0_rx_data_in_p_1 [get_bd_ports ch0_rx_data_in_p] [get_bd_pins axi_ad9361_0/rx_data_in_p]
  connect_bd_net -net ch0_rx_frame_in_n_1 [get_bd_ports ch0_rx_frame_in_n] [get_bd_pins axi_ad9361_0/rx_frame_in_n]
  connect_bd_net -net ch0_rx_frame_in_p_1 [get_bd_ports ch0_rx_frame_in_p] [get_bd_pins axi_ad9361_0/rx_frame_in_p]
  connect_bd_net -net ch1_rx_clk_in_n_1 [get_bd_ports ch1_rx_clk_in_n] [get_bd_pins axi_ad9361_1/rx_clk_in_n]
  connect_bd_net -net ch1_rx_clk_in_p_1 [get_bd_ports ch1_rx_clk_in_p] [get_bd_pins axi_ad9361_1/rx_clk_in_p]
  connect_bd_net -net ch1_rx_data_in_n_1 [get_bd_ports ch1_rx_data_in_n] [get_bd_pins axi_ad9361_1/rx_data_in_n]
  connect_bd_net -net ch1_rx_data_in_p_1 [get_bd_ports ch1_rx_data_in_p] [get_bd_pins axi_ad9361_1/rx_data_in_p]
  connect_bd_net -net ch1_rx_frame_in_n_1 [get_bd_ports ch1_rx_frame_in_n] [get_bd_pins axi_ad9361_1/rx_frame_in_n]
  connect_bd_net -net ch1_rx_frame_in_p_1 [get_bd_ports ch1_rx_frame_in_p] [get_bd_pins axi_ad9361_1/rx_frame_in_p]
  connect_bd_net -net ch2_dac_data_i0_1 [get_bd_ports ch2_dac_data_i0] [get_bd_pins axi_ad9361_2/dac_data_i0]
  connect_bd_net -net ch2_dac_data_i1_1 [get_bd_ports ch2_dac_data_i1] [get_bd_pins axi_ad9361_2/dac_data_i1]
  connect_bd_net -net ch2_dac_data_q0_1 [get_bd_ports ch2_dac_data_q0] [get_bd_pins axi_ad9361_2/dac_data_q0]
  connect_bd_net -net ch2_dac_data_q1_1 [get_bd_ports ch2_dac_data_q1] [get_bd_pins axi_ad9361_2/dac_data_q1]
  connect_bd_net -net ch2_rx_clk_in_n_1 [get_bd_ports ch2_rx_clk_in_n] [get_bd_pins axi_ad9361_2/rx_clk_in_n]
  connect_bd_net -net ch2_rx_clk_in_p_1 [get_bd_ports ch2_rx_clk_in_p] [get_bd_pins axi_ad9361_2/rx_clk_in_p]
  connect_bd_net -net ch2_rx_data_in_n_1 [get_bd_ports ch2_rx_data_in_n] [get_bd_pins axi_ad9361_2/rx_data_in_n]
  connect_bd_net -net ch2_rx_data_in_p_1 [get_bd_ports ch2_rx_data_in_p] [get_bd_pins axi_ad9361_2/rx_data_in_p]
  connect_bd_net -net ch2_rx_frame_in_n_1 [get_bd_ports ch2_rx_frame_in_n] [get_bd_pins axi_ad9361_2/rx_frame_in_n]
  connect_bd_net -net ch2_rx_frame_in_p_1 [get_bd_ports ch2_rx_frame_in_p] [get_bd_pins axi_ad9361_2/rx_frame_in_p]
  connect_bd_net -net ch3_rx_clk_in_n_1 [get_bd_ports ch3_rx_clk_in_n] [get_bd_pins axi_ad9361_3/rx_clk_in_n]
  connect_bd_net -net ch3_rx_clk_in_p_1 [get_bd_ports ch3_rx_clk_in_p] [get_bd_pins axi_ad9361_3/rx_clk_in_p]
  connect_bd_net -net ch3_rx_data_in_n_1 [get_bd_ports ch3_rx_data_in_n] [get_bd_pins axi_ad9361_3/rx_data_in_n]
  connect_bd_net -net ch3_rx_data_in_p_1 [get_bd_ports ch3_rx_data_in_p] [get_bd_pins axi_ad9361_3/rx_data_in_p]
  connect_bd_net -net ch3_rx_frame_in_n_1 [get_bd_ports ch3_rx_frame_in_n] [get_bd_pins axi_ad9361_3/rx_frame_in_n]
  connect_bd_net -net ch3_rx_frame_in_p_1 [get_bd_ports ch3_rx_frame_in_p] [get_bd_pins axi_ad9361_3/rx_frame_in_p]
  connect_bd_net -net gpio_i_1 [get_bd_ports gpio_i] [get_bd_pins ps/emio_gpio_i]
  connect_bd_net -net ps_emio_gpio_o [get_bd_ports gpio_o] [get_bd_pins ps/emio_gpio_o]
  connect_bd_net -net ps_emio_gpio_t [get_bd_ports gpio_t] [get_bd_pins ps/emio_gpio_t]
  connect_bd_net -net ps_emio_spi0_m_o [get_bd_ports spi_mosi] [get_bd_pins ps/emio_spi0_m_o]
  connect_bd_net -net ps_emio_spi0_sclk_o [get_bd_ports spi_sclk] [get_bd_pins ps/emio_spi0_sclk_o]
  connect_bd_net -net ps_emio_spi0_ss1_o_n [get_bd_ports spi_csn_1] [get_bd_pins ps/emio_spi0_ss1_o_n]
  connect_bd_net -net ps_emio_spi0_ss2_o_n [get_bd_ports spi_csn_2] [get_bd_pins ps/emio_spi0_ss2_o_n]
  connect_bd_net -net ps_emio_spi0_ss_o_n [get_bd_ports spi_csn_0] [get_bd_pins ps/emio_spi0_ss_o_n]
  connect_bd_net -net ps_pl_clk0 [get_bd_ports axil_clk] [get_bd_pins axi_ad9361_0/s_axi_aclk] [get_bd_pins axi_ad9361_1/s_axi_aclk] [get_bd_pins axi_ad9361_2/s_axi_aclk] [get_bd_pins axi_ad9361_3/s_axi_aclk] [get_bd_pins axi_dma_0/s_axi_lite_aclk] [get_bd_pins axi_dma_1/s_axi_lite_aclk] [get_bd_pins ps/maxihpm0_lpd_aclk] [get_bd_pins ps/pl_clk0] [get_bd_pins ps_axi_periph/ACLK] [get_bd_pins ps_axi_periph/M00_ACLK] [get_bd_pins ps_axi_periph/M01_ACLK] [get_bd_pins ps_axi_periph/M02_ACLK] [get_bd_pins ps_axi_periph/M03_ACLK] [get_bd_pins ps_axi_periph/M04_ACLK] [get_bd_pins ps_axi_periph/M05_ACLK] [get_bd_pins ps_axi_periph/M06_ACLK] [get_bd_pins ps_axi_periph/S00_ACLK] [get_bd_pins rst_ps_99M/slowest_sync_clk]
  connect_bd_net -net ps_pl_clk1 [get_bd_ports bus_clk] [get_bd_pins axi_dma_0/m_axi_mm2s_aclk] [get_bd_pins axi_dma_0/m_axi_s2mm_aclk] [get_bd_pins axi_dma_1/m_axi_mm2s_aclk] [get_bd_pins axi_dma_1/m_axi_s2mm_aclk] [get_bd_pins axi_smc/aclk] [get_bd_pins ps/pl_clk1] [get_bd_pins ps/saxihp0_fpd_aclk] [get_bd_pins ps/saxihpc0_fpd_aclk] [get_bd_pins rst_ps_249M/slowest_sync_clk] [get_bd_pins smartconnect_0/aclk]
  connect_bd_net -net ps_pl_clk2 [get_bd_pins axi_ad9361_0/delay_clk] [get_bd_pins axi_ad9361_1/delay_clk] [get_bd_pins axi_ad9361_2/delay_clk] [get_bd_pins axi_ad9361_3/delay_clk] [get_bd_pins ps/pl_clk2] [get_bd_pins rst_ps_99M1/slowest_sync_clk]
  connect_bd_net -net ps_pl_resetn0 [get_bd_pins ps/pl_resetn0] [get_bd_pins rst_ps_249M/ext_reset_in] [get_bd_pins rst_ps_99M/ext_reset_in] [get_bd_pins rst_ps_99M1/ext_reset_in]
  connect_bd_net -net rst_ps_249M_peripheral_aresetn [get_bd_pins axi_smc/aresetn] [get_bd_pins rst_ps_249M/peripheral_aresetn] [get_bd_pins smartconnect_0/aresetn]
  connect_bd_net -net rst_ps_99M_peripheral_aresetn [get_bd_ports axil_rst_n] [get_bd_pins axi_ad9361_0/s_axi_aresetn] [get_bd_pins axi_ad9361_1/s_axi_aresetn] [get_bd_pins axi_ad9361_2/s_axi_aresetn] [get_bd_pins axi_ad9361_3/s_axi_aresetn] [get_bd_pins axi_dma_0/axi_resetn] [get_bd_pins axi_dma_1/axi_resetn] [get_bd_pins ps_axi_periph/ARESETN] [get_bd_pins ps_axi_periph/M00_ARESETN] [get_bd_pins ps_axi_periph/M01_ARESETN] [get_bd_pins ps_axi_periph/M02_ARESETN] [get_bd_pins ps_axi_periph/M03_ARESETN] [get_bd_pins ps_axi_periph/M04_ARESETN] [get_bd_pins ps_axi_periph/M05_ARESETN] [get_bd_pins ps_axi_periph/M06_ARESETN] [get_bd_pins ps_axi_periph/S00_ARESETN] [get_bd_pins rst_ps_99M/peripheral_aresetn]
  connect_bd_net -net spi_miso_1 [get_bd_ports spi_miso] [get_bd_pins ps/emio_spi0_m_i]
  connect_bd_net -net xlconcat_0_dout [get_bd_pins ps/pl_ps_irq0] [get_bd_pins xlconcat_0/dout]
  connect_bd_net -net xlconstant_0_dout [get_bd_pins axi_ad9361_0/up_enable] [get_bd_pins axi_ad9361_0/up_txnrx] [get_bd_pins axi_ad9361_1/up_enable] [get_bd_pins axi_ad9361_1/up_txnrx] [get_bd_pins axi_ad9361_2/dac_dunf] [get_bd_pins axi_ad9361_2/up_enable] [get_bd_pins axi_ad9361_2/up_txnrx] [get_bd_pins axi_ad9361_3/up_enable] [get_bd_pins axi_ad9361_3/up_txnrx] [get_bd_pins ps/emio_spi0_s_i] [get_bd_pins ps/emio_spi0_sclk_i] [get_bd_pins xlconstant_0/dout]
  connect_bd_net -net xlconstant_1_dout [get_bd_pins ps/emio_spi0_ss_i_n] [get_bd_pins xlconstant_1/dout]

  # Create address segments
  assign_bd_address -offset 0x00000000 -range 0x80000000 -target_address_space [get_bd_addr_spaces axi_dma_0/Data_MM2S] [get_bd_addr_segs ps/SAXIGP0/HPC0_DDR_LOW] -force
  assign_bd_address -offset 0xC0000000 -range 0x20000000 -target_address_space [get_bd_addr_spaces axi_dma_0/Data_MM2S] [get_bd_addr_segs ps/SAXIGP0/HPC0_QSPI] -force
  assign_bd_address -offset 0x00000000 -range 0x80000000 -target_address_space [get_bd_addr_spaces axi_dma_0/Data_S2MM] [get_bd_addr_segs ps/SAXIGP0/HPC0_DDR_LOW] -force
  assign_bd_address -offset 0xC0000000 -range 0x20000000 -target_address_space [get_bd_addr_spaces axi_dma_0/Data_S2MM] [get_bd_addr_segs ps/SAXIGP0/HPC0_QSPI] -force
  assign_bd_address -offset 0x00000000 -range 0x80000000 -target_address_space [get_bd_addr_spaces axi_dma_1/Data_MM2S] [get_bd_addr_segs ps/SAXIGP0/HPC0_DDR_LOW] -force
  assign_bd_address -offset 0xC0000000 -range 0x20000000 -target_address_space [get_bd_addr_spaces axi_dma_1/Data_MM2S] [get_bd_addr_segs ps/SAXIGP0/HPC0_QSPI] -force
  assign_bd_address -offset 0x00000000 -range 0x80000000 -target_address_space [get_bd_addr_spaces axi_dma_1/Data_S2MM] [get_bd_addr_segs ps/SAXIGP0/HPC0_DDR_LOW] -force
  assign_bd_address -offset 0xC0000000 -range 0x20000000 -target_address_space [get_bd_addr_spaces axi_dma_1/Data_S2MM] [get_bd_addr_segs ps/SAXIGP0/HPC0_QSPI] -force
  assign_bd_address -offset 0x80000000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs axi_ad9361_0/s_axi/axi_lite] -force
  assign_bd_address -offset 0x80010000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs axi_ad9361_1/s_axi/axi_lite] -force
  assign_bd_address -offset 0x80020000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs axi_ad9361_2/s_axi/axi_lite] -force
  assign_bd_address -offset 0x80030000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs axi_ad9361_3/s_axi/axi_lite] -force
  assign_bd_address -offset 0x80040000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs axi_dma_0/S_AXI_LITE/Reg] -force
  assign_bd_address -offset 0x80060000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs axi_dma_1/S_AXI_LITE/Reg] -force
  assign_bd_address -offset 0x80050000 -range 0x00010000 -target_address_space [get_bd_addr_spaces ps/Data] [get_bd_addr_segs m_sdr_ctrl/Reg] -force
  assign_bd_address -offset 0x00000000 -range 0x80000000 -target_address_space [get_bd_addr_spaces s_axi] [get_bd_addr_segs ps/SAXIGP2/HP0_DDR_LOW] -force
  assign_bd_address -offset 0xFF000000 -range 0x01000000 -target_address_space [get_bd_addr_spaces s_axi] [get_bd_addr_segs ps/SAXIGP2/HP0_LPS_OCM] -force
  assign_bd_address -offset 0xC0000000 -range 0x20000000 -target_address_space [get_bd_addr_spaces s_axi] [get_bd_addr_segs ps/SAXIGP2/HP0_QSPI] -force

  # Exclude Address Segments
  exclude_bd_addr_seg -offset 0xFF000000 -range 0x01000000 -target_address_space [get_bd_addr_spaces axi_dma_0/Data_MM2S] [get_bd_addr_segs ps/SAXIGP0/HPC0_LPS_OCM]
  exclude_bd_addr_seg -offset 0xFF000000 -range 0x01000000 -target_address_space [get_bd_addr_spaces axi_dma_0/Data_S2MM] [get_bd_addr_segs ps/SAXIGP0/HPC0_LPS_OCM]
  exclude_bd_addr_seg -offset 0xFF000000 -range 0x01000000 -target_address_space [get_bd_addr_spaces axi_dma_1/Data_MM2S] [get_bd_addr_segs ps/SAXIGP0/HPC0_LPS_OCM]
  exclude_bd_addr_seg -offset 0xFF000000 -range 0x01000000 -target_address_space [get_bd_addr_spaces axi_dma_1/Data_S2MM] [get_bd_addr_segs ps/SAXIGP0/HPC0_LPS_OCM]


  # Restore current instance
  current_bd_instance $oldCurInst

  validate_bd_design
  save_bd_design
}
# End of create_root_design()


##################################################################
# MAIN FLOW
##################################################################

create_root_design ""


