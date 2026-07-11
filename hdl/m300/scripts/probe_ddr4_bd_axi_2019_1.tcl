set script_dir [file dirname [file normalize [info script]]]
set work_dir [file normalize [file join $script_dir ../.tmp_probe_ddr4_bd]]
file delete -force $work_dir
file mkdir $work_dir

create_project -force probe_ddr4_bd $work_dir -part xcku5p-ffvb676-1-i
create_bd_design probe_bd

set parts [list \
    MT40A512M8RH-075E \
    MT40A1G8PM-075E \
    MT40A256M16GE-075E \
    EDY4016AABG-DR-F \
    MT40A512M16HA-075E \
    MT40A1G16WBU-083E \
]

foreach mempart $parts {
    puts "=== DDR4 probe part=$mempart ==="
    catch {delete_bd_objs [get_bd_cells -quiet ddr4_0]}
    create_bd_cell -type ip -vlnv xilinx.com:ip:ddr4:2.2 ddr4_0
    set rc [catch {
        set_property -dict [list \
            CONFIG.C0_DDR4_BOARD_INTERFACE {Custom} \
            CONFIG.C0_CLOCK_BOARD_INTERFACE {Custom} \
            CONFIG.RESET_BOARD_INTERFACE {Custom} \
            CONFIG.Phy_Only {Complete_Memory_Controller} \
            CONFIG.C0.DDR4_TimePeriod {833} \
            CONFIG.C0.DDR4_InputClockPeriod {4998} \
            CONFIG.C0.DDR4_PhyClockRatio {4:1} \
            CONFIG.C0.DDR4_MemoryType {Components} \
            CONFIG.C0.DDR4_MemoryPart $mempart \
            CONFIG.C0.DDR4_Slot {Single} \
            CONFIG.C0.DDR4_MemoryVoltage {1.2V} \
            CONFIG.C0.DDR4_DataWidth {72} \
            CONFIG.C0.DDR4_AxiSelection {true} \
            CONFIG.C0.DDR4_AxiDataWidth {256} \
            CONFIG.C0.DDR4_AxiIDWidth {4} \
            CONFIG.C0.DDR4_AxiNarrowBurst {false} \
            CONFIG.C0.DDR4_AxiArbitrationScheme {RD_PRI_REG} \
        ] [get_bd_cells ddr4_0]
    } msg]
    if {$rc != 0} {
        puts "base_config_error: $msg"
    } else {
        set cell [get_bd_cells ddr4_0]
        puts "Ecc=[get_property CONFIG.C0.DDR4_Ecc $cell]"
        puts "DataMask=[get_property CONFIG.C0.DDR4_DataMask $cell]"
        puts "AxiAddressWidth=[get_property CONFIG.C0.DDR4_AxiAddressWidth $cell]"
        puts "AxiDataWidth=[get_property CONFIG.C0.DDR4_AxiDataWidth $cell]"
        puts "DQWidth=[get_property CONFIG.C0.DDR4_DataWidth $cell]"
        puts "intf_pins=[join [get_bd_intf_pins -quiet ddr4_0/*] { }]"
        puts "pins=[join [lsort [get_bd_pins -quiet ddr4_0/*]] { }]"
        foreach ecc_val {false true} {
            foreach dm_val {DM_NO_DBI NO_DM_NO_DBI NO_DM_DBI_RD NO_DM_DBI_WR NO_DM_DBI_WR_RD} {
                set rc2 [catch {
                    set_property -dict [list \
                        CONFIG.C0.DDR4_Ecc $ecc_val \
                        CONFIG.C0.DDR4_DataMask $dm_val \
                    ] $cell
                } msg2]
                if {$rc2 == 0} {
                    puts "try ecc=$ecc_val dm=$dm_val OK -> Ecc=[get_property CONFIG.C0.DDR4_Ecc $cell] DataMask=[get_property CONFIG.C0.DDR4_DataMask $cell]"
                } else {
                    puts "try ecc=$ecc_val dm=$dm_val FAIL: $msg2"
                }
            }
        }
    }
}

close_project
