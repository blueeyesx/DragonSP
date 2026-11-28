# DragonSP

DragonSP is a planned native Game Boy Advance emulator project for Nokia E6 / Symbian Anna (ARMv6).

> **Development status:** initial source scaffold only. This package is not yet a working GBA emulator and does not yet produce a Symbian `.sis`/`.sisx` package. The GitHub Actions workflow currently checks that the portable C++ foundation compiles on Ubuntu. A verified Symbian SDK/toolchain and packaging configuration must be added before native Nokia E6 builds are possible.

## Project goals

- Native Symbian Anna / ARMv6 application and Avkon/Window Server interface.
- GBA ARM7TDMI interpreter first; ARMv6 dynarec later.
- Memory bus, PPU, APU, DMA, IRQ, timers, save RAM and save states.
- ROM support: `.gba`, `.agb`, `.zip`.
- Game library with Grid, List and 4-cover Cover Box modes; virtual folders and icon organizer.
- Touchscreen, physical QWERTY and hybrid input.
- Wallpaper, audio, display filters, cheats, fast-forward, screenshots, logging, backup and multiplayer.

These are goals, not implemented features.

## Source layout

```text
DragonSP/
├── .github/workflows/ci.yml
├── CMakeLists.txt
├── README.md
├── docs/ROADMAP.md
└── src/
    ├── main.cpp
    └── core/
        ├── gba_types.h
        ├── cpu_arm7tdmi.h
        ├── cpu_arm7tdmi.cpp
        ├── memory.h
        ├── memory.cpp
        ├── ppu.h
        ├── ppu.cpp
        ├── emulator.h
        └── emulator.cpp
```

## Build the current scaffold on GitHub

1. Create a new GitHub repository named `DragonSP`.
2. Extract this ZIP and upload the **contents** of the `DragonSP` folder to the repository root.
3. Open **Actions** and run the `DragonSP - Source CI` workflow, or push a commit.
4. The workflow builds the portable scaffold and runs a basic startup check.

This CI build is a Linux validation build, **not** a Nokia E6 binary.

## Local build (Linux / desktop)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/dragonsp
```

The executable name is `dragonsp` (without the invisible formatting characters shown in some text renderers).

## Nokia E6 build status

A native Symbian build requires a compatible Symbian SDK/compiler, platform headers, application registration/resource files, and a verified packaging workflow. Do not treat a successful Ubuntu CI run as proof of ARMv6/Symbian compatibility. The Symbian target will be added after the exact SDK/toolchain and build command are confirmed.
