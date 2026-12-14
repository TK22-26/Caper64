#include "common.h"
#include "sdk/audio.h"

void initialize_synth(AudioSynth *synth, AudioConfig *config)
{
    if (gAudioSynth == NULL) {
        gAudioSynth = synth;
        audio_synth_initialize(synth, config);
    }
}
