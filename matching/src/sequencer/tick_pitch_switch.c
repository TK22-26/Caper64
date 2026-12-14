#include "sequence/track.h"

f32 tick_pitch_switch(MusicTrack *track)
{
    if (--track->sweepTicks == 0) {
        if (!track->pitchOffset) {
            track->pitchOffset = track->sweepStart;
            track->sweepTicks = track->sweep;
        } else {
            track->pitchOffset = 0;
            track->sweepTicks = track->sweepStep;
        }
    }
    return track->pitchOffset;
}
