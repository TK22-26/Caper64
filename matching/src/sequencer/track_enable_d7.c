#include "sequence/track.h"

u8 *track_enable_d7(MusicTrack *track, u8 *cursor)
{
    track->flagD7 = 1;
    return cursor;
}
