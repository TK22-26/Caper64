#include "sequence/track.h"

u32 voice_source_field(s32 handle)
{
    s32 i;
    MusicTrack *track;

    if (!handle) {
        return 0;
    }
    for (i = 0, track = gMusicTracks; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle) {
            if (track->song) {
                return track->song->flags;
            }
            return track->effects->flags;
        }
    }
    return 0;
}
