#include "sequence/mixer.h"

s32 mixer_heap_usage(void)
{
    return D_800B08D0.next - D_800B08D0.base;
}
