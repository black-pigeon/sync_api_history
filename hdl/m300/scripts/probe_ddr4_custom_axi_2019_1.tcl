set script_dir [file dirname [file normalize [info script]]]
set repo_dir [file normalize [file join $script_dir ../..]]
set custom_parts [file normalize [file join $repo_dir fnic_xdma/data/ddr4_custom_parts_fnic.csv]]
set proj_dir [file normalize [file join $repo_dir fnic_xdma/.tmp_probe_ddr4_custom_axi]]

file delete -force $proj_dir
create_project probe_ddr4_custom_axi $proj_dir -part xcku5p-ffvb676-2-e
create_bd_design design_1

create_bd_cell -type ip -vlnv xilinx.com:ip:ddr4:2.2 ddr4_0

set base_props [list \
    CONFIG.C0_DDR4_BOARD_INTERFACE {Custom} \
    CONFIG.C0_CLOCK_BOARD_INTERFACE {Custom} \
    CONFIG.RESET_BOARD_INTERFACE {Custom} \
    CONFIG.Phy_Only {Complete_Memory_Controller} \
    CONFIG.C0.DDR4_TimePeriod {833} \
    CONFIG.C0.DDR4_InputClockPeriod {4998} \
    CONFIG.C0.DDR4_PhyClockRatio {4:1} \
    CONFIG.C0.DDR4_MemoryType {Components} \
    CONFIG.C0.DDR4_isCustom {true} \
    CONFIG.C0.DDR4_CustomParts $custom_parts \
    CONFIG.C0.DDR4_MemoryPart {MT40A512M16LY-062E} \
    CONFIG.C0.DDR4_Slot {Single} \
    CONFIG.C0.DDR4_MemoryVoltage {1.2V} \
    CONFIG.C0.DDR4_DataWidth {72} \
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
]

set tries {
    {ecc_false_dm CONFIG.C0.DDR4_Ecc false CONFIG.C0.DDR4_DataMask DM_NO_DBI}
    {ecc_true_no_dm CONFIG.C0.DDR4_Ecc true CONFIG.C0.DDR4_DataMask NO_DM_NO_DBI}
    {ecc_true_dm CONFIG.C0.DDR4_Ecc true CONFIG.C0.DDR4_DataMask DM_NO_DBI}
}

foreach try $tries {
    set name [lindex $try 0]
    puts "==== TRY $name ===="
    set props $base_props
    lappend props [lindex $try 1] [lindex $try 2] [lindex $try 3] [lindex $try 4]
    set ok [catch {
        set_property -dict $props [get_bd_cells ddr4_0]
        validate_bd_design
    } err]
    if {$ok} {
        puts "RESULT $name FAIL: $err"
    } else {
        puts "RESULT $name OK"
        puts "MemoryPart=[get_property CONFIG.C0.DDR4_MemoryPart [get_bd_cells ddr4_0]]"
        puts "isCustom=[get_property CONFIG.C0.DDR4_isCustom [get_bd_cells ddr4_0]]"
        puts "CustomParts=[get_property CONFIG.C0.DDR4_CustomParts [get_bd_cells ddr4_0]]"
        puts "DataWidth=[get_property CONFIG.C0.DDR4_DataWidth [get_bd_cells ddr4_0]]"
        puts "DataMask=[get_property CONFIG.C0.DDR4_DataMask [get_bd_cells ddr4_0]]"
        puts "Ecc=[get_property CONFIG.C0.DDR4_Ecc [get_bd_cells ddr4_0]]"
        puts "AxiSelection=[get_property CONFIG.C0.DDR4_AxiSelection [get_bd_cells ddr4_0]]"
        puts "AxiDataWidth=[get_property CONFIG.C0.DDR4_AxiDataWidth [get_bd_cells ddr4_0]]"
    }
}
