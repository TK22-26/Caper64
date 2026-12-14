#include "sequence/track.h"

s32 music_set_frequency(s32 handle, f32 frequency)
{
    s32 i;
    MusicTrack *track;
    s32 count;

    if (!handle) {
        return 0;
    }
    i = 0;
    track = D_800B066C;
    count = 0;
    for (; i < D_800B0664; i++, track++) {
        if (track->handle == handle) {
            track->tuning = frequency + track->fineTune;
            count++;
        }
    }
    return count;
}
