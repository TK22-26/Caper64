#include "sequence/track.h"

f32 track_vibrato(MusicTrack *track)
{
    s32 ticks = track->elapsed - track->vibratoDelay;
    f32 value;

    if (ticks <= 0) {
        value = 0.0f;
    } else {
        value = sine_single(ticks * track->vibratoRate) * track->vibratoDepth;
        track->modulation = value;
    }
    return value;
}
