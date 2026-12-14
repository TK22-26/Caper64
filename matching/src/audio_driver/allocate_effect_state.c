#include "common.h"
#include "sequence/mixer.h"

void allocate_effect_state(DelayEffect **slot, AudioConfig *config, AudioHeap *heap)
{
    DelayEffect *state = allocate_audio_block(NULL, 0, heap, 1, sizeof(DelayEffect));

    *slot = state;
    state->set = audio_effect_set;
    D_800C0BB8.taps = allocate_audio_block(NULL, 0, heap, largest_audio_first_field(), sizeof(DelayTap));
    D_800C0BB8.buffer = allocate_audio_block(NULL, 0, heap, largest_audio_second_field(), sizeof(s16));
    D_800C0BC0.resampler = allocate_audio_block(NULL, 0, heap, 1, sizeof(AudioResampler));
    D_800C0BC0.resampleState = allocate_audio_block(NULL, 0, heap, 1, 0x20);
    D_800C0BC0.filter = allocate_audio_block(NULL, 0, heap, 1, sizeof(LowPassFilter));
    D_800C0BC0.filterState = allocate_audio_block(NULL, 0, heap, 1, 8);
    load_delay_preset(config->parameters);
}
