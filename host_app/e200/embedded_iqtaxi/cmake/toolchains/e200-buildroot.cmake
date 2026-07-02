set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

get_filename_component(_TOOLCHAIN_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(_EMBEDDED_IQTAXI_DIR "${_TOOLCHAIN_DIR}/../.." ABSOLUTE)
get_filename_component(_REPO_ROOT "${_EMBEDDED_IQTAXI_DIR}/../../.." ABSOLUTE)

set(_E200_HOST_DIR "${_REPO_ROOT}/buildroot-xilinx/output/e200/host")
set(_E200_SYSROOT "${_E200_HOST_DIR}/arm-buildroot-linux-gnueabihf/sysroot")

set(CMAKE_C_COMPILER "${_E200_HOST_DIR}/bin/arm-linux-gnueabihf-gcc")
set(CMAKE_CXX_COMPILER "${_E200_HOST_DIR}/bin/arm-linux-gnueabihf-g++")
set(CMAKE_SYSROOT "${_E200_SYSROOT}")

set(CMAKE_FIND_ROOT_PATH "${_E200_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
