#include "sequence/track.h"

u8 *track_disable_d6(MusicTrack *track, u8 *cursor)
{
    track->flagD6 = 0;
    return cursor;
}
