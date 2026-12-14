#include "sequence/track.h"

u8 *scale_pitch_curve(MusicTrack *track, u8 *pc)
{
    f32 factor = (f32)*pc * (1.0 / 64.0);

    track->pitchScale = factor;
    track->pitch = track->basePitch * factor;
    return pc + 1;
}
