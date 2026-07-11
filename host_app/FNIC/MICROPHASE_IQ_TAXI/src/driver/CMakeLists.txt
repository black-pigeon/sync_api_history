file(GLOB_RECURSE TRANSPORT_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)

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

if(ENABLE_WIN)
    add_library(sdr_driver STATIC
        ${TRANSPORT_SOURCES}
        ${M300_AD9361_SOURCES}
    )
else()
    add_library(sdr_driver SHARED
        ${TRANSPORT_SOURCES}
        ${M300_AD9361_SOURCES}
    )
endif()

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

if(NOT ENABLE_WIN)
   install(TARGETS sdr_driver
       LIBRARY DESTINATION /usr/local/lib
   )
    install(DIRECTORY ../../include/ DESTINATION include/iq_taxi)
endif()
