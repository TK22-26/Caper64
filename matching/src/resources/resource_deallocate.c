#include "heap.h"
#include "sdk/interrupts.h"

void resource_deallocate(void *allocation)
{
    u32 saved = change_interrupt_mask(1);

    heap_return_block(allocation);
    change_interrupt_mask(saved);
}
