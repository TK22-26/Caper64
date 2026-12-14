#include "sequence/commands.h"

void queue_clear_voice_flag(s32 handle)
{
    VoiceCommand command;

    command.type = CLEAR_VOICE_FLAG;
    command.value = handle;
    push_audio_command(&command);
}
