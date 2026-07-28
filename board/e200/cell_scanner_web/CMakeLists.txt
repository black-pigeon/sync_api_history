cmake_minimum_required(VERSION 3.13)

project(e200_cell_scanner_cli LANGUAGES CXX)

set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../..")
set(EMBEDDED_IQTAXI_SOURCE_DIR "${REPO_ROOT}/host_app/e200/embedded_iqtaxi" CACHE PATH
    "Source directory of the embedded IQTAXI library")
set(BSD_DECODER_INCLUDE_DIR "/home/wcc/mp_demo/Decode/bsd_scanner/include" CACHE PATH
    "Decoder ABI include directory")

if(NOT EXISTS "${EMBEDDED_IQTAXI_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "Embedded IQTAXI source not found: ${EMBEDDED_IQTAXI_SOURCE_DIR}")
endif()
if(NOT EXISTS "${BSD_DECODER_INCLUDE_DIR}/bsd_scanner/cellular_backend_api.h")
  message(FATAL_ERROR "Decoder ABI header not found: ${BSD_DECODER_INCLUDE_DIR}")
endif()

add_subdirectory("${EMBEDDED_IQTAXI_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/embedded_iqtaxi" EXCLUDE_FROM_ALL)

add_executable(e200_cell_scanner_cli
  src/e200_cell_scanner_cli.cpp)
target_compile_features(e200_cell_scanner_cli PRIVATE cxx_std_17)
target_compile_options(e200_cell_scanner_cli PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(e200_cell_scanner_cli PRIVATE "${BSD_DECODER_INCLUDE_DIR}")
target_link_libraries(e200_cell_scanner_cli PRIVATE embedded_iqtaxi dl)
set_target_properties(e200_cell_scanner_cli PROPERTIES
  BUILD_RPATH "${CMAKE_BINARY_DIR}/embedded_iqtaxi"
  INSTALL_RPATH "/usr/lib")

include(GNUInstallDirs)
install(TARGETS e200_cell_scanner_cli RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
