cmake_minimum_required(VERSION 3.19)

set(GC080X_NATIVE_BUILD OFF CACHE BOOL "Build with the host compiler for local analysis only")

if(NOT GC080X_NATIVE_BUILD AND NOT CMAKE_TOOLCHAIN_FILE)
    set(E206_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../..")
    set(E206_BUILDROOT_TOOLCHAIN
        "${E206_REPO_ROOT}/buildroot-xilinx/output/e206/host/share/buildroot/toolchainfile.cmake")
    set(E206_VITIS_CC
        "/opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-linux-gnueabi/bin/arm-linux-gnueabihf-gcc")

    if(DEFINED ENV{E206_TOOLCHAIN_FILE} AND EXISTS "$ENV{E206_TOOLCHAIN_FILE}")
        set(CMAKE_TOOLCHAIN_FILE "$ENV{E206_TOOLCHAIN_FILE}" CACHE FILEPATH
            "E206 cross-compilation toolchain file" FORCE)
    elseif(EXISTS "${E206_BUILDROOT_TOOLCHAIN}")
        set(CMAKE_TOOLCHAIN_FILE "${E206_BUILDROOT_TOOLCHAIN}" CACHE FILEPATH
            "E206 Buildroot toolchain file" FORCE)
    elseif(EXISTS "${E206_VITIS_CC}")
        set(CMAKE_SYSTEM_NAME Linux CACHE STRING "" FORCE)
        set(CMAKE_SYSTEM_PROCESSOR armv7l CACHE STRING "" FORCE)
        set(CMAKE_C_COMPILER "${E206_VITIS_CC}" CACHE FILEPATH
            "E206 Vitis ARM compiler" FORCE)
    else()
        message(FATAL_ERROR
            "No E206 ARM toolchain was found. Build the Buildroot toolchain first, "
            "set E206_TOOLCHAIN_FILE, or configure with -DGC080X_NATIVE_BUILD=ON "
            "for a host-only build.")
    endif()
endif()

project(gc080x_e206_legacy_rate_port C)

if(NOT GC080X_NATIVE_BUILD AND NOT CMAKE_C_COMPILER MATCHES "arm.*linux.*gcc$")
    message(FATAL_ERROR
        "This build is using '${CMAKE_C_COMPILER}', which will not run on the Zynq ARM target. "
        "Use a fresh build directory, or pass -DGC080X_NATIVE_BUILD=ON if you intentionally "
        "want a host-only executable.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

option(GC080X_BUILD_SERVER "Build e206_v25_server" ON)
option(GC080X_BUILD_DDS_TONE "Build e206_v25_dds_tone" ON)
option(GC080X_BUILD_GET_DNA "Build e206_get_dna" ON)
option(GC080X_BUILD_AUTH_TOOL "Build e206_auth" ON)
option(GC080X_BUILD_PROFILE_CHECK "Build the legacy sample-rate profile self-check" ON)
option(GC080X_LINK_STATIC "Link executables statically" OFF)

set(GC080X_COMMON_COMPILE_DEFINITIONS
    _DEFAULT_SOURCE
    _GNU_SOURCE
)

set(GC080X_COMMON_COMPILE_OPTIONS
    -Wall
    -Wextra
)

set(LEGACY_GC080X_SRCS
    lib/gc080x/common.c
    lib/gc080x/custom_cfg.c
    lib/gc080x/digtal.c
    lib/gc080x/driver.c
    lib/gc080x/efuse.c
    lib/gc080x/fsm_lut_d1.c
    lib/gc080x/fsm_lut_d2f1.c
    lib/gc080x/fsm_lut_e1.c
    lib/gc080x/fsm_lut_gsreda1b1.c
    lib/gc080x/gctrl.c
    lib/gc080x/main_init.c
    lib/gc080x/platform.c
    lib/gc080x/qec_chip.c
    lib/gc080x/qec_common.c
    lib/gc080x/qec_tracking_task.c
    lib/gc080x/regs_init.c
    lib/gc080x/rx_dc_tracking_task.c
    lib/gc080x/spi_rw.c
    lib/gc080x/transceiver_api.c
    lib/gc080x/utility.c
    lib/gc080x/iiod/log.c
)

set(BUSINESS_SRCS
    business/platform/axi_sdr_ctrl.c
    business/platform/axi_dma_control.c
    business/platform/e100_manager.c
    business/platform/epoll_loop.c
    business/platform/ip_listen.c
    business/platform/initial_check.c
    business/platform/legacy_auth.c
    business/platform/md5.c
    business/platform/soapy_discover.c
    business/platform/uhd_discover.c
    business/platform/uoe_net_config.c
    business/platform/temp.c
    business/platform/util.c
    business/platform/utils.c
    business/chdr/seq_fifo.c
)

add_library(gc080x_legacy_rate_port STATIC
    ${LEGACY_GC080X_SRCS}
    ${BUSINESS_SRCS}
    app/legacy_driver_hooks.c
    app/legacy_rate_profiles.c
    app/legacy_rf_adapter.c
    app/e206_rf_legacy.c
)

target_include_directories(gc080x_legacy_rate_port PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/app
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/gc080x
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/gc080x/iiod
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/business/chdr
)

target_compile_definitions(gc080x_legacy_rate_port PUBLIC
    ${GC080X_COMMON_COMPILE_DEFINITIONS}
)
target_compile_options(gc080x_legacy_rate_port PRIVATE ${GC080X_COMMON_COMPILE_OPTIONS})

find_package(Threads REQUIRED)

if(GC080X_BUILD_SERVER)
    add_executable(e206_v25_server
        app/e206_v25_server.c
    )
    target_link_libraries(e206_v25_server PRIVATE gc080x_legacy_rate_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e206_v25_server PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_DDS_TONE)
    add_executable(e206_v25_dds_tone
        app/e206_v25_dds_tone.c
    )
    target_link_libraries(e206_v25_dds_tone PRIVATE gc080x_legacy_rate_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e206_v25_dds_tone PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_GET_DNA)
    add_executable(e206_get_dna
        app/e206_get_dna.c
    )
    target_link_libraries(e206_get_dna PRIVATE gc080x_legacy_rate_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e206_get_dna PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_AUTH_TOOL)
    add_executable(e206_auth
        app/e206_auth.c
    )
    target_link_libraries(e206_auth PRIVATE gc080x_legacy_rate_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e206_auth PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_PROFILE_CHECK)
    add_executable(legacy_rate_profile_check
        app/legacy_rate_profile_check.c
    )
    target_link_libraries(legacy_rate_profile_check PRIVATE gc080x_legacy_rate_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(legacy_rate_profile_check PRIVATE -static)
    endif()
endif()
