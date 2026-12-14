#include "common.h"
#include "sdk/filters.h"

AudioCommand *emit_output_commands(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                   AudioCommand *commands)
{
    OutputFilter *output = (OutputFilter *)filter;
    AudioFilter *source = filter->source;

    AudioCommand *cursor = source->pull(source, offset, count, time, commands);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x08000000;
        cmd->argument = (u16)(count * 2);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0D000000;
        cmd->argument = 0x04400580;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x08000000;
        cmd->argument = (u16)(count * 4);
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x06000000;
        cmd->argument = (u32)output->destination;
    }
    return cursor;
}
