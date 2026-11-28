
cmake_minimum_required(VERSION 3.28)

project(DragonSP LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(
    DragonSP
    src/app.cc
    src/window_server.cc
)

target_link_libraries(
    DragonSP
    PRIVATE
    Symbian::Stackless
    Symbian::WindowServer
    Symbian::Gdi
)
