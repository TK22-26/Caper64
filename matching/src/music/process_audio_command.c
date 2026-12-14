#include "sequence/commands.h"

#include "sequence/track.h"

void process_audio_command(VoiceCommand *command)
{
    switch (command->type) {
        case SET_VOICE_FLAG:
            change_voice_flags(command->value, ~1, 1);
            break;
        case CLEAR_VOICE_FLAG:
            change_voice_flags(command->value, ~1, 0);
            break;
        case CHANGE_EFFECT:
            select_effect_preset(command->value);
            break;
    }
}
