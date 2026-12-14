#include "sequence/track.h"

s32 random_track_variation(s32 range)
{
    s32 i;
    u32 bits;

    for (i = 0; i < 8; i++) {
        bits = gTrackRandomState & 0x48000000;
        gTrackRandomState = (u32)gTrackRandomState << 1;
        if ((bits == 0x48000000) | (bits == 0x08000000)) {
            gTrackRandomState |= 1;
        }
    }
    return range * ((f32)gTrackRandomState / 65536.0f / 65536.0f);
}
