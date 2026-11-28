#ifndef DRAGONSP_EMULATOR_H
#define DRAGONSP_EMULATOR_H

#include "cpu_arm7tdmi.h"
#include "memory.h"
#include "ppu.h"

namespace dragonsp {

class Emulator {
public:
    Emulator();
    bool Initialize();
    void Reset();
    void Shutdown();

private:
    Memory memory_;
    CpuArm7Tdmi cpu_;
    Ppu ppu_;
    bool initialized_;
};

}

#endif
