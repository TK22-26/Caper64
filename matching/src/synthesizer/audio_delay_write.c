#include "common.h"
#include "sdk/effects.h"

AudioCommand *audio_delay_write(DelayEffect *effect, s16 *destination, s32 buffer, s32 count,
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
    next = destination + count;
    if (next > end) {
        before = end - destination;
        after = next - end;
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x08000000;
            cmd->argument = (buffer << 16) | (u16)(before * 2);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x06000000;
            cmd->argument = guest_physical_address(destination);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x08000000;
            cmd->argument = ((buffer + before * 2) << 16) | (u16)(after * 2);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x06000000;
            cmd->argument = guest_physical_address(effect->buffer);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x08000000;
            cmd->argument = (u16)(count * 2);
        }
    } else {
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x08000000;
            cmd->argument = (buffer << 16) | (u16)(count * 2);
        }
        {
            AudioCommand *cmd = cursor++;
            cmd->op = 0x06000000;
            cmd->argument = guest_physical_address(destination);
        }
    }
    return cursor;
}
