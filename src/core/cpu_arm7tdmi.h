#ifndef DRAGONSP_CPU_ARM7TDMI_H
#define DRAGONSP_CPU_ARM7TDMI_H

#include "gba_types.h"

namespace dragonsp {

class Memory;

class CpuArm7Tdmi {
public:
    CpuArm7Tdmi();
    void Reset();
    void AttachMemory(Memory* memory);
    void Step();

    u32 ProgramCounter() const;
    bool IsHalted() const;

private:
    Memory* memory_;
    u32 registers_[16];
    u32 cpsr_;
    bool halted_;
};

}

#endif
