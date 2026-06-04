cmake_minimum_required(VERSION 3.19)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(DFONE_BUILDROOT_HOST
    "${REPO_ROOT}/buildroot-xilinx/output/dfone/host"
    CACHE PATH "DFONE Buildroot host directory")

if(NOT CMAKE_TOOLCHAIN_FILE)
    set(DFONE_TOOLCHAIN_FILE "${DFONE_BUILDROOT_HOST}/share/buildroot/toolchainfile.cmake")
    if(NOT EXISTS "${DFONE_TOOLCHAIN_FILE}")
        message(FATAL_ERROR
            "Missing DFONE Buildroot toolchain file: ${DFONE_TOOLCHAIN_FILE}\n"
            "Build the board image first, or configure with "
            "-DDFONE_BUILDROOT_HOST=/path/to/buildroot/host")
    endif()
    set(CMAKE_TOOLCHAIN_FILE "${DFONE_TOOLCHAIN_FILE}" CACHE FILEPATH "Buildroot toolchain file")
endif()

project(init_ad9361 C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

file(GLOB AD9361_SRC CONFIGURE_DEPENDS lib/ad9361/*.c)
set(PLATFORM_SRC
    lib/platform/adf4002.c
    lib/platform/axi_center_ctrl.c
    lib/platform/axi_dma_control.c
    lib/platform/dfone_ad9361_config.c
    lib/platform/dfone_manager.c
    lib/platform/epoll_loop.c
    lib/platform/util.c
    lib/platform/utils.c
)
file(GLOB LINUX_PLATFORM_SRC CONFIGURE_DEPENDS lib/linux_platform/*.c)
file(GLOB CHDR_SRC CONFIGURE_DEPENDS lib/chdr/*.c)
file(GLOB IIOD_SRC CONFIGURE_DEPENDS lib/ad9361/iiod/*.c)
file(GLOB NO_OS_SRC CONFIGURE_DEPENDS lib/no_os/*.c)

add_executable(init_ad9361
    main.c
    dfone_hardware_auth.c
    dfone_cal_table.c
    dfone_cal_table_service.c
    ${AD9361_SRC}
    ${PLATFORM_SRC}
    ${LINUX_PLATFORM_SRC}
    ${CHDR_SRC}
    ${IIOD_SRC}
    ${NO_OS_SRC}
)

target_include_directories(init_ad9361 PRIVATE
    include
    lib/chdr
    lib/ad9361
    lib/ad9361/iiod
    lib/linux_platform
    lib/no_os
    ${CMAKE_CURRENT_SOURCE_DIR}
)

find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)

target_link_libraries(init_ad9361 PRIVATE
    Threads::Threads
    OpenSSL::Crypto
    m
)
