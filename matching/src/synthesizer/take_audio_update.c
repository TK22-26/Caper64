#include "common.h"
#include "sdk/audio.h"

AudioUpdate *take_audio_update(void)
{
    AudioUpdate *update = NULL;
    if (gAudioSynth->updates != NULL) {
        update = gAudioSynth->updates;
        gAudioSynth->updates = update->next;
        update->next = NULL;
    }
    return update;
}
