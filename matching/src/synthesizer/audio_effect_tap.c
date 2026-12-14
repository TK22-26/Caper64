#include "common.h"
#include "sdk/effects.h"

AudioCommand *audio_effect_tap(DelayEffect *effect, DelayTap *tap, s32 buffer,
                               s32 count, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    s32 span;
    f32 ratio;
    f32 needed;
    s32 samples;
    s16 *source;
    s32 alignment;

    if (tap->resampler != NULL) {
        span = tap->output - tap->input;
        ratio = 1.0 - (s32)(advance_effect_phase(tap, count) / span * 32768.0f) / 32768.0f;
        needed = tap->resampler->phase + ratio * count;
        samples = (s32)needed;
        tap->resampler->phase = needed - samples;

        source = effect->cursor + (tap->offset - tap->output);
        alignment = ((s32)source & 7) >> 1;
        cursor = audio_delay_read(effect, source - alignment, 0x280, samples + alignment, cursor);
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x08000000 | (0x280 + alignment * 2);
            cmd->argument = (buffer << 16) | (u16)(count * 2);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x05000000 | ((u8)tap->resampler->first << 16)
                | (u16)(s32)(ratio * 32768.0f);
            cmd->argument = guest_physical_address(tap->resampler->state);
        }
        tap->resampler->first = 0;
        tap->offset += samples - count;
    } else {
        cursor = audio_delay_read(effect, effect->cursor - tap->output, buffer, count, cursor);
    }
    return cursor;
}
