#include "common.h"
#include "sdk/effects.h"

AudioCommand *emit_low_pass_filter(LowPassFilter *filter, s32 buffer, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    s32 bank = buffer >> 8;
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0B000000 | sizeof(filter->coefficients);
        cmd->argument = guest_physical_address(filter->coefficients);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0E000000 | ((u8)filter->first << 16) | (u16)filter->gain;
        cmd->argument = (bank << 24) | (guest_physical_address(filter->state) & 0xFFFFFF);
    }
    filter->first = 0;
    return cursor;
}
