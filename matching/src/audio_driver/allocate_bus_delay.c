#include "sequence/mixer.h"

DelayEffect *allocate_bus_delay(s16 index, AudioConfig *config, AudioHeap *heap)
{
    allocate_effect_state(&gAudioMixer->aux->effects[index], config, heap);
    return gAudioMixer->aux->effects[index];
}
