#include "common.h"
#include "sdk/mixer.h"

s32 allocate_mixer_voice(MixerVoice *voice, VoiceConfig *config)
{
    PhysicalVoice *physical = NULL;
    AudioUpdate *update;
    s32 stolen;

    voice->priority = config->priority;
    voice->unityPitch = config->unityPitch;
    voice->wave = NULL;
    voice->bus = config->bus;
    voice->state = 0;
    voice->physical = NULL;

    stolen = select_mixer_voice(&physical, config->priority);
    if (physical != NULL) {
        if (stolen) {
            /* Fade the old voice for two blocks, then leave a block before reuse. */
            physical->offset = MIXER_BLOCK * 3;
            physical->voice->physical = NULL;
            physical->voice = voice;
            voice->physical = physical;

            update = reserve_mixer_update();
            update->time = AUDIO_MIXER->nextTime;
            update->type = SET_VOLUME;
            update->value.number = 0;
            update->duration = MIXER_BLOCK * 2;
            control_physical_voice(voice->physical, SET_UPDATE, update);

            update = reserve_mixer_update();
            if (update != NULL) {
                update->time = AUDIO_MIXER->nextTime + physical->offset;
                update->type = STOP_VOICE;
                update->next = NULL;
                control_physical_voice(voice->physical, SET_UPDATE, update);
            }
        } else {
            physical->offset = 0;
            physical->voice = voice;
            voice->physical = physical;
        }
    }
    return physical != NULL;
}
