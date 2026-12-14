#include "common.h"
#include "sdk/effects.h"

AudioCommand *mix_delay_sections(s32 time, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    DelayEffect *effect = AUDIO_MIXER->aux->effect;
    s16 input = 0;
    s16 output = MIXER_BLOCK * 2;
    s16 mixed = 0x930;
    s16 i;
    s16 *previous = NULL;

    cursor = pull_aux_bus(time, cursor);
    /* Fold the auxiliary channels into the delay line. */
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0C000000 | 0xDA83;
        cmd->argument = (0x7C0 << 16) | 0x7C0;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0C000000 | 0x5A82;
        cmd->argument = (0x930 << 16) | 0x7C0;
    }
    cursor = save_delay_samples(effect, effect->cursor, 0x7C0, cursor);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x02000000 | 0x930;
        cmd->argument = MIXER_BLOCK * 2;
    }

    for (i = 0; i < effect->count; i++) {
        DelayTap *tap = &effect->taps[i];
        s16 *source = effect->cursor - tap->input;
        s16 *destination = effect->cursor - tap->output;

        if (source == previous) {
            s16 temp = output;
            output = input;
            input = temp;
        } else {
            cursor = load_delay_samples(effect, source, input, MIXER_BLOCK, cursor);
        }
        cursor = resample_delay_tap(effect, tap, output, cursor);
        if (tap->feedback) {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0C000000 | (u16)tap->feedback;
            cmd->argument = ((u32)(u16)input << 16) | (output & 0xFFFF);
            if (!tap->resampler && !tap->lowPass) {
                cursor = save_delay_samples(effect, destination, output, cursor);
            }
        }
        if (tap->feedforward) {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0C000000 | (u16)tap->feedforward;
            cmd->argument = ((u32)(u16)output << 16) | (input & 0xFFFF);
            cursor = save_delay_samples(effect, source, input, cursor);
        }
        if (tap->lowPass) {
            cursor = emit_low_pass_filter(tap->lowPass, output, cursor);
        }
        if (!tap->resampler) {
            cursor = save_delay_samples(effect, destination, output, cursor);
        }
        if (tap->gain) {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x0C000000 | (u16)tap->gain;
            cmd->argument = ((u32)(u16)output << 16) | 0x930;
        }
        previous = effect->cursor + tap->output;
    }

    effect->cursor += MIXER_BLOCK;
    if (effect->cursor > effect->buffer + effect->length) {
        effect->cursor -= effect->length;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0A000000 | (u16)mixed;
        cmd->argument = (0x7C0 << 16) | (MIXER_BLOCK * 2);
    }
    return cursor;
}
