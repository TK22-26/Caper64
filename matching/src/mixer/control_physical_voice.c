#include "common.h"
#include "sdk/mixer.h"

s32 control_physical_voice(PhysicalVoice *voice, s32 command, void *parameter)
{
    switch (command) {
    case SET_UPDATE:
        if (voice->envelope.tail != NULL) {
            voice->envelope.tail->next = parameter;
        } else {
            voice->envelope.head = parameter;
        }
        voice->envelope.tail = parameter;
        break;
    case RESET_VOICE:
        voice->envelope.first = 1;
        voice->envelope.motion = 0;
        voice->envelope.volume = 1;
        voice->envelope.duration = 0;
        voice->resampler.phase = 0;
        voice->resampler.first = 1;
        voice->resampler.unityPitch = 0;
        configure_voice_decoder(voice, command, parameter);
        break;
    case PLAY_VOICE:
        voice->envelope.motion = 1;
        break;
    default:
        configure_voice_decoder(voice, command, parameter);
        break;
    }
    return 0;
}
