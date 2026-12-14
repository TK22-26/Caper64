#include "common.h"
#include "sdk/audio.h"

AudioUpdate *reserve_mixer_update(void)
{
    AudioUpdate *update = NULL;
    if (gAudioMixer->updates != NULL) {
        update = gAudioMixer->updates;
        gAudioMixer->updates = update->next;
        update->next = NULL;
    }
    return update;
}
