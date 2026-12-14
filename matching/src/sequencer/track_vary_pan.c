#include "sequence/track.h"

u8 *track_vary_pan(MusicTrack *track, u8 *pc)
{
    track->pan = random_track_variation(*pc++);
    track->pan += *pc++;
    return pc;
}
