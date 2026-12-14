#include "sequence/track.h"

u8 *track_disable_override(MusicTrack *track, u8 *cursor)
{
    track->override = 0;
    return cursor;
}
