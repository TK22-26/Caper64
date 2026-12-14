#include "sequence/track.h"

u8 *track_large_offset(MusicTrack *track, u8 *cursor)
{
    s32 high = *cursor++;

    track->largeOffset = (high << 8) | *cursor++;
    track->smallOffset = 0;
    return cursor;
}
