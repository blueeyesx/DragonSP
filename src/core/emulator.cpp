#include "emulator.h"

namespace dragonsp {

Emulator::Emulator() : initialized_(false) {}

bool Emulator::Initialize()
{
    if (!memory_.Initialize()) return false;
    cpu_.AttachMemory(&memory_);
    Reset();
    initialized_ = true;
    return true;
}

void Emulator::Reset()
{
    cpu_.Reset();
    ppu_.Reset();
}

void Emulator::Shutdown()
{
    if (!initialized_) return;
    memory_.Shutdown();
    initialized_ = false;
}

}
