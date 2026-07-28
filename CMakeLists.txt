cmake_minimum_required(VERSION 3.20)
project(LowLevelCPP_EFM32 LANGUAGES CXX)

add_library(LowLevelCPP_EFM32 INTERFACE)
add_library(LowLevelCPP::EFM32 ALIAS LowLevelCPP_EFM32)

target_compile_features(LowLevelCPP_EFM32 INTERFACE cxx_std_20)

target_sources(
    LowLevelCPP_EFM32
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/Devices/ADCs/EFM32ADC.h
        ${CMAKE_CURRENT_SOURCE_DIR}/Devices/ADCs/EFM32IADC.h
        ${CMAKE_CURRENT_SOURCE_DIR}/Devices/DACs/EFM32DAC.h
        ${CMAKE_CURRENT_SOURCE_DIR}/Devices/I2CControllers/EFM32I2CAccess.h
        ${CMAKE_CURRENT_SOURCE_DIR}/Devices/PIOs/EFM32IOPin.h
        ${CMAKE_CURRENT_SOURCE_DIR}/Devices/SPIControllers/EFM32SPIAccess.h
        ${CMAKE_CURRENT_SOURCE_DIR}/Utilities/EFM32Delay.h
)

target_include_directories(
    LowLevelCPP_EFM32
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Devices/ADCs>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Devices/DACs>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Devices/I2CControllers>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Devices/PIOs>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Devices/SPIControllers>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Utilities>
)

if(NOT TARGET LowLevelEmbedded)
    if(NOT COMMAND CPMAddPackage)
        set(CPM_VERSION 0.43.1)
        message("Downloading CPM Package Manager version ${CPM_VERSION}")
        file(
            DOWNLOAD
            https://github.com/cpm-cmake/CPM.cmake/releases/download/v${CPM_VERSION}/CPM.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/CPM_${CPM_VERSION}.cmake
        )
        include("${CMAKE_CURRENT_BINARY_DIR}/CPM_${CPM_VERSION}.cmake")
    endif()

    CPMAddPackage(
        NAME LowLevelCPPClasses
        GITHUB_REPOSITORY JeroenVandezande/LowLevelCPPClasses
        GIT_TAG v4.0.0
    )
endif()

target_link_libraries(LowLevelCPP_EFM32 INTERFACE LowLevelEmbedded)
