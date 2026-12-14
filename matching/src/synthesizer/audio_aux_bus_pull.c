#include "common.h"
#include "sdk/filters.h"

AudioCommand *audio_aux_bus_pull(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                                 AudioCommand *commands)
{
    AudioBus *bus = (AudioBus *)filter;
    AudioFilter **sources = bus->sources;
    s32 i;

    {
        AudioCommand *cmd = commands++;
        cmd->op = 0x02000000 | 0x440;
        cmd->argument = count * 2;
    }
    {
        AudioCommand *cmd = commands++;
        cmd->op = 0x02000000 | 0x580;
        cmd->argument = count * 2;
    }
    for (i = 0; i < bus->count; i++) {
        commands = sources[i]->pull(sources[i], offset, count, time, commands);
        {
            AudioCommand *cmd = commands++;
            cmd->op = 0x08000000;
            cmd->argument = (u16)(count * 2);
        }
        {
            AudioCommand *cmd = commands++;
            cmd->op = 0x0C000000 | 0x7FFF;
            cmd->argument = (0x6C0 << 16) | 0x440;
        }
        {
            AudioCommand *cmd = commands++;
            cmd->op = 0x0C000000 | 0x7FFF;
            cmd->argument = (0x800 << 16) | 0x580;
        }
    }
    return commands;
}
