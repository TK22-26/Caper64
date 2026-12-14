#include "heap.h"
#include "sdk/interrupts.h"

u32 resource_free_capacity(void)
{
    u32 saved = change_interrupt_mask(1);
    u32 available = heap_free_bytes();

    change_interrupt_mask(saved);
    return available;
}
