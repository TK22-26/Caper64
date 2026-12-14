#include "sequence/track.h"

void change_voice_flags(s32 handle, u32 mask, u32 bits)
{
    s32 i;
    MusicTrack *track;

    for (i = 0, track = gMusicTracks; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle) {
            track->status = (track->status & mask) | bits;
        }
    }
}
