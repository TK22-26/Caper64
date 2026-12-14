#include "sequence/track.h"

u8 *track_pan(MusicTrack *track, u8 *cursor)
{
    track->pan = *cursor++ >> 1;
    return cursor;
}
