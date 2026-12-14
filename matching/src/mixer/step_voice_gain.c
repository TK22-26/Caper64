#include "sequence/mixer.h"

s16 step_voice_gain(s32 gain, s32 samples, s16 whole, u16 fraction)
{
    samples >>= 3;
    return samples ? gain + (((fraction * samples) >> 16) + whole * samples) : gain;
}
