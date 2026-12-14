#include "common.h"
#include "sdk/hardware.h"

extern s32 gVideoClockHz;

s32 configure_ai_frequency(u32 frequency)
{
    u32 period = (f32)gVideoClockHz / (f32)frequency + 0.5f;
    u8 bits;

    if (period < 132) {
        return -1;
    }
    bits = period / 66;
    if (bits > 16) {
        bits = 16;
    }
    AI_DAC_RATE = period - 1;
    AI_BIT_RATE = bits - 1;
    return gVideoClockHz / (s32)period;
}
