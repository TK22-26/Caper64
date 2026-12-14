#include "sequence/track.h"

SoundBank *voice_source(s32 handle)
{
    s32 i;
    MusicTrack *track;

    if (!handle) {
        return 0;
    }
    for (i = 0, track = gMusicTracks; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle) {
            return track->source;
        }
    }
    return 0;
}
