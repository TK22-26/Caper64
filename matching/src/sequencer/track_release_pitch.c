#include "sequence/track.h"

u8 *track_release_pitch(MusicTrack *track, u8 *cursor)
{
    track->holdPitch = 0;
    return cursor;
}
