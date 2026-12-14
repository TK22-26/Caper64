#include "common.h"
#include "sdk/mixer.h"

void set_voice_pitch(MixerVoice *voice, f32 pitch)
{
    AudioUpdate *update;

    if (voice->physical != NULL) {
        update = reserve_mixer_update();
        if (update != NULL) {
            update->time = gAudioMixer->nextTime + voice->physical->offset;
            update->type = SET_PITCH;
            update->value.ratio = pitch;
            update->next = NULL;
            control_physical_voice(voice->physical, SET_UPDATE, update);
        }
    }
}
