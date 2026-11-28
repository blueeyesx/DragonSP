#ifndef DRAGONSP_MEMORY_H
#define DRAGONSP_MEMORY_H

#include "gba_types.h"
#include <vector>

namespace dragonsp {

class Memory {
public:
    Memory();
    bool Initialize();
    void Shutdown();
    u8 Read8(u32 address) const;
    u16 Read16(u32 address) const;
    u32 Read32(u32 address) const;

private:
    std::vector<u8> bios_;
    std::vector<u8> ewram_;
    std::vector<u8> iwram_;
    std::vector<u8> io_;
};

}

#endif
