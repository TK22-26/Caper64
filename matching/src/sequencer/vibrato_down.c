#include "sequence/track.h"

u8 *vibrato_down(MusicTrack *track, u8 *pc)
{
    track->vibratoDelay = *pc++;
    track->vibratoPeriod = *pc++;
    track->vibratoDepth = -(f32)*pc++ / 50.0;
    track->vibratoRate = 6.2831852 / (f32)track->vibratoPeriod;
    return pc;
}
