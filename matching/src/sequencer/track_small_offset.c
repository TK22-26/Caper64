#include "sequence/track.h"

u8 *track_small_offset(MusicTrack *track, u8 *cursor)
{
    track->smallOffset = *cursor++;
    track->largeOffset = 0;
    return cursor;
}
