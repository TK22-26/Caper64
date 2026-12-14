#include "sequence/track.h"

void tick_pan_sweep(MusicTrack *track)
{
    u32 step = track->panStep;

    do {
        u32 phase = track->panIndex + step;
        track->panOrigin += 256;
        if (phase < 64) {
            track->panIndex = phase;
        } else {
            track->panIndex = phase & 63;
            phase >>= 6;
            if (!track->panDirection) {
                track->pan += phase;
                if (track->pan > 127) {
                    track->pan = 127;
                    track->panDirection = 1;
                }
            } else {
                track->pan -= phase;
                if ((track->pan > 127) | (track->pan == 0)) {
                    track->pan = 0;
                    track->panDirection = 0;
                }
            }
        }
    } while ((s32)(track->panOrigin - track->clock) < 0);
}
