if(NOT ENABLE_LINUX)
    find_package(SoapySDR REQUIRED)

    SOAPY_SDR_MODULE_UTIL(
            TARGET Microphase_E100
            SOURCES
            Registration.cpp
            e100_Streaming.cpp
            e100_Settings.cpp
            LIBRARIES
            ${SOAPYSDR_LIBRARIES}
            sdr_core
            sdr_driver
    )
endif()
