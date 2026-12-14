#include "sequence/track.h"

s32 clear_track(MusicTrack *track)
{
    track->levelPC = NULL;
    track->pitchPC = NULL;
    track->song = NULL;
    track->effects = NULL;
    track->handle = 0;
    track->pending = NULL;
    return 0;
}
