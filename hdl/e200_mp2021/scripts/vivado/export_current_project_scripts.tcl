if {$argc < 4} {
  puts "usage: export_current_project_scripts.tcl <project.xpr> <out_dir> <apply:0|1> <hdl_dir> ?ip_dir?"
  exit 2
}

set project_file [file normalize [lindex $argv 0]]
set out_dir      [file normalize [lindex $argv 1]]
set apply        [lindex $argv 2]
set hdl_dir      [file normalize [lindex $argv 3]]
if {$argc >= 5} {
  set ip_dir [file normalize [lindex $argv 4]]
} else {
  set ip_dir [file normalize [file join $hdl_dir "ip_repo"]]
}
set external_dir [file normalize [file join $hdl_dir "lib" "external"]]

proc e200_path_is_under {path root} {
  set path [string map {\\ /} [file normalize $path]]
  set root [string trimright [string map {\\ /} [file normalize $root]] /]
  return [expr {$path eq $root || [string first "${root}/" $path] == 0}]
}

proc e200_relative_to {path root} {
  set path [string map {\\ /} [file normalize $path]]
  set root [string trimright [string map {\\ /} [file normalize $root]] /]
  if {$path eq $root} {
    return ""
  }
  return [string range $path [expr {[string length $root] + 1}] end]
}

proc e200_should_export_relpath {rel allowed_exts} {
  set rel [string map {\\ /} $rel]
  if {[string match "vivado/project/*" $rel]} {
    return 0
  }
  if {[string match "scripts/vivado/generated/*" $rel]} {
    return 0
  }
  if {[string match "artifacts/*" $rel]} {
    return 0
  }
  if {[string match "*.runs/*" $rel] ||
      [string match "*.gen/*" $rel] ||
      [string match "*.cache/*" $rel] ||
      [string match "*.hw/*" $rel] ||
      [string match "*.ip_user_files/*" $rel] ||
      [string match "*.sim/*" $rel] ||
      [string match "*.srcs/sources_1/bd/*/ip/*" $rel] ||
      [string match "*.srcs/sources_1/bd/*/hw_handoff/*" $rel] ||
      [string match "*.srcs/sources_1/bd/*/ui/*" $rel] ||
      [string match "*.srcs/constrs_1/*" $rel] ||
      [string match "*.tmp/*" $rel]} {
    return 0
  }

  set ext [string tolower [file extension $rel]]

  if {[string match "ip_repo/*" $rel]} {
    if {$ext eq ".xci" || $ext eq ".xcix"} {
      return [expr {[lsearch -exact $allowed_exts $ext] >= 0}]
    }
    if {[string match "ip_repo/*/component.xml" $rel] ||
        [string match "ip_repo/*/hdl/*" $rel] ||
        [string match "ip_repo/*/src/*" $rel] ||
        [string match "ip_repo/*/xgui/*" $rel] ||
        [string match "ip_repo/*/bd/*" $rel]} {
      return [expr {[lsearch -exact $allowed_exts $ext] >= 0}]
    }
    return 0
  }

  return [expr {[lsearch -exact $allowed_exts $ext] >= 0}]
}

proc e200_collect_fileset_relpaths {fileset hdl_dir allowed_exts} {
  set out [list]
  foreach f [get_files -quiet -of_objects [get_filesets $fileset]] {
    set nf [file normalize $f]
    if {![e200_path_is_under $nf $hdl_dir]} {
      continue
    }
    set rel [e200_relative_to $nf $hdl_dir]
    if {![e200_should_export_relpath $rel $allowed_exts]} {
      continue
    }
    lappend out $rel
  }
  return [lsort -unique $out]
}

proc e200_collect_and_stage_fileset_relpaths {fileset hdl_dir allowed_exts external_dir} {
  set out [list]
  set external_root_patterns [list \
    "/home/wcc/mp_demo/SDR/CM200G/demo/libantsdr_hdl/src/" \
    "/home/wcc/mp_demo/SDR/CM200G/demo/libantsdr_hdl/" \
  ]

  foreach f [get_files -quiet -of_objects [get_filesets $fileset]] {
    set nf [file normalize $f]

    if {[e200_path_is_under $nf $hdl_dir]} {
      set rel [e200_relative_to $nf $hdl_dir]
      if {[e200_should_export_relpath $rel $allowed_exts]} {
        lappend out $rel
      }
      continue
    }

    set matched_root ""
    foreach root $external_root_patterns {
      set nroot [file normalize $root]
      if {[e200_path_is_under $nf $nroot]} {
        set matched_root $nroot
        break
      }
    }
    if {$matched_root eq ""} {
      puts "WARNING: skipping source outside HDL tree: $nf"
      continue
    }

    set ext [string tolower [file extension $nf]]
    if {[lsearch -exact $allowed_exts $ext] < 0} {
      if {![($ext eq "" && [lsearch -exact $allowed_exts ".ngc"] >= 0)]} {
        continue
      }
    }

    set ext_rel [e200_relative_to $nf $matched_root]
    set dest_rel [file join "lib" "external" $ext_rel]
    set dest_file [file join $hdl_dir $dest_rel]
    file mkdir [file dirname $dest_file]
    if {![file exists $dest_file] || [file mtime $nf] > [file mtime $dest_file]} {
      file copy -force $nf $dest_file
    }
    lappend out [string map {\\ /} $dest_rel]
  }

  return [lsort -unique $out]
}

proc e200_is_bd_generated_ip {path hdl_dir} {
  set rel [e200_relative_to $path $hdl_dir]
  set rel [string map {\\ /} $rel]
  return [expr {[string match "*.srcs/sources_1/bd/*/ip/*" $rel] ||
                [string match "*.gen/sources_1/bd/*/ip/*" $rel]}]
}

proc e200_stage_project_ip_files {hdl_dir ip_dir} {
  set out [list]
  foreach f [get_files -quiet -filter {FILE_TYPE == "IP"}] {
    set nf [file normalize $f]
    set ext [string tolower [file extension $nf]]
    if {$ext ne ".xci" && $ext ne ".xcix"} {
      continue
    }

    if {[e200_path_is_under $nf [file join $hdl_dir "ip_repo"]]} {
      lappend out [e200_relative_to $nf $hdl_dir]
      continue
    }

    if {![e200_path_is_under $nf $hdl_dir]} {
      puts "WARNING: skipping IP outside HDL tree: $nf"
      continue
    }

    if {[e200_is_bd_generated_ip $nf $hdl_dir]} {
      continue
    }

    set ip_name [file rootname [file tail $nf]]
    set dest_dir [file join $ip_dir $ip_name]
    set dest_file [file join $dest_dir "${ip_name}${ext}"]
    file mkdir $dest_dir

    if {[file normalize $nf] ne [file normalize $dest_file]} {
      file copy -force $nf $dest_file
      puts "Exported project IP:"
      puts "  $nf"
      puts "  -> $dest_file"
    }

    if {[e200_path_is_under $dest_file $hdl_dir]} {
      lappend out [e200_relative_to $dest_file $hdl_dir]
    } else {
      lappend out [string map {\\ /} [file normalize $dest_file]]
    }
  }
  return [lsort -unique $out]
}

proc e200_write_rel_list {fp var_name relpaths} {
  puts $fp "set ${var_name} \[list \\"
  foreach rel $relpaths {
    puts $fp "  \"$rel\" \\"
  }
  puts $fp "\]"
}

proc e200_write_sources_tcl {path source_relpaths ip_relpaths constraint_relpaths} {
  set fp [open $path w]
  puts $fp "# Generated by export_current_project_scripts.tcl from the current Vivado project."
  puts $fp "# Do not edit this file by hand; open the Vivado project, update filesets, then rerun:"
  puts $fp "#   hdl/e200_mp2021/scripts/export_current_project_scripts.sh --apply"
  puts $fp ""
  puts $fp "if {!\[info exists root_dir\]} {"
  puts $fp "  set script_dir \[file normalize \[file dirname \[info script\]\]\]"
  puts $fp "  set root_dir   \[file normalize \[file join \$script_dir \"..\" \"..\"\]\]"
  puts $fp "}"
  puts $fp ""
  puts $fp "proc e200_add_rel_files {fileset root_dir relpaths args} {"
  puts $fp "  if {\[llength \$relpaths\] == 0} {"
  puts $fp "    return"
  puts $fp "  }"
  puts $fp "  set files \[list\]"
  puts $fp "  foreach rel \$relpaths {"
  puts $fp "    lappend files \[file join \$root_dir \$rel\]"
  puts $fp "  }"
  puts $fp "  add_files -fileset \$fileset {*}\$args \$files"
  puts $fp "}"
  puts $fp ""
  e200_write_rel_list $fp "e200_source_rel_files" $source_relpaths
  puts $fp ""
  e200_write_rel_list $fp "e200_ip_rel_files" $ip_relpaths
  puts $fp ""
  e200_write_rel_list $fp "e200_constraint_rel_files" $constraint_relpaths
  puts $fp ""
  puts $fp "e200_add_rel_files sources_1 \$root_dir \$e200_source_rel_files -norecurse"
  puts $fp "e200_add_rel_files sources_1 \$root_dir \$e200_ip_rel_files"
  puts $fp "e200_add_rel_files constrs_1 \$root_dir \$e200_constraint_rel_files -norecurse"
  close $fp
}

if {![file exists $project_file]} {
  puts stderr "missing Vivado project: $project_file"
  exit 1
}

file mkdir $out_dir
open_project $project_file

set bd_files_all [get_files -quiet -filter {FILE_TYPE == "Block Designs"}]
set bd_files [list]
foreach bd $bd_files_all {
  set rel [string map {\\ /} [e200_relative_to $bd $hdl_dir]]
  if {[string match "*.srcs/sources_1/bd/*/*.bd" $rel]} {
    lappend bd_files $bd
  }
}
if {[llength $bd_files] != 1} {
  puts stderr "expected exactly one top-level block design, found [llength $bd_files]: $bd_files"
  puts stderr "all block designs: $bd_files_all"
  exit 1
}

set bd_file [lindex $bd_files 0]
open_bd_design $bd_file
set bd_name [get_property NAME [current_bd_design]]

set generated_bd_tcl [file join $out_dir "create_${bd_name}.tcl"]
set generated_sources_tcl [file join $out_dir "create_e200_fmql_gc080x_sources.tcl"]
write_bd_tcl -force $generated_bd_tcl

set source_relpaths [e200_collect_and_stage_fileset_relpaths sources_1 $hdl_dir [list ".v" ".sv" ".vh" ".vhd" ".vhdl" ".coe" ".mem" ".mif" ".ngc" ".json"] $external_dir]
set ip_relpaths [concat \
  [e200_collect_fileset_relpaths sources_1 $hdl_dir [list ".xci" ".xcix"]] \
  [e200_stage_project_ip_files $hdl_dir $ip_dir] \
]
set ip_relpaths [lsort -unique $ip_relpaths]

set constraint_relpaths [e200_collect_fileset_relpaths constrs_1 $hdl_dir [list ".xdc"]]
set canonical_constraints [list "xdc/pin.xdc" "xdc/timing.xdc"]
foreach rel $canonical_constraints {
  if {[file exists [file join $hdl_dir $rel]]} {
    set constraint_relpaths [linsert $constraint_relpaths end $rel]
  }
}
set constraint_relpaths [lsort -unique $constraint_relpaths]

e200_write_sources_tcl $generated_sources_tcl $source_relpaths $ip_relpaths $constraint_relpaths

set report_file [file join $out_dir "PROJECT_STATE.txt"]
set fp [open $report_file w]
puts $fp "project_file=$project_file"
puts $fp "project_name=[get_property NAME [current_project]]"
puts $fp "project_part=[get_property PART [current_project]]"
puts $fp "top=[get_property top [get_filesets sources_1]]"
puts $fp "block_design=$bd_file"
puts $fp "generated_bd_tcl=$generated_bd_tcl"
puts $fp "generated_sources_tcl=$generated_sources_tcl"
puts $fp ""
puts $fp "exported_source_rel_files:"
foreach f $source_relpaths {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "exported_ip_rel_files:"
foreach f $ip_relpaths {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "exported_constraint_rel_files:"
foreach f $constraint_relpaths {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "source_files:"
foreach f [lsort [get_files -quiet -of_objects [get_filesets sources_1]]] {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "constraint_files:"
foreach f [lsort [get_files -quiet -of_objects [get_filesets constrs_1]]] {
  puts $fp "  $f"
}
puts $fp ""
puts $fp "ip_files:"
foreach f [lsort [get_files -quiet -filter {FILE_TYPE == "IP"}]] {
  puts $fp "  $f"
}
close $fp

puts "Generated:"
puts "  $generated_bd_tcl"
puts "  $generated_sources_tcl"
puts "  $report_file"

if {$apply eq "1"} {
  set target [file join $hdl_dir "scripts" "vivado" "create_e200_fmql_gc080x_bd.tcl"]
  if {[file exists $target]} {
    set backup "${target}.bak"
    file copy -force $target $backup
    puts "Backup:"
    puts "  $backup"
  }
  file copy -force $generated_bd_tcl $target
  puts "Applied:"
  puts "  $target"

  set sources_target [file join $hdl_dir "scripts" "vivado" "create_e200_fmql_gc080x_sources.tcl"]
  if {[file exists $sources_target]} {
    set sources_backup "${sources_target}.bak"
    file copy -force $sources_target $sources_backup
    puts "Backup:"
    puts "  $sources_backup"
  }
  file copy -force $generated_sources_tcl $sources_target
  puts "Applied:"
  puts "  $sources_target"
} else {
  puts ""
  puts "Review the generated Tcl first. To replace create_e200_fmql_gc080x_bd.tcl and create_e200_fmql_gc080x_sources.tcl, rerun with --apply."
}
