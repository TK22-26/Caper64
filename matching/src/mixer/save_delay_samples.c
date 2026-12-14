#include "common.h"
#include "sdk/effects.h"

AudioCommand *save_delay_samples(DelayEffect *effect, s16 *destination, s32 buffer,
                                 AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    s16 *end = effect->buffer + effect->length;
    s16 *next;
    s32 before;
    s32 after;

    if (destination < effect->buffer) {
        destination += effect->length;
    }
    next = destination + MIXER_BLOCK;
    if (next > end) {
        before = end - destination;
        after = next - end;
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x06000000 | (((before * 2) & 0xFFF) << 12) | (buffer & 0xFFF);
            cmd->argument = guest_physical_address(destination);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x06000000 | (((after * 2) & 0xFFF) << 12) | ((buffer + before * 2) & 0xFFF);
            cmd->argument = guest_physical_address(effect->buffer);
        }
    } else {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x06000000 | ((MIXER_BLOCK * 2) << 12) | (buffer & 0xFFF);
        cmd->argument = guest_physical_address(destination);
    }
    return cursor;
}
