#include "common.h"
#include "sdk/audio.h"

void close_synth(AudioSynth *synth)
{
    if (AUDIO_SYNTH != NULL) {
        clear_audio_players(synth);
        AUDIO_SYNTH = NULL;
    }
}
