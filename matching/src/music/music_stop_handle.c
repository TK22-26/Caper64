#include "sequence/track.h"

s32 music_stop_handle(s32 handle, s32 fade)
{
    s32 i;
    MusicTrack *track;
    s32 count;
    s32 duration;

    if (!handle) {
        return 0;
    }
    duration = fade ? fade : 1;
    i = 0;
    track = D_800B066C;
    count = 0;
    for (; i < D_800B0664; i++, track++) {
        if (track->handle == handle && track->fade == -1) {
            if (track->status & 1) {
                track->fadeLength = 1;
                track->fade = 0;
                track->status &= ~1;
            } else {
                track->fadeLength = duration;
                track->fade = fade;
            }
            count++;
        }
    }
    return count;
}
