#include "sequence/track.h"

u8 *track_vary_note(MusicTrack *track, u8 *pc)
{
    track->note = random_track_variation(*pc++);
    track->note += *pc++;
    return pc;
}
