#include "sequence/track.h"
#include "sequence/playback.h"

s32 adjust_voice_parameter(s32 handle, s32 value)
{
    s32 i;
    MusicTrack *track;
    s32 count;

    if (!handle) {
        return 0;
    }
    if (value < 0) {
        value = 0;
    } else if (value > 127) {
        value = 127;
    }
    i = 0;
    track = gMusicTracks;
    count = 0;
    for (; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle) {
            track->effectMix = value;
            track->lastEffectMix = 0xFF;
            count++;
        }
    }
    return count;
}
