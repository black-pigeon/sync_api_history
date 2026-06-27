if(ENABLE_WIN)
    set(TRANSPORT_SOURCES
        device.cpp
        IQTAXI/iqtaxi_udp_impl.cpp
        E100/e100_impl.cpp
        E200/e200_impl.cpp
        E200_MP2021/e200_mp2021_impl.cpp
        transport/local_ctrl.cpp
    )
    add_library(sdr_driver STATIC ${TRANSPORT_SOURCES})
else()
    file(GLOB_RECURSE TRANSPORT_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
    )
    add_library(sdr_driver SHARED ${TRANSPORT_SOURCES})
endif()

target_link_libraries(sdr_driver PUBLIC 
                    sdr_core
)

target_link_libraries(sdr_driver PRIVATE pthread)
                    
target_include_directories(sdr_driver PUBLIC
        ${SDR_INCLUDE_DIR}
)

if(ENABLE_WIN)

else()
    install(TARGETS sdr_driver
        LIBRARY DESTINATION /usr/local/lib
    )
    install(DIRECTORY ../../include/ DESTINATION include/iq_taxi)
endif()
