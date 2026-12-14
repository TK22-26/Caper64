#ifndef CAPER64_SDK_ENVELOPE_H
#define CAPER64_SDK_ENVELOPE_H

#include "sdk/mixer.h"

extern s16 D_80090860[128];
#define PAN_GAIN D_80090860

typedef struct {
    AudioUpdate *next;
    s32 time;
    s16 type;
    s16 unityPitch;
    void *pitch;
    s16 volume;
    u8 pan;
    u8 mix;
    s32 duration;
    WaveTable *wave;
} StartUpdate;

void retire_voice(AudioSynth *synth, AudioLink *voice);
void release_audio_update(AudioUpdate *update);
f32 apply_envelope_rate(f32 volume, s32 samples, s16 whole, u16 fraction);
s16 compute_envelope_rate(f64 start, f64 target, s32 samples, u16 *fraction);
AudioCommand *mix_legacy_envelope(AudioEnvelope *env, s16 *input, s16 *offset, s32 count,
                                  s32 time, AudioCommand *commands);

#endif
