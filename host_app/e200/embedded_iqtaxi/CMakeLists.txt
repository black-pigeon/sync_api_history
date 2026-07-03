cmake_minimum_required(VERSION 3.13)

set(EMBEDDED_IQTAXI_USE_HOST_COMPILER OFF CACHE BOOL
    "Build embedded_iqtaxi with the host compiler instead of the E200 Buildroot toolchain")

if(NOT EMBEDDED_IQTAXI_USE_HOST_COMPILER AND NOT CMAKE_TOOLCHAIN_FILE)
    set(_E200_DEFAULT_TOOLCHAIN
        "${CMAKE_CURRENT_LIST_DIR}/cmake/toolchains/e200-buildroot.cmake")
    if(EXISTS "${_E200_DEFAULT_TOOLCHAIN}")
        set(CMAKE_TOOLCHAIN_FILE "${_E200_DEFAULT_TOOLCHAIN}" CACHE FILEPATH
            "Default E200 Buildroot toolchain" FORCE)
        message(STATUS "Defaulting to E200 Buildroot toolchain: ${CMAKE_TOOLCHAIN_FILE}")
    endif()
endif()

project(embedded_iqtaxi VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(EMBEDDED_IQTAXI_BOARD_INCLUDE "${REPO_ROOT}/board/e200/init_ad9361_e200/include"
    CACHE PATH "Path to board support headers with e100_manager.h and my-axi-dma-driver.h")
set(EMBEDDED_IQTAXI_BOARD_EXTRA_INCLUDES "${REPO_ROOT}/board/e200/init_ad9361_e200/business/chdr"
    CACHE STRING "Additional semicolon-separated board support include paths")

if(DEFINED E200_BOARD_INCLUDE)
    set(EMBEDDED_IQTAXI_BOARD_INCLUDE "${E200_BOARD_INCLUDE}" CACHE PATH
        "Path to board support headers with e100_manager.h and my-axi-dma-driver.h" FORCE)
endif()

add_library(embedded_iqtaxi SHARED
    src/axi_dma_channel.cpp
    src/control_client.cpp
    src/device.cpp
)

add_library(embedded_iqtaxi_dma ALIAS embedded_iqtaxi)

target_include_directories(embedded_iqtaxi
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
    "${EMBEDDED_IQTAXI_BOARD_INCLUDE}"
    ${EMBEDDED_IQTAXI_BOARD_EXTRA_INCLUDES}
)

target_compile_options(embedded_iqtaxi PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

set_target_properties(embedded_iqtaxi PROPERTIES
    VERSION "${PROJECT_VERSION}"
    SOVERSION 0
)

add_executable(embedded_iqtaxi_dma_smoke
    tools/dma_smoke.cpp
)

target_link_libraries(embedded_iqtaxi_dma_smoke PRIVATE
    embedded_iqtaxi_dma
)

add_executable(embedded_iqtaxi_rx_capture
    tools/rx_capture.cpp
)

target_link_libraries(embedded_iqtaxi_rx_capture PRIVATE
    embedded_iqtaxi_dma
)

add_executable(embedded_iqtaxi_rx_stream_check
    tools/rx_stream_check.cpp
)

target_link_libraries(embedded_iqtaxi_rx_stream_check PRIVATE
    embedded_iqtaxi_dma
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embedded_iqtaxi.pc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/embedded_iqtaxi.pc"
    @ONLY
)

install(TARGETS embedded_iqtaxi
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(TARGETS
    embedded_iqtaxi_dma_smoke
    embedded_iqtaxi_rx_capture
    embedded_iqtaxi_rx_stream_check
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(FILES
    include/embedded_iqtaxi/axi_dma_channel.hpp
    include/embedded_iqtaxi/control_client.hpp
    include/embedded_iqtaxi/device.hpp
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/embedded_iqtaxi"
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/embedded_iqtaxi.pc"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
)
