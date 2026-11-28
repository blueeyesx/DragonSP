#include "ppu.h"

namespace dragonsp {

Ppu::Ppu() : framebuffer_(kGbaScreenWidth * kGbaScreenHeight, 0) {}

void Ppu::Reset()
{
    for (std::size_t i = 0; i < framebuffer_.size(); ++i)
        framebuffer_[i] = 0;
}

const std::vector<u16>& Ppu::Framebuffer() const
{
    return framebuffer_;
}

}
