#ifndef CAPER_HEAP_H
#define CAPER_HEAP_H

#include "common.h"

typedef struct HeapBlock {
    u32 size;
    struct HeapBlock *next;
    u32 reserved[2];
} HeapBlock;

extern u32 D_800BB870;
extern HeapBlock *D_800C0E0C;
extern HeapBlock *D_800C06B4;
extern u32 D_800BAF84;

u32 change_interrupt_mask(u32 mask);
u32 heap_free_bytes(void);
void heap_initialize(HeapBlock *base, u32 bytes);
void heap_fill(void *dest, u32 size, u32 value);
void *heap_take_low(u32 size);
void *heap_take_high(u32 size);
void heap_return_block(void *allocation);
void *resource_allocate(u32 size);
void *resource_allocate_high(u32 size);
void resource_deallocate(void *allocation);

#endif
