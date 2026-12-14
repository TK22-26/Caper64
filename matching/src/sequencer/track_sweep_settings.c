#include "sequence/track.h"

u8 *track_sweep_settings(MusicTrack *track, u8 *cursor)
{
    track->sweepStart = *cursor++;
    track->sweep = *cursor++;
    track->sweepStep = *cursor++;
    return cursor;
}
