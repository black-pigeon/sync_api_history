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

project(embedded_iqtaxi LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(E200_BOARD_INCLUDE "${REPO_ROOT}/board/e200/init_ad9361_e200/include")
set(HOST_IQTAXI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../MICROPHASE_IQ_TAXI")

add_library(embedded_iqtaxi_dma STATIC
    src/axi_dma_channel.cpp
    src/control_client.cpp
    src/dma_zero_copy.cpp
)

target_include_directories(embedded_iqtaxi_dma PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${E200_BOARD_INCLUDE}"
    "${HOST_IQTAXI_DIR}"
)

target_compile_options(embedded_iqtaxi_dma PRIVATE
    -Wall
    -Wextra
    -Wpedantic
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

install(TARGETS embedded_iqtaxi_dma_smoke embedded_iqtaxi_rx_capture
    RUNTIME DESTINATION bin
)
