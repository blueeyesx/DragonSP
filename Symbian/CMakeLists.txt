
cmake_minimum_required(VERSION 3.28)

project(DragonSP LANGUAGES CXX ASM)

include(SymbianApp)

# JPEG decoding is temporarily disabled while isolating the device startup failure.

symbian_add_executable(
    DragonSP
    app.cc
    window_server.cc
    key_mapping.cc
    wallpaper_manager.cc
)

target_link_libraries(
    DragonSP
    PRIVATE
    Symbian::Stackless
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::Bitmap
    Symbian::FileServer
)
