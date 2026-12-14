#include "sequence/track.h"

void reset_pan_sweep(MusicTrack *track)
{
    track->panIndex = 0;
    track->panOrigin = track->panSource;
    track->panDirection = track->pan & 0x40;
}
