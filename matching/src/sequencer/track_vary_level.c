#include "sequence/track.h"

u8 *track_vary_level(MusicTrack *track, u8 *pc)
{
    track->level = random_track_variation(*pc++);
    track->level += *pc++;
    return pc;
}
