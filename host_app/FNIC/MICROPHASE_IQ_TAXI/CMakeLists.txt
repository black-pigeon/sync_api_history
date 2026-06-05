cmake_minimum_required(VERSION 3.11)
project(microphase_iq_taxi LANGUAGES CXX C)

option(ENABLE_E100 "Build E100 module" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SDR_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/)
message(STATUS "SDR头文件目录: ${SDR_INCLUDE_DIR}")

# 第二步：添加子目录
add_subdirectory(src/core)
add_subdirectory(src/driver)
add_subdirectory(src/example)
add_subdirectory(src/soapysdr)
add_subdirectory(src/UHD)
add_subdirectory(src/plugin)

