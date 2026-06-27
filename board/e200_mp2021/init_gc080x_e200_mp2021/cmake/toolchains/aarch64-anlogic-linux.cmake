set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

get_filename_component(E100_IMAGE_BUILDER_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/../../../../.."
    ABSOLUTE
)

set(ANLOGIC_SDK_ROOT
    "${E100_IMAGE_BUILDER_ROOT}/vendor/anlogic-sdk"
    CACHE PATH
    "Root path of the Anlogic SDK used for E100 cross compilation"
)

set(ANLOGIC_TOOLCHAIN_BIN
    "${ANLOGIC_SDK_ROOT}/toolchains/aarch64-linux/bin"
    CACHE PATH
    "Directory containing aarch64-linux-gnu toolchain binaries"
)

set(ANLOGIC_SYSROOT
    "${ANLOGIC_SDK_ROOT}/device/output/anlogic_dr1m90/buildroot/host/aarch64-buildroot-linux-gnu/sysroot"
    CACHE PATH
    "Target sysroot for the E100 embedded Linux image"
)

set(CMAKE_C_COMPILER
    "${ANLOGIC_TOOLCHAIN_BIN}/aarch64-linux-gnu-gcc"
    CACHE FILEPATH
    "C compiler for E100 cross compilation"
)

set(CMAKE_CXX_COMPILER
    "${ANLOGIC_TOOLCHAIN_BIN}/aarch64-linux-gnu-g++"
    CACHE FILEPATH
    "C++ compiler for E100 cross compilation"
)

set(CMAKE_SYSROOT "${ANLOGIC_SYSROOT}" CACHE PATH "Cross-compilation sysroot")
set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}" CACHE PATH "Find root path")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
