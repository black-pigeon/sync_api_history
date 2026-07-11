proc fnic_make_bd_intf_external_renamed {pin_name port_name} {
    if {[llength [get_bd_intf_ports -quiet $port_name]] != 0} {
        return
    }

    set pin [get_bd_intf_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        error "BD interface pin not found: $pin_name"
    }

    make_bd_intf_pins_external $pin
    set leaf [lindex [split $pin_name /] end]
    set cell_leaf [lindex [split [lindex [split $pin_name /] 0] /] end]
    set candidates [list ${leaf}_0 $leaf ${cell_leaf}_${leaf}_0 ${cell_leaf}_${leaf}]
    foreach candidate $candidates {
        set port [get_bd_intf_ports -quiet $candidate]
        if {[llength $port] != 0} {
            set_property name $port_name $port
            return
        }
    }

    error "Could not find external interface port created for $pin_name"
}

proc fnic_make_bd_pin_external_renamed {pin_name port_name} {
    if {[llength [get_bd_ports -quiet $port_name]] != 0} {
        return
    }

    set pin [get_bd_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        error "BD pin not found: $pin_name"
    }

    make_bd_pins_external $pin
    set leaf [lindex [split $pin_name /] end]
    set cell_leaf [lindex [split [lindex [split $pin_name /] 0] /] end]
    set candidates [list ${leaf}_0 $leaf ${cell_leaf}_${leaf}_0 ${cell_leaf}_${leaf}]
    foreach candidate $candidates {
        set port [get_bd_ports -quiet $candidate]
        if {[llength $port] != 0} {
            set_property name $port_name $port
            return
        }
    }

    set pin_dir [get_property DIR $pin]
    if {$pin_dir eq ""} {
        error "Could not determine direction for $pin_name"
    }
    create_bd_port -dir $pin_dir $port_name
    connect_bd_net $pin [get_bd_ports $port_name]
}

proc fnic_connect_const_one_bit {cell_name value pin_name} {
    if {[llength [get_bd_cells -quiet $cell_name]] == 0} {
        create_bd_cell -type ip -vlnv xilinx.com:ip:xlconstant:1.1 $cell_name
        set_property -dict [list CONFIG.CONST_WIDTH {1} CONFIG.CONST_VAL $value] \
            [get_bd_cells $cell_name]
    }

    set pin [get_bd_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        return
    }

    if {[llength [get_bd_nets -quiet -of_objects $pin]] == 0} {
        connect_bd_net [get_bd_pins $cell_name/dout] $pin
    }
}

proc fnic_connect_const_to_pin {cell_name width value pin_name} {
    if {[llength [get_bd_cells -quiet $cell_name]] == 0} {
        create_bd_cell -type ip -vlnv xilinx.com:ip:xlconstant:1.1 $cell_name
        set_property -dict [list CONFIG.CONST_WIDTH $width CONFIG.CONST_VAL $value] \
            [get_bd_cells $cell_name]
    }

    set pin [get_bd_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        return
    }

    if {[llength [get_bd_nets -quiet -of_objects $pin]] == 0} {
        connect_bd_net [get_bd_pins $cell_name/dout] $pin
    }
}

proc fnic_reconnect_const_to_pin {cell_name width value pin_name} {
    set pin [get_bd_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        return
    }

    foreach net [get_bd_nets -quiet -of_objects $pin] {
        disconnect_bd_net $net $pin
    }

    fnic_connect_const_to_pin $cell_name $width $value $pin_name
}

proc fnic_disconnect_pin_all_nets {pin_name} {
    set pin [get_bd_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        return
    }

    foreach net [get_bd_nets -quiet -of_objects $pin] {
        disconnect_bd_net $net $pin
    }
}

proc fnic_connect_bd_pins_if_needed {src_pin_name dst_pin_name} {
    set src_pin [get_bd_pins -quiet $src_pin_name]
    set dst_pin [get_bd_pins -quiet $dst_pin_name]
    if {[llength $src_pin] == 0 || [llength $dst_pin] == 0} {
        error "BD pin not found while connecting $src_pin_name to $dst_pin_name"
    }

    set src_nets [get_bd_nets -quiet -of_objects $src_pin]
    set dst_nets [get_bd_nets -quiet -of_objects $dst_pin]
    if {[llength $dst_nets] == 0} {
        connect_bd_net $src_pin $dst_pin
    } elseif {[llength $src_nets] == 0} {
        connect_bd_net $src_pin $dst_pin
    } elseif {[lindex $src_nets 0] ne [lindex $dst_nets 0]} {
        error "BD pins already connected to different nets: $src_pin_name $dst_pin_name"
    }
}

proc fnic_make_reset_output_external {pin_name port_name} {
    set pin [get_bd_pins -quiet $pin_name]
    if {[llength $pin] == 0} {
        error "BD pin not found: $pin_name"
    }

    if {[llength [get_bd_ports -quiet $port_name]] == 0} {
        create_bd_port -dir O -from 0 -to 0 -type rst $port_name
    }

    if {[llength [get_bd_nets -quiet -of_objects [get_bd_ports $port_name]]] == 0} {
        connect_bd_net $pin [get_bd_ports $port_name]
    }
}

proc fnic_add_ddr4_to_current_bd {} {
    if {[llength [get_bd_cells -quiet ddr4_0]] == 0} {
        create_bd_cell -type ip -vlnv xilinx.com:ip:ddr4:2.2 ddr4_0
    }

    # Vivado 2019.1 AXI mode forces 72-bit DDR4 to use ECC and disables DM/DBI.
    # The native DDR4 test project can use ECC=false + DM_NO_DBI, but that
    # parameter combination is not accepted by the DDR4 AXI interface. Use the
    # built-in MT40A512M16HA-075E entry as a compatible mode for the board's
    # MT40A512M16LY-062E devices; the custom CSV path generates incomplete
    # timing parameters in Vivado 2019.1 DDR4 AXI mode.
    set_property -dict [list \
        CONFIG.C0_DDR4_BOARD_INTERFACE {Custom} \
        CONFIG.C0_CLOCK_BOARD_INTERFACE {Custom} \
        CONFIG.RESET_BOARD_INTERFACE {Custom} \
        CONFIG.Phy_Only {Complete_Memory_Controller} \
        CONFIG.C0.DDR4_TimePeriod {833} \
        CONFIG.C0.DDR4_InputClockPeriod {4998} \
        CONFIG.C0.DDR4_PhyClockRatio {4:1} \
        CONFIG.C0.DDR4_MemoryType {Components} \
        CONFIG.C0.DDR4_isCustom {false} \
        CONFIG.C0.DDR4_CustomParts {no_file_loaded} \
        CONFIG.C0.DDR4_MemoryPart {MT40A512M16HA-075E} \
        CONFIG.C0.DDR4_Slot {Single} \
        CONFIG.C0.DDR4_MemoryVoltage {1.2V} \
        CONFIG.C0.DDR4_DataWidth {72} \
        CONFIG.C0.DDR4_DataMask {NO_DM_NO_DBI} \
        CONFIG.C0.DDR4_Ecc {true} \
        CONFIG.C0.DDR4_CasLatency {17} \
        CONFIG.C0.DDR4_CasWriteLatency {12} \
        CONFIG.C0.DDR4_ChipSelect {true} \
        CONFIG.C0.DDR4_isCKEShared {false} \
        CONFIG.C0.DDR4_Mem_Add_Map {ROW_COLUMN_BANK} \
        CONFIG.C0.DDR4_AxiSelection {true} \
        CONFIG.C0.DDR4_AxiDataWidth {256} \
        CONFIG.C0.DDR4_AxiAddressWidth {32} \
        CONFIG.C0.DDR4_AxiIDWidth {4} \
        CONFIG.C0.DDR4_AxiNarrowBurst {false} \
        CONFIG.C0.DDR4_AxiArbitrationScheme {RD_PRI_REG} \
    ] [get_bd_cells ddr4_0]

    fnic_connect_const_one_bit ddr4_sys_rst_const 0 ddr4_0/sys_rst

    fnic_make_bd_intf_external_renamed ddr4_0/C0_SYS_CLK c0_sys_clk
    set_property CONFIG.FREQ_HZ 200080032 [get_bd_intf_ports c0_sys_clk]
    fnic_make_bd_intf_external_renamed ddr4_0/C0_DDR4 c0_ddr4
    fnic_make_bd_intf_external_renamed ddr4_0/C0_DDR4_S_AXI ddr_axi

    if {[llength [get_bd_cells -quiet ddr4_axi_reset]] == 0} {
        create_bd_cell -type ip -vlnv xilinx.com:ip:proc_sys_reset:5.0 ddr4_axi_reset
    }

    if {[llength [get_bd_ports -quiet ddr_axi_aresetn]] != 0} {
        delete_bd_objs [get_bd_ports ddr_axi_aresetn]
    }
    fnic_disconnect_pin_all_nets ddr4_0/c0_ddr4_aresetn
    fnic_connect_bd_pins_if_needed ddr4_0/c0_ddr4_ui_clk ddr4_axi_reset/slowest_sync_clk
    fnic_connect_bd_pins_if_needed ddr4_0/c0_ddr4_ui_clk_sync_rst ddr4_axi_reset/ext_reset_in
    fnic_connect_const_to_pin ddr4_reset_const1_1 1 1 ddr4_axi_reset/dcm_locked
    # proc_sys_reset aux_reset_in is active-low. Tie it high; tying it low
    # keeps peripheral_aresetn/ddr_axi_aresetn asserted forever.
    fnic_reconnect_const_to_pin ddr4_ctrl_const1_1 1 1 ddr4_axi_reset/aux_reset_in
    fnic_reconnect_const_to_pin ddr4_ctrl_const0_1 1 0 ddr4_axi_reset/mb_debug_sys_rst
    fnic_connect_bd_pins_if_needed ddr4_axi_reset/peripheral_aresetn ddr4_0/c0_ddr4_aresetn
    fnic_make_reset_output_external ddr4_axi_reset/peripheral_aresetn ddr_axi_aresetn

    fnic_make_bd_pin_external_renamed ddr4_0/c0_ddr4_ui_clk ddr_ui_clk
    fnic_make_bd_pin_external_renamed ddr4_0/c0_ddr4_ui_clk_sync_rst ddr_ui_clk_sync_rst
    fnic_make_bd_pin_external_renamed ddr4_0/c0_init_calib_complete ddr_init_calib_complete

    # Keep the optional AXI-Lite control port disabled for this stage.
    fnic_connect_const_to_pin ddr4_ctrl_const0_1 1 0 ddr4_0/c0_ddr4_s_axi_ctrl_awvalid
    fnic_connect_const_to_pin ddr4_ctrl_const0_1 1 0 ddr4_0/c0_ddr4_s_axi_ctrl_wvalid
    fnic_connect_const_to_pin ddr4_ctrl_const0_1 1 0 ddr4_0/c0_ddr4_s_axi_ctrl_arvalid
    fnic_connect_const_to_pin ddr4_ctrl_const1_1 1 1 ddr4_0/c0_ddr4_s_axi_ctrl_bready
    fnic_connect_const_to_pin ddr4_ctrl_const1_1 1 1 ddr4_0/c0_ddr4_s_axi_ctrl_rready
    fnic_connect_const_to_pin ddr4_ctrl_const0_32 32 0 ddr4_0/c0_ddr4_s_axi_ctrl_awaddr
    fnic_connect_const_to_pin ddr4_ctrl_const0_32 32 0 ddr4_0/c0_ddr4_s_axi_ctrl_wdata
    fnic_connect_const_to_pin ddr4_ctrl_const0_32 32 0 ddr4_0/c0_ddr4_s_axi_ctrl_araddr

    if {[llength [get_bd_addr_segs -quiet ddr_axi/SEG_ddr4_0_C0_DDR4_ADDRESS_BLOCK]] == 0} {
        create_bd_addr_seg \
            -range 0x100000000 \
            -offset 0x00000000 \
            [get_bd_addr_spaces ddr_axi] \
            [get_bd_addr_segs ddr4_0/C0_DDR4_MEMORY_MAP/C0_DDR4_ADDRESS_BLOCK] \
            SEG_ddr4_0_C0_DDR4_ADDRESS_BLOCK
    }
}
