#include "common.h"
#include "sdk/mixer.h"

void start_mixer_voice(MixerVoice *voice, void *wave)
{
    AudioUpdate *update;

    if (voice->physical != NULL) {
        update = reserve_mixer_update();
        if (update != NULL) {
            update->time = gAudioMixer->nextTime + voice->physical->offset;
            update->type = START_VOICE;
            update->value.wave = wave;
            update->next = NULL;
            update->unityPitch = voice->unityPitch;
            control_physical_voice(voice->physical, SET_UPDATE, update);
        }
    }
}
