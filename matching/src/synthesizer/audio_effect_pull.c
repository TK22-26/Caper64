#include "common.h"
#include "sdk/effects.h"

AudioCommand *audio_effect_pull(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    DelayEffect *effect = (DelayEffect *)filter;
    AudioFilter *source = filter->source;
    s16 input;
    s16 output;
    s16 mixed = 0x800;
    s16 *previous = NULL;
    s16 i;

    cursor = source->pull(source, offset, count, time, cursor);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x08000000;
        cmd->argument = (u16)(count * 2);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0C000000 | 0xDA83;
        cmd->argument = (0x6C0 << 16) | 0x6C0;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0C000000 | 0x5A82;
        cmd->argument = (0x800 << 16) | 0x6C0;
    }
    cursor = audio_delay_write(effect, effect->cursor, 0x6C0, count, cursor);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x02000000 | 0x800;
        cmd->argument = count * 2;
    }

    input = 0;
    output = 0x140;
    for (i = 0; i < effect->count; i++) {
        DelayTap *tap = &effect->taps[i];
        s16 *read = effect->cursor - tap->input;
        s16 *write = effect->cursor - tap->output;

        if (read == previous) {
            s16 swap = output;
            output = input;
            input = swap;
        } else {
            cursor = audio_delay_read(effect, read, input, count, cursor);
        }
        cursor = audio_effect_tap(effect, tap, output, count, cursor);
        if (tap->feedback) {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0C000000 | (u16)tap->feedback;
            cmd->argument = (input << 16) | (output & 0xFFFF);
            if (!tap->resampler && !tap->lowPass) {
                cursor = audio_delay_write(effect, write, output, count, cursor);
            }
        }
        if (tap->feedforward) {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0C000000 | (u16)tap->feedforward;
            cmd->argument = (output << 16) | (input & 0xFFFF);
            cursor = audio_delay_write(effect, read, input, count, cursor);
        }
        if (tap->lowPass) {
            cursor = emit_pole_filter(tap->lowPass, output, count, cursor);
        }
        if (!tap->resampler) {
            cursor = audio_delay_write(effect, write, output, count, cursor);
        }
        if (tap->gain) {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0C000000 | (u16)tap->gain;
            cmd->argument = (output << 16) | (mixed & 0xFFFF);
        }
        previous = effect->cursor + tap->output;
    }
    effect->cursor += count;
    if (effect->cursor > effect->buffer + effect->length) {
        effect->cursor -= effect->length;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0A000000 | (mixed & 0xFFFFFF);
        cmd->argument = (0x6C0 << 16) | (u16)(count * 2);
    }
    return cursor;
}
