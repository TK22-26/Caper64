#include "sequence/commands.h"
#include "sequence/track.h"

u8 *track_effect_index(MusicTrack *track, u8 *cursor)
{
    s32 effect = *cursor++;

    if (gEffectMode == 1) {
        select_effect_preset(effect);
    }
    return cursor;
}
