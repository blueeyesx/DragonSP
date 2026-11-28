#ifndef DRAGONSP_GBA_TYPES_H
#define DRAGONSP_GBA_TYPES_H

#include <cstdint>

namespace dragonsp {
typedef std::uint8_t  u8;
typedef std::uint16_t u16;
typedef std::uint32_t u32;
typedef std::uint64_t u64;
typedef std::int8_t   s8;
typedef std::int16_t  s16;
typedef std::int32_t  s32;
typedef std::int64_t  s64;

static const unsigned kGbaScreenWidth = 240;
static const unsigned kGbaScreenHeight = 160;
}

#endif
