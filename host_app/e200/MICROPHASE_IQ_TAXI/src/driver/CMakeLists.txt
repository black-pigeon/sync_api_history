if(ENABLE_WIN)
    set(TRANSPORT_SOURCES
        device.cpp
        IQTAXI/iqtaxi_udp_impl.cpp
        E100/e100_impl.cpp
        E200/e200_impl.cpp
        E206/e206_impl.cpp
        transport/local_ctrl.cpp
    )
    add_library(sdr_driver STATIC ${TRANSPORT_SOURCES})
else()
    file(GLOB_RECURSE TRANSPORT_SOURCES CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
    )
    add_library(sdr_driver SHARED ${TRANSPORT_SOURCES})
endif()

set(E200_NOOS_ROOT ${CMAKE_SOURCE_DIR}/../../../board/e200/init_ad9361_e200)
set(M300_NOOS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/M300/noos_ad9361)

set(M300_AD9361_SOURCES
    ${E200_NOOS_ROOT}/lib/ad9361/ad9361.c
    ${E200_NOOS_ROOT}/lib/ad9361/ad9361_api.c
    ${E200_NOOS_ROOT}/lib/ad9361/ad9361_conv.c
    ${E200_NOOS_ROOT}/lib/ad9361/ad9361_util.c
    ${E200_NOOS_ROOT}/lib/ad9361/delay.c
    ${E200_NOOS_ROOT}/lib/no_os/no_os_gpio.c
    ${E200_NOOS_ROOT}/lib/no_os/no_os_util.c
    ${M300_NOOS_DIR}/m300_axi_adc_core.c
    ${M300_NOOS_DIR}/m300_axi_dac_core.c
    ${M300_NOOS_DIR}/m300_ad9361_defaults.c
)

target_sources(sdr_driver PRIVATE ${M300_AD9361_SOURCES})

target_link_libraries(sdr_driver PUBLIC 
                    sdr_core
)

target_link_libraries(sdr_driver PRIVATE pthread)

target_compile_definitions(sdr_driver PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:__STDC_VERSION__=199901L>
)
                    
target_include_directories(sdr_driver PUBLIC
        ${SDR_INCLUDE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/M300
        ${M300_NOOS_DIR}
        ${E200_NOOS_ROOT}/lib/ad9361
        ${E200_NOOS_ROOT}/lib/no_os
)

if(ENABLE_WIN)

else()
    install(TARGETS sdr_driver
        LIBRARY DESTINATION /usr/local/lib
    )
    install(DIRECTORY ../../include/ DESTINATION include/iq_taxi)
endif()
