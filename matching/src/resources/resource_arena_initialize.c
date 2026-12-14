#include "heap.h"

#include "scheduler.h"

extern MessageQueue gResourceDmaQueue;
extern void *gResourceDmaMessages[];

s32 resource_arena_initialize(u8 *start, u32 bytes)
{
    u32 aligned;

    create_message_queue(&gResourceDmaQueue, gResourceDmaMessages, 1);
    heap_fill(start, bytes, 0);
    aligned = (((u32)start + 15) >> 4) << 4;
    bytes -= aligned - (u32)start;
    heap_initialize((HeapBlock *)aligned, bytes);
    return 1;
}
