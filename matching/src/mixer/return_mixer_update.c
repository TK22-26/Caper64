#include "common.h"
#include "sdk/audio.h"

void return_mixer_update(AudioUpdate *update)
{
    update->next = AUDIO_MIXER->updates;
    AUDIO_MIXER->updates = update;
}
