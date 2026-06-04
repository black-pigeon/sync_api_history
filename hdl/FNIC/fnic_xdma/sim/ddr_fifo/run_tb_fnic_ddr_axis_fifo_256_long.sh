#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
PROJECT_DIR=$(cd "${SCRIPT_DIR}/../.." && pwd)
BUILD_DIR="${SCRIPT_DIR}/build"

TOTAL_BYTES=${TOTAL_BYTES:-4194304}
PACKET_BYTES=${PACKET_BYTES:-32768}

mkdir -p "${BUILD_DIR}"

iverilog -g2012 -Wall \
    -o "${BUILD_DIR}/tb_fnic_ddr_axis_fifo_256_long.vvp" \
    "${PROJECT_DIR}/fnic_xdma_2019_1/fnic_xdma_2019_1.srcs/sources_1/ip/ila_1/ila_1_stub.v" \
    "${PROJECT_DIR}/hdl/fnic_axis_fifo_256.v" \
    "${PROJECT_DIR}/hdl/fnic_ddr_axis_fifo_256.v" \
    "${SCRIPT_DIR}/fnic_axi_ram_256_model.v" \
    "${SCRIPT_DIR}/tb_fnic_ddr_axis_fifo_256_long.v"

vvp "${BUILD_DIR}/tb_fnic_ddr_axis_fifo_256_long.vvp" \
    +TOTAL_BYTES="${TOTAL_BYTES}" \
    +PACKET_BYTES="${PACKET_BYTES}"
