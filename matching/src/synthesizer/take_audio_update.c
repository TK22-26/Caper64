#include "common.h"
#include "sdk/audio.h"

AudioUpdate *take_audio_update(void)
{
    AudioUpdate *update = NULL;
    if (AUDIO_SYNTH->updates != NULL) {
        update = AUDIO_SYNTH->updates;
        AUDIO_SYNTH->updates = update->next;
        update->next = NULL;
    }
    return update;
}
