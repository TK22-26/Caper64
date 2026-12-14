#include "common.h"
#include "sdk/effects.h"

extern s32 gSynthPreset1[];
extern s32 gSynthPreset2[];
extern s32 gSynthPreset5[];
extern s32 gSynthPreset3[];
extern s32 gSynthPreset4[];
extern s32 gDefaultSynthPreset[];

void audio_effect_initialize(DelayEffect *effect, AudioConfig *config, AudioHeap *heap)
{
    s32 *settings;
    u16 i;
    u16 sample;
    u16 field;

    initialize_signal_filter(&effect->base, NULL, connect_effect_source, 5);
    effect->base.pull = audio_effect_pull;
    effect->set = audio_effect_set;
    switch (config->effect) {
    case 1:
        settings = gSynthPreset1;
        break;
    case 2:
        settings = gSynthPreset2;
        break;
    case 5:
        settings = gSynthPreset5;
        break;
    case 3:
        settings = gSynthPreset3;
        break;
    case 4:
        settings = gSynthPreset4;
        break;
    case 6:
        settings = config->parameters;
        break;
    default:
        settings = gDefaultSynthPreset;
        break;
    }

    effect->count = settings[0];
    effect->length = settings[1];
    effect->taps = allocate_audio_block(NULL, 0, heap, effect->count, sizeof(DelayTap));
    effect->buffer = allocate_audio_block(NULL, 0, heap, effect->length, sizeof(s16));
    effect->cursor = effect->buffer;
    field = 2;
    for (sample = 0; sample < effect->length; sample++) {
        effect->buffer[sample] = 0;
    }

    /* The two-word header is followed by eight settings per delay tap. */
    for (i = 0; i < effect->count; i++) {
        DelayTap *tap = &effect->taps[i];

        tap->input = settings[field++];
        tap->output = settings[field++];
        tap->feedforward = settings[field++];
        tap->feedback = settings[field++];
        tap->gain = settings[field++];
        if (settings[field]) {
            tap->increment = 2.0 * (settings[field++] / 1000.0f) / config->sampleRate;
            tap->depth = ((f32)settings[field++] / 173123.404906676) * (tap->output - tap->input);
            tap->position = 1.0f;
            tap->offset = 0;
            tap->resampler = allocate_audio_block(NULL, 0, heap, 1, sizeof(AudioResampler));
            tap->resampler->state = allocate_audio_block(NULL, 0, heap, 1, 32);
            tap->resampler->phase = 0;
            tap->resampler->first = 1;
        } else {
            tap->resampler = NULL;
            field += 2;
        }
        if (settings[field]) {
            tap->lowPass = allocate_audio_block(NULL, 0, heap, 1, sizeof(LowPassFilter));
            tap->lowPass->state = allocate_audio_block(NULL, 0, heap, 1, 8);
            tap->lowPass->cutoff = settings[field++];
            initialize_low_pass(tap->lowPass);
        } else {
            tap->lowPass = NULL;
            field++;
        }
    }
}
