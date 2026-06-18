cmake_minimum_required(VERSION 3.19)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(E200_BUILDROOT_HOST
    "${REPO_ROOT}/buildroot-xilinx/output/e200/host"
    CACHE PATH "E200 Buildroot host directory")

if(NOT CMAKE_TOOLCHAIN_FILE)
    set(E200_TOOLCHAIN_FILE "${E200_BUILDROOT_HOST}/share/buildroot/toolchainfile.cmake")
    if(NOT EXISTS "${E200_TOOLCHAIN_FILE}")
        message(FATAL_ERROR
            "Missing E200 Buildroot toolchain file: ${E200_TOOLCHAIN_FILE}\n"
            "Build the board image first, or configure with "
            "-DE200_BUILDROOT_HOST=/path/to/buildroot/host")
    endif()
    set(CMAKE_TOOLCHAIN_FILE "${E200_TOOLCHAIN_FILE}" CACHE FILEPATH "Buildroot toolchain file")
endif()

project(init_ad9361_e200 C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(AD9361_SRC
    lib/ad9361/ad9361.c
    lib/ad9361/ad9361_api.c
    lib/ad9361/ad9361_conv.c
    lib/ad9361/ad9361_util.c
    lib/ad9361/axi_adc_core.c
    lib/ad9361/axi_dac_core.c
    lib/ad9361/delay.c
)

set(NO_OS_SRC
    lib/linux_platform/linux_gpio.c
    lib/no_os/no_os_gpio.c
    lib/no_os/no_os_spi.c
    lib/no_os/no_os_util.c
)

add_executable(init_ad9361
    main.c
    e200_ad9361_config.c
    lib/platform/e200_ad9361_defaults.c
    ${AD9361_SRC}
    ${NO_OS_SRC}
)

target_include_directories(init_ad9361 PRIVATE
    include
    lib/ad9361
    lib/linux_platform
    lib/no_os
)

target_link_libraries(init_ad9361 PRIVATE m)
