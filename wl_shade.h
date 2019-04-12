#if defined(USE_SHADING) && !defined(_WL_SHADE_H_)
#define _WL_SHADE_H_

#include <stdint.h>

#define SHADE_COUNT 32

#define LSHADE_NOSHADING 0xff
#define LSHADE_NORMAL 0
#define LSHADE_FOG 5

namespace ShadeGlow
{
    enum e
    {
        off,
        on,
        max,
    };
}

extern uint8_t shadetable[ShadeGlow::max][SHADE_COUNT][256];

void InitLevelShadeTable();
int GetShade(int scale);

#endif
