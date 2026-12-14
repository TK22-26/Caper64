#include "common.h"
#include "sdk/audio.h"

void retire_mixer_voice(AudioLink *voice)
{
    remove_audio_link(voice);
    insert_audio_link(voice, &AUDIO_MIXER->retired);
}
