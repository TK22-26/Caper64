#include "common.h"
#include "sdk/mixer.h"

AudioCommand *write_audio_buffer(s32 time, AudioCommand *commands)
{
    AudioCommand *cursor = mix_output_channels(time, commands);
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x0D000000;
    }
    {
        AudioCommand *cmd = cursor++;
        cmd->op = 0x06000000 | (MIXER_BLOCK * 4 << 12);
        cmd->argument = (u32)gAudioMixer->destination;
    }
    return cursor;
}
