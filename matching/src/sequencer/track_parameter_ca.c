#include "sequence/track.h"

u8 *track_parameter_ca(MusicTrack *track, u8 *cursor)
{
    track->paramCA = *cursor++;
    return cursor;
}
