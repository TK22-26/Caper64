#include "sequence/mixer.h"
#include "sequence/commands.h"

s32 mixer_heap_usage(void)
{
    return gMixerHeap.next - gMixerHeap.base;
}
