#include "sequence/track.h"
#include "sequence/playback.h"

void music_stop_group(s32 mask, s32 fade)
{
    s32 i;
    MusicTrack *track;
    s32 duration = fade ? fade : 1;

    for (i = 0, track = gMusicTracks; i < gTrackCapacity; i++, track++) {
        if ((track->effects ? mask & 1 : mask & 2) && track->pc && track->fade == -1) {
            if (track->status & 1) {
                track->fadeLength = 1;
                track->fade = 0;
                track->status &= ~1;
            } else {
                track->fadeLength = duration;
                track->fade = fade;
            }
        }
    }
}
