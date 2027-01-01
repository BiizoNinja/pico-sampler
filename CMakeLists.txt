# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# NEW: tell CMake where pico-extras is (the folder that directly contains "src")
set(PICO_EXTRAS_PATH C:/pico/pico-extras CACHE PATH "Path to pico-extras")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

# NEW: pull in pico-extras (right after the SDK import, before project)
include(pico_extras_import.cmake)

project(pico_sampler_project C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1
add_executable(pico_sampler_project 
src/main.c
sample_src/sample_4.c
src/sequencer.c 
src/audio_engine.c 
src/oled.c
src/ui.c
)

pico_set_program_name(pico_sampler_project "pico_sampler_project")
pico_set_program_version(pico_sampler_project "0.1")

# CHANGED: output over USB instead of UART
pico_enable_stdio_uart(pico_sampler_project 0)
pico_enable_stdio_usb(pico_sampler_project 1)

# Add the standard library to the build
target_link_libraries(pico_sampler_project
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(pico_sampler_project PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/include
)

# Add any user requested libraries
target_link_libraries(pico_sampler_project
        pico_audio_i2s   
        pico_multicore
        hardware_adc
        hardware_i2c
        )

# NEW: I2S pins. BCK = GPIO 7, LRCK is automatically GPIO 8, data = GPIO 6
target_compile_definitions(pico_sampler_project PRIVATE
        PICO_AUDIO_I2S_DATA_PIN=6
        PICO_AUDIO_I2S_CLOCK_PIN_BASE=7
        )

pico_add_extra_outputs(pico_sampler_project)