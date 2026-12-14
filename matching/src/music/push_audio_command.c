#include "sequence/commands.h"

s32 push_audio_command(VoiceCommand *command)
{
    s32 next = (gVoiceCommandWriteIndex + 1) % gVoiceCommandCapacity;

    if (next == gVoiceCommandReadIndex) {
        return 0;
    }
    move_mixer_bytes((u8 *)&gVoiceCommands[gVoiceCommandWriteIndex], (u8 *)command, sizeof(VoiceCommand));
    gVoiceCommandWriteIndex = next;
    return 1;
}
