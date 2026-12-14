#include "common.h"
#include "sdk/mixer.h"

DelayEffect *create_bus_effect(s16 bus, AudioConfig *config, AudioHeap *heap)
{
    create_delay_effect(&AUDIO_MIXER->aux->effects[bus], config, heap);
    return AUDIO_MIXER->aux->effects[bus];
}
