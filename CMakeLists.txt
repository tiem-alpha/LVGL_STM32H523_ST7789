cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME lvgl_prj)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Display driver & portable SPI bus
    Components/display/display_bus_spi.c
    Components/display/st7789/st7789.c

    # STM32 HAL BSP abstractions (GPIO, SPI, Time)
    Components/bsp/bsp_gpio.c
    Components/bsp/bsp_spi.c
    Components/bsp/bsp_time.c

    # LVGL port
    Components/lvgl_port/lvgl_port_disp.c

    # UI / Screens / Widgets / Assets
    Components/ui/ui.c
    Components/ui/screens/screen_boot.c
    Components/ui/widgets/loading_process.c
    Components/ui/assets/font_vietnamese_14.c

    # Logging
    Components/log/log.c
    Components/log/SEGGER_RTT.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Components/common
    Components/display
    Components/display/st7789
    Components/bsp
    Components/lvgl_port
    Components/ui
    Components/ui/screens
    Components/ui/widgets
    Components/ui/assets
    Components/log
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    LOG_ENABLE
)

# Force-include global system types & utility macros into all C sources
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-include${CMAKE_CURRENT_SOURCE_DIR}/Components/common/sys_types.h>
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    lvgl
)

set(LV_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/Core/Inc/lv_conf.h" CACHE STRING "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
add_subdirectory(Drivers/lvgl)
