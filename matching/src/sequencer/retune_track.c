#include "sequence/track.h"

u8 *retune_track(MusicTrack *track, u8 *pc)
{
    f32 tune;
    s32 cents = *pc++;

    if (cents & 0x80) {
        cents |= ~0xFF;
    }
    tune = track->tuning - track->fineTune;
    track->fineTune = (f32)cents / 100.0;
    track->tuning = tune + track->fineTune;
    return pc;
}
