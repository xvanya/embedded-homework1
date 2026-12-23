cmake_minimum_required(VERSION 3.22)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

set(CMAKE_PROJECT_NAME blink2_reg)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

project(${CMAKE_PROJECT_NAME})
enable_language(CXX ASM)

# Уся прошивка: startup (асемблер) + наш main.cpp. Жодного HAL.
add_executable(${CMAKE_PROJECT_NAME}
    startup_stm32f103xb.s
    main.cpp
)

# Експеримент із заняття: -DNO_VOLATILE=ON прибирає volatile з макроса REG32
option(NO_VOLATILE "Build register access without volatile" OFF)
if(NO_VOLATILE)
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE NO_VOLATILE)
endif()

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${CMAKE_PROJECT_NAME}>)
