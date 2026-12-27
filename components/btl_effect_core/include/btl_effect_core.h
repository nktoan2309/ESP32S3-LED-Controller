#pragma once
#include <stdint.h>

// Caller bounds phase by {8, 8, 14, 8, 4, 4, 2, 256, 1} for modes 1..9.
static inline uint8_t btl_pattern(unsigned mode, unsigned p, int8_t *direction)
{
    static const uint8_t center[] = {0x18, 0x3c, 0x7e, 0xff};
    static const uint8_t ends[] = {0x81, 0xc3, 0xe7, 0xff};
    *direction = (mode == 2 || (mode == 3 && p >= 7)) ? -1 : 1;
    switch (mode) {
    case 1:
        return 1u << p;
    case 2:
        return 0x80u >> p;
    case 3:
        return 1u << (p <= 7 ? p : 14 - p);
    case 4:
        return (1u << (p + 1)) - 1;
    case 5:
        return center[p];
    case 6:
        return ends[p];
    case 7:
        return p ? 0x55 : 0xaa;
    case 8:
        return (uint8_t)p;
    case 9:
        return 0xff;
    default:
        return 0;
    }
}

// Symmetric smoothstep. 0 <= t < 2*half, limit in thousandths.
static inline uint16_t btl_breath(uint32_t t, uint32_t half, uint32_t limit)
{
    uint32_t x = (t > half ? t - half : half - t) * 1000u / half;
    uint32_t envelope = x * x * (3000u - 2u * x) / 1000000u;
    return (limit * envelope + 500u) / 1000u;
}
