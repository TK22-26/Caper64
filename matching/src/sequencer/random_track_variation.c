#include "sequence/track.h"

s32 random_track_variation(s32 range)
{
    s32 i;
    u32 bits;

    for (i = 0; i < 8; i++) {
        bits = D_800B0684 & 0x48000000;
        D_800B0684 = (u32)D_800B0684 << 1;
        if ((bits == 0x48000000) | (bits == 0x08000000)) {
            D_800B0684 |= 1;
        }
    }
    return range * ((f32)D_800B0684 / 65536.0f / 65536.0f);
}
