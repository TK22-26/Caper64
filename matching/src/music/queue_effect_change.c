#include "sequence/commands.h"

void queue_effect_change(s32 effect)
{
    VoiceCommand command;

    command.type = CHANGE_EFFECT;
    command.value = effect;
    gRequestedEffectPreset = effect;
    push_audio_command(&command);
}
