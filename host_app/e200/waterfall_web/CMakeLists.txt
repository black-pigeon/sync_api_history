cmake_minimum_required(VERSION 3.13)

project(e200_waterfall_web VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(EMBEDDED_IQTAXI REQUIRED IMPORTED_TARGET embedded_iqtaxi)
pkg_check_modules(FFTW3F REQUIRED IMPORTED_TARGET fftw3f)

add_executable(e200_waterfall_web
    src/e200_waterfall_web.cpp
)

target_link_libraries(e200_waterfall_web PRIVATE
    PkgConfig::EMBEDDED_IQTAXI
    PkgConfig::FFTW3F
    pthread
)

target_compile_options(e200_waterfall_web PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_definitions(e200_waterfall_web PRIVATE
    E200_WATERFALL_WEB_ROOT="/usr/share/e200-waterfall-web/web"
)

install(TARGETS e200_waterfall_web
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

install(DIRECTORY web/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/e200-waterfall-web/web"
)
