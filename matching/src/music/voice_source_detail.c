#include "sequence/track.h"

void *voice_source_detail(s32 handle)
{
    s32 i;
    MusicTrack *track;

    if (!handle) {
        return 0;
    }
    for (i = 0, track = gMusicTracks; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle) {
            if (track->song) {
                return (void *)track->song->detail;
            }
            return track->effects->detail;
        }
    }
    return 0;
}
