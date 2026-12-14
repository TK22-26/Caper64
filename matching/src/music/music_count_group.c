#include "sequence/track.h"

s32 music_count_group(s32 mask)
{
    s32 i;
    MusicTrack *track;
    s32 count;

    i = 0;
    track = gMusicTracks;
    count = 0;
    for (; i < gTrackCapacity; i++, track++) {
        if (track->pc && (track->effects ? mask & 1 : mask & 2)) {
            count++;
        }
    }
    return count;
}
