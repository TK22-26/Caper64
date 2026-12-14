#include "common.h"
#include "sdk/effects.h"

AudioCommand *resample_delay_tap(DelayEffect *effect, DelayTap *tap, s32 buffer,
                                 AudioCommand *commands)
{
    s32 span;
    f32 ratio;
    f32 needed;
    s32 samples;
    s32 count = MIXER_BLOCK;
    AudioCommand *cursor = commands;
    s16 *source;
    s32 alignment;
    u16 pitch;
    s32 channel;

    if (tap->resampler != NULL) {
        span = tap->output - tap->input;
        ratio = 1.0 - (s32)(advance_effect_phase(tap, MIXER_BLOCK) / span * 32768.0f) / 32768.0f;
        needed = tap->resampler->phase + ratio * count;
        samples = (s32)needed;
        tap->resampler->phase = needed - samples;

        source = effect->cursor + (tap->offset - tap->output);
        alignment = ((s32)source & 7) >> 1;
        cursor = load_delay_samples(effect, source - alignment, 0x2E0, samples + alignment, cursor);
        pitch = (s32)(ratio * 32768.0f);
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x05000000 | (guest_physical_address(tap->resampler->state) & 0xFFFFFF);
            channel = buffer >> 8;
            cmd->argument = (tap->resampler->first << 30) | (pitch << 14)
                | ((0x2E0 | (alignment * 2)) << 2) | (channel & 3);
        }
        tap->resampler->first = 0;
        samples -= count;
        tap->offset += samples;
    } else {
        cursor = load_delay_samples(effect, effect->cursor - tap->output, buffer, MIXER_BLOCK, cursor);
    }
    return cursor;
}
