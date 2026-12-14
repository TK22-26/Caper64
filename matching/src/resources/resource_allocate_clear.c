#include "heap.h"
#include "sdk/interrupts.h"

void *resource_allocate_clear(u32 bytes)
{
    u32 mask = change_interrupt_mask(1);
    void *allocation = heap_take_low(bytes);

    if (allocation) {
        heap_fill(allocation, bytes, 0);
    }
    change_interrupt_mask(mask);
    return allocation;
}
