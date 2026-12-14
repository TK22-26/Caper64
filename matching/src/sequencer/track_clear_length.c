#include "sequence/track.h"

u8 *track_clear_length(MusicTrack *track, u8 *cursor)
{
    track->noteLength = 0;
    return cursor;
}
