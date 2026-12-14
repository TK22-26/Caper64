#include "sequence/track.h"

s32 music_count_handle(s32 handle)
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
            count++;
        }
    }
    return count;
}
