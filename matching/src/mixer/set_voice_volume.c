#include "common.h"
#include "sdk/mixer.h"

void set_voice_volume(MixerVoice *voice, s16 volume, s32 micros)
{
    AudioUpdate *update;

    if (voice->physical != NULL) {
        update = reserve_mixer_update();
        if (update != NULL) {
            update->time = gAudioMixer->nextTime + voice->physical->offset;
            update->type = SET_VOLUME;
            update->value.number = volume;
            update->duration = aligned_mixer_samples(micros);
            update->next = NULL;
            control_physical_voice(voice->physical, SET_UPDATE, update);
        }
    }
}
