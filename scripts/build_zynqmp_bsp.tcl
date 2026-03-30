set hw [lindex $argv 0]
set out_dir [lindex $argv 1]
set repo_dir [lindex $argv 2]
set fsbl_proc [lindex $argv 3]
set pmufw_proc [lindex $argv 4]
set fsbl_stdio [lindex $argv 5]
set pmufw_stdio [lindex $argv 6]

if {$fsbl_stdio eq ""} {
	set fsbl_stdio "psu_uart_0"
}

if {$pmufw_stdio eq ""} {
	set pmufw_stdio $fsbl_stdio
}

proc enable_fsbl_debug {cfg_path} {
	if {![file exists $cfg_path]} {
		return
	}

	set fd [open $cfg_path r]
	set data [read $fd]
	close $fd

	set data [string map [list \
		"#define FSBL_DEBUG_VAL              (0U)" "#define FSBL_DEBUG_VAL              (1U)" \
		"#define FSBL_DEBUG_INFO_VAL         (0U)" "#define FSBL_DEBUG_INFO_VAL         (1U)" \
		"#define FSBL_DEBUG_DETAILED_VAL     (0U)" "#define FSBL_DEBUG_DETAILED_VAL     (1U)" \
	] $data]

	set fd [open $cfg_path w]
	puts -nonewline $fd $data
	close $fd
}

proc rewrite_file {path map_list} {
	if {![file exists $path]} {
		return
	}

	set fd [open $path r]
	set data [read $fd]
	close $fd

	set data [string map $map_list $data]

	set fd [open $path w]
	puts -nonewline $fd $data
	close $fd
}

proc relocate_fsbl_handoff {src_path} {
	if {![file exists $src_path]} {
		return
	}

	# ATF reads the handoff structure address from PMU_GLOBAL.GLOBAL_GEN_STORAGE6,
	# so it does not need to live in the SDK's dedicated .handoff_params window.
	# Put it in .bss instead, which keeps it below BL31's OCM load range.
	rewrite_file $src_path [list \
		{__attribute__((section (".handoff_params")));} {__attribute__((section (".bss.handoff_params")));} \
	]
}

proc uart_baseaddr {inst} {
	switch -- $inst {
		psu_uart_0 { return 0xFF000000 }
		psu_uart_1 { return 0xFF010000 }
		default { error "unsupported stdio peripheral: $inst" }
	}
}

proc configure_stdio {mss_path xparams_path stdin_inst stdout_inst} {
	set stdin_base [format "0x%08X" [uart_baseaddr $stdin_inst]]
	set stdout_base [format "0x%08X" [uart_baseaddr $stdout_inst]]

	rewrite_file $mss_path [list \
		"PARAMETER stdin = psu_uart_0" "PARAMETER stdin = $stdin_inst" \
		"PARAMETER stdin = psu_uart_1" "PARAMETER stdin = $stdin_inst" \
		"PARAMETER stdout = psu_uart_0" "PARAMETER stdout = $stdout_inst" \
		"PARAMETER stdout = psu_uart_1" "PARAMETER stdout = $stdout_inst" \
	]

	rewrite_file $xparams_path [list \
		"#define STDIN_BASEADDRESS 0xFF000000" "#define STDIN_BASEADDRESS $stdin_base" \
		"#define STDIN_BASEADDRESS 0xFF010000" "#define STDIN_BASEADDRESS $stdin_base" \
		"#define STDOUT_BASEADDRESS 0xFF000000" "#define STDOUT_BASEADDRESS $stdout_base" \
		"#define STDOUT_BASEADDRESS 0xFF010000" "#define STDOUT_BASEADDRESS $stdout_base" \
	]
}

proc first_existing {paths} {
	foreach p $paths {
		if {[file exists $p]} {
			return $p
		}
	}
	return ""
}

proc export_elf {src_candidates dst} {
	set src [first_existing $src_candidates]
	if {$src eq ""} {
		error "missing ELF output for $dst"
	}

	file mkdir [file dirname $dst]
	file copy -force $src $dst
}

if {$hw eq "" || $out_dir eq "" || $fsbl_proc eq "" || $pmufw_proc eq ""} {
	puts "usage: xsct build_zynqmp_bsp.tcl <hw.hdf|hw.xsa> <out_dir> <embeddedsw_repo> <fsbl_proc> <pmufw_proc> ?<fsbl_stdio>? ?<pmufw_stdio>?"
	exit 1
}

if {[file exists $out_dir]} {
	file delete -force $out_dir
}
file mkdir $out_dir

setws $out_dir
if {$repo_dir ne ""} {
	if {[llength [info commands repo]] > 0} {
		repo -set $repo_dir
	} elseif {[llength [info commands set_user_repo_path]] > 0} {
		set_user_repo_path $repo_dir
	} elseif {[llength [info commands sdk]] > 0} {
		sdk set_user_repo_path $repo_dir
	} else {
		error "unable to set embeddedsw repo path for xsct"
	}
}

createhw -name hw_0 -hwspec $hw

createapp -name fsbl -app {Zynq MP FSBL} -hwproject hw_0 -proc $fsbl_proc -os standalone -lang C
configapp -app fsbl build-config release

createapp -name pmufw -app {ZynqMP PMU Firmware} -hwproject hw_0 -proc $pmufw_proc -os standalone -lang C
configapp -app pmufw build-config release

enable_fsbl_debug [file join $out_dir hw_0 zynqmp_fsbl xfsbl_config.h]
enable_fsbl_debug [file join $out_dir fsbl src xfsbl_config.h]
relocate_fsbl_handoff [file join $out_dir hw_0 zynqmp_fsbl xfsbl_image_header.c]
relocate_fsbl_handoff [file join $out_dir fsbl src xfsbl_image_header.c]
configure_stdio \
	[file join $out_dir hw_0 zynqmp_fsbl zynqmp_fsbl_bsp system.mss] \
	[file join $out_dir hw_0 zynqmp_fsbl zynqmp_fsbl_bsp psu_cortexa53_0 include xparameters.h] \
	$fsbl_stdio $fsbl_stdio
configure_stdio \
	[file join $out_dir hw_0 zynqmp_pmufw zynqmp_pmufw_bsp system.mss] \
	[file join $out_dir hw_0 zynqmp_pmufw zynqmp_pmufw_bsp psu_pmu_0 include xparameters.h] \
	$pmufw_stdio $pmufw_stdio

exit
