#include "common.h"
#include "sdk/audio.h"

void retire_voice(AudioSynth *synth, AudioLink *voice)
{
    remove_audio_link(voice);
    insert_audio_link(voice, &synth->retired);
}
