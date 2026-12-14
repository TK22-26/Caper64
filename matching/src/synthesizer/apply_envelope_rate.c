#include "common.h"

f32 apply_envelope_rate(f32 volume, s32 samples, s16 whole, u16 fraction)
{
    f32 multiplier;
    f32 rate;
    s32 i;

    samples >>= 3;
    if (!samples) {
        return volume;
    }
    rate = ((f32)(whole << 16) + (f32)fraction) / 65536.0f;
    multiplier = 1.0f;
    for (i = 0; i < 32; i++) {
        if (samples & 1) {
            multiplier *= rate;
        }
        samples >>= 1;
        if (!samples) {
            return volume * multiplier;
        }
        rate *= rate;
    }
    return volume * multiplier;
}
