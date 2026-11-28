# DragonSP implementation roadmap

This is a staged plan. Items below are not implemented merely because they appear here.

## Stage 0 - Project foundation
- [x] Portable C++ project scaffold
- [x] CMake build
- [x] GitHub Actions source compile check
- [ ] Confirm exact Symbian Anna SDK/toolchain and native build command
- [ ] Add Symbian application entry point, resources, registration and packaging

## Stage 1 - GBA core correctness
- [ ] Complete ARM7TDMI ARM instruction set
- [ ] Complete Thumb instruction set
- [ ] CPSR/SPSR, banked registers, exceptions and IRQ
- [ ] GBA memory map, BIOS/HLE BIOS and cartridge ROM mapping
- [ ] Timers, DMA, serial, keypad and interrupt controller
- [ ] CPU and memory unit tests

## Stage 2 - Graphics and audio
- [ ] PPU modes 0-5, backgrounds, sprites, windows, blending
- [ ] VBlank/HBlank timing and framebuffer output
- [ ] APU channels, FIFO DMA and audio output
- [ ] Frame pacing and performance profiling on ARMv6

## Stage 3 - Application and game management
- [ ] Native Symbian UI and orientation handling
- [ ] ROM browser and Grid/List/Cover Box views
- [ ] Virtual folders, drag/drop and persistent layout
- [ ] Touch, QWERTY and remappable controls
- [ ] Save RAM, save states, BIOS selection and settings

## Stage 4 - Advanced features
- [ ] Fast-forward, filters, screenshots, logs and overlays
- [ ] Cheats and per-game configuration
- [ ] Wallpaper and audio settings
- [ ] Backup/restore and Bluetooth file transfer
- [ ] Bluetooth/Wi-Fi link emulation and remote sessions
- [ ] ARMv6 dynarec, only after interpreter correctness

## Important constraints
- Do not bundle copyrighted GBA BIOS files; the user must provide a legally obtained BIOS.
- A successful desktop CI build does not establish Symbian ABI compatibility.
- Test each stage on the actual Nokia E6 where possible.
