#include "sequence/track.h"

u8 *track_clear_modulation(MusicTrack *track, u8 *cursor)
{
    track->vibratoPeriod = 0;
    track->modulation = 0;
    return cursor;
}
