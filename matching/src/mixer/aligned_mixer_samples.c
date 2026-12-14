#include "common.h"
#include "sdk/audio.h"

s32 aligned_mixer_samples(s32 micros)
{
    s32 samples = (s32)(f32)((f32)micros * AUDIO_MIXER->sampleRate / 1000000.0 + 0.5);
    return samples & ~15;
}
