#include "common.h"
#include "sdk/effects.h"

AudioFilter *create_effect_filter(AudioSynth *synth, s16 index, AudioConfig *config, AudioHeap *heap)
{
    audio_effect_initialize((DelayEffect *)synth->aux[index].effect, config, heap);
    connect_effect_source((AudioFilter *)synth->aux[index].effect, 1, &synth->aux[index]);
    connect_main_source(&synth->main->base, 2, synth->aux[index].effect);
    return (AudioFilter *)synth->aux[index].effect;
}
