# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(lab2_zad1 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()
include(FreeRTOS_Kernel_import.cmake)

# Add executable. Default name is the project name, version 0.1

add_executable(lab2_zad1 lab2_zad1.cpp led.cpp buttons.cpp terminal.cpp rs485.cpp commands.cpp ws2812.cpp)

pico_set_program_name(lab2_zad1 "lab2_zad1")
pico_set_program_version(lab2_zad1 "0.1")

# no_flash means the target is to run from RAM
pico_set_binary_type(lab2_zad1 no_flash)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(lab2_zad1 1)
pico_enable_stdio_usb(lab2_zad1 0)

# Add the standard library to the build
target_link_libraries(lab2_zad1
        pico_cyw43_arch_none
        pico_stdlib
        hardware_timer
        hardware_gpio
        pico_aon_timer
        hardware_pwm
        hardware_i2c 
        hardware_pio
        FreeRTOS-Kernel-Heap4
        pico_async_context_freertos

        )

# Add the standard include files to the build
target_include_directories(lab2_zad1 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(lab2_zad1 
        pico_cyw43_arch_none
        )

pico_add_extra_outputs(lab2_zad1)

#wygeneruje header pio.h
pico_generate_pio_header(lab2_zad1 ${CMAKE_CURRENT_LIST_DIR}/ws2812.pio)
