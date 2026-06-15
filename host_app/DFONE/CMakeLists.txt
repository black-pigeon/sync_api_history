cmake_minimum_required(VERSION 3.16)
project(dfone_host LANGUAGES CXX)

include(GNUInstallDirs)
find_package(Threads REQUIRED)

option(DFONE_BUILD_SHARED "Build dfone_host as a shared library" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(DFONE_HAS_FACTORY_SOURCES OFF)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/factory/src/dfone_host.cpp")
    set(DFONE_HAS_FACTORY_SOURCES ON)
endif()

set(DFONE_HAS_APP_SOURCES OFF)
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/apps/calibration_gui/dfone_gui.cpp")
    set(DFONE_HAS_APP_SOURCES ON)
endif()

option(DFONE_BUILD_EXAMPLES "Build DFONE example executables" ${DFONE_HAS_FACTORY_SOURCES})
if (WIN32)
    set(DFONE_BUILD_GUI_DEFAULT OFF)
else()
    set(DFONE_BUILD_GUI_DEFAULT ${DFONE_HAS_APP_SOURCES})
endif()
option(DFONE_BUILD_GUI "Build DFONE ImGui GUI" ${DFONE_BUILD_GUI_DEFAULT})
option(DFONE_BUILD_FACTORY_GUI "Build DFONE internal factory maintenance GUI" ${DFONE_BUILD_GUI_DEFAULT})
option(DFONE_BUILD_TESTS "Build DFONE tests" ${DFONE_HAS_FACTORY_SOURCES})
option(DFONE_INSTALL_SDK "Install the DFONE host SDK library and public headers" ON)

if ((DFONE_BUILD_EXAMPLES OR DFONE_BUILD_GUI OR DFONE_BUILD_FACTORY_GUI OR DFONE_BUILD_TESTS) AND
    NOT DFONE_HAS_FACTORY_SOURCES)
    message(FATAL_ERROR
        "Internal factory/app targets were requested, but factory sources are not present. "
        "Disable DFONE_BUILD_EXAMPLES, DFONE_BUILD_GUI, DFONE_BUILD_FACTORY_GUI and "
        "DFONE_BUILD_TESTS, or use the full internal source tree.")
endif()

if ((DFONE_BUILD_GUI OR DFONE_BUILD_FACTORY_GUI) AND NOT DFONE_HAS_APP_SOURCES)
    message(FATAL_ERROR
        "GUI targets were requested, but app sources are not present. "
        "Disable DFONE_BUILD_GUI and DFONE_BUILD_FACTORY_GUI, or use the full internal source tree.")
endif()

function(dfone_target_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

set(DFONE_PUBLIC_HOST_SOURCES
    src/public/maintenance.cpp
    src/public/session.cpp
    src/transport/control_client.cpp
    src/transport/stream_client.cpp
)

set(DFONE_HOST_LIBRARY_TYPE STATIC)
if (DFONE_BUILD_SHARED)
    set(DFONE_HOST_LIBRARY_TYPE SHARED)
endif()

add_library(dfone_host ${DFONE_HOST_LIBRARY_TYPE}
    ${DFONE_PUBLIC_HOST_SOURCES}
)

target_include_directories(dfone_host
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/common/include
)

dfone_target_warnings(dfone_host)

if (DFONE_BUILD_SHARED)
    target_compile_definitions(dfone_host PRIVATE DFONE_BUILDING_LIBRARY)
else()
    target_compile_definitions(dfone_host PUBLIC DFONE_STATIC)
endif()

if (WIN32)
    target_link_libraries(dfone_host PUBLIC ws2_32)
endif()

set(DFONE_NEEDS_FACTORY_HOST
    ${DFONE_BUILD_EXAMPLES}
)
if (DFONE_BUILD_GUI OR DFONE_BUILD_FACTORY_GUI OR DFONE_BUILD_TESTS)
    set(DFONE_NEEDS_FACTORY_HOST ON)
endif()

if (DFONE_NEEDS_FACTORY_HOST)
    add_library(dfone_factory_host STATIC
        factory/src/iq_processing.cpp
        factory/src/doa_processing.cpp
        factory/src/dfone_host.cpp
        src/public/maintenance.cpp
        src/transport/control_client.cpp
        src/transport/stream_client.cpp
    )

    target_include_directories(dfone_factory_host
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/public/include
            ${CMAKE_CURRENT_SOURCE_DIR}/src/common/include
            ${CMAKE_CURRENT_SOURCE_DIR}/factory/include
    )

    target_compile_definitions(dfone_factory_host PUBLIC DFONE_FACTORY_HOST DFONE_STATIC)
    dfone_target_warnings(dfone_factory_host)

    if (WIN32)
        target_link_libraries(dfone_factory_host PUBLIC ws2_32)
    endif()
endif()

if (DFONE_BUILD_EXAMPLES)
    add_executable(dfone_cli
        apps/cli/dfone_cli.cpp
    )

    target_include_directories(dfone_cli PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/common/include
        ${CMAKE_CURRENT_SOURCE_DIR}/factory/include
    )

    target_link_libraries(dfone_cli PRIVATE dfone_factory_host Threads::Threads)
    dfone_target_warnings(dfone_cli)

endif()

if (DFONE_BUILD_TESTS)
    enable_testing()

    add_executable(dfone_doa_processing_test
        factory/tests/doa_processing_test.cpp
    )

    target_include_directories(dfone_doa_processing_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/common/include
        ${CMAKE_CURRENT_SOURCE_DIR}/factory/include
        ${CMAKE_CURRENT_SOURCE_DIR}/public/include
    )

    target_link_libraries(dfone_doa_processing_test PRIVATE dfone_factory_host)
    dfone_target_warnings(dfone_doa_processing_test)

    add_test(NAME dfone_doa_processing_test COMMAND dfone_doa_processing_test)
endif()

if (DFONE_BUILD_GUI OR DFONE_BUILD_FACTORY_GUI)
    find_package(OpenGL REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW3 REQUIRED glfw3)
    pkg_check_modules(GLEW REQUIRED glew)
    if (DFONE_BUILD_GUI OR DFONE_BUILD_FACTORY_GUI)
        find_package(OpenSSL REQUIRED)
    endif()

    set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)

    set(DFONE_IMGUI_SOURCES
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    function(dfone_configure_imgui_target target)
        target_include_directories(${target} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/public/include
            ${CMAKE_CURRENT_SOURCE_DIR}/src/common/include
            ${CMAKE_CURRENT_SOURCE_DIR}/factory/include
            ${CMAKE_CURRENT_SOURCE_DIR}/apps/gui_common
            ${IMGUI_DIR}
            ${IMGUI_DIR}/backends
            ${GLFW3_INCLUDE_DIRS}
            ${GLEW_INCLUDE_DIRS}
        )

        target_link_directories(${target} PRIVATE
            ${GLFW3_LIBRARY_DIRS}
            ${GLEW_LIBRARY_DIRS}
        )

        target_link_libraries(${target} PRIVATE
            dfone_factory_host
            OpenGL::GL
            Threads::Threads
            ${GLFW3_LIBRARIES}
            ${GLEW_LIBRARIES}
            ${CMAKE_DL_LIBS}
        )

        target_compile_definitions(${target} PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
        dfone_target_warnings(${target})
        target_compile_options(${target} PRIVATE
            ${GLFW3_CFLAGS_OTHER}
            ${GLEW_CFLAGS_OTHER}
        )
    endfunction()
endif()

if (DFONE_BUILD_GUI)
    add_executable(dfone_gui
        apps/calibration_gui/dfone_gui.cpp
        apps/gui_common/dfone_gui_plots.cpp
        apps/gui_common/dfone_gui_utils.cpp
        ${DFONE_IMGUI_SOURCES}
    )

    dfone_configure_imgui_target(dfone_gui)
    target_compile_definitions(dfone_gui PRIVATE DFONE_FACTORY_MAINTENANCE)
    target_link_libraries(dfone_gui PRIVATE OpenSSL::Crypto)

endif()

if (DFONE_BUILD_FACTORY_GUI)
    add_executable(dfone_factory_gui
        apps/factory_gui/dfone_factory_gui.cpp
        apps/gui_common/dfone_gui_plots.cpp
        apps/gui_common/dfone_gui_utils.cpp
        ${DFONE_IMGUI_SOURCES}
    )

    dfone_configure_imgui_target(dfone_factory_gui)
    target_compile_definitions(dfone_factory_gui PRIVATE DFONE_FACTORY_MAINTENANCE)
    target_link_libraries(dfone_factory_gui PRIVATE OpenSSL::Crypto)
endif()

if (DFONE_INSTALL_SDK)
    install(TARGETS dfone_host
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(DIRECTORY public/include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )
endif()
