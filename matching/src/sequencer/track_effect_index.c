#include "sequence/track.h"

extern s32 D_800B0690;
extern void select_effect_preset(s32 effect);

u8 *track_effect_index(MusicTrack *track, u8 *cursor)
{
    s32 effect = *cursor++;

    if (D_800B0690 == 1) {
        select_effect_preset(effect);
    }
    return cursor;
}
