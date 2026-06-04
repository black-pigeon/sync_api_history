#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
PROJECT_DIR=$(cd "${SCRIPT_DIR}/../.." && pwd)
ROOT_DIR=$(cd "${PROJECT_DIR}/../../.." && pwd)
XILINX_VIVADO=${XILINX_VIVADO:-/opt/Xilinx/Vivado/2019.1}
XSIM_EXPORT_DIR="${SCRIPT_DIR}/xilinx_ddr4_xsim/design_1/xsim"
BUILD_DIR="${SCRIPT_DIR}/build/ddr4_model_xsim"
DDR4_MODEL_DIR="${XILINX_VIVADO}/data/ip/xilinx/ddr4_v2_2/data/dlib/ultrascale/ddr4_sdram/tb/ddr4_model"
DDR4_TB_DIR="${XILINX_VIVADO}/data/ip/xilinx/ddr4_v2_2/data/dlib/ultrascale/ddr4_sdram/tb"

TOTAL_BYTES=${TOTAL_BYTES:-4194304}
PACKET_BYTES=${PACKET_BYTES:-32768}
RUNTIME_US=${RUNTIME_US:-20000}

mkdir -p "${BUILD_DIR}"
rm -rf "${BUILD_DIR}/xsim.dir" "${BUILD_DIR}"/*.log "${BUILD_DIR}"/*.jou "${BUILD_DIR}"/*.pb "${BUILD_DIR}"/*.wdb

cd "${BUILD_DIR}"

cp "${XSIM_EXPORT_DIR}/vlog.prj" ./vlog.prj
cp "${XSIM_EXPORT_DIR}/vhdl.prj" ./vhdl.prj
cp "${XSIM_EXPORT_DIR}/glbl.v" ./glbl.v
cp "${XSIM_EXPORT_DIR}/xsim.ini" ./xsim.ini
sed -i 's#../../../../../fnic_xdma_2019_1#../../../../fnic_xdma_2019_1#g' ./vlog.prj ./vhdl.prj

{
    printf '`ifndef FNIC_DDR4_SDRAM_MODEL_WRAPPER_SV\n'
    printf '`define FNIC_DDR4_SDRAM_MODEL_WRAPPER_SV\n'
    sed -n '/^`define DDR4_16G_X8/,$p' "${DDR4_TB_DIR}/ddr4_sdram_model_wrapper.sv"
    printf '`endif\n'
} > ./ddr4_sdram_model_wrapper.sv

"${XILINX_VIVADO}/bin/xvlog" --relax --initfile xsim.ini \
    -d SIMULATION -d SKIP_SIM_INIT_DELAY \
    -i "${DDR4_MODEL_DIR}" \
    -prj vlog.prj 2>&1 | tee compile_vlog.log

"${XILINX_VIVADO}/bin/xvhdl" --relax --initfile xsim.ini \
    -prj vhdl.prj 2>&1 | tee compile_vhdl.log

"${XILINX_VIVADO}/bin/xvlog" --relax --initfile xsim.ini --work xil_defaultlib \
    -sv -d SIMULATION -d SKIP_SIM_INIT_DELAY \
    -i "." \
    -i "${DDR4_MODEL_DIR}" \
    "${PROJECT_DIR}/fnic_xdma_2019_1/fnic_xdma_2019_1.srcs/sources_1/ip/ila_1/ila_1_stub.v" \
    "${PROJECT_DIR}/hdl/fnic_axis_fifo_256.v" \
    "${PROJECT_DIR}/hdl/fnic_ddr_axis_fifo_256.v" \
    "./ddr4_sdram_model_wrapper.sv" \
    "${SCRIPT_DIR}/tb_fnic_ddr4_model_axis_fifo_256.sv" \
    2>&1 | tee compile_tb.log

"${XILINX_VIVADO}/bin/xelab" --relax --debug typical --mt auto --initfile xsim.ini \
    -L xil_defaultlib \
    -L xpm \
    -L gtwizard_ultrascale_v1_7_6 \
    -L fifo_generator_v13_2_4 \
    -L blk_mem_gen_v8_4_3 \
    -L xdma_v4_1_3 \
    -L xlconstant_v1_1_6 \
    -L microblaze_v11_0_1 \
    -L lib_cdc_v1_0_2 \
    -L proc_sys_reset_v5_0_13 \
    -L lmb_v10_v3_0_9 \
    -L lmb_bram_if_cntlr_v4_0_16 \
    -L iomodule_v3_1_4 \
    -L unisims_ver \
    -L unimacro_ver \
    -L secureip \
    --snapshot tb_fnic_ddr4_model_axis_fifo_256 \
    xil_defaultlib.tb_fnic_ddr4_model_axis_fifo_256 \
    xil_defaultlib.glbl \
    -log elaborate.log

cat > run.tcl <<EOF
run ${RUNTIME_US} us
quit
EOF

"${XILINX_VIVADO}/bin/xsim" tb_fnic_ddr4_model_axis_fifo_256 \
    --initfile xsim.ini \
    -testplusarg TOTAL_BYTES="${TOTAL_BYTES}" \
    -testplusarg PACKET_BYTES="${PACKET_BYTES}" \
    -tclbatch run.tcl \
    -log simulate.log
