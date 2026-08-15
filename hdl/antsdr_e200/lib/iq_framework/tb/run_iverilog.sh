#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
rtl_dir=$(CDPATH= cd -- "$script_dir/.." && pwd)
fifo_dir=$(CDPATH= cd -- "$rtl_dir/../external/lib/fifo" && pwd)
tmp_dir=$(mktemp -d /tmp/e200-iqtaxi-tb.XXXXXX)

cleanup() {
	rm -rf "$tmp_dir"
}
trap cleanup EXIT HUP INT TERM

common_rtl="
$rtl_dir/custom_tx_control.v
$rtl_dir/custom_tx_frame_unpacke.v
$rtl_dir/custom_tx_deframer.v
$rtl_dir/time_compare.v
$fifo_dir/axi_fifo.v
$fifo_dir/axi_fifo_short.v
"

upack_rtl="
$rtl_dir/custom_tx_upack.v
$rtl_dir/util_upack2/util_upack2.v
$rtl_dir/util_upack2/util_upack2_impl.v
$rtl_dir/util_pack_common/pack_shell.v
$rtl_dir/util_pack_common/pack_network.v
$rtl_dir/util_pack_common/pack_interconnect.v
$rtl_dir/util_pack_common/pack_ctrl.v
$rtl_dir/util_pack_common/ad_perfect_shuffle.v
"

# The ADI pack_interconnect RTL uses "interconnect" as an identifier.  It is
# legal in the Vivado Verilog flow but became a keyword in newer SystemVerilog,
# so select the compatible Icarus language generation for this regression.
iverilog -g2005-sv -s custom_tx_burst_tb \
	-o "$tmp_dir/custom_tx_burst_tb.vvp" \
	"$script_dir/custom_tx_burst_tb.sv" $common_rtl
vvp "$tmp_dir/custom_tx_burst_tb.vvp"

iverilog -g2005-sv -s custom_tx_real_upack_tb \
	-o "$tmp_dir/custom_tx_real_upack_tb.vvp" \
	"$script_dir/custom_tx_real_upack_tb.sv" $common_rtl $upack_rtl
vvp "$tmp_dir/custom_tx_real_upack_tb.vvp"

iverilog -g2005-sv -s tx_fc_gen_tb \
	-o "$tmp_dir/tx_fc_gen_tb.vvp" \
	"$script_dir/tx_fc_gen_tb.sv" "$rtl_dir/tx_fc_gen.v"
vvp "$tmp_dir/tx_fc_gen_tb.vvp"
