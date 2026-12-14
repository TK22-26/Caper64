#include "common.h"
#include "sdk/audio.h"

void initialize_synth(AudioSynth *synth, AudioConfig *config)
{
    if (AUDIO_SYNTH == NULL) {
        AUDIO_SYNTH = synth;
        audio_synth_initialize(synth, config);
    }
}
