#include "common.h"
#include "sequence/worker.h"

u32 configure_audio_frames(u32 frames, u32 frequency, u32 rate, u32 percent)
{
    u32 reserve;
    u32 samples = (frames * frequency + rate - 1) / rate;

    samples = (samples / FRAME_SAMPLES + 1) * FRAME_SAMPLES;
    D_800B08E0 = samples;
    D_800B08E4 = D_800B08E0 - FRAME_SAMPLES;
    D_800B08E8 = D_800B08E0 + FRAME_SAMPLES;
    reserve = D_800B08E0 * percent / 100;
    D_800B08EC = reserve;
    reserve += FRAME_SAMPLES;
    return D_800B08E0 + reserve;
}
