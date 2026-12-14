#ifndef CAPER_HEAP_H
#define CAPER_HEAP_H

#include "common.h"

typedef struct HeapBlock {
    u32 size;
    struct HeapBlock *next;
    u32 reserved[2];
} HeapBlock;

extern u32 gHeapAllocationCount;
extern HeapBlock *gHeapFreeList;
extern HeapBlock *gHeapBase;
extern u32 gHeapSizeBytes;

u32 heap_free_bytes(void);
void heap_initialize(HeapBlock *base, u32 bytes);
void heap_fill(void *dest, u32 size, u32 value);
void *heap_take_low(u32 size);
void *heap_take_high(u32 size);
void heap_return_block(void *allocation);
void *resource_allocate(u32 size);
void *resource_allocate_high(u32 size);
void resource_deallocate(void *allocation);

void *resource_allocate_clear(u32 bytes);
void resource_copy_bytes(const void *source, void *destination, u32 size);

s32 resource_arena_initialize(u8 *start, u32 bytes);

#endif
