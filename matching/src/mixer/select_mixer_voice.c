#include "common.h"
#include "sdk/mixer.h"

s32 select_mixer_voice(PhysicalVoice **result, s16 priority)
{
    PhysicalVoice *voice;
    s32 stolen = 0;

    voice = (PhysicalVoice *)AUDIO_MIXER->retired.next;
    if (voice == NULL) {
        voice = (PhysicalVoice *)AUDIO_MIXER->available.next;
    }
    if (voice != NULL) {
        *result = voice;
        remove_audio_link(&voice->link);
        insert_audio_link(&voice->link, &AUDIO_MIXER->used);
    } else {
        for (voice = (PhysicalVoice *)AUDIO_MIXER->used.next; voice;
             voice = (PhysicalVoice *)voice->link.next) {
            if (voice->voice->priority <= priority && !voice->offset) {
                *result = voice;
                priority = voice->voice->priority;
                stolen = 1;
            }
        }
    }
    return stolen;
}
