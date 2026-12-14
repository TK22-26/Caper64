#include "common.h"
#include "sdk/audio.h"

s32 duration_in_samples(AudioSynth *synth, s32 micros)
{
    return (s32)(f32)((f32)micros * synth->sampleRate / 1000000.0 + 0.5);
}
