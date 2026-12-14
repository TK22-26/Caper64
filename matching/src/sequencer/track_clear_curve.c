#include "sequence/track.h"

u8 *track_clear_curve(MusicTrack *track, u8 *cursor)
{
    track->curve = NULL;
    return cursor;
}
