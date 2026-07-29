#!/bin/bash
set -euo pipefail

TB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
HDL_DIR="$(cd "${TB_DIR}/.." && pwd)"
BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "${BUILD_DIR}"' EXIT

iverilog -g2012 -Wall -s tb_m300_flash_stream_fifo \
    -o "${BUILD_DIR}/fifo_tb" \
    "${HDL_DIR}/hdl/flash_update/m300_flash_stream_fifo.v" \
    "${TB_DIR}/tb_m300_flash_stream_fifo.v"
vvp "${BUILD_DIR}/fifo_tb"

iverilog -g2012 -Wall -s tb_update_handler \
    -o "${BUILD_DIR}/handler_tb" \
    "${HDL_DIR}/hdl/flash_update/update_handler.v" \
    "${TB_DIR}/tb_update_handler.v"
vvp "${BUILD_DIR}/handler_tb"

iverilog -g2012 -Wall -s tb_spi_wr_rd_4byte \
    -o "${BUILD_DIR}/spi_tb" \
    "${HDL_DIR}/hdl/flash_controller/spi_wr_rd.v" \
    "${TB_DIR}/tb_spi_wr_rd_4byte.v"
vvp "${BUILD_DIR}/spi_tb"

iverilog -g2012 -Wall -s flash_download \
    -o "${BUILD_DIR}/flash_download_compile" \
    "${TB_DIR}/startupe2_stub.v" \
    "${HDL_DIR}/hdl/flash_controller/spi_wr_rd.v" \
    "${HDL_DIR}/hdl/flash_controller/flash_controller.v" \
    "${HDL_DIR}/hdl/flash_update/m300_flash_stream_fifo.v" \
    "${HDL_DIR}/hdl/flash_update/update_handler.v" \
    "${HDL_DIR}/hdl/flash_update/flash_download.v"

echo "PASS flash_download compile"
