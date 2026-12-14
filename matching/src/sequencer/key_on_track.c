#include "sequence/track.h"

void key_on_track(MusicTrack *track, s32 index)
{
    if (track->active) {
        stop_mixer_voice(&D_800B0668[index]);
    }
    track->active = 1;
    start_mixer_voice(&D_800B0668[index], track->pending);
    track->pending = NULL;
}
