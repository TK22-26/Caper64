#include "sequence/track.h"

void key_on_track(MusicTrack *track, s32 index)
{
    if (track->active) {
        stop_mixer_voice(&gSequenceVoices[index]);
    }
    track->active = 1;
    start_mixer_voice(&gSequenceVoices[index], track->pending);
    track->pending = NULL;
}
