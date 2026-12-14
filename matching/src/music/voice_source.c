#include "sequence/track.h"

SoundBank *voice_source(s32 handle)
{
    s32 i;
    MusicTrack *track;

    if (!handle) {
        return 0;
    }
    for (i = 0, track = D_800B066C; i < D_800B0664; i++, track++) {
        if (track->handle == handle) {
            return track->source;
        }
    }
    return 0;
}
