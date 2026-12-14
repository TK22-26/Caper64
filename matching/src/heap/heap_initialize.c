#include "heap.h"

void heap_initialize(HeapBlock *base, u32 bytes)
{
    D_800BB870 = 0;
    D_800C0E0C = base;
    D_800C06B4 = base;
    bytes = (bytes >> 3) << 3;
    D_800BAF84 = bytes;
    base->size = bytes;
    base->next = NULL;
}
