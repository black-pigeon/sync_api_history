cmake_minimum_required(VERSION 3.16)
project(dfone_user_apps LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(DFONE_USER_BUILD_GUI "Build the public-API GUI example" ON)
set(DFONE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." CACHE PATH "Path to the DFONE host SDK root")

if (NOT TARGET dfone_host)
    set(DFONE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(DFONE_BUILD_GUI OFF CACHE BOOL "" FORCE)
    add_subdirectory("${DFONE_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/dfone_host")
endif()

add_executable(dfone_user_cli
    src/user_cli.cpp
)

target_link_libraries(dfone_user_cli PRIVATE dfone_host)
target_compile_options(dfone_user_cli PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

if (DFONE_USER_BUILD_GUI)
    find_package(OpenGL REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLFW3 REQUIRED glfw3)
    pkg_check_modules(GLEW REQUIRED glew)

    set(IMGUI_DIR "${DFONE_ROOT}/../T510_AI_DPDK/gui/third_party/imgui"
        CACHE PATH "Path to Dear ImGui")

    add_executable(dfone_user_gui
        src/user_gui.cpp
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )

    target_include_directories(dfone_user_gui PRIVATE
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
        ${GLFW3_INCLUDE_DIRS}
        ${GLEW_INCLUDE_DIRS}
    )

    target_link_directories(dfone_user_gui PRIVATE
        ${GLFW3_LIBRARY_DIRS}
        ${GLEW_LIBRARY_DIRS}
    )

    target_link_libraries(dfone_user_gui PRIVATE
        dfone_host
        OpenGL::GL
        ${GLFW3_LIBRARIES}
        ${GLEW_LIBRARIES}
        ${CMAKE_DL_LIBS}
    )

    target_compile_definitions(dfone_user_gui PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
    target_compile_options(dfone_user_gui PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        ${GLFW3_CFLAGS_OTHER}
        ${GLEW_CFLAGS_OTHER}
    )
endif()
