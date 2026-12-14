#include "common.h"
#include "sequence/mixer.h"

void load_delay_preset(DelayPreset *preset)
{
    DelayEffect *effect = D_800C0BA8->aux->effects[0];
    s32 *parameters = (s32 *)preset;
    u16 field;
    u16 i;

    field = 2;
    effect->count = preset->sections;
    effect->length = preset->length;
    effect->taps = D_800C0BB8.taps;
    effect->buffer = D_800C0BB8.buffer;
    effect->cursor = effect->buffer;
    for (i = 0; i < effect->length; i++) {
        effect->buffer[i] = 0;
    }

    for (i = 0; i < effect->count; i++) {
        DelayTap *tap = &effect->taps[i];

        tap->input = parameters[field++];
        tap->output = parameters[field++];
        tap->feedforward = parameters[field++];
        tap->feedback = parameters[field++];
        tap->gain = parameters[field++];
        if (parameters[field]) {
            tap->increment = 2.0 * (parameters[field++] / 1000.0f) / D_800C0BA8->sampleRate;
            tap->depth = ((f32)parameters[field++] / 173123.404906676) *
                         (tap->output - tap->input);
            tap->offset = 0;
            tap->position = 1.0f;
            tap->resampler = D_800C0BC0.resampler;
            tap->resampler->state = D_800C0BC0.resampleState;
            tap->resampler->phase = 0;
            tap->resampler->first = 1;
        } else {
            tap->resampler = NULL;
            field += 2;
        }
        if (parameters[field]) {
            tap->lowPass = D_800C0BC0.filter;
            tap->lowPass->state = D_800C0BC0.filterState;
            tap->lowPass->cutoff = parameters[field++];
            build_low_pass_coefficients(tap->lowPass);
        } else {
            tap->lowPass = NULL;
            field++;
        }
    }
}
