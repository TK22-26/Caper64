#include "common.h"
#include "sdk/effects.h"

AudioCommand *load_delay_samples(DelayEffect *effect, s16 *source, s32 buffer, s32 count,
                                 AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    s16 *end = effect->buffer + effect->length;
    s16 *next;
    s32 before;
    s32 after;

    if (source < effect->buffer) {
        source += effect->length;
    }
    next = source + count;
    if (next > end) {
        before = end - source;
        after = next - end;
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x04000000 | (((before * 2) & 0xFFF) << 12) | (buffer & 0xFFF);
            cmd->argument = guest_physical_address(source);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x04000000 | (((after * 2) & 0xFFF) << 12) | ((buffer + before * 2) & 0xFFF);
            cmd->argument = guest_physical_address(effect->buffer);
        }
    } else {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x04000000 | (((count * 2) & 0xFFF) << 12) | (buffer & 0xFFF);
        cmd->argument = guest_physical_address(source);
    }
    return cursor;
}
