#include "common.h"
#include "sdk/filters.h"

AudioCommand *pull_audio_bus(AudioFilter *filter, s16 *offset, s32 count, s32 time,
                             AudioCommand *commands)
{
    AudioBus *bus = (AudioBus *)filter;
    AudioFilter **sources = bus->sources;
    s32 i;

    {
        AudioCommand *cmd = commands++;
        cmd->op = 0x02000000 | 0x6C0;
        cmd->argument = count * 2;
    }
    {
        AudioCommand *cmd = commands++;
        cmd->op = 0x02000000 | 0x800;
        cmd->argument = count * 2;
    }
    for (i = 0; i < bus->count; i++) {
        commands = sources[i]->pull(sources[i], offset, count, time, commands);
    }
    return commands;
}
