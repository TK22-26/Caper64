#include "sequence/track.h"

u8 *read_gain_envelope(MusicTrack *track, u8 *pc)
{
    s32 time = *pc++;

    if (!time) {
        time = 1;
    }
    track->attack = time;
    track->attackRate = 1024 / time;
    track->decay = *pc++;

    time = *pc++;
    track->decayTime = time;
    track->sustain = *pc++;
    track->decayRate = (1.0 / (f32)time) * (f32)(track->sustain - track->decay);
    time = *pc++;
    track->sustainTime = time;
    track->release = *pc++;
    track->sustainRate = (1.0 / (f32)time) * (f32)(track->release - track->sustain);
    time = *pc++;
    track->releaseTime = time;
    track->releaseRate = 1.0 / (f32)time;
    return pc;
}
