#include "common.h"
#include "sdk/effects.h"

extern s32 gDelayPreset1[], gDelayPreset2[], gDelayPreset5[];
extern s32 gDelayPreset3[], gDelayPreset4[], gDefaultDelayPreset[];

void create_delay_effect(DelayEffect **slot, AudioConfig *config, AudioHeap *heap)
{
    DelayEffect *effect = allocate_audio_block(NULL, 0, heap, 1, sizeof(DelayEffect));
    s32 *parameters;
    u16 index;
    u16 i, field;

    *slot = effect;
    switch (config->effect) {
    case 1:
        parameters = gDelayPreset1;
        break;
    case 2:
        parameters = gDelayPreset2;
        break;
    case 5:
        parameters = gDelayPreset5;
        break;
    case 3:
        parameters = gDelayPreset3;
        break;
    case 4:
        parameters = gDelayPreset4;
        break;
    case 6:
        parameters = config->parameters;
        break;
    default:
        parameters = gDefaultDelayPreset;
        break;
    }

    effect->count = parameters[0];
    effect->length = parameters[1];
    field = 2;
    effect->taps = allocate_audio_block(NULL, 0, heap, effect->count, sizeof(DelayTap));
    effect->buffer = allocate_audio_block(NULL, 0, heap, effect->length, sizeof(s16));
    effect->cursor = effect->buffer;
    for (index = 0; index < effect->length; index++) {
        effect->buffer[index] = 0;
    }

    for (i = 0; i < effect->count; i++) {
        DelayTap *tap = &effect->taps[i];

        tap->input = parameters[field++];
        tap->output = parameters[field++];
        tap->feedforward = parameters[field++];
        tap->feedback = parameters[field++];
        tap->gain = parameters[field++];
        if (parameters[field]) {
            tap->increment = 2.0 * (parameters[field++] / 1000.0f) / config->sampleRate;
            tap->depth = ((f32)parameters[field++] / 173123.404906676) *
                         (tap->output - tap->input);
            tap->offset = 0;
            tap->position = 1.0f;
            tap->resampler = allocate_audio_block(NULL, 0, heap, 1, sizeof(AudioResampler));
            tap->resampler->state = allocate_audio_block(NULL, 0, heap, 1, 32);
            tap->resampler->phase = 0;
            tap->resampler->first = 1;
        } else {
            tap->resampler = NULL;
            field += 2;
        }
        if (parameters[field]) {
            tap->lowPass = allocate_audio_block(NULL, 0, heap, 1, sizeof(LowPassFilter));
            tap->lowPass->state = allocate_audio_block(NULL, 0, heap, 1, 8);
            tap->lowPass->cutoff = parameters[field++];
            build_low_pass_coefficients(tap->lowPass);
        } else {
            tap->lowPass = NULL;
            field++;
        }
    }
}
