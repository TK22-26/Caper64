#include "common.h"
#include "sdk/mixer.h"

void set_voice_pan(MixerVoice *voice, u8 pan)
{
    AudioUpdate *update;

    if (voice->physical != NULL) {
        update = reserve_mixer_update();
        if (update != NULL) {
            update->time = gAudioMixer->nextTime + voice->physical->offset;
            update->type = SET_PAN;
            update->value.number = pan;
            update->next = NULL;
            control_physical_voice(voice->physical, SET_UPDATE, update);
        }
    }
}
