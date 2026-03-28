set hw [lindex $argv 0]
set out_dir [lindex $argv 1]
set repo_dir [lindex $argv 2]
set fsbl_proc [lindex $argv 3]
set pmufw_proc [lindex $argv 4]

proc enable_fsbl_debug {cfg_path} {
	if {![file exists $cfg_path]} {
		return
	}

	set fd [open $cfg_path r]
	set data [read $fd]
	close $fd

	set data [string map [list \
		"#define FSBL_DEBUG_VAL              (0U)" "#define FSBL_DEBUG_VAL              (0U)" \
		"#define FSBL_DEBUG_INFO_VAL         (0U)" "#define FSBL_DEBUG_INFO_VAL         (1U)" \
		"#define FSBL_DEBUG_DETAILED_VAL     (0U)" "#define FSBL_DEBUG_DETAILED_VAL     (0U)" \
	] $data]

	set fd [open $cfg_path w]
	puts -nonewline $fd $data
	close $fd
}

proc relocate_fsbl_handoff {lscript_path} {
	if {![file exists $lscript_path]} {
		return
	}

	set fd [open $lscript_path r]
	set data [read $fd]
	close $fd

	# BL31's PT_LOAD segment starts at 0xFFFE0000 even though its entry point is
	# 0xFFFEA000, so the SDK default handoff buffer at 0xFFFE9E00 gets clobbered.
	# Move the handoff section below 0xFFFE0000 but still inside FSBL OCM space.
	regsub {psu_ocm_ram_1_S_AXI_BASEADDR\s*: ORIGIN = 0xFFFE9E00, LENGTH = 0x00000200} \
		$data \
		{psu_ocm_ram_1_S_AXI_BASEADDR : ORIGIN = 0xFFFDFE00, LENGTH = 0x00000200} \
		data

	set fd [open $lscript_path w]
	puts -nonewline $fd $data
	close $fd
}

if {$hw eq "" || $out_dir eq "" || $fsbl_proc eq "" || $pmufw_proc eq ""} {
	puts "usage: xsct build_zynqmp_bsp.tcl <hw.hdf|hw.xsa> <out_dir> <embeddedsw_repo> <fsbl_proc> <pmufw_proc>"
	exit 1
}

if {[file exists $out_dir]} {
	file delete -force $out_dir
}
file mkdir $out_dir

setws $out_dir
if {$repo_dir ne ""} {
	set_user_repo_path $repo_dir
}

createhw -name hw_0 -hwspec $hw

createapp -name fsbl -app {Zynq MP FSBL} -hwproject hw_0 -proc $fsbl_proc -os standalone -lang C
configapp -app fsbl build-config release
enable_fsbl_debug [file join $out_dir fsbl src xfsbl_config.h]
relocate_fsbl_handoff [file join $out_dir fsbl src lscript.ld]
projects -build -type bsp -name fsbl_bsp
projects -build -type app -name fsbl

createapp -name pmufw -app {ZynqMP PMU Firmware} -hwproject hw_0 -proc $pmufw_proc -os standalone -lang C
configapp -app pmufw build-config release
projects -build -type bsp -name pmufw_bsp
projects -build -type app -name pmufw

if {![file exists [file join $out_dir fsbl Release fsbl.elf]]} {
	error "fsbl build did not produce $out_dir/fsbl/Release/fsbl.elf"
}

if {![file exists [file join $out_dir pmufw Release pmufw.elf]]} {
	error "pmufw build did not produce $out_dir/pmufw/Release/pmufw.elf"
}

exit
