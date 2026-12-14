#include "common.h"
#include "sequence/mixer.h"

void allocate_effect_state(DelayEffect **slot, AudioConfig *config, AudioHeap *heap)
{
    DelayEffect *state = allocate_audio_block(NULL, 0, heap, 1, sizeof(DelayEffect));

    *slot = state;
    state->set = audio_effect_set;
    gDelayBuffers.taps = allocate_audio_block(NULL, 0, heap, largest_audio_first_field(), sizeof(DelayTap));
    gDelayBuffers.buffer = allocate_audio_block(NULL, 0, heap, largest_audio_second_field(), sizeof(s16));
    gDelayTapStorage.resampler = allocate_audio_block(NULL, 0, heap, 1, sizeof(AudioResampler));
    gDelayTapStorage.resampleState = allocate_audio_block(NULL, 0, heap, 1, 0x20);
    gDelayTapStorage.filter = allocate_audio_block(NULL, 0, heap, 1, sizeof(LowPassFilter));
    gDelayTapStorage.filterState = allocate_audio_block(NULL, 0, heap, 1, 8);
    load_delay_preset(config->parameters);
}
