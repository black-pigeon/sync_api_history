cmake_minimum_required(VERSION 3.16)
project(dfone_host LANGUAGES CXX)

include(GNUInstallDirs)
find_package(Threads REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DFONE_BUILD_EXAMPLES "Build DFONE example executables" ON)
if (WIN32)
    set(DFONE_BUILD_GUI_DEFAULT OFF)
else()
    set(DFONE_BUILD_GUI_DEFAULT ON)
endif()
option(DFONE_BUILD_GUI "Build DFONE ImGui GUI" ${DFONE_BUILD_GUI_DEFAULT})
option(DFONE_BUILD_TESTS "Build DFONE tests" ON)
option(DFONE_INSTALL_SDK "Install the DFONE host SDK library and public headers" ON)

function(dfone_target_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(dfone_host STATIC
    internal/src/processing/iq_processing.cpp
    internal/src/processing/doa_processing.cpp
    internal/src/device/dfone_host.cpp
    internal/src/device/session.cpp
    internal/src/transport/control_client.cpp
    internal/src/transport/stream_client.cpp
)

target_include_directories(dfone_host
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/internal/include
)

dfone_target_warnings(dfone_host)

if (WIN32)
    target_link_libraries(dfone_host PUBLIC ws2_32)
endif()

if (DFONE_BUILD_EXAMPLES)
    add_executable(dfone_cli
        internal/programs/cli/dfone_cli.cpp
    )

    target_include_directories(dfone_cli PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/internal/include
    )

    target_link_libraries(dfone_cli PRIVATE dfone_host Threads::Threads)
    dfone_target_warnings(dfone_cli)

endif()

if (DFONE_BUILD_TESTS)
    enable_testing()

    add_executable(dfone_doa_processing_test
        internal/tests/doa_processing_test.cpp
    )

    target_include_directories(dfone_doa_processing_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/internal/include
        ${CMAKE_CURRENT_SOURCE_DIR}/public/include
    )

    target_link_libraries(dfone_doa_processing_test PRIVATE dfone_host)
    dfone_target_warnings(dfone_doa_processing_test)

    add_test(NAME dfone_doa_processing_test COMMAND dfone_doa_processing_test)
endif()

if (DFONE_BUILD_GUI)
    find_package(OpenGL REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW3 REQUIRED glfw3)
    pkg_check_modules(GLEW REQUIRED glew)

    set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../T510_AI_DPDK/gui/third_party/imgui)

    add_executable(dfone_gui
        internal/programs/gui/src/dfone_gui.cpp
        internal/programs/gui/src/dfone_gui_plots.cpp
        internal/programs/gui/src/dfone_gui_utils.cpp
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(dfone_gui PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/public/include
        ${CMAKE_CURRENT_SOURCE_DIR}/internal/include
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
        ${GLFW3_INCLUDE_DIRS}
        ${GLEW_INCLUDE_DIRS}
    )

    target_link_directories(dfone_gui PRIVATE
        ${GLFW3_LIBRARY_DIRS}
        ${GLEW_LIBRARY_DIRS}
    )

    target_link_libraries(dfone_gui PRIVATE
        dfone_host
        OpenGL::GL
        Threads::Threads
        ${GLFW3_LIBRARIES}
        ${GLEW_LIBRARIES}
        ${CMAKE_DL_LIBS}
    )

    target_compile_definitions(dfone_gui PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
    dfone_target_warnings(dfone_gui)
    target_compile_options(dfone_gui PRIVATE
        ${GLFW3_CFLAGS_OTHER}
        ${GLEW_CFLAGS_OTHER}
    )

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
