#include "common.h"
#include "sdk/audio.h"

void release_audio_update(AudioUpdate *update)
{
    update->next = gAudioSynth->updates;
    gAudioSynth->updates = update;
}
