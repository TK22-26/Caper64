#include "sequence/track.h"
#include "sequence/commands.h"

extern s32 gEffectMode;

u8 *track_effect_index(MusicTrack *track, u8 *cursor)
{
    s32 effect = *cursor++;

    if (gEffectMode == 1) {
        select_effect_preset(effect);
    }
    return cursor;
}
