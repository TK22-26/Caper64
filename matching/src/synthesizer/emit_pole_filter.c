#include "common.h"
#include "sdk/effects.h"

AudioCommand *emit_pole_filter(LowPassFilter *filter, s16 buffer, s32 count, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x08000000 | (u16)buffer;
        cmd->argument = ((u16)buffer << 16) | (u16)(count * 2);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0B000000 | sizeof(filter->coefficients);
        cmd->argument = guest_physical_address(filter->coefficients);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0E000000 | ((u8)filter->first << 16) | (u16)filter->gain;
        cmd->argument = guest_physical_address(filter->state);
    }
    filter->first = 0;
    return cursor;
}
