#include "sequence/track.h"
#include "sequence/playback.h"

s32 music_set_pan(s32 handle, s32 pan)
{
    s32 i;
    MusicTrack *track;
    s32 count;

    if (!handle) {
        return 0;
    }
    i = 0;
    track = gMusicTracks;
    count = 0;
    for (; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle) {
            track->balance = pan;
            track->lastPan = 0xFF;
            count++;
        }
    }
    return count;
}
