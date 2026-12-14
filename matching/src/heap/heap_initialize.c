#include "heap.h"

void heap_initialize(HeapBlock *base, u32 bytes)
{
    gHeapAllocationCount = 0;
    gHeapFreeList = base;
    gHeapBase = base;
    bytes = (bytes >> 3) << 3;
    gHeapSizeBytes = bytes;
    base->size = bytes;
    base->next = NULL;
}
