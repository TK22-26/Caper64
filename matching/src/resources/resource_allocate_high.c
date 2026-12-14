#include "heap.h"
#include "sdk/interrupts.h"

void *resource_allocate_high(u32 bytes)
{
    u32 saved = change_interrupt_mask(1);
    void *allocation = heap_take_high(bytes);

    change_interrupt_mask(saved);
    return allocation;
}
