
cmake_minimum_required(VERSION 3.28)

project(DragonSP LANGUAGES CXX ASM)

include(SymbianApp)

symbian_add_executable(
    DragonSP
    app.cc
    window_server.cc
    key_mapping.cc
    wallpaper_manager.cc
)

# The JPEG decoder uses Symbian leave-capable APIs (FileNewL/new(ELeave))
# inside a TRAP boundary. Enable the SDK C++ leave runtime for this source.
symbian_enable_native_leaves(DragonSP SOURCES window_server.cc)

target_link_libraries(
    DragonSP
    PRIVATE
    Symbian::Stackless
    Symbian::WindowServer
    Symbian::Gdi
    Symbian::Bitmap
    Symbian::ImageConversion
    Symbian::FileServer
)
