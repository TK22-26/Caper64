#include "common.h"
#include "sdk/mixer.h"

AudioCommand *mix_output_channels(s32 time, AudioCommand *commands)
{
    AudioCommand *cursor = commands;
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x02000000 | 0x4E0;
        cmd->argument = MIXER_BLOCK * 4;
    }
    cursor = AUDIO_MIXER->main->pull(time, cursor);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0C000000 | 0x7FFF;
        cmd->argument = (0x7C0 << 16) | 0x4E0;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0C000000 | 0x7FFF;
        cmd->argument = (0x930 << 16) | 0x650;
    }
    return cursor;
}
