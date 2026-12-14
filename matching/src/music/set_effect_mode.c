#include "sequence/commands.h"

s32 set_effect_mode(s32 mode)
{
    VoiceCommand command;
    s32 result = 1;

    if (!mode) {
        command.type = CHANGE_EFFECT;
        command.value = gRequestedEffectPreset;
        gRequestedEffectPreset = command.value;
        result = push_audio_command(&command);
    }
    if (result) {
        gEffectMode = mode;
    }
    return result;
}
