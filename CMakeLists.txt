cmake_minimum_required(VERSION 3.16)
project(DragonSP VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(dragonsp
    src/main.cpp
    src/core/cpu_arm7tdmi.cpp
    src/core/memory.cpp
    src/core/ppu.cpp
    src/core/emulator.cpp
)

target_include_directories(dragonsp PRIVATE src src/core)

if(MSVC)
    target_compile_options(dragonsp PRIVATE /W4)
else()
    target_compile_options(dragonsp PRIVATE -Wall -Wextra -Wpedantic)
endif()
