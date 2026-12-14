#include "sequence/track.h"

u8 *track_stop_sweep(MusicTrack *track, u8 *cursor)
{
    track->sweep = 0;
    return cursor;
}
