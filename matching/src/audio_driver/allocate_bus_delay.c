#include "sequence/mixer.h"

DelayEffect *allocate_bus_delay(s16 index, AudioConfig *config, AudioHeap *heap)
{
    allocate_effect_state(&AUDIO_MIXER->aux->effects[index], config, heap);
    return AUDIO_MIXER->aux->effects[index];
}
