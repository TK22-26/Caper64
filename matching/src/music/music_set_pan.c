#include "sequence/track.h"

s32 music_set_pan(s32 handle, s32 pan)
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
            track->balance = pan;
            track->lastPan = 0xFF;
            count++;
        }
    }
    return count;
}
