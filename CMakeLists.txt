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
set(CMAKE_PROJECT_NAME 00_basic)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Enable %f in newlib-nano for the LCD's show_float().
if(CMAKE_C_COMPILER_ID STREQUAL "GNU" OR STARM_TOOLCHAIN_CONFIG STREQUAL "STARM_HYBRID")
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE "LINKER:-u,_printf_float")
endif()

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE

    # APP
    APP/app_main.c
    APP/usmart_config.c
    APP/usmart_port.c
    APP/Tasks/usmart_task.c
    APP/Tasks/input_task.c
    APP/Tasks/uart_rx_task.c
    APP/Tasks/display_task.c

    # Service
    Service/UART/uart_service.c
    Service/LED/led_service.c
    Service/Buzzer/buzzer_service.c

    # BSP
    BSP/KEY/bsp_key.c
    BSP/LED/bsp_led.c
    BSP/BUZZER/bsp_buzzer.c
    BSP/UART/bsp_uart.c
    BSP/SPI_LCD/st7789.c
    BSP/SPI_LCD/fonts.c

    # 第三方组件
    Middlewares/MultiButton/multi_button.c
    Middlewares/USMART/usmart.c
    Middlewares/USMART/usmart_str.c

    # FreeRTOS
    RTOS/Src/croutine.c
    RTOS/Src/event_groups.c
    RTOS/Src/heap_4.c
    RTOS/Src/list.c
    RTOS/Src/port.c
    RTOS/Src/queue.c
    RTOS/Src/stream_buffer.c
    RTOS/Src/tasks.c
    RTOS/Src/timers.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE

    # APP
    APP
    APP/Tasks

    # Service
    Service/UART
    Service/LED
    Service/Buzzer

    # BSP
    BSP/LED
    BSP/UART
    BSP/BUZZER
    BSP/KEY
    BSP/SPI_LCD

    # 第三方组件
    Middlewares/MultiButton
    Middlewares/USMART

    # FreeRTOS
    RTOS/Inc
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
