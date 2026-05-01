cmake_minimum_required(VERSION 3.16)
project(dfone_host LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DFONE_BUILD_EXAMPLES "Build DFONE example executables" ON)
option(DFONE_BUILD_GUI "Build DFONE ImGui GUI" ON)

add_library(dfone_host STATIC
    src/processing/iq_processing.cpp
    src/device/dfone_host.cpp
    src/transport/control_client.cpp
    src/transport/stream_client.cpp
)

target_include_directories(dfone_host PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(dfone_host PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

if (DFONE_BUILD_EXAMPLES)
    add_executable(dfone_cli
        src/example/dfone_cli.cpp
    )

    target_link_libraries(dfone_cli PRIVATE dfone_host)
    target_compile_options(dfone_cli PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

if (DFONE_BUILD_GUI)
    find_package(OpenGL REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW3 REQUIRED glfw3)
    pkg_check_modules(GLEW REQUIRED glew)

    set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../T510_AI_DPDK/gui/third_party/imgui)

    add_executable(dfone_gui
        gui/src/dfone_gui.cpp
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(dfone_gui PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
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
        ${GLFW3_LIBRARIES}
        ${GLEW_LIBRARIES}
        ${CMAKE_DL_LIBS}
    )

    target_compile_definitions(dfone_gui PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
    target_compile_options(dfone_gui PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        ${GLFW3_CFLAGS_OTHER}
        ${GLEW_CFLAGS_OTHER}
    )
endif()
