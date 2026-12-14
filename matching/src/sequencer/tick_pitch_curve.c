#include "sequence/track.h"

void tick_pitch_curve(MusicTrack *track)
{
    u8 value;

    do {
        track->pitchClock += 256;
        if (--track->pitchStep == 0) {
            value = *track->pitchPC++;
            if (value >= 128) {
                track->basePitch = (f32)(value & 0x7F) - 64.0;
                track->pitch = track->basePitch * track->pitchScale;
                value = *track->pitchPC++;
                if (value >= 128) {
                    track->pitchStep = (value & 0x7F) << 8;
                    track->pitchStep += *track->pitchPC++ + 2;
                } else {
                    track->pitchStep = value + 2;
                }
            } else {
                track->basePitch = (f32)value - 64.0;
                track->pitch = track->basePitch * track->pitchScale;
                track->pitchStep = 1;
            }
        }
    } while (track->pitchClock - track->clock < 0);
}
