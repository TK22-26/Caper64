#ifndef CAPER_SEQUENCE_ENVELOPE_H
#define CAPER_SEQUENCE_ENVELOPE_H

#include "sequence/track.h"

/* Each instrument supplies seven bytes of envelope levels and timing. */
static __inline__ void read_track_envelope(MusicTrack *track, u8 *data)
{
    s32 time = *data++;

    if (!time) {
        time = 1;
    }
    track->attack = time;
    track->attackRate = 1024 / time;
    track->decay = *data++;

    time = *data++;
    track->decayTime = time;
    track->sustain = *data++;
    track->decayRate = (1.0 / (f32)time) * (f32)(track->sustain - track->decay);

    time = *data++;
    track->sustainTime = time;
    track->release = *data++;
    track->sustainRate = (1.0 / (f32)time) * (f32)(track->release - track->sustain);

    time = *data++;
    track->releaseTime = time;
    track->releaseRate = 1.0 / (f32)time;
}

#endif
