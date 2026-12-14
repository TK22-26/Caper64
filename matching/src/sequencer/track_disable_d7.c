#include "sequence/track.h"

u8 *track_disable_d7(MusicTrack *track, u8 *cursor)
{
    track->flagD7 = 0;
    return cursor;
}
