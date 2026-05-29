cmake_minimum_required(VERSION 3.16)
project(dfone_host LANGUAGES CXX)

include(GNUInstallDirs)
find_package(Threads REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(dfone_target_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(dfone_host STATIC
    src/public/maintenance.cpp
    src/public/session.cpp
    src/transport/control_client.cpp
    src/transport/stream_client.cpp
)

target_include_directories(dfone_host
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/common/include
)

dfone_target_warnings(dfone_host)

if (WIN32)
    target_link_libraries(dfone_host PUBLIC ws2_32)
endif()

install(TARGETS dfone_host
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY public/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
