#include "sequence/mixer.h"

AudioHeap *mixer_heap(void)
{
    return &gMixerHeap;
}
