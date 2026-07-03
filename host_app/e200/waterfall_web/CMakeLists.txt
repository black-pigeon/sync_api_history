cmake_minimum_required(VERSION 3.13)

project(e200_waterfall_web VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(EMBEDDED_IQTAXI REQUIRED IMPORTED_TARGET embedded_iqtaxi)
pkg_check_modules(FFTW3F REQUIRED IMPORTED_TARGET fftw3f)

set(WATERFALL_WEB_TARGET "e200_waterfall_web" CACHE STRING "waterfall web executable target")
set(WATERFALL_WEB_INSTALL_DIR "e200-waterfall-web" CACHE STRING "waterfall web data install directory")
set(WATERFALL_WEB_BOARD_NAME "E200" CACHE STRING "waterfall web board display name")
set(WATERFALL_WEB_SOURCE_NAME "e200-iqtaxi-dma" CACHE STRING "waterfall web API source name")

add_executable(${WATERFALL_WEB_TARGET}
    src/e200_waterfall_web.cpp
)

target_link_libraries(${WATERFALL_WEB_TARGET} PRIVATE
    PkgConfig::EMBEDDED_IQTAXI
    PkgConfig::FFTW3F
    pthread
)

target_compile_options(${WATERFALL_WEB_TARGET} PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_definitions(${WATERFALL_WEB_TARGET} PRIVATE
    WATERFALL_WEB_ROOT="/usr/share/${WATERFALL_WEB_INSTALL_DIR}/web"
    WATERFALL_WEB_BOARD_NAME="${WATERFALL_WEB_BOARD_NAME}"
    WATERFALL_WEB_SOURCE_NAME="${WATERFALL_WEB_SOURCE_NAME}"
)

install(TARGETS ${WATERFALL_WEB_TARGET}
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(DIRECTORY web/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/${WATERFALL_WEB_INSTALL_DIR}/web"
)
