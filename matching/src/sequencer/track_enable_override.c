#include "sequence/track.h"

u8 *track_enable_override(MusicTrack *track, u8 *cursor)
{
    track->override = 1;
    return cursor;
}
