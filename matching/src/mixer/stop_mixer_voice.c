#include "common.h"
#include "sdk/mixer.h"

void stop_mixer_voice(MixerVoice *voice)
{
    AudioUpdate *update;

    if (voice->physical != NULL) {
        update = reserve_mixer_update();
        if (update != NULL) {
            update->time = AUDIO_MIXER->nextTime + voice->physical->offset;
            update->type = STOP_VOICE;
            update->next = NULL;
            control_physical_voice(voice->physical, SET_UPDATE, update);
        }
    }
}
