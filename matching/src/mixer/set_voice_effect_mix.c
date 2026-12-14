#include "common.h"
#include "sdk/mixer.h"

void set_voice_effect_mix(MixerVoice *voice, u8 mix)
{
    AudioUpdate *update;

    if (voice->physical != NULL) {
        update = reserve_mixer_update();
        if (update != NULL) {
            update->time = AUDIO_MIXER->nextTime + voice->physical->offset;
            update->type = SET_EFFECT_MIX;
            if (mix > 127) {
                mix = 127;
            }
            update->value.number = mix;
            update->next = NULL;
            control_physical_voice(voice->physical, SET_UPDATE, update);
        }
    }
}
