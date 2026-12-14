#include "common.h"
#include "sdk/audio.h"

s32 mixer_samples(s32 micros)
{
    return (s32)(f32)((f32)micros * gAudioMixer->sampleRate / 1000000.0 + 0.5);
}
