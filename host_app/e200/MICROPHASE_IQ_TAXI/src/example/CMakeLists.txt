add_executable(e100_test e100_test.cpp)
target_link_libraries(e100_test sdr_core sdr_driver)

add_executable(e100_full_duplex_test e100_full_duplex_test.cpp)
target_link_libraries(e100_full_duplex_test sdr_core sdr_driver)

add_executable(e200_iq_example e200_iq_example.cpp)
target_link_libraries(e200_iq_example sdr_core sdr_driver)
set_target_properties(e200_iq_example PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e200_dual_rx_capture e200_dual_rx_capture.cpp)
target_link_libraries(e200_dual_rx_capture sdr_core sdr_driver)
set_target_properties(e200_dual_rx_capture PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e200_record_iq_test e200_record_iq_test.cpp)
target_link_libraries(e200_record_iq_test sdr_core sdr_driver)
set_target_properties(e200_record_iq_test PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e200_replay_iq_test e200_replay_iq_test.cpp)
target_link_libraries(e200_replay_iq_test sdr_core sdr_driver)
set_target_properties(e200_replay_iq_test PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e100_record_iq_test e100_record_iq_test.cpp)
target_link_libraries(e100_record_iq_test sdr_core sdr_driver)
set_target_properties(e100_record_iq_test PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e206_record_iq_test e206_record_iq_test.cpp)
target_link_libraries(e206_record_iq_test sdr_core sdr_driver)
set_target_properties(e206_record_iq_test PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e100_replay_iq_test e100_replay_iq_test.cpp)
target_link_libraries(e100_replay_iq_test sdr_core sdr_driver)
set_target_properties(e100_replay_iq_test PROPERTIES
    BUILD_RPATH "$ORIGIN/../driver;$ORIGIN/../core"
)

add_executable(e100_control_stress_test e100_control_stress_test.cpp)
target_link_libraries(e100_control_stress_test sdr_core sdr_driver)

add_executable(e100_rate_switch_probe e100_rate_switch_probe.cpp)
target_link_libraries(e100_rate_switch_probe sdr_core sdr_driver)

add_executable(m300_xdma_smoke m300_xdma_smoke.cpp)
target_link_libraries(m300_xdma_smoke sdr_core sdr_driver)

find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW3 REQUIRED glfw3)
pkg_check_modules(GLEW REQUIRED glew)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)

add_executable(e100_gui
    e100_gui.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(e100_gui PRIVATE
    ${SDR_INCLUDE_DIR}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${GLFW3_INCLUDE_DIRS}
    ${GLEW_INCLUDE_DIRS}
)

target_link_directories(e100_gui PRIVATE
    ${GLFW3_LIBRARY_DIRS}
    ${GLEW_LIBRARY_DIRS}
)

target_link_libraries(e100_gui PRIVATE
    sdr_core
    sdr_driver
    OpenGL::GL
    ${GLFW3_LIBRARIES}
    ${GLEW_LIBRARIES}
    ${CMAKE_DL_LIBS}
)

get_filename_component(E100_IMAGE_BUILDER_ROOT
    "${CMAKE_SOURCE_DIR}/../.."
    ABSOLUTE
)

target_compile_definitions(e100_gui PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
target_compile_definitions(e100_gui PRIVATE
    E100_IMAGE_BUILDER_ROOT="${E100_IMAGE_BUILDER_ROOT}"
)
target_compile_options(e100_gui PRIVATE ${GLFW3_CFLAGS_OTHER} ${GLEW_CFLAGS_OTHER})

add_executable(iqtaxi_firmware_update_gui
    iqtaxi_firmware_update_gui.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(iqtaxi_firmware_update_gui PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${GLFW3_INCLUDE_DIRS}
    ${GLEW_INCLUDE_DIRS}
)

target_link_directories(iqtaxi_firmware_update_gui PRIVATE
    ${GLFW3_LIBRARY_DIRS}
    ${GLEW_LIBRARY_DIRS}
)

target_link_libraries(iqtaxi_firmware_update_gui PRIVATE
    OpenGL::GL
    ${GLFW3_LIBRARIES}
    ${GLEW_LIBRARIES}
    ${CMAKE_DL_LIBS}
    pthread
)

target_compile_definitions(iqtaxi_firmware_update_gui PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
target_compile_options(iqtaxi_firmware_update_gui PRIVATE ${GLFW3_CFLAGS_OTHER} ${GLEW_CFLAGS_OTHER})
