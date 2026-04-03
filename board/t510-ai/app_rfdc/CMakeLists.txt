cmake_minimum_required(VERSION 3.16)

project(app_rfdc C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(APP_RFDC_SOURCES
    main.c
    rfdc_platform.c
    lmk04828/lmk04828.c
    xrfdc/xrfdc.c
    xrfdc/xrfdc_ap.c
    xrfdc/xrfdc_clock.c
    xrfdc/xrfdc_dp.c
    xrfdc/xrfdc_intr.c
    xrfdc/xrfdc_mb.c
    xrfdc/xrfdc_mixer.c
    xrfdc/xrfdc_mts.c
)

add_executable(app_rfdc ${APP_RFDC_SOURCES})

target_compile_options(app_rfdc PRIVATE -O2 -Wall -Wextra)

target_include_directories(app_rfdc
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/lmk04828
        ${CMAKE_CURRENT_SOURCE_DIR}/xrfdc
)

if(CMAKE_SYSROOT)
    target_include_directories(app_rfdc SYSTEM PRIVATE "${CMAKE_SYSROOT}/usr/include")
    find_library(LIBMETAL_LIB
        NAMES metal
        PATHS "${CMAKE_SYSROOT}/usr/lib" "${CMAKE_SYSROOT}/lib"
        NO_DEFAULT_PATH
        REQUIRED
    )
else()
    find_library(LIBMETAL_LIB NAMES metal REQUIRED)
endif()

target_link_libraries(app_rfdc PRIVATE "${LIBMETAL_LIB}")

if(CMAKE_STRIP)
    add_custom_command(
        TARGET app_rfdc
        POST_BUILD
        COMMAND "${CMAKE_STRIP}" --strip-unneeded "$<TARGET_FILE:app_rfdc>"
        VERBATIM
    )
endif()
