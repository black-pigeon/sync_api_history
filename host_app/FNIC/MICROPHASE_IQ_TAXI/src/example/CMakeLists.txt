add_executable(e100_test e100_test.cpp)
target_link_libraries(e100_test sdr_core sdr_driver)

add_executable(e100_rate_switch_probe e100_rate_switch_probe.cpp)
target_link_libraries(e100_rate_switch_probe sdr_core sdr_driver)

add_executable(m300_xdma_smoke m300_xdma_smoke.cpp)
target_link_libraries(m300_xdma_smoke sdr_core sdr_driver)

add_executable(m300_ad9361_spi_probe m300_ad9361_spi_probe.cpp)
target_link_libraries(m300_ad9361_spi_probe sdr_core sdr_driver)

add_executable(m300_ad9361_init_probe m300_ad9361_init_probe.cpp)
target_link_libraries(m300_ad9361_init_probe sdr_core sdr_driver)

add_executable(m300_ad9361_status_probe m300_ad9361_status_probe.cpp)
target_link_libraries(m300_ad9361_status_probe sdr_core sdr_driver)

add_executable(fnic_xdma_smoke fnic_xdma_smoke.cpp)
target_link_libraries(fnic_xdma_smoke sdr_core sdr_driver)

add_executable(fnic_c2h_raw_dump fnic_c2h_raw_dump.cpp)
target_link_libraries(fnic_c2h_raw_dump sdr_core sdr_driver)

add_executable(fnic_h2c_write_probe fnic_h2c_write_probe.cpp)
target_link_libraries(fnic_h2c_write_probe sdr_core sdr_driver)

add_executable(fnic_h2c_tx_smoke fnic_h2c_tx_smoke.cpp)
target_link_libraries(fnic_h2c_tx_smoke sdr_core sdr_driver)

add_executable(fnic_loopback_smoke fnic_loopback_smoke.cpp)
target_link_libraries(fnic_loopback_smoke sdr_core sdr_driver)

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

target_compile_definitions(e100_gui PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
target_compile_options(e100_gui PRIVATE ${GLFW3_CFLAGS_OTHER} ${GLEW_CFLAGS_OTHER})

add_executable(fnic_iq_viewer
    fnic_iq_viewer.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(fnic_iq_viewer PRIVATE
    ${SDR_INCLUDE_DIR}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${GLFW3_INCLUDE_DIRS}
    ${GLEW_INCLUDE_DIRS}
)

target_link_directories(fnic_iq_viewer PRIVATE
    ${GLFW3_LIBRARY_DIRS}
    ${GLEW_LIBRARY_DIRS}
)

target_link_libraries(fnic_iq_viewer PRIVATE
    sdr_core
    sdr_driver
    OpenGL::GL
    ${GLFW3_LIBRARIES}
    ${GLEW_LIBRARIES}
    ${CMAKE_DL_LIBS}
)

target_compile_definitions(fnic_iq_viewer PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
target_compile_options(fnic_iq_viewer PRIVATE ${GLFW3_CFLAGS_OTHER} ${GLEW_CFLAGS_OTHER})
