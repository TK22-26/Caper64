#include "sequence/track.h"

u8 *track_level(MusicTrack *track, u8 *cursor)
{
    track->level = *cursor++;
    return cursor;
}
