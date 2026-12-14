#ifndef CAPER64_SDK_EFFECTS_H
#define CAPER64_SDK_EFFECTS_H

#include "sdk/filters.h"
#include "sdk/mixer.h"
#include "sdk/hardware.h"

typedef struct {
    s16 cutoff;
    s16 gain;
    s32 reserved;
    s16 coefficients[16];
    void *state;
    s32 first;
} LowPassFilter;

typedef struct {
    u32 input;
    u32 output;
    s16 feedback;
    s16 feedforward;
    s16 gain;
    f32 increment;
    f32 position;
    s32 offset;
    f32 depth;
    LowPassFilter *lowPass;
    AudioResampler *resampler;
} DelayTap;

struct DelayEffect {
    AudioFilter base;
    s16 *buffer;
    s16 *cursor;
    u32 length;
    DelayTap *taps;
    u8 count;
    s32 (*set)(DelayEffect *, s32, s32 *);
};

typedef struct {
    AudioResampler *resampler;
    void *resampleState;
    LowPassFilter *filter;
    void *filterState;
} DelayStorage;

typedef struct {
    DelayTap *taps;
    s16 *buffer;
} DelayBuffers;

extern DelayBuffers gDelayBuffers;
extern DelayStorage gDelayTapStorage;

AudioCommand *load_delay_samples(DelayEffect *effect, s16 *source, s32 buffer, s32 count,
                                 AudioCommand *commands);
AudioCommand *save_delay_samples(DelayEffect *effect, s16 *destination, s32 buffer,
                                 AudioCommand *commands);
AudioCommand *audio_delay_read(DelayEffect *effect, s16 *source, s32 buffer, s32 count,
                               AudioCommand *commands);
AudioCommand *audio_delay_write(DelayEffect *effect, s16 *destination, s32 buffer, s32 count,
                                AudioCommand *commands);
AudioCommand *resample_delay_tap(DelayEffect *effect, DelayTap *tap, s32 buffer,
                                 AudioCommand *commands);
AudioCommand *audio_effect_tap(DelayEffect *effect, DelayTap *tap, s32 buffer,
                               s32 count, AudioCommand *commands);

AudioPull audio_effect_pull;
s32 audio_effect_set(DelayEffect *effect, s32 parameter, s32 *value);

void audio_effect_initialize(DelayEffect *effect, AudioConfig *config, AudioHeap *heap);

static __inline__ void initialize_low_pass(LowPassFilter *filter)
{
    s16 first;
    f64 ratio;
    f64 power;
    s32 i;

    filter->first = 1;
    /* The cutoff is scaled by one half in 16.16 fixed point. */
    first = (filter->cutoff * 0x8000) >> 16;
    filter->gain = 0x4000 - first;
    for (i = 7; i >= 0; i--) {
        filter->coefficients[i] = 0;
    }

    filter->coefficients[8] = first;
    power = ratio = first / 16384.0;
    for (i = 9; i < 16; i++) {
        power *= ratio;
        filter->coefficients[i] = (s32)(power * 16384.0);
    }
}

void build_low_pass_coefficients(LowPassFilter *filter);
AudioCommand *emit_low_pass_filter(LowPassFilter *filter, s32 buffer, AudioCommand *commands);
AudioCommand *emit_pole_filter(LowPassFilter *filter, s16 buffer, s32 count, AudioCommand *commands);
f32 advance_effect_phase(DelayTap *oscillator, s32 samples);

#endif
