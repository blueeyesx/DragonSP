#include "cpu_arm7tdmi.h"
#include "memory.h"

namespace dragonsp {

CpuArm7Tdmi::CpuArm7Tdmi()
    : memory_(0), cpsr_(0x000000D3u), halted_(false)
{
    Reset();
}

void CpuArm7Tdmi::AttachMemory(Memory* memory)
{
    memory_ = memory;
}

void CpuArm7Tdmi::Reset()
{
    for (unsigned i = 0; i < 16; ++i) registers_[i] = 0;
    registers_[15] = 0x00000000u;
    cpsr_ = 0x000000D3u;
    halted_ = false;
}

void CpuArm7Tdmi::Step()
{
    // TODO: Implement ARM/Thumb instruction decode, execution, timing,
    // banked registers, exceptions, IRQ and SWI handling.
    if (memory_ != 0 && !halted_) {
        registers_[15] += 4;
    }
}

u32 CpuArm7Tdmi::ProgramCounter() const { return registers_[15]; }
bool CpuArm7Tdmi::IsHalted() const { return halted_; }

}
