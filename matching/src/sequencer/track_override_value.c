#include "sequence/track.h"

u8 *track_override_value(MusicTrack *track, u8 *cursor)
{
    track->overrideValue = *cursor++;
    track->override = 0;
    return cursor;
}
