#include "sequence/track.h"

u8 *track_mark_parameter(MusicTrack *track, u8 *cursor)
{
    track->paramPending = 1;
    return cursor;
}
