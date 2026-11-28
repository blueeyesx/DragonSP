#include "memory.h"

namespace dragonsp {

Memory::Memory() {}

bool Memory::Initialize()
{
    // Allocate the basic GBA memory regions. Bus mapping and device registers
    // are intentionally not implemented in this scaffold.
    bios_.assign(0x4000, 0);
    ewram_.assign(0x40000, 0);
    iwram_.assign(0x8000, 0);
    io_.assign(0x400, 0);
    return true;
}

void Memory::Shutdown()
{
    bios_.clear();
    ewram_.clear();
    iwram_.clear();
    io_.clear();
}

u8 Memory::Read8(u32 address) const
{
    if (address >= 0x02000000u && address < 0x02040000u)
        return ewram_[address - 0x02000000u];
    if (address >= 0x03000000u && address < 0x03008000u)
        return iwram_[address - 0x03000000u];
    if (address >= 0x04000000u && address < 0x04000400u)
        return io_[address - 0x04000000u];
    return 0;
}

u16 Memory::Read16(u32 address) const
{
    return static_cast<u16>(Read8(address) |
        (static_cast<u16>(Read8(address + 1)) << 8));
}

u32 Memory::Read32(u32 address) const
{
    return static_cast<u32>(Read16(address)) |
        (static_cast<u32>(Read16(address + 2)) << 16);
}

}
