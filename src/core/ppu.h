#ifndef DRAGONSP_PPU_H
#define DRAGONSP_PPU_H

#include "gba_types.h"
#include <vector>

namespace dragonsp {

class Ppu {
public:
    Ppu();
    void Reset();
    const std::vector<u16>& Framebuffer() const;

private:
    std::vector<u16> framebuffer_;
};

}

#endif
