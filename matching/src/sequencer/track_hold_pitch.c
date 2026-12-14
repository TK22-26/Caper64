#include "sequence/track.h"

u8 *track_hold_pitch(MusicTrack *track, u8 *cursor)
{
    track->holdPitch = *cursor++;
    if (track->holdPitch) {
        track->heldFrequency = track->frequency;
    }
    return cursor;
}
