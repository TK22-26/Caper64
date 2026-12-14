#include "common.h"
#include "sequence/worker.h"

u32 configure_audio_frames(u32 frames, u32 frequency, u32 rate, u32 percent)
{
    u32 reserve;
    u32 samples = (frames * frequency + rate - 1) / rate;

    samples = (samples / FRAME_SAMPLES + 1) * FRAME_SAMPLES;
    gAudioFrameSamples = samples;
    gShortAudioFrameSamples = gAudioFrameSamples - FRAME_SAMPLES;
    gLongAudioFrameSamples = gAudioFrameSamples + FRAME_SAMPLES;
    reserve = gAudioFrameSamples * percent / 100;
    gAudioReserveSamples = reserve;
    reserve += FRAME_SAMPLES;
    return gAudioFrameSamples + reserve;
}
