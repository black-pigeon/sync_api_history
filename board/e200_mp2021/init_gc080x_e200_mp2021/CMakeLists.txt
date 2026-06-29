cmake_minimum_required(VERSION 3.19)

set(GC080X_NATIVE_BUILD OFF CACHE BOOL "Build with the host compiler for local analysis only")

if(NOT GC080X_NATIVE_BUILD AND NOT CMAKE_TOOLCHAIN_FILE)
    set(E200_MP2021_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../..")
    set(E200_MP2021_BUILDROOT_TOOLCHAIN
        "${E200_MP2021_REPO_ROOT}/buildroot-xilinx/output/e200_mp2021/host/share/buildroot/toolchainfile.cmake")
    set(E200_MP2021_VITIS_CC
        "/opt/Xilinx/Vitis/2022.2/gnu/aarch32/lin/gcc-arm-linux-gnueabi/bin/arm-linux-gnueabihf-gcc")

    if(DEFINED ENV{E200_MP2021_TOOLCHAIN_FILE} AND EXISTS "$ENV{E200_MP2021_TOOLCHAIN_FILE}")
        set(CMAKE_TOOLCHAIN_FILE "$ENV{E200_MP2021_TOOLCHAIN_FILE}" CACHE FILEPATH
            "E200 MP2021 cross-compilation toolchain file" FORCE)
    elseif(EXISTS "${E200_MP2021_BUILDROOT_TOOLCHAIN}")
        set(CMAKE_TOOLCHAIN_FILE "${E200_MP2021_BUILDROOT_TOOLCHAIN}" CACHE FILEPATH
            "E200 MP2021 Buildroot toolchain file" FORCE)
    elseif(EXISTS "${E200_MP2021_VITIS_CC}")
        set(CMAKE_SYSTEM_NAME Linux CACHE STRING "" FORCE)
        set(CMAKE_SYSTEM_PROCESSOR armv7l CACHE STRING "" FORCE)
        set(CMAKE_C_COMPILER "${E200_MP2021_VITIS_CC}" CACHE FILEPATH
            "E200 MP2021 Vitis ARM compiler" FORCE)
    else()
        message(FATAL_ERROR
            "No E200 MP2021 ARM toolchain was found. Build the Buildroot toolchain first, "
            "set E200_MP2021_TOOLCHAIN_FILE, or configure with -DGC080X_NATIVE_BUILD=ON "
            "for a host-only build.")
    endif()
endif()

project(gc080x_e200_mp2021_v25_port C)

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

option(GC080X_BUILD_SERVER "Build e100_v25_server" ON)
option(GC080X_BUILD_DDS_TONE "Build e100_v25_dds_tone" ON)
option(GC080X_BUILD_GET_DNA "Build e100_get_dna" ON)
option(GC080X_BUILD_AUTH_TOOL "Build e200_mp2021_auth" ON)
option(GC080X_LINK_STATIC "Link executables statically" OFF)

set(GC080X_COMMON_COMPILE_DEFINITIONS
    _DEFAULT_SOURCE
    _GNU_SOURCE
)

set(GC080X_COMMON_COMPILE_OPTIONS
    -Wall
    -Wextra
)

set(DRIVER_SRCS
    driver/gc080x_intf.c
    driver/gc080x_api.c
    driver/gc080x_hal.c
    driver/gc080x_proc.c
    driver/gc080x_task.c
    driver/gc080x_util.c
    platform/gc080x_linux_platform.c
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
    business/platform/temp.c
    business/platform/util.c
    business/platform/utils.c
    business/chdr/seq_fifo.c
)

set(APP_SRCS
    app/e100_rf_adapter.c
    app/e100_v25_server.c
)

add_library(gc080x_v25_port STATIC
    ${DRIVER_SRCS}
    ${BUSINESS_SRCS}
    app/e100_rf_adapter.c
    app/e100_rf_profiles.c
)

target_include_directories(gc080x_v25_port PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/driver
    ${CMAKE_CURRENT_SOURCE_DIR}/platform
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/business/chdr
)

target_compile_definitions(gc080x_v25_port PUBLIC ${GC080X_COMMON_COMPILE_DEFINITIONS})
target_compile_options(gc080x_v25_port PRIVATE ${GC080X_COMMON_COMPILE_OPTIONS})

find_package(Threads REQUIRED)

if(GC080X_BUILD_SERVER)
    add_executable(e100_v25_server
        app/e100_v25_server.c
    )
    set_target_properties(e100_v25_server PROPERTIES OUTPUT_NAME e200_mp2021_v25_server)
    target_link_libraries(e100_v25_server PRIVATE gc080x_v25_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e100_v25_server PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_DDS_TONE)
    add_executable(e100_v25_dds_tone
        app/e100_v25_dds_tone.c
    )
    target_link_libraries(e100_v25_dds_tone PRIVATE gc080x_v25_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e100_v25_dds_tone PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_GET_DNA)
    add_executable(e100_get_dna
        app/e100_get_dna.c
    )
    set_target_properties(e100_get_dna PROPERTIES OUTPUT_NAME e200_mp2021_get_dna)
    target_link_libraries(e100_get_dna PRIVATE gc080x_v25_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e100_get_dna PRIVATE -static)
    endif()
endif()

if(GC080X_BUILD_AUTH_TOOL)
    add_executable(e200_mp2021_auth
        app/e200_mp2021_auth.c
    )
    target_link_libraries(e200_mp2021_auth PRIVATE gc080x_v25_port Threads::Threads m)
    if(GC080X_LINK_STATIC)
        target_link_options(e200_mp2021_auth PRIVATE -static)
    endif()
endif()
