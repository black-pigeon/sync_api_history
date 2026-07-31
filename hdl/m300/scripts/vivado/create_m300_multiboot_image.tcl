if {$argc < 3} {
    puts stderr "usage: create_m300_multiboot_image.tcl <golden.bit> <update.bit> <output_base> ?interface? ?size_mb? ?update_offset? ?update_bin?"
    exit 2
}

set golden_bit [file normalize [lindex $argv 0]]
set update_bit [file normalize [lindex $argv 1]]
set output_base [file normalize [lindex $argv 2]]
set cfgmem_interface "SPIx4"
set cfgmem_size_mb 32
set update_offset 0x00a00000
set update_bin [file join [file dirname $output_base] "m300_update.bin"]

if {$argc >= 4 && [lindex $argv 3] ne ""} {
    set cfgmem_interface [lindex $argv 3]
}
if {$argc >= 5 && [lindex $argv 4] ne ""} {
    set cfgmem_size_mb [lindex $argv 4]
}
if {$argc >= 6 && [lindex $argv 5] ne ""} {
    set update_offset [lindex $argv 5]
}
if {$argc >= 7 && [lindex $argv 6] ne ""} {
    set update_bin [file normalize [lindex $argv 6]]
}

foreach input_file [list $golden_bit $update_bit] {
    if {![file exists $input_file]} {
        puts stderr "missing bitstream: $input_file"
        exit 1
    }
}

set update_offset_value [expr {$update_offset}]
set flash_bytes [expr {$cfgmem_size_mb * 1024 * 1024}]
if {$cfgmem_size_mb <= 0} {
    puts stderr "configuration memory size must be positive"
    exit 1
}
if {[file size $golden_bit] > $update_offset_value} {
    puts stderr "Golden bitstream ([file size $golden_bit] bytes) overlaps Update slot at $update_offset"
    exit 1
}
if {$update_offset_value + [file size $update_bit] > $flash_bytes} {
    puts stderr "Update bitstream exceeds ${cfgmem_size_mb} MiB flash at offset $update_offset"
    exit 1
}

file mkdir [file dirname $output_base]
file mkdir [file dirname $update_bin]
set load_bits "up 0x00000000 $golden_bit up $update_offset $update_bit"

write_cfgmem -force -format bin -interface $cfgmem_interface \
    -size $cfgmem_size_mb -loadbit $load_bits "${output_base}.bin"
write_cfgmem -force -format mcs -interface $cfgmem_interface \
    -size $cfgmem_size_mb -loadbit $load_bits "${output_base}.mcs"

# This file starts at offset zero on the host.  The updater writes its first
# byte to UPDATE_OFFSET; do not send the combined BIN through h2c_1.
write_cfgmem -force -format bin -interface $cfgmem_interface \
    -size $cfgmem_size_mb -loadbit "up 0x00000000 $update_bit" $update_bin

# The RTL programs 256-byte pages and pauses every 4 KiB for a host ACK.  Pad
# to the handshake boundary so every XDMA transfer is a complete 4 KiB block.
set update_bin_size [file size $update_bin]
set update_bin_padding [expr {(4096 - ($update_bin_size % 4096)) % 4096}]
if {$update_bin_padding != 0} {
    set update_fd [open $update_bin "ab"]
    fconfigure $update_fd -translation binary
    puts -nonewline $update_fd [binary format H* [string repeat "ff" $update_bin_padding]]
    close $update_fd
}

puts "M300 MultiBoot images:"
puts "  ${output_base}.bin"
puts "  ${output_base}.mcs"
puts "  $update_bin (online update, [file size $update_bin] bytes)"
puts "  Golden: 0x00000000 $golden_bit"
puts "  Update: $update_offset $update_bit"
puts "  Flash:  $cfgmem_size_mb MiB"
