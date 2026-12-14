#include "sequence/track.h"

u8 *track_enable_d6(MusicTrack *track, u8 *cursor)
{
    track->flagD6 = 1;
    return cursor;
}
