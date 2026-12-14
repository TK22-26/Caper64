#include "common.h"
#include "sdk/audio.h"

void release_audio_update(AudioUpdate *update)
{
    update->next = AUDIO_SYNTH->updates;
    AUDIO_SYNTH->updates = update;
}
