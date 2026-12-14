#include "common.h"
#include "sdk/audio.h"
#include "sdk/mixer.h"

void return_mixer_update(AudioUpdate *update)
{
    update->next = gAudioMixer->updates;
    gAudioMixer->updates = update;
}
