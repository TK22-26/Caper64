#include "sequence/track.h"

u8 *track_select_curve(MusicTrack *track, u8 *pc)
{
    s32 index = *pc++;

    if (index >= 128) {
        index &= 0x7F;
        index <<= 8;
        index |= *pc++;
    }
    track->curve = track->song->curves + index * 6;
    return pc;
}
