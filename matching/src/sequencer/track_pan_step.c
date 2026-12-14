#include "sequence/track.h"

u8 *track_pan_step(MusicTrack *track, u8 *cursor)
{
    track->panStep = *cursor++;
    return cursor;
}
