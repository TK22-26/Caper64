#include "sequence/track.h"

s32 adjust_voice_parameter(s32 handle, s32 value)
{
    s32 i;
    MusicTrack *track;
    s32 count;

    if (!handle) {
        return 0;
    }
    if (value < 0) {
        value = 0;
    } else if (value > 127) {
        value = 127;
    }
    i = 0;
    track = D_800B066C;
    count = 0;
    for (; i < D_800B0664; i++, track++) {
        if (track->handle == handle) {
            track->effectMix = value;
            track->lastEffectMix = 0xFF;
            count++;
        }
    }
    return count;
}
