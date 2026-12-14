#include "common.h"
#include "sdk/audio.h"

void close_synth(AudioSynth *synth)
{
    if (gAudioSynth != NULL) {
        clear_audio_players(synth);
        gAudioSynth = NULL;
    }
}
