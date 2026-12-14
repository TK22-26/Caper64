#include "common.h"
#include "sdk/audio.h"

AudioUpdate *reserve_mixer_update(void)
{
    AudioUpdate *update = NULL;
    if (AUDIO_MIXER->updates != NULL) {
        update = AUDIO_MIXER->updates;
        AUDIO_MIXER->updates = update->next;
        update->next = NULL;
    }
    return update;
}
