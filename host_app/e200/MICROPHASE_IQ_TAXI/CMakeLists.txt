cmake_minimum_required(VERSION 3.11)
project(microphase_iq_taxi LANGUAGES CXX C)

option(ENABLE_E100 "Build E100 module" ON)
option(ENABLE_E200 "Build E200 module" ON)
option(ENABLE_GNURADIO_IQTAXI "Build GNU Radio IQTAXI RX/TX blocks" ON)
option(ENABLE_WIN "Build Windows static libraries (MXE)" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SDR_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/)
message(STATUS "SDR头文件目录: ${SDR_INCLUDE_DIR}")

add_subdirectory(src/core)
add_subdirectory(src/driver)

if(NOT ENABLE_WIN)
    add_subdirectory(src/example)
    add_subdirectory(src/soapysdr)
    add_subdirectory(src/UHD)
    add_subdirectory(src/plugin)
    if(ENABLE_GNURADIO_IQTAXI)
        add_subdirectory(src/gnuradio)
    endif()
endif()
